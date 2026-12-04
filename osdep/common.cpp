/*
   common to all platforms / libraries
*/
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "printlog.h"
             
clock_t myStartClock;
bool showMouseEvents = false;
bool logPlaySample = false;
extern const char *musicPlayProg;
extern const char *musicPlayFnFmt;
const char *videoOpt = 0;
bool langEn = false;   // src/lang.h: texts drawn by the code
#include "portopts.h"
#ifdef USE_SDL2
bool sdl2SetOption(int argc, char *argv[], int &i); // osdep/sdl2.cpp
const char *sdl2Help(void);
#endif

// /////////////
#ifdef _WIN32
#include <windows.h>

// v- crash on windoze if true; no idea why
bool xBrzScaling = false;

void showMessage(char type, const char *msg, ...) {
  char str[4096];
  va_list vl;

  va_start(vl, msg);
  vsprintf(str, msg, vl);
  va_end(vl);
  switch(type) {
    case '!':
      MessageBoxA(0, str, "Polanie ERROR", MB_OK | MB_ICONERROR);
      break;

    case 'i':
      MessageBoxA(0, str, "Polanie INFO", MB_OK | MB_ICONINFORMATION);
      break;
  }
}
#else

bool xBrzScaling = true;

void showMessage(char type, const char *msg, ...) {
  va_list vl;

  switch(type) {
    case '!': fputs("ERROR ", stderr); break;
    case 'i': fputs("INFO ", stderr); break;
  }
 
  va_start(vl, msg);
  vfprintf(stderr, msg, vl);
  va_end(vl);
  fputs("\n\r", stderr);
  fflush(stderr);
}
#endif

// //////////
void printLog(const char *fmt, ...) {
  static FILE *os = 0;
  va_list vl;

  if ( !os ) {
#ifdef _WIN32
    os = fopen("polanie.log", "wb");
    if ( !os ) {
      perror("polanie.log");
      exit(-1);
    }
#else
    os = stderr;
#endif
  }

  va_start(vl, fmt);
  vfprintf(os, fmt, vl);
  va_end(vl);
  fflush(os);
}

// //////////
#ifdef USE_SDL2
FILE *dataFopen(const char *pathname, const char *mode);   // osdep/datadirs.cpp
#endif
FILE *myFopen(const char *pathname, const char *mode) {
#ifdef USE_SDL2
  // separate CD / floppy data folders (polanie.cfg)
  FILE *df = dataFopen(pathname, mode);
  if ( !df ) printLog("fopen(\"%s\", \"%s\") failed\n", pathname, mode);
  return df;
#endif
  char fn[4096];
  FILE *stream;
  int i;
  
#ifdef _WIN32
  for ( i = 0; pathname[i] != 0; i++ ) {
    fn[i] = pathname[i];
    if ( fn[i] == '/' ) fn[i] = '\\';
  }
  fn[i] = 0;
printLog("fopen(\"%s\", \"%s\");\n", fn, mode);

#else
// v- TODO: start don't work; need to analyse it
//  stream = fopen(fn, mode);
//  if ( stream ) return stream;

  // v- strupr
  for ( i = 0; pathname[i] != 0; i++ ) {
    fn[i] = toupper(pathname[i]);
    if ( fn[i] == '\\' ) fn[i] = '/';
  }
  fn[i] = 0;

  stream = fopen(fn, mode);
  if ( stream ) return stream;

  // v- strlwr
  for ( i = 0; pathname[i] != 0; i++ ) {
    fn[i] = tolower(pathname[i]);
    if ( fn[i] == '\\' ) fn[i] = '/';
  }
  fn[i] = 0;
#endif

  stream = fopen(fn, mode);
  if ( stream ) return stream;

  perror(fn);
  return 0;
}

// //////////
int myFclose(FILE *stream) {
  if ( stream ) {
    return fclose(stream);
  }

  return 0;
}

// //////////
int LoadGame2(const char *fn);
extern char skroller;
extern int speed;
#ifdef USE_SDL2
int myScale = 0;   // 0 = largest integer scale that fits the desktop (osdep/sdl2.cpp)
#else
int myScale = 2;
#endif
extern int myFadeSpeed;

