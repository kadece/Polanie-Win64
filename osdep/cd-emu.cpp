
// template created with
//   cat err | plsearch 'undefined reference to `([^\)]+\))' '$1 { NEWLINE }\n' | sort | sort -u | sed 's/NEWLINE/\n/g'

#ifdef USE_SDL2
#include <SDL.h>
#include <SDL_mixer.h>
#endif
#include <dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(USE_SDL2)
// Music: the original played CD audio; the tracks are S3M modules in graf/graf.NNN.
// Played in-process with SDL2_mixer (no external player, no fork).
#include <SDL.h>
#include <SDL_mixer.h>

 extern bool hasSound;
 bool audioInit(void); // menegdma-sdl2.cpp
 const char *musicPlayProg = "(SDL2_mixer)";
 const char *musicPlayFnFmt = "graf/graf.%03d";

 static Mix_Music *myMusic = 0;
 static void *myMusicBuf = 0;
 extern unsigned int smallVolume;

 // AdLib S3M (all Polanie tracks): own OPL player hooked into the mixer
 #include "s3madlib.h"
 static S3MAdlib *adlib = 0;
 static int16_t adlibBuf[4096 * 2];

 static void adlibHook(void *, Uint8 *stream, int len) {
   // mixer format is AUDIO_S16SYS stereo (menegdma-sdl2.cpp: Mix_OpenAudio)
   int frames = len / 4;
   int16_t *out = (int16_t *)stream;
   int vol = (int)(smallVolume * 512 / 5);   // x2: emulated OPL output is quiet
   while ( frames > 0 ) {
     int n = frames > 4096 ? 4096 : frames;
     adlib->render(adlibBuf, n);
     for ( int i = 0; i < n * 2; i++ ) {
       int v = (adlibBuf[i] * vol) >> 8;
       out[i] = (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
     }
     out += n * 2;
     frames -= n;
   }
 }

 void stopChild(void) {
   if ( adlib ) {
     Mix_HookMusic(0, 0);   // locks the audio device: no callback runs after this
     delete adlib;
     adlib = 0;
   }
   if ( myMusic ) {
     Mix_HaltMusic();
     Mix_FreeMusic(myMusic);
     myMusic = 0;
   }
   free(myMusicBuf);
   myMusicBuf = 0;
 }

 int isChildAlive(void) {
   if ( adlib ) return 1;
   return myMusic != 0 && Mix_PlayingMusic();
 }

 void startChild(const char *resv, const char *fn) {
   (void)resv;
   if ( !audioInit() ) return;
   stopChild();

   FILE *f = myFopen(fn, "rb");
   if ( !f ) return;
   fseek(f, 0, SEEK_END);
   long size = ftell(f);
   fseek(f, 0, SEEK_SET);
   if ( size <= 0 ) { fclose(f); return; }
   myMusicBuf = malloc(size);
   size_t got = myMusicBuf ? fread(myMusicBuf, 1, size, f) : 0;
   fclose(f);
   if ( !got ) { stopChild(); return; }

   if ( S3MAdlib::isAdlib((const uint8_t *)myMusicBuf, got) ) {
     int freq, channels;
     Uint16 format;
     Mix_QuerySpec(&freq, &format, &channels);
     adlib = new S3MAdlib();
     if ( !adlib->load((const uint8_t *)myMusicBuf, got, freq) ) {
       printLog("ERROR: music %s: bad S3M\n", fn);
       delete adlib;
       adlib = 0;
       stopChild();
       return;
     }
     free(myMusicBuf);   // player keeps its own copy of the patterns
     myMusicBuf = 0;
     Mix_HookMusic(adlibHook, 0);
     printLog("play music %s (AdLib)\n", fn);
     return;
   }

   // buffer must stay alive while the music plays
   myMusic = Mix_LoadMUSType_RW(SDL_RWFromConstMem(myMusicBuf, (int)got), MUS_MOD, 1);
   if ( !myMusic ) {
     printLog("ERROR: music %s: %s\n", fn, Mix_GetError());
     stopChild();
     return;
   }
   Mix_VolumeMusic((int)(smallVolume * MIX_MAX_VOLUME / 5));
   Mix_PlayMusic(myMusic, -1); // loop, like a repeated CD track
   printLog("play music %s\n", fn);
 }

 void applyMusicVolume(void) {
   if ( hasSound ) Mix_VolumeMusic((int)(smallVolume * MIX_MAX_VOLUME / 5));
 }

#elif defined(WITH_LOGG_LIB)
#include <logg.h>

 extern bool hasSound;
 const char *musicPlayProg = "ogg123";
 const char *musicPlayFnFmt = "music/graf%03d.ogg";

 static SAMPLE *myMusicSample = 0;

 void stopChild(void) {
   if ( !hasSound ) return; 
   if ( myMusicSample ) {
     destroy_sample(myMusicSample);
   }
 }

 int isChildAlive(void) {
   if ( !hasSound ) return true;
   return myMusicSample != 0;
 }

 void startChild(const char *resv, const char *fn) {
   if ( !hasSound ) return;
   stopChild();

   myMusicSample = logg_load(fn);
   if ( myMusicSample ) {
     printLog("play %s\n", fn);
     play_sample(myMusicSample, 255, 127, 1000, 1);
   }
 }


#elif __linux__
# include <sys/types.h>
# include <sys/wait.h>
# include <signal.h>
# include <unistd.h>

  const char *musicPlayProg = "adplay";
  const char *musicPlayFnFmt = "graf/graf.%03d";

  static pid_t pid = 0;

  void startChild(const char *progName, const char *fn) {
    pid = fork();
    if ( pid == 0 ) {
      exit(execlp(progName, progName, fn, 0));
    }
  }

  int isChildAlive(void) {
    char fn[64];
    int rc = 0;

    if ( !pid ) return 0;

    sprintf(fn, "/proc/%lu", pid);
    return access(fn, F_OK) == 0;

    //if ( waitpid(pid, &rc, WNOHANG) != pid ) return 1;
    //if ( WIFEXITED(rc) ) return 0;
    //return 1;
  }
  
  void stopChild(void) {
    if ( !pid ) return;

    if ( kill(pid, SIGTERM) != 0 ) {
      printLog("pid=%u ", pid);
      perror("kill(pid, SIGTERM)");
    }
    pid = 0;
  }

#elif _WIN32
# define WASSERT(expr, ...) expr
# include <windows.h>

  const char *musicPlayProg = "ogg123";
  const char *musicPlayFnFmt = "music/graf%03d.ogg";

  HANDLE pid = 0;

  void startChild(const char *progName, const char *fn) {
    PROCESS_INFORMATION piProcInfo; 
    STARTUPINFO siStartInfo;
    char cmd[4096];

    // Set up members of the PROCESS_INFORMATION structure. 
    ZeroMemory( &piProcInfo, sizeof(PROCESS_INFORMATION) );
    
    // Set up members of the STARTUPINFO structure. 
    // This structure specifies the STDIN and STDOUT handles for redirection.
    ZeroMemory( &siStartInfo, sizeof(STARTUPINFO) );
    siStartInfo.cb = sizeof(STARTUPINFO);

    if ( pid ) {
      CloseHandle(pid);
    }

    sprintf(cmd, "\"%s\" \"%s\"", progName, fn);
    WASSERT(CreateProcessA(NULL, 
      cmd,           // command line 
      NULL,          // process security attributes 
      NULL,          // primary thread security attributes 
      TRUE,          // handles are inherited 
      CREATE_NO_WINDOW, // creation flags 
      NULL,          // use parent's environment 
      NULL,          // use parent's current directory 
      &siStartInfo,  // STARTUPINFO pointer 
      &piProcInfo)   // receives PROCESS_INFORMATION 
     != 0, "CreateProcess(cmd:='%s') failed", cmd);

    CloseHandle(piProcInfo.hThread);
    pid = piProcInfo.hProcess;
  }
  
  int isChildAlive(void) {
    DWORD rc = 0;

    if ( !pid ) return 0;

    // https://stackoverflow.com/questions/1591342/c-how-to-determine-if-a-windows-process-is-running
    GetExitCodeProcess(pid, &rc);
    
    return rc == STILL_ACTIVE;
  }
  
  void stopChild(void) {
    if ( !pid ) return;

    TerminateProcess(pid, 0); 
    CloseHandle(pid);
    pid = 0;
  }

#endif

#define STUB(...)

static int maxTracks = 18;
static bool glMusic = true;
int track = 1;

unsigned int smallVolume = 5;

// //////////////
void BigOffCDAudio(void) { }
void BigOnCDAudio(void) { }
void DeInitCD(void) { }
void ReadNrOfTracks(void) { }
void SetMaxTrack(int maxTracks) { }

// checks if the correct track is played and returns if necessary
void CheckCD(void) { }

int getVolume(void) { // from 0 to 5
  return smallVolume;
}

void setVolume(int vol) { // goes from 0 to 5
  smallVolume = vol;
#ifdef USE_SDL2
  applyMusicVolume();
#endif
}

// /////
int GetCurrentTrack(void) { return track; }

int StopPlaying(void) {
  if ( !glMusic ) return 0;

  if ( isChildAlive() ) {
    stopChild();
  }
  
  return 0; // Okay
}

int PlayTrack(int trackNr) {
  char fn[256];

  if ( !glMusic ) return 0;
 
  if ( trackNr <= 0 ) trackNr = 1;
  if ( trackNr > maxTracks ) trackNr = maxTracks;

  if ( trackNr == track ) {
    if ( isChildAlive() ) return 0;
  }

  StopPlaying();
  track = trackNr;

  // v- these are s3m files
  sprintf(fn, musicPlayFnFmt, trackNr);
printLog("play %s\n", fn);
  startChild(musicPlayProg, fn);

  return 0; // Okay
}

int PlayNext(void) { return PlayTrack(track+1); }
int PlayPrevious(void) { return PlayTrack(track-1); }

// v- selectable from menu
void OffCDAudio(void) {
  StopPlaying();
  glMusic = false;
}

void OnCDAudio(void) {
  glMusic = true;
}

int InitCD(void) {
  atexit(stopChild);
  OnCDAudio(); 
  return 0; // Okay
}

