// Sound effects (WAV samples) via SDL2_mixer.
// Logic (sample number remapping) taken over from menegdma-allegro.cpp.
#include <SDL.h>   // before dos.h (inp/outp macros)
#include "menegdma.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include <SDL_mixer.h>

int MENEGERDMA::jest_odtwarzany = 0;

extern bool logPlaySample;

bool hasSound = false;

#define MAX_SAMPLES 200
static Mix_Chunk *allSamples[MAX_SAMPLES];
static int allSampleIdx = 1;
static Mix_Chunk *globalSamples[MAX_SAMPLES];  // from data/sound.dat
static int globalCount = 0;

static Mix_Chunk *playWavChunk = 0;
static int playWavChannel = -1;

// shared with cd-emu.cpp (music); safe to call more than once
bool audioInit(void) {
  static bool tried = false;
  if ( tried ) return hasSound;
  tried = true;

  if ( SDL_InitSubSystem(SDL_INIT_AUDIO) != 0 ) {
    printLog("ERROR: SDL audio: %s\n", SDL_GetError());
    return false;
  }
  Mix_Init(MIX_INIT_MOD);  // S3M music; WAV needs no flag
  if ( Mix_OpenAudio(22050, AUDIO_S16SYS, 2, 1024) != 0 ) {
    printLog("ERROR: Mix_OpenAudio: %s\n", Mix_GetError());
    return false;
  }
  Mix_AllocateChannels(16);
  Mix_ReserveChannels(1);   // channel 0: game sound effects (sound.dat)
  hasSound = true;
  printLog("audio ok\n");
  return true;
}

void MENEGERDMA::Init(int, int, int, int) {
  audioInit();
}

#define SFX_CHANNEL 0
static int playingHandle = -1;

static void playSample(int nr) {
  if ( !hasSound ) return;

  if ( globalCount > 0 ) {
    // original MENEGERDMA: one voice; while a sample plays, only a higher
    // handle may interrupt it
    if ( nr < 0 || nr >= globalCount || !globalSamples[nr] ) return;
    if ( Mix_Playing(SFX_CHANNEL) && nr < playingHandle + 1 ) return;
    if ( logPlaySample ) printLog("play sample #%d (sound.dat)\n", nr);
    Mix_PlayChannel(SFX_CHANNEL, globalSamples[nr], 0);
    playingHandle = nr;
    return;
  }

  int origNr = nr;

  switch ( origNr ) {
    case 24: nr = 8; break; // cow

    case 68: case 69: case 70: nr = 25; break;    // choose mage
    case 35: case 36: nr = 23; break;             // choose lumberjack
    case 37: nr = 28; break;
    case 79: case 80: case 81: nr = 28; break;    // choose fighter
    case 46: case 47: case 48: nr = 29; break;    // choose archer
    case 101: case 102: case 103: nr = 32; break; // choose knight
    case 90: case 91: case 92: nr = 24; break;    // choose spearman
    case 58: case 59: case 60: nr = 48; break;    // choose priestess
    case 112: case 113: case 114: nr = 51; break; // choose bear (guess)

    case 71: case 72: case 73: nr = 42; break;    // move mage
    case 82: case 83: case 84: nr = 39; break;    // move fighter
    case 49: case 50: case 51: nr = 40; break;    // move archer
    case 104: case 105: case 106: nr = 43; break; // move knight
    case 93: case 94: case 95: nr = 40; break;    // move spearman
    case 61: case 62: case 63: nr = 41; break;    // move priestess
    case 115: case 116: case 117: nr = 51; break; // move bear (guess)

    case 167: case 168: case 169: nr = 27; break; // choose group
    case 170: nr = 45; break;                     // move group

    default:
      nr++;
  }

  if ( logPlaySample ) printLog("play sample #%d (orig %d)\n", nr, origNr);

  if ( nr < 0 || nr >= MAX_SAMPLES || allSamples[nr] == 0 ) return;
  Mix_PlayChannel(-1, allSamples[nr], 0);
}

int MENEGERDMA::operator()(int nr) {
  playSample(nr);
  return 0;
}

