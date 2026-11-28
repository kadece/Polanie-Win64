/*
   S3M player for AdLib (OPL2 FM) instruments, as used by Polanie's music
   (graf/graf.NNN). libxmp/modplug play only sampled instruments, so these
   files were silent. Effect handling follows the behaviour of AdPlug's s3m
   player; the OPL chip is emulated by Nuked-OPL3 (third_party/, LGPL-2.1).
*/
#include "s3madlib.h"
#include <string.h>
#include <stdlib.h>

extern "C" {
#include "opl3.h"
}

namespace {

const uint16_t noteTable[12] = {340, 363, 385, 408, 432, 458, 485, 514, 544, 577, 611, 647};
const uint8_t opTable[9] = {0x00, 0x01, 0x02, 0x08, 0x09, 0x0a, 0x10, 0x11, 0x12};
const uint8_t vibratoTable[32] = {0, 24, 49, 74, 97, 120, 141, 161, 180, 197, 212, 224, 235, 244, 250, 253,
                                  255, 253, 250, 244, 235, 224, 212, 197, 180, 161, 141, 120, 97, 74, 49, 24};

struct Cell { uint8_t note, ins, vol, cmd, info; };   // note: 255 none, 254 off; vol: 255 none

struct Instr { uint8_t type; uint8_t d[12]; uint8_t volume; };

struct Chan {
  uint16_t freq, nextfreq;
  uint8_t oct, nextoct;
  uint8_t vol, inst, fx, info, dualinfo, key, trigger;
};

} // namespace

struct S3MAdlib::Impl {
  opl3_chip chip;
  int rate = 22050;

  uint8_t chnset[32];
  uint8_t orders[256];
  int ordnum = 0;
  Instr ins[100];
  int insnum = 0;
  Cell (*pat)[64][32] = 0;   // pat[p][row][chan]
  int patnum = 0;
  uint8_t initSpeed = 6, initTempo = 125;

  Chan ch[9];
  int speed, tempo, ord, row, tick;
  int patBreakRow, jumpOrd;
  bool loaded = false;
  double samplesPerTick = 0, sampleAcc = 0;

  ~Impl() { free(pat); }

  void write(int reg, int v) { OPL3_WriteRegBuffered(&chip, (uint16_t)reg, (uint8_t)v); }

  void setFreq(int c) {
    write(0xa0 + c, ch[c].freq & 255);
    write(0xb0 + c, ((ch[c].freq & 768) >> 8) + (ch[c].oct << 2) + (ch[c].key ? 32 : 0));
  }

  void setVolume(int c) {
    const Instr &in = ins[ch[c].inst];
    int op = opTable[c];
    int v = ch[c].vol;
    write(0x43 + op, (int)(63 - ((63 - (in.d[3] & 63)) / 63.0) * v) + (in.d[3] & 192));
    if ( in.d[10] & 1 )
      write(0x40 + op, (int)(63 - ((63 - (in.d[2] & 63)) / 63.0) * v) + (in.d[2] & 192));
  }

  void setInstrument(int c) {
    const Instr &in = ins[ch[c].inst];
    int op = opTable[c];
    write(0xb0 + c, 0); // stop old note
    write(0x20 + op, in.d[0]); write(0x23 + op, in.d[1]);
    write(0x40 + op, in.d[2]); write(0x43 + op, in.d[3]);
    write(0x60 + op, in.d[4]); write(0x63 + op, in.d[5]);
    write(0x80 + op, in.d[6]); write(0x83 + op, in.d[7]);
    write(0xe0 + op, in.d[8]); write(0xe3 + op, in.d[9]);
    write(0xc0 + c, in.d[10]);
  }

  void slideDown(int c, int amount) {
    ch[c].freq -= amount;
    if ( ch[c].freq <= 340 ) {
      if ( ch[c].oct ) { ch[c].oct--; ch[c].freq <<= 1; }
      else ch[c].freq = 340;
    }
  }

  void slideUp(int c, int amount) {
    ch[c].freq += amount;
    if ( ch[c].freq >= 686 ) {
      if ( ch[c].oct < 7 ) { ch[c].oct++; ch[c].freq >>= 1; }
      else ch[c].freq = 686;
    }
  }

