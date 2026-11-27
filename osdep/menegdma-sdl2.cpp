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
  hasSound = true;
  printLog("audio ok\n");
  return true;
}

void MENEGERDMA::Init(int, int, int, int) {
  audioInit();
}

static void playSample(int nr) {
  if ( !hasSound ) return;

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

static Mix_Chunk *loadWav(const char *fn) {
  // myFopen handles upper/lower case file names
  FILE *f = myFopen(fn, "rb");
  if ( !f ) return 0;
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  if ( size <= 0 ) { fclose(f); return 0; }
  void *buf = malloc(size);
  if ( !buf ) { fclose(f); return 0; }
  size_t got = fread(buf, 1, size, f);
  fclose(f);
  Mix_Chunk *c = Mix_LoadWAV_RW(SDL_RWFromConstMem(buf, (int)got), 1);
  free(buf);  // Mix_LoadWAV_RW converts into its own buffer
  if ( !c ) printLog("ERROR: %s: %s\n", fn, Mix_GetError());
  return c;
}

int MENEGERDMA::InstalujWAV(const char *fn) {
  if ( !hasSound ) return 0;

  printLog("load sample %d from %s\n", allSampleIdx, fn);
  if ( allSampleIdx < MAX_SAMPLES ) allSamples[allSampleIdx] = loadWav(fn);
  allSampleIdx++;
  return 0;
}

int MENEGERDMA::LoadGlobalData(const char *fn, int count) {
  printLog("TODO load %d samples from %s\n", count, fn);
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