// raw PCM -> Mix_Chunk in the mixer's output format
static Mix_Chunk *makeChunk(SDL_AudioFormat srcFormat, int srcChannels, int srcFreq, const Uint8 *data, Uint32 len) {
  int freq, channels;
  Uint16 format;
  Mix_QuerySpec(&freq, &format, &channels);

  SDL_AudioCVT cvt;
  if ( SDL_BuildAudioCVT(&cvt, srcFormat, srcChannels, srcFreq, format, channels, freq) < 0 ) return 0;
  int frame = (SDL_AUDIO_BITSIZE(srcFormat) / 8) * srcChannels;
  cvt.len = (int)(len / frame) * frame;
  if ( cvt.len <= 0 ) return 0;
  cvt.buf = (Uint8 *)SDL_calloc(1, (size_t)cvt.len * (cvt.len_mult > 0 ? cvt.len_mult : 1) + 64);
  if ( !cvt.buf ) return 0;
  memcpy(cvt.buf, data, cvt.len);
  if ( cvt.needed && SDL_ConvertAudio(&cvt) < 0 ) { SDL_free(cvt.buf); return 0; }

  Mix_Chunk *c = (Mix_Chunk *)SDL_calloc(1, sizeof(Mix_Chunk));
  if ( !c ) { SDL_free(cvt.buf); return 0; }
  c->allocated = 1;   // Mix_FreeChunk frees abuf with SDL_free
  c->abuf = cvt.buf;
  c->alen = (Uint32)(cvt.needed ? cvt.len_cvt : cvt.len);
  c->volume = MIX_MAX_VOLUME;
  return c;
}

// Own WAV loading + conversion: Mix_LoadWAV_RW's converter has a buffer-size bug
// in some SDL2_mixer 2.8 builds (heap overflow for 8-bit mono files like ours).
static Mix_Chunk *loadWav(const char *fn) {
  FILE *f = myFopen(fn, "rb");  // handles upper/lower case file names
  if ( !f ) return 0;
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  if ( size <= 0 ) { fclose(f); return 0; }
  Uint8 *file = (Uint8 *)malloc(size);
  size_t got = file ? fread(file, 1, size, f) : 0;
  fclose(f);
  if ( !got ) { free(file); return 0; }

  SDL_AudioSpec spec;
  Uint8 *wav = 0;
  Uint32 wavLen = 0;
  if ( !SDL_LoadWAV_RW(SDL_RWFromConstMem(file, (int)got), 1, &spec, &wav, &wavLen) ) {
    printLog("ERROR: %s: %s\n", fn, SDL_GetError());
    free(file);
    return 0;
  }
  free(file);

  Mix_Chunk *c = makeChunk(spec.format, spec.channels, spec.freq, wav, wavLen);
  SDL_FreeWAV(wav);
  if ( !c ) printLog("ERROR: %s: %s\n", fn, SDL_GetError());
  return c;
}

int MENEGERDMA::InstalujWAV(const char *fn) {
  if ( !hasSound ) return 0;

  printLog("load sample %d from %s\n", allSampleIdx, fn);
  if ( allSampleIdx < MAX_SAMPLES ) allSamples[allSampleIdx] = loadWav(fn);
  allSampleIdx++;
  return 0;
}

// data/sound.dat (Polanie CD): all samples as raw 8-bit unsigned mono PCM,
// followed by `count` 32-bit little-endian lengths. Sound Blaster time constant
// 211 in the original = 22222 Hz.
int MENEGERDMA::LoadGlobalData(const char *fn, int count) {
  if ( !hasSound || count <= 0 || count > MAX_SAMPLES ) return 0;
  FILE *f = myFopen(fn, "rb");
  if ( !f ) return 0;
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  long dataLen = size - count * 4L;
  if ( dataLen <= 0 ) { fclose(f); return 0; }
  Uint8 *data = (Uint8 *)malloc(size);
  if ( !data || fread(data, 1, size, f) != (size_t)size ) { free(data); fclose(f); return 0; }
  fclose(f);

  long pos = 0;
  for ( int i = 0; i < count; i++ ) {
    const Uint8 *p = data + dataLen + i * 4;
    Uint32 len = p[0] | (p[1] << 8) | (p[2] << 16) | ((Uint32)p[3] << 24);
    if ( len == 0 || pos + (long)len > dataLen ) { printLog("sound.dat: bad length #%d\n", i); break; }
    globalSamples[i] = makeChunk(AUDIO_U8, 1, 22222, data + pos, len);
    pos += len;
    globalCount = i + 1;
  }
  free(data);
  printLog("sound.dat: %d samples loaded\n", globalCount);
  return 0;
}

int MENEGERDMA::PlayWav(const char *fn) {
  if ( !hasSound ) return 0;
  EndPlayWav();

  printLog("play wav %s\n", fn);
  playWavChunk = loadWav(fn);
  if ( !playWavChunk ) return -1;
  playWavChannel = Mix_PlayChannel(-1, playWavChunk, 0);
  return 0;
}

void MENEGERDMA::EndPlayWav(void) {
  if ( !playWavChunk ) return;
  if ( playWavChannel >= 0 ) Mix_HaltChannel(playWavChannel);
  Mix_FreeChunk(playWavChunk);
  playWavChunk = 0;
  playWavChannel = -1;
}

void MENEGERDMA::Przerwij_odtwarzanie_DMA(void) { // stop all samples
  if ( hasSound ) Mix_HaltChannel(-1);
}