  void volSlide(int c, int info) {
    int up = info >> 4, down = info & 15;
    if ( up ) { int v = ch[c].vol + up; ch[c].vol = v > 63 ? 63 : v; }
    else if ( down ) { int v = ch[c].vol - down; ch[c].vol = v < 0 ? 0 : v; }
    setVolume(c);
  }

  void tonePorta(int c, int info) {
    int cur = ch[c].freq + (ch[c].oct << 10);
    int dst = ch[c].nextfreq + (ch[c].nextoct << 10);
    if ( cur < dst ) {
      slideUp(c, info);
      if ( ch[c].freq + (ch[c].oct << 10) > dst ) { ch[c].freq = ch[c].nextfreq; ch[c].oct = ch[c].nextoct; }
    } else if ( cur > dst ) {
      slideDown(c, info);
      if ( ch[c].freq + (ch[c].oct << 10) < dst ) { ch[c].freq = ch[c].nextfreq; ch[c].oct = ch[c].nextoct; }
    }
    setFreq(c);
  }

  void vibrato(int c, int info) {
    int speed = info >> 4, depth = (info & 15) / 2;
    for ( int i = 0; i < speed; i++ ) {
      ch[c].trigger++;
      while ( ch[c].trigger >= 64 ) ch[c].trigger -= 64;
      int t = ch[c].trigger;
      int amount = vibratoTable[t & 31] * (depth + 1) / 128;
      if ( t < 32 ) slideUp(c, amount); else slideDown(c, amount);
    }
    setFreq(c);
  }

  void setTempo(int t) {
    if ( t < 32 ) t = 32;
    tempo = t;
    samplesPerTick = (double)rate * 5.0 / (2.0 * tempo);   // ticks/s = tempo * 2 / 5
  }

  int currentPattern(void) {
    // skip "+++" markers, wrap at end ("---" or past ordnum)
    for ( int guard = 0; guard < 512; guard++ ) {
      if ( ord >= ordnum || orders[ord] == 255 ) { ord = 0; continue; }
      if ( orders[ord] == 254 || orders[ord] >= patnum ) { ord++; continue; }
      return orders[ord];
    }
    return -1;
  }

  void rewind(void) {
    OPL3_Reset(&chip, rate);
    write(1, 32);   // allow waveform select (OPL2)
    memset(ch, 0, sizeof ch);
    speed = initSpeed ? initSpeed : 6;
    setTempo(initTempo ? initTempo : 125);
    ord = 0; row = 0; tick = 0;
    patBreakRow = -1; jumpOrd = -1;
    sampleAcc = 0;
  }