void commonInit(int argc, char *argv[]) {
  int i;

  myStartClock = clock(); 
  for ( i = 1; i < argc; i++ ) {
    if ( strcmp(argv[i], "-h") == 0 ) {
Usage:
      showMessage('i', "usage: polanie [<options>]\n"
             "OPTIONS:\n"
             " -h # this help\n"
             " -scale <scale> # default: 2\n"
             " -scroll <scrollSpeed> # (default: %d)\n"
             " -speed <gameSpeed> # (default: %d)\n"
             " -mevt # show mouse events\n"
             " -ps # show play samples\n"
             " -xbrz # enables xbrz scaling\n"
             " -no-xbrz # disable xbrz scaling\n"
             " -card <video-option> #\n"
             " -music-play-prog <progname> # program to start to play music (default: %s)\n"
             " -pl # Polish texts (default; original Polanie CD graphics)\n"
             " -classic # authentic 1996: original controls, unit behaviour and 4:3 picture (this run)\n"
             " -modern # the port's additions on (this run)\n"
             " -en # English texts (for the translated graf.dat of polanie-game)\n"
             " -music-play-fn-fmt <format> # filename format to play music file (default: %s)\n"
#ifdef _WIN32
             "NOTE: see polanie.log for log messages\n"
             "\n"
             "Valid video options (case sensitive):\n"
             " DXAC # DirectX Accel\n"
             " DXSA # DirectX Safe\n"
             " DXSO # DirectX Software\n"
             " DXWN # DirectX Win\n"
             " DXOV # DirectX Overlay\n"
             " GDIB # GDI\n"
#endif
             // TODO: -vol <volume> // + setVolume
            , skroller, 5-speed, musicPlayProg, musicPlayFnFmt);
#ifdef USE_SDL2
      showMessage('i', "SDL2 OPTIONS:\n%s", sdl2Help());
#endif
      exit(1);
 
    } else if ( strcmp(argv[i], "-card") == 0 ) {
      i++;
      videoOpt = argv[i];

    } else if ( strcmp(argv[i], "-xbrz") == 0 ) {
      xBrzScaling = true;

    } else if ( strcmp(argv[i], "-no-xbrz") == 0 ) {
      xBrzScaling = false;

    } else if ( strcmp(argv[i], "-ps") == 0 ) {
      logPlaySample = true; 

    } else if ( strcmp(argv[i], "-scale") == 0 ) {
      i++;
      myScale = atoi(argv[i]);
#ifndef USE_SDL2
      if ( !myScale ) myScale = 2;
      myFadeSpeed = 4*myScale;
#endif

    } else if ( strcmp(argv[i], "-scroll") == 0 ) {
      i++;
      skroller = atoi(argv[i]);
      if ( skroller < 0 ) skroller = 0;
      if ( skroller > 5 ) skroller = 5;

    } else if ( strcmp(argv[i], "-speed") == 0 ) {
      i++;
      speed = atoi(argv[i]);
      if ( speed < 0 ) speed = 0;
      if ( speed > 5 ) speed = 5;
      speed = 5-speed;

    } else if ( strcmp(argv[i], "-mevt") == 0 ) {
      showMouseEvents = true;
    
      /* TODO -v
    } else if ( strcmp(argv[i], "-l") == 0 ) {
      // ATTENTION: Path ala foo/bar/ABC don't work, because EVERYTHING will be changd in lower or upper case (see myFopen)
      
      i++;
      if ( LoadGame2(argv[i]) ) {
        perror(argv[i]);
      }
      */

    } else if ( strcmp(argv[i], "-en") == 0 ) {
      langEn = true;
    } else if ( strcmp(argv[i], "-pl") == 0 ) {
      langEn = false;
    } else if ( strcmp(argv[i], "-classic") == 0 ) {
      portCliPreset = PRESET_CLASSIC;
    } else if ( strcmp(argv[i], "-modern") == 0 ) {
      portCliPreset = PRESET_MODERN;
#ifdef USE_SDL2
    } else if ( sdl2SetOption(argc, argv, i) ) {
      // handled by the SDL2 backend
#endif
    } else {
      //printLog("ERROR: invalid option \"%s\"; see -h for help\n", argv[i]);
      showMessage('!', "ERROR: invalid option \"%s\"; see -h for help\n", argv[i]);
      exit(-1);
    }
  }
}

// /////////////
void myDump(const char *fn, const void *data, int dataSize) {
  FILE *os;

  os = fopen(fn, "wb");
  if ( !os ) {
    perror(fn);
    return;
  }
  
  fwrite(data, 1, dataSize, os);
  fclose(os);
}

