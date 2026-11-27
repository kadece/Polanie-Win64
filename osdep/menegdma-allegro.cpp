#include "menegdma.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _SDL_H
# include <allegro.h>
#endif

int MENEGERDMA::jest_odtwarzany = 0;

static SAMPLE **allSamples = 0;
static int allSampleIdx = 1;
static SAMPLE *playingSample = 0;

extern bool logPlaySample;

bool hasSound = false;

#define isPlaying (MENEGERDMA::jest_odtwarzany)

// //////////
void MENEGERDMA::Init(int, int, int, int) {
  if ( install_sound(DIGI_AUTODETECT, MIDI_NONE, ".") != 0 ) {
    hasSound = false; 
    printLog("ERROR: install_sound: %s\n", allegro_error);
    return;
  }

  hasSound = true; 
  allSamples = (SAMPLE**)calloc(200, sizeof(void*));
}

// //////////
static void playSample(int nr) {
  if ( !hasSound ) return;

  int origNr = nr;

  //*
  switch(origNr) {
    case 24: nr = 8; break; // Muhh from cow

    case 68: case 69: case 70: nr = 25; break; // choose mage
    case 35: case 36: nr = 23; break; // choose lumberjack
      case 37: nr = 28; break; // choose lumberjack ; Häh
    case 79: case 80: case 81: nr = 28; break; // choose Fighter
    case 46: case 47: case 48: nr = 29; break; // choose Bogenschütze
    case 101: case 102: case 103: nr = 32; break; // choose knight
    case 90: case 91: case 92: nr = 24; break; // choose Speerwerfer
    case 58: case 59: case 60: nr = 48; break; // choose female priest
    case 112: case 113: case 114: nr = 51; break; // choose bear (guess)

    case 71: case 72: case 73: nr = 42; break; // move mage
    case 82: case 83: case 84: nr = 39; break; // move fighter
    case 49: case 50: case 51: nr = 40; break; // move Bogenschütze
    case 104: case 105: case 106: nr = 43; break; // move knight
    case 93: case 94: case 95: nr = 40; break; // move Speerwerfer
    case 61: case 62: case 63: nr = 41; break; // move female priest
    case 115: case 116: case 117: nr = 51; break; // move bear (guess)

    case 167: case 168: case 169: nr = 27; break; // choose group
    case 170: nr = 45; break; // move group

    default:
      // OK: "building destroyed", choose building, 
      nr++;
  }/**/

  if ( logPlaySample ) {
    printLog("play sample #%d (orig %d)\n", nr, origNr);
  }

  if ( allSamples[nr] == 0 ) return;
  play_sample(allSamples[nr], 255, 127, 1000, 0); 
}

// //////////
int MENEGERDMA::operator()(int nr) {
  playSample(nr);
  return 0;
}

int MENEGERDMA::InstalujWAV(const char *fn) {
  if ( !hasSound ) return 0;

  printLog("load sample from %s ... ", fn);
  allSamples[allSampleIdx] = load_wav(fn);
  if ( allSamples[allSampleIdx] == 0 ) {
    printLog("ERROR %s\n", allegro_error);
  } else {
    /*
if ( allSampleIdx == 4 ) {
  playSample(allSampleIdx);
}
   */
    printLog("ok\n");
  }
  allSampleIdx++;

  return 0;
}

int MENEGERDMA::LoadGlobalData(const char *fn, int count) {
printLog("TODO load %d samples from %s\n", count, fn);
  return 0;
}

static SAMPLE *playWavSample = 0;
 
int MENEGERDMA::PlayWav(const char *fn) {
  if ( !hasSound ) return 0;

  printLog("play wav %s ... ", fn);
  playWavSample = load_wav(fn);
  if ( !playWavSample ) {
    printLog("ERROR: %s\n", allegro_error);
    return -1;
  }

  play_sample(playWavSample, 255, 127, 1000, 0); 
  printLog("ok\n");
  return 0;
}

void MENEGERDMA::EndPlayWav(void) {
  if ( !playWavSample ) return;
  destroy_sample(playWavSample);
  playWavSample = 0; 
}

void MENEGERDMA::Przerwij_odtwarzanie_DMA(void) { // interrupt/stop playing
  //deallocate_voice(0); 
  // TODO
}