  void processRow(void) {
    int p = currentPattern();
    if ( p < 0 ) return;

    for ( int pc = 0; pc < 32; pc++ ) {
      if ( chnset[pc] < 16 || chnset[pc] > 24 ) continue;   // AdLib melody channels only
      int c = chnset[pc] - 16;
      const Cell &cell = pat[p][row][pc];

      if ( cell.ins && cell.ins <= insnum && ins[cell.ins - 1].type >= 2 ) {
        ch[c].inst = cell.ins - 1;
        ch[c].vol = ins[ch[c].inst].volume > 63 ? 63 : ins[ch[c].inst].volume;
        if ( cell.cmd != 7 ) setInstrument(c);   // G (tone porta) keeps the playing note
      }

      if ( cell.note < 254 ) {
        int n = cell.note & 15, o = cell.note >> 4;
        if ( n > 11 ) n = 11;
        if ( cell.cmd == 7 ) {             // G: tone portamento target
          ch[c].nextfreq = noteTable[n];
          ch[c].nextoct = o;
        } else {
          ch[c].freq = noteTable[n];
          ch[c].oct = o;
          ch[c].key = 0;
          setFreq(c);                      // retrigger
          ch[c].key = 1;
          ch[c].trigger = 0;
        }
      } else if ( cell.note == 254 ) {
        ch[c].key = 0;
      }

      if ( cell.vol != 255 ) {
        ch[c].vol = cell.vol > 63 ? 63 : cell.vol;
      }
      if ( cell.vol != 255 || cell.ins || cell.note < 254 ) setVolume(c);
      if ( cell.note <= 254 && cell.cmd != 7 ) setFreq(c);

      // effects: remember info for "continue" (00) parameters
      ch[c].fx = cell.cmd;
      if ( cell.info ) ch[c].info = cell.info;
      int info = ch[c].info;

      switch ( cell.cmd ) {
        case 1: if ( cell.info ) speed = cell.info; break;                            // A
        case 2: jumpOrd = cell.info; break;                                           // B
        case 3: patBreakRow = (cell.info >> 4) * 10 + (cell.info & 15); break;        // C (BCD)
        case 4:                                                                       // D: fine slides on tick 0
          if ( (info & 15) == 15 && (info >> 4) ) { int v = ch[c].vol + (info >> 4); ch[c].vol = v > 63 ? 63 : v; setVolume(c); }
          else if ( (info >> 4) == 15 && (info & 15) ) { int v = ch[c].vol - (info & 15); ch[c].vol = v < 0 ? 0 : v; setVolume(c); }
          break;
        case 5:                                                                       // E: fine porta down
          if ( (info >> 4) == 15 ) { slideDown(c, info & 15); setFreq(c); }
          else if ( (info >> 4) == 14 ) { slideDown(c, (info & 15) / 4 + 1); setFreq(c); }
          break;
        case 6:                                                                       // F: fine porta up
          if ( (info >> 4) == 15 ) { slideUp(c, info & 15); setFreq(c); }
          else if ( (info >> 4) == 14 ) { slideUp(c, (info & 15) / 4 + 1); setFreq(c); }
          break;
        case 10: ch[c].dualinfo = info; ch[c].trigger = 0; break;                     // J
        case 20: if ( cell.info >= 32 ) setTempo(cell.info); break;                  // T
      }
    }
  }

  void processTickEffects(void) {
    for ( int c = 0; c < 9; c++ ) {
      int info = ch[c].info;
      switch ( ch[c].fx ) {
        case 4:                                                                       // D (normal)
          if ( (info & 15) != 15 && (info >> 4) != 15 ) volSlide(c, info);
          break;
        case 5: if ( (info >> 4) < 14 ) { slideDown(c, info); setFreq(c); } break;   // E
        case 6: if ( (info >> 4) < 14 ) { slideUp(c, info); setFreq(c); } break;     // F
        case 7: tonePorta(c, info); break;                                           // G
        case 8: vibrato(c, info); break;                                             // H
        case 10: {                                                                   // J arpeggio
          int step = ch[c].trigger % 3, n;
          ch[c].trigger++;
          // approximate: shift F-number by semitone ratio
          static const double ratio[16] = {1, 1.0595, 1.1225, 1.1892, 1.2599, 1.3348, 1.4142, 1.4983,
                                           1.5874, 1.6818, 1.7818, 1.8877, 2, 2.1189, 2.2449, 2.3784};
          n = step == 0 ? 0 : (step == 1 ? (ch[c].dualinfo >> 4) : (ch[c].dualinfo & 15));
          uint16_t f = ch[c].freq;
          uint8_t o = ch[c].oct;
          int nf = (int)(f * ratio[n]);
          while ( nf > 1023 && o < 7 ) { nf >>= 1; o++; }
          write(0xa0 + c, nf & 255);
          write(0xb0 + c, ((nf & 768) >> 8) + (o << 2) + (ch[c].key ? 32 : 0));
          break;
        }
        case 11: vibrato(c, 0); volSlide(c, info); break;                             // K
        case 12: tonePorta(c, 0); volSlide(c, info); break;                           // L
      }
    }
  }

  void doTick(void) {
    if ( tick == 0 ) processRow();
    else processTickEffects();

    if ( ++tick >= speed ) {
      tick = 0;
      if ( jumpOrd >= 0 ) {
        ord = jumpOrd;
        row = patBreakRow >= 0 ? patBreakRow : 0;
      } else if ( patBreakRow >= 0 ) {
        ord++;
        row = patBreakRow;
      } else if ( ++row >= 64 ) {
        row = 0;
        ord++;
      }
      if ( row > 63 ) row = 0;
      jumpOrd = -1;
      patBreakRow = -1;
    }
  }

  bool load(const uint8_t *d, size_t len) {
    if ( len < 0x60 || memcmp(d + 0x2c, "SCRM", 4) != 0 ) return false;
    ordnum = d[0x20] | (d[0x21] << 8);
    insnum = d[0x22] | (d[0x23] << 8);
    patnum = d[0x24] | (d[0x25] << 8);
    if ( ordnum > 256 || insnum > 99 || patnum > 255 ) return false;
    initSpeed = d[0x31];
    initTempo = d[0x32];
    memcpy(chnset, d + 0x40, 32);
    size_t pos = 0x60;
    if ( pos + ordnum + 2 * (insnum + patnum) > len ) return false;
    memcpy(orders, d + pos, ordnum);
    pos += ordnum;

    memset(ins, 0, sizeof ins);
    for ( int i = 0; i < insnum; i++ ) {
      size_t ip = (size_t)(d[pos + 2 * i] | (d[pos + 2 * i + 1] << 8)) * 16;
      if ( ip + 0x50 > len ) continue;
      ins[i].type = d[ip];
      memcpy(ins[i].d, d + ip + 0x10, 12);
      ins[i].volume = d[ip + 0x1c];
    }
    size_t patPtrs = pos + 2 * insnum;

    free(pat);
    pat = (Cell (*)[64][32])malloc(sizeof(Cell[64][32]) * (patnum ? patnum : 1));
    if ( !pat ) return false;
    for ( int p = 0; p < patnum; p++ ) {
      for ( int r = 0; r < 64; r++ )
        for ( int c = 0; c < 32; c++ ) { Cell e = {255, 0, 255, 0, 0}; pat[p][r][c] = e; }
      size_t pp = (size_t)(d[patPtrs + 2 * p] | (d[patPtrs + 2 * p + 1] << 8)) * 16;
      if ( !pp || pp + 2 > len ) continue;
      size_t plen = d[pp] | (d[pp + 1] << 8);
      size_t q = pp + 2, end = pp + plen;
      if ( end > len ) end = len;
      int r = 0;
      while ( r < 64 && q < end ) {
        uint8_t what = d[q++];
        if ( !what ) { r++; continue; }
        Cell &e = pat[p][r][what & 31];
        if ( what & 32 ) { if ( q + 2 > end ) break; e.note = d[q]; e.ins = d[q + 1]; q += 2; }
        if ( what & 64 ) { if ( q + 1 > end ) break; e.vol = d[q]; q += 1; }
        if ( what & 128 ) { if ( q + 2 > end ) break; e.cmd = d[q]; e.info = d[q + 1]; q += 2; }
      }
    }
    loaded = true;
    rewind();
    return true;
  }

  void render(int16_t *out, int frames) {
    while ( frames > 0 ) {
      if ( sampleAcc <= 0 ) {
        doTick();
        sampleAcc += samplesPerTick;
      }
      int n = (int)sampleAcc + 1;
      if ( n > frames ) n = frames;
      if ( n < 1 ) n = 1;
      OPL3_GenerateStream(&chip, out, n);
      out += 2 * n;
      frames -= n;
      sampleAcc -= n;
    }
  }
};

S3MAdlib::S3MAdlib() : d(new Impl) {}
S3MAdlib::~S3MAdlib() { delete d; }

bool S3MAdlib::load(const uint8_t *data, size_t len, int rate) {
  d->rate = rate;
  return d->load(data, len);
}

bool S3MAdlib::isAdlib(const uint8_t *data, size_t len) {
  if ( len < 0x60 || memcmp(data + 0x2c, "SCRM", 4) != 0 ) return false;
  for ( int i = 0; i < 32; i++ ) if ( data[0x40 + i] >= 16 && data[0x40 + i] <= 24 ) return true;
  return false;
}

void S3MAdlib::render(int16_t *stereo, int frames) {
  if ( !d->loaded ) { memset(stereo, 0, frames * 4); return; }
  d->render(stereo, frames);
}
