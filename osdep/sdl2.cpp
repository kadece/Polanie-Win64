/*
   Polanie - SDL2 backend (Win64 / Linux x86-64)

   Replaces sdl12.cpp / allegro.cpp. Emulates the small piece of DOS the game
   talks to:
     - VGA mode 13h framebuffer (get_DOS_memory(0xA000)) + palette ports 0x3C8/0x3C9
     - INT 33h mouse
     - getch()/kbhit() with DOS semantics (0 + scancode for extended keys)
     - global tick counter `licznik`
     - PIT timer used by the FLC player (osPitTicks)

   Backend hotkeys (not passed to the game):
     Alt+Enter, F11  toggle fullscreen
     F2 / F3         smaller / bigger window
     F4              scaling: wide view / stretch in missions / 4:3 / stretch / whole multiples
     F7 / F8         lower / raise screen refresh limit
*/
#include <SDL.h>   // before dos.h (inp/outp macros)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <string>
#include "dos.h"

#include <SDL.h>

#ifndef POLANIE_VERSION
#define POLANIE_VERSION "dev"
#endif
#ifndef POLANIE_GIT
#define POLANIE_GIT "local"
#endif
#define VERSION POLANIE_VERSION " (" POLANIE_GIT ")"

// ---------------------------------------------------------------- globals used by the game / common.cpp
int licznik = 0;            // game tick counter
int fps = 60;               // screen refresh limit
int lastBiosKey = 0;        // full BIOS key code (scan<<8|ascii) of the last getch() key

extern clock_t myStartClock;
extern bool showMouseEvents;
extern int myScale;
extern bool xBrzScaling;    // unused here (xBRZ not compiled in SDL2 build)

volatile int myMouseLeftButtonPressCount = 0;
volatile int myMouseRightButtonPressCount = 0;

// options (set from commonInit via sdl2SetOption)
static int  tickMs = 55;          // game tick length: original used the 18.2 Hz DOS timer (INT 8)
static bool startFullscreen = false;
static bool aspect43 = true;      // stretch 320x200 to 4:3 like a CRT
static bool linearFilter = false;
static bool skipDataCheck = false;
static const char *cdDirArg = 0, *fdDirArg = 0;   // -cd / -fd
static bool resetDataDirs = false;                // -setup
// F4 cycles: 0 wide view in missions: more of the map, square pixels (default)
//            1 missions stretched to the window, 2 always 4:3, 3 always stretched,
//            4 whole multiples only. Menus keep 4:3 in modes 0-2.
#include "portopts.h"
#define scaleMode (popt.display)   // port options (polanie.cfg)
static const char *scaleNames[5] = {"wide view", "stretch in missions", "fit 4:3", "stretch", "integer"};
static bool layoutChanged = false;   // window shape or scaling mode changed: the game re-lays out
int GetInGameplay(void);   // src/battle.cpp: 1 while the mission screen is shown

// ---------------------------------------------------------------- video state
#define SCR_MAXW 512              // widest mission view (src/image13h.h)
extern int lineLength;            // current screen width, set by the game (320 or wider)
static uint8_t vram[SCR_MAXW * 400];   // +200 lines safety area (upstream: valgrind found overwrites)
static SDL_Color pal[256];
static uint32_t pal32[256];
static bool palChanged = true;

static SDL_Window   *window   = 0;
static SDL_Renderer *renderer = 0;
static SDL_Texture  *texture  = 0;
static bool sdlReady = false;
static bool hasFocus = true;

#define SDLASSERT(expr) \
  do { \
    if ( !(expr) ) { \
      printLog("SDL-ERROR: %s: %s\n", SDL_GetError(), #expr); \
      SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Polanie", SDL_GetError(), 0); \
      exit(-1); \
    } \
  } while ( 0 )

#define STUB(...) do { printLog("IGNORE " __VA_ARGS__); printLog("\n"); } while (0)

static void init(void);
static void pumpEvents(void);

// ---------------------------------------------------------------- options
// called by common.cpp for options it does not know
bool sdl2SetOption(int argc, char *argv[], int &i) {
  if ( strcmp(argv[i], "-fullscreen") == 0 || strcmp(argv[i], "-fs") == 0 ) { startFullscreen = true; return true; }
  if ( strcmp(argv[i], "-window") == 0 ) { startFullscreen = false; return true; }
  if ( strcmp(argv[i], "-noaspect") == 0 ) { aspect43 = false; return true; }
  if ( strcmp(argv[i], "-linear") == 0 ) { linearFilter = true; return true; }
  if ( strcmp(argv[i], "-skipcheck") == 0 ) { skipDataCheck = true; return true; }
  if ( strcmp(argv[i], "-setup") == 0 ) { resetDataDirs = true; return true; }
  if ( strcmp(argv[i], "-cd") == 0 && i+1 < argc ) { cdDirArg = argv[++i]; return true; }
  if ( strcmp(argv[i], "-fd") == 0 && i+1 < argc ) { fdDirArg = argv[++i]; return true; }
  if ( strcmp(argv[i], "-integer") == 0 ) { portCliDisplay = 4; return true; }
  if ( strcmp(argv[i], "-stretch") == 0 ) { portCliDisplay = 3; return true; }
  if ( strcmp(argv[i], "-aspect") == 0 ) { portCliDisplay = 2; return true; }
  if ( strcmp(argv[i], "-fill") == 0 ) { portCliDisplay = 1; return true; }
  if ( strcmp(argv[i], "-wide") == 0 ) { portCliDisplay = 0; return true; }
  if ( strcmp(argv[i], "-tick") == 0 && i+1 < argc ) {
    i++;
    tickMs = atoi(argv[i]);
    if ( tickMs < 5 ) tickMs = 5;
    if ( tickMs > 200 ) tickMs = 200;
    return true;
  }
  if ( strcmp(argv[i], "-fps") == 0 && i+1 < argc ) {
    i++;
    fps = atoi(argv[i]);
    if ( fps < 5 ) fps = 5;
    return true;
  }
  return false;
}

const char *sdl2Help(void) {
  return
    " -fullscreen | -fs # start in fullscreen (Alt+Enter / F11 toggles)\n"
    " -window # start in a window (default)\n"
    " -noaspect # do not stretch 320x200 to 4:3\n"
    " -linear # smooth (linear) scaling instead of sharp pixels\n"
    " (default: wide view - missions show more of the map; F4 cycles the modes)\n"
    " -fill # missions stretched to the window instead of the wide view\n"
    " -aspect # always keep 4:3\n"
    " -stretch # always stretch to the whole window\n"
    " -integer # scale only by whole multiples\n"
    " -setup # choose the game data folders again\n"
    " -cd <folder> # folder with Polanie CD data (saved in polanie.cfg)\n"
    " -fd <folder> # folder with the floppy edition, - = none (optional)\n"
    " -skipcheck # start without checking the game data\n"
    " -tick <ms> # game tick length in ms (default: 55 = original DOS timer)\n"
    " -fps <n> # screen refresh limit (default: 60)\n";
}

// ---------------------------------------------------------------- screen
static int logicalH(void) { return aspect43 ? 240 : 200; }

static void windowSize(int &w, int &h) {
  int s = myScale < 1 ? 1 : myScale;
  w = 320 * s;
  h = logicalH() * s;
}

// where the 320x200 picture goes, in renderer output pixels (handles DPI scaling)
static SDL_Rect gameRect(void) {
  int ow = 320, oh = 200, gw = lineLength;
  SDL_GetRendererOutputSize(renderer, &ow, &oh);
  int lh = logicalH();
  SDL_Rect r;
  if ( scaleMode == 3 || (scaleMode == 1 && GetInGameplay()) ) {
    r.x = 0; r.y = 0; r.w = ow; r.h = oh;
    return r;
  }
  if ( scaleMode == 4 ) {
    int s = ow / gw;
    if ( oh / lh < s ) s = oh / lh;
    if ( s < 1 ) s = 1;
    r.w = gw * s;
    r.h = lh * s;
  } else if ( ow * lh > oh * gw ) {   // window wider than the picture: bars left/right
    r.h = oh;
    r.w = oh * gw / lh;
  } else {
    r.w = ow;
    r.h = ow * lh / gw;
  }
  r.x = (ow - r.w) / 2;
  r.y = (oh - r.h) / 2;
  return r;
}

void DrawTooltipOverlay(unsigned char *buf);   // src/image13h.cpp
static uint8_t overlayBuf[SCR_MAXW * 200];

static void updateScreen(bool force = false) {
  static uint32_t last = 0;
  uint32_t now;

  if ( !sdlReady ) return;

  now = SDL_GetTicks();
  if ( !force && (now - last) < (uint32_t)(1000 / (fps > 0 ? fps : 1)) ) return;
  last = now;

  if ( palChanged ) {
    palChanged = false;
    for ( int i = 0; i < 256; i++ ) {
      pal32[i] = 0xFF000000u | ((uint32_t)pal[i].r << 16) | ((uint32_t)pal[i].g << 8) | (uint32_t)pal[i].b;
    }
  }

  // tooltips go onto a copy of the screen, never into the game's own picture
  memcpy(overlayBuf, vram, lineLength * 200);
  DrawTooltipOverlay(overlayBuf);

  void *pixels;
  int pitch;
  if ( SDL_LockTexture(texture, 0, &pixels, &pitch) == 0 ) {
    for ( int y = 0; y < 200; y++ ) {
      uint32_t *dst = (uint32_t *)((uint8_t *)pixels + y * pitch);
      const uint8_t *src = overlayBuf + y * lineLength;
      for ( int x = 0; x < lineLength; x++ ) dst[x] = pal32[src[x]];
    }
    SDL_UnlockTexture(texture);
  }

  SDL_Rect dst = gameRect();
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);
  SDL_Rect srcR = {0, 0, lineLength, 200};
  SDL_RenderCopy(renderer, texture, &srcR, &dst);
  SDL_RenderPresent(renderer);
}

static void saveWindowShot(void) {
  static int n = 0;
  int ow, oh;
  SDL_GetRendererOutputSize(renderer, &ow, &oh);
  updateScreen(true);   // renders and presents; draw once more to read back before presenting
  SDL_Rect dst = gameRect();
  SDL_SetRenderDrawColor(renderer, 40, 0, 40, 255);   // purple = area outside the game picture
  SDL_RenderClear(renderer);
  SDL_Rect srcR = {0, 0, lineLength, 200};
  SDL_RenderCopy(renderer, texture, &srcR, &dst);
  SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, ow, oh, 32, SDL_PIXELFORMAT_ARGB8888);
  if ( sf && SDL_RenderReadPixels(renderer, 0, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch) == 0 ) {
    char fn[64];
    snprintf(fn, sizeof fn, "window_%03d.bmp", n++);
    SDL_SaveBMP(sf, fn);
    printLog("SCRIPT window shot %s %dx%d game %d,%d %dx%d\n", fn, ow, oh, dst.x, dst.y, dst.w, dst.h);
  }
  if ( sf ) SDL_FreeSurface(sf);
  SDL_RenderPresent(renderer);
}

static void toggleFullscreen(void) {
  Uint32 flags = SDL_GetWindowFlags(window);
  if ( flags & SDL_WINDOW_FULLSCREEN_DESKTOP ) {
    SDL_SetWindowFullscreen(window, 0);
  } else {
    SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP);
  }
  updateScreen(true);
}

static void changeWindowScale(int delta) {
  if ( SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP ) return;
  myScale += delta;
  if ( myScale < 1 ) myScale = 1;
  if ( myScale > 8 ) myScale = 8;
  int w, h;
  windowSize(w, h);
  SDL_SetWindowSize(window, w, h);
  SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
  updateScreen(true);
}

// ---------------------------------------------------------------- timer
static void updateTicks(void) {
  static uint32_t lastTick = 0;
  uint32_t now = SDL_GetTicks();

  if ( !lastTick ) lastTick = now;
  // advance at most one tick per call: the game compares licznik with exact values
  // (mapa.cpp), so it must never jump; calls are frequent enough to catch up.
  if ( now - lastTick >= (uint32_t)tickMs ) {
    licznik++;
    lastTick += tickMs;
    if ( now - lastTick > 1000 ) lastTick = now;   // don't race after a long stall
  }
}

// The game waits for its clock and for input in busy loops (fine under DOS,
// a full CPU core on Windows). Called from those loops: sleep ~1 ms.
void osIdle(void) {
  SDL_Delay(1);
  pumpEvents();
}

// wide mission view: screen width (in game pixels) that fills the window at
// the window's shape; 320 = classic layout
int osWideScreenWidth(void) {
  if ( scaleMode != 0 || !renderer ) return 320;
  int ow = 4, oh = 3;
  SDL_GetRendererOutputSize(renderer, &ow, &oh);
  if ( oh <= 0 ) return 320;
  int w = (int)((double)logicalH() * ow / oh);
  return w < 320 ? 320 : w;
}

int osTakeLayoutChange(void) {
  int r = layoutChanged;
  layoutChanged = false;
  return r;
}

// game speed "max" (speed 0): the original loop did not wait at all, so it ran as
// fast as a 1996 PC could; on a modern CPU that is hundreds of times too fast.
// Limit it to one game frame per half tick (2x the normal speed).
int osFastFrameReady(void) {
  static uint32_t last = 0;
  uint32_t now = SDL_GetTicks();
  if ( now - last >= (uint32_t)(tickMs / 2) ) { last = now; return 1; }
  pumpEvents();
  return 0;
}

// 1.193182 MHz PIT counter used by the FLC player (playfli.cpp)
uint32_t osPitTicks(void) {
  pumpEvents();
  updateScreen();   // the FLC player busy-waits on this timer
  uint64_t c = SDL_GetPerformanceCounter();
  uint64_t f = SDL_GetPerformanceFrequency();
  return (uint32_t)((c / f) * 1193182u + ((c % f) * 1193182u) / f);
}

// ---------------------------------------------------------------- keyboard
#define KEYQ 64
static int keyQueue[KEYQ];   // BIOS codes: scan<<8 | ascii
static int keyHead = 0, keyTail = 0;
static int pendingScan = -1; // second byte of an extended key

static int keyModQueue[KEYQ];      // port: Shift/Ctrl/Alt state per queued key
static int lastKeyMods = 0;
static int curKeyMods = 0;
static void pushKey(int code) {
  int next = (keyTail + 1) % KEYQ;
  if ( next == keyHead ) return; // full
  keyQueue[keyTail] = code;
  keyModQueue[keyTail] = curKeyMods;
  keyTail = next;
}
// modifiers held when the key last returned by getch() was pressed: 1 Shift, 2 Ctrl, 4 Alt
int osLastKeyMods(void) { return lastKeyMods; }

static int pcScancode(SDL_Scancode sc) {
  switch ( sc ) {
    case SDL_SCANCODE_ESCAPE: return 0x01;
    case SDL_SCANCODE_1: return 0x02; case SDL_SCANCODE_2: return 0x03; case SDL_SCANCODE_3: return 0x04;
    case SDL_SCANCODE_4: return 0x05; case SDL_SCANCODE_5: return 0x06; case SDL_SCANCODE_6: return 0x07;
    case SDL_SCANCODE_7: return 0x08; case SDL_SCANCODE_8: return 0x09; case SDL_SCANCODE_9: return 0x0A;
    case SDL_SCANCODE_0: return 0x0B; case SDL_SCANCODE_MINUS: return 0x0C; case SDL_SCANCODE_EQUALS: return 0x0D;
    case SDL_SCANCODE_BACKSPACE: return 0x0E; case SDL_SCANCODE_TAB: return 0x0F;
    case SDL_SCANCODE_Q: return 0x10; case SDL_SCANCODE_W: return 0x11; case SDL_SCANCODE_E: return 0x12;
    case SDL_SCANCODE_R: return 0x13; case SDL_SCANCODE_T: return 0x14; case SDL_SCANCODE_Y: return 0x15;
    case SDL_SCANCODE_U: return 0x16; case SDL_SCANCODE_I: return 0x17; case SDL_SCANCODE_O: return 0x18;
    case SDL_SCANCODE_P: return 0x19; case SDL_SCANCODE_LEFTBRACKET: return 0x1A; case SDL_SCANCODE_RIGHTBRACKET: return 0x1B;
    case SDL_SCANCODE_RETURN: return 0x1C; case SDL_SCANCODE_KP_ENTER: return 0x1C;
    case SDL_SCANCODE_A: return 0x1E; case SDL_SCANCODE_S: return 0x1F; case SDL_SCANCODE_D: return 0x20;
    case SDL_SCANCODE_F: return 0x21; case SDL_SCANCODE_G: return 0x22; case SDL_SCANCODE_H: return 0x23;
    case SDL_SCANCODE_J: return 0x24; case SDL_SCANCODE_K: return 0x25; case SDL_SCANCODE_L: return 0x26;
    case SDL_SCANCODE_SEMICOLON: return 0x27; case SDL_SCANCODE_APOSTROPHE: return 0x28; case SDL_SCANCODE_GRAVE: return 0x29;
    case SDL_SCANCODE_BACKSLASH: return 0x2B;
    case SDL_SCANCODE_Z: return 0x2C; case SDL_SCANCODE_X: return 0x2D; case SDL_SCANCODE_C: return 0x2E;
    case SDL_SCANCODE_V: return 0x2F; case SDL_SCANCODE_B: return 0x30; case SDL_SCANCODE_N: return 0x31;
    case SDL_SCANCODE_M: return 0x32; case SDL_SCANCODE_COMMA: return 0x33; case SDL_SCANCODE_PERIOD: return 0x34;
    case SDL_SCANCODE_SLASH: return 0x35; case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
    case SDL_SCANCODE_SPACE: return 0x39;
    case SDL_SCANCODE_F1: return 0x3B; case SDL_SCANCODE_F2: return 0x3C; case SDL_SCANCODE_F3: return 0x3D;
    case SDL_SCANCODE_F4: return 0x3E; case SDL_SCANCODE_F5: return 0x3F; case SDL_SCANCODE_F6: return 0x40;
    case SDL_SCANCODE_F7: return 0x41; case SDL_SCANCODE_F8: return 0x42; case SDL_SCANCODE_F9: return 0x43;
    case SDL_SCANCODE_F10: return 0x44;
    case SDL_SCANCODE_HOME: case SDL_SCANCODE_KP_7: return 0x47;
    case SDL_SCANCODE_UP: case SDL_SCANCODE_KP_8: return 0x48;
    case SDL_SCANCODE_PAGEUP: case SDL_SCANCODE_KP_9: return 0x49;
    case SDL_SCANCODE_KP_MINUS: return 0x4A;
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_KP_4: return 0x4B;
    case SDL_SCANCODE_KP_5: return 0x4C;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_KP_6: return 0x4D;
    case SDL_SCANCODE_KP_PLUS: return 0x4E;
    case SDL_SCANCODE_END: case SDL_SCANCODE_KP_1: return 0x4F;
    case SDL_SCANCODE_DOWN: case SDL_SCANCODE_KP_2: return 0x50;
    case SDL_SCANCODE_PAGEDOWN: case SDL_SCANCODE_KP_3: return 0x51;
    case SDL_SCANCODE_INSERT: case SDL_SCANCODE_KP_0: return 0x52;
    case SDL_SCANCODE_DELETE: case SDL_SCANCODE_KP_PERIOD: return 0x53;
    case SDL_SCANCODE_F11: return 0x85; case SDL_SCANCODE_F12: return 0x86;
    default: return 0;
  }
}

// ASCII produced by a key (US layout, like the original DOS keyboard driver)
static int asciiFor(const SDL_Keysym &ks) {
  bool shift = (ks.mod & KMOD_SHIFT) != 0;
  bool caps  = (ks.mod & KMOD_CAPS) != 0;
  bool ctrl  = (ks.mod & KMOD_CTRL) != 0;
  SDL_Keycode k = ks.sym;

  if ( k >= 'a' && k <= 'z' ) {
    if ( ctrl ) return k - 'a' + 1;
    return (shift != caps) ? (k - 'a' + 'A') : k;
  }
  if ( shift ) {
    switch ( k ) {
      case '1': return '!'; case '2': return '@'; case '3': return '#'; case '4': return '$';
      case '5': return '%'; case '6': return '^'; case '7': return '&'; case '8': return '*';
      case '9': return '('; case '0': return ')'; case '-': return '_'; case '=': return '+';
      case '[': return '{'; case ']': return '}'; case ';': return ':'; case '\'': return '"';
      case ',': return '<'; case '.': return '>'; case '/': return '?'; case '\\': return '|';
      case '`': return '~';
    }
  }
  switch ( k ) {
    case SDLK_RETURN: case SDLK_KP_ENTER: return 13;
    case SDLK_ESCAPE: return 27;
    case SDLK_BACKSPACE: return 8;
    case SDLK_TAB: return 9;
    case SDLK_KP_PLUS: return '+';
    case SDLK_KP_MINUS: return '-';
    case SDLK_KP_MULTIPLY: return '*';
    case SDLK_KP_DIVIDE: return '/';
  }
  if ( !(ks.mod & KMOD_NUM) ) {
    // numpad without NumLock = cursor keys (extended)
    if ( k >= SDLK_KP_1 && k <= SDLK_KP_0 ) return 0;
  } else {
    if ( k >= SDLK_KP_1 && k <= SDLK_KP_9 ) return '1' + (k - SDLK_KP_1);
    if ( k == SDLK_KP_0 ) return '0';
    if ( k == SDLK_KP_PERIOD ) return '.';
  }
  if ( k >= 32 && k < 127 ) return k;
  return 0;
}

// returns true if the key was handled by the backend
// Keep the cursor inside the window (fullscreen, maximized, or during a mission):
// otherwise it can wander to a second monitor and the game sees it stuck at the edge.
// F12 turns this off; it is always released when the window loses focus.
extern int tooltipActive;
static bool scriptMouseActive(void);
#define grabAllowed (popt.grab)
static void updateGrab(void) {
  static int last = -1;
  Uint32 f = SDL_GetWindowFlags(window);
  int want = grabAllowed && hasFocus && !scriptMouseActive() &&
             ((f & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_MAXIMIZED)) || tooltipActive);
  if ( want != last ) {
    SDL_SetWindowGrab(window, want ? SDL_TRUE : SDL_FALSE);
    last = want;
  }
}

// port options page changed popt.display: redo the layout like F4
void osApplyDisplay(void) {
  layoutChanged = true;
  printLog("scaling: %s\n", scaleNames[scaleMode]);
  updateScreen(true);
}

static bool handleHotkey(const SDL_Keysym &ks) {
  if ( (ks.sym == SDLK_RETURN && (ks.mod & KMOD_ALT)) || ks.sym == SDLK_F11 ) { toggleFullscreen(); return true; }
  switch ( ks.sym ) {
    case SDLK_F4:
      scaleMode = (scaleMode + 1) % 5;
      layoutChanged = true;
      printLog("scaling: %s\n", scaleNames[scaleMode]);
      portOptsSave();
      updateScreen(true);
      return true;
    case SDLK_F12:
      grabAllowed = !grabAllowed;
      printLog("mouse confinement %s\n", grabAllowed ? "on" : "off");
      portOptsSave();
      return true;
    case SDLK_F2: changeWindowScale(-1); return true;
    case SDLK_F3: changeWindowScale(+1); return true;
    case SDLK_F7: if ( fps > 5 ) fps -= 5; printLog("FPS %d\n", fps); return true;
    case SDLK_F8: fps += 5; printLog("FPS %d\n", fps); return true;
    case SDLK_LSHIFT: case SDLK_RSHIFT: case SDLK_LCTRL: case SDLK_RCTRL:
    case SDLK_LALT: case SDLK_RALT: case SDLK_LGUI: case SDLK_RGUI:
    case SDLK_CAPSLOCK: case SDLK_NUMLOCKCLEAR: case SDLK_SCROLLLOCK:
      return true;
  }
  return false;
}

// ---------------------------------------------------------------- mouse
static int mouseX = 320, mouseY = 100;   // DOS coordinates: x 0..639, y 0..199
static int mouseB = 0;                   // bit0 left, bit1 right, bit2 middle
static bool scriptMouseActive(void);

static void updateMouse(void) {
  if ( !sdlReady || scriptMouseActive() ) return;

  int gx, gy, wx, wy, ww, wh;
  Uint32 b = SDL_GetGlobalMouseState(&gx, &gy);
  SDL_GetWindowPosition(window, &wx, &wy);
  SDL_GetWindowSize(window, &ww, &wh);

  mouseB = 0;
  if ( hasFocus ) {
    if ( b & SDL_BUTTON_LMASK ) mouseB |= 1;
    if ( b & SDL_BUTTON_RMASK ) mouseB |= 2;
    if ( b & SDL_BUTTON_MMASK ) mouseB |= 4;
  } else {
    return; // keep the last position while the window is in the background
  }

  // window coordinates, clamped to the window: pushing against the
  // edge keeps the cursor at the edge, so map scrolling works in a window too
  int px = gx - wx, py = gy - wy;
  if ( px < 0 ) px = 0;
  if ( py < 0 ) py = 0;
  if ( px > ww - 1 ) px = ww - 1;
  if ( py > wh - 1 ) py = wh - 1;

  // window coordinates -> output pixels (differ with Windows display scaling) -> game
  int ow, oh;
  SDL_GetRendererOutputSize(renderer, &ow, &oh);
  float fx = ww > 0 ? (float)px * ow / ww : px;
  float fy = wh > 0 ? (float)py * oh / wh : py;
  SDL_Rect r = gameRect();
  int x = (int)((fx - r.x) * (float)lineLength / r.w);
  int y = (int)((fy - r.y) * 200.0f / r.h);
  if ( x < 0 ) x = 0;
  if ( x > lineLength - 1 ) x = lineLength - 1;
  if ( y < 0 ) y = 0;
  if ( y > 199 ) y = 199;

  mouseX = x * 2;
  mouseY = y;
}

// ---------------------------------------------------------------- test script (POLANIE_SCRIPT)
// Tokens separated by spaces:
//   w<ms>          wait
//   k<code>        key: decimal BIOS code (scan<<8|ascii) or a single character, e.g. k13 kq k283
//   c<ch> h<ch> d<ch>  Ctrl+ch, Shift+ch, plain ch (use for digits: d1, c1, h1)
//   m<x>,<y>       move mouse (320x200 coordinates)
//   l / r          left / right click (press+release)
//   L / R / U      left down / right down / all buttons up
//   s              screenshot -> shot_NNN.bmp
//   z<w>,<h>       resize window
//   p              screenshot of the whole window output -> window_NNN.bmp
//   q              quit
static const char *scriptPos = 0;
static uint32_t scriptWaitUntil = 0;
static bool scriptMouse = false;
static int scriptShot = 0;
static bool scriptRelease = false;

void DrawTooltipOverlay(unsigned char *buf);   // src/image13h.cpp

static void saveShot(void) {
  char fn[64];
  snprintf(fn, sizeof fn, "shot_%03d.bmp", scriptShot++);
  static uint8_t shot[SCR_MAXW * 200];   // what the player sees, tooltips included
  memcpy(shot, vram, lineLength * 200);
  DrawTooltipOverlay(shot);
  SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormatFrom(shot, lineLength, 200, 8, lineLength, SDL_PIXELFORMAT_INDEX8);
  if ( !sf ) return;
  SDL_SetPaletteColors(sf->format->palette, pal, 0, 256);
  SDL_SaveBMP(sf, fn);
  SDL_FreeSurface(sf);
  printLog("SCRIPT screenshot %s (licznik=%d, width %d)\n", fn, licznik, lineLength);
}


static void saveWindowShot(void);

static void runScript(void) {
  if ( !scriptPos ) {
    static bool checked = false;
    if ( checked ) return;
    checked = true;
    scriptPos = getenv("POLANIE_SCRIPT");
    if ( !scriptPos ) return;
    scriptMouse = true;
    printLog("SCRIPT: %s\n", scriptPos);
  }
  while ( *scriptPos || scriptRelease ) {
    if ( SDL_TICKS_PASSED(SDL_GetTicks(), scriptWaitUntil) == 0 ) return;
    if ( scriptRelease ) { scriptRelease = false; mouseB = 0; scriptWaitUntil = SDL_GetTicks() + 100; continue; }
    while ( *scriptPos == ' ' ) scriptPos++;
    if ( !*scriptPos ) break;
    char c = *scriptPos++;
    const char *start = scriptPos;
    while ( *scriptPos && *scriptPos != ' ' ) scriptPos++;
    char arg[32];
    int n = (int)(scriptPos - start);
    if ( n > 31 ) n = 31;
    memcpy(arg, start, n);
    arg[n] = 0;
    switch ( c ) {
      case 'w': scriptWaitUntil = SDL_GetTicks() + atoi(arg); break;
      case 'k': {
        int code = (n == 1 && !(arg[0] >= '0' && arg[0] <= '9')) ? (unsigned char)arg[0] : atoi(arg);
        pushKey(code);
        printLog("SCRIPT key %d\n", code);
        scriptWaitUntil = SDL_GetTicks() + 50;
        break;
      }
      case 'c': case 'h': case 'd': {   // c<char> Ctrl+char, h<char> Shift+char, d<char> plain char (digits too)
        curKeyMods = c == 'c' ? 2 : c == 'h' ? 1 : 0;
        pushKey((unsigned char)arg[0]);
        curKeyMods = 0;
        printLog("SCRIPT key %c%c\n", c, arg[0]);
        scriptWaitUntil = SDL_GetTicks() + 50;
        break;
      }
      case 'm': {
        int x = 0, y = 0;
        sscanf(arg, "%d,%d", &x, &y);
        mouseX = x * 2; mouseY = y;
        break;
      }
      case 'l': mouseB = 1; myMouseLeftButtonPressCount++; scriptRelease = true; scriptWaitUntil = SDL_GetTicks() + 150; break;
      case 'r': mouseB = 2; myMouseRightButtonPressCount++; scriptRelease = true; scriptWaitUntil = SDL_GetTicks() + 150; break;
      case 'L': mouseB |= 1; myMouseLeftButtonPressCount++; break;
      case 'R': mouseB |= 2; myMouseRightButtonPressCount++; break;
      case 'U': mouseB = 0; break;
      case 's': saveShot(); break;
      case 'z': {
        int w = 640, h = 480;
        sscanf(arg, "%d,%d", &w, &h);
        SDL_SetWindowSize(window, w, h);
        scriptWaitUntil = SDL_GetTicks() + 200;
        break;
      }
      case 'p': saveWindowShot(); break;
      case 'q': printLog("SCRIPT quit\n"); exit(0);
    }
  }
}

// ---------------------------------------------------------------- events
static void pumpEvents(void) {
  SDL_Event ev;

  if ( !sdlReady ) return;

  while ( SDL_PollEvent(&ev) ) {
    switch ( ev.type ) {
      case SDL_QUIT:
        printLog("window closed\n");
        exit(0);

      case SDL_WINDOWEVENT:
        if ( ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED ) hasFocus = true;
        if ( ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST ) hasFocus = false;
        if ( ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ) layoutChanged = true;
        if ( ev.window.event == SDL_WINDOWEVENT_EXPOSED || ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ) updateScreen(true);
        break;

      case SDL_MOUSEBUTTONDOWN:
        if ( ev.button.button == SDL_BUTTON_LEFT ) myMouseLeftButtonPressCount++;
        if ( ev.button.button == SDL_BUTTON_RIGHT ) myMouseRightButtonPressCount++;
        break;

      case SDL_KEYDOWN: {
        const SDL_Keysym &ks = ev.key.keysym;
        if ( handleHotkey(ks) ) break;
        int scan = pcScancode(ks.scancode);
        int ascii = asciiFor(ks);
        if ( !scan && !ascii ) break;
        curKeyMods = ((ks.mod & KMOD_SHIFT) ? 1 : 0) | ((ks.mod & KMOD_CTRL) ? 2 : 0) | ((ks.mod & KMOD_ALT) ? 4 : 0);
        pushKey((scan << 8) | ascii);
        curKeyMods = 0;
        break;
      }
    }
  }

  updateTicks();
  runScript();
  updateMouse();
  updateGrab();
}

static bool scriptMouseActive(void) { return scriptMouse; }

int kbhit(void) {
  pumpEvents();
  updateScreen();
  return pendingScan >= 0 || keyHead != keyTail;
}

int getch(void) {
  if ( pendingScan >= 0 ) {
    int s = pendingScan;
    pendingScan = -1;
    return s;
  }

  updateScreen(true);
  while ( keyHead == keyTail ) {
    pumpEvents();
    updateScreen();
    SDL_Delay(5);
  }

  int code = keyQueue[keyHead];
  lastKeyMods = keyModQueue[keyHead];
  keyHead = (keyHead + 1) % KEYQ;
  lastBiosKey = code;

  int ascii = code & 0xff;
  if ( ascii ) return ascii;
  pendingScan = (code >> 8) & 0xff;   // DOS: extended key = 0, then scancode
  return 0;
}

void delay(int ms) {
  uint32_t end = SDL_GetTicks() + (ms > 0 ? ms : 0);
  updateScreen(true);
  do {
    pumpEvents();
    updateScreen();
    uint32_t now = SDL_GetTicks();
    if ( (int32_t)(end - now) <= 0 ) break;
    uint32_t left = end - now;
    SDL_Delay(left < 10 ? left : 10);
  } while ( 1 );
}

// ---------------------------------------------------------------- DOS interrupts
int int386x(int ivec, union REGS *in, union REGS *out, struct SREGS *seg) {
  (void)seg;
  if ( ivec == 0x33 ) { // mouse
    pumpEvents();
    updateScreen();

    if ( showMouseEvents ) {
      static int old = -1;
      if ( old != mouseB ) {
        old = mouseB;
        printLog("MouseEvent @%d/%d button=%d ms=%ld\n", mouseX, mouseY, mouseB,
                 (long)((clock() - myStartClock) / (CLOCKS_PER_SEC / 1000)));
      }
    }

    switch ( in->h.al ) {
      case 0: // init
        out->w.ax = 0xffff;
        out->w.bx = 2;
        return out->w.ax;

      case 3: // position and buttons
        out->w.cx = mouseX;
        out->w.dx = mouseY;
        out->w.bx = mouseB;
        return out->w.ax;

      case 4: // set cursor position: the OS cursor is not moved, game clamps on its own
        return out->w.ax;

      case 5: { // button press information
        int button = in->w.bx;
        out->w.ax = mouseB;
        out->w.cx = mouseX;
        out->w.dx = mouseY;
        if ( button == 0 ) { out->w.bx = myMouseLeftButtonPressCount; myMouseLeftButtonPressCount = 0; }
        else if ( button == 1 ) { out->w.bx = myMouseRightButtonPressCount; myMouseRightButtonPressCount = 0; }
        else out->w.bx = 0;
        return out->w.ax;
      }
    }
  }

  if ( ivec == 0x10 && in->h.ah == 0 ) { // set video mode: always 13h here
    return 0;
  }

  STUB("int386x(ivec=0x%X, eax=0x%lX)", ivec, (unsigned long)in->x.eax);
  return 0;
}

unsigned char dos_inp(unsigned short port) {
  switch ( port ) {
    case 0x3DA: { // VGA status: toggle vertical retrace bit so wait loops finish
      static unsigned char state = 0;
      pumpEvents();
      updateScreen();
      state ^= 8;
      return state;
    }
    case 0x60: { // keyboard data port: only "Esc pressed" (scancode 1) is used
      pumpEvents();
      if ( !sdlReady ) return 0;
      const Uint8 *ks = SDL_GetKeyboardState(0);
      return ks[SDL_SCANCODE_ESCAPE] ? 1 : 0x81;
    }
    case 0x40:
      return 0;
  }
  STUB("inp(port=0x%X)", port);
  return 0;
}

void dos_outp(unsigned short port, unsigned char data) {
  static int palIdx = 0, whichRgb = 0;

  switch ( port ) {
    case 0x3C6: // PEL mask, written before palette uploads
      updateScreen();
      return;

    case 0x3C7: case 0x3C8:
      palIdx = data;
      whichRgb = 0;
      return;

    case 0x3C9: {
      int v = (data & 63) << 2 | (data & 63) >> 4; // 6-bit VGA -> 8-bit
      if ( whichRgb == 0 ) pal[palIdx].r = v;
      else if ( whichRgb == 1 ) pal[palIdx].g = v;
      else pal[palIdx].b = v;
      palChanged = true;
      if ( ++whichRgb == 3 ) { whichRgb = 0; palIdx = (palIdx + 1) & 255; }
      return;
    }

    case 0x40: case 0x43: // PIT programming (FLC player) - timing comes from osPitTicks()
      return;
  }

  STUB("outp(port=0x%X, data=0x%X)", port, data);
}

// ---------------------------------------------------------------- DOS memory
static void *dosBuf = 0;

int alloc_DOS_memory(short unsigned nParagraphs, short unsigned &segment, short unsigned &selector) {
  int size = nParagraphs * 16;
  segment = selector = 0xCAFE;
  free(dosBuf);
  dosBuf = calloc(1, size + 4);
  return 0;
}

IntPtrSize get_DOS_memory(short unsigned segment) {
  if ( segment == 0xA000 ) return (IntPtrSize)vram;   // no SDL needed: safe during static init
  if ( segment != 0xCAFE ) printLog("get_DOS_memory: unknown segment 0x%X\n", segment);
  return (IntPtrSize)dosBuf;
}

int free_DOS_memory(short unsigned selector) {
  (void)selector;
  free(dosBuf);
  dosBuf = 0;
  return 0;
}

void _dos_setvect(int intNr, IntHandler handler) { (void)intNr; (void)handler; }
IntHandler _dos_getvect(int intNr) { (void)intNr; return 0; }

// ---------------------------------------------------------------- init / main
static void shutdown(void) {
  if ( texture ) SDL_DestroyTexture(texture);
  if ( renderer ) SDL_DestroyRenderer(renderer);
  if ( window ) SDL_DestroyWindow(window);
  texture = 0; renderer = 0; window = 0;
  sdlReady = false;
  SDL_Quit();
}

static void init(void) {
  if ( sdlReady ) return;

  printLog("Polanie Win64 port %s\n", VERSION);
  // render at the real pixel size on scaled Windows displays (125%, 150%...)
  SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");
  SDLASSERT(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_EVENTS) == 0);
  atexit(shutdown);

  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, linearFilter ? "linear" : "nearest");

  if ( myScale <= 0 ) {
    // auto: largest integer scale whose window fits the usable desktop area
    SDL_Rect r;
    myScale = 2;
    if ( SDL_GetDisplayUsableBounds(0, &r) == 0 ) {
      for ( int s = 8; s >= 1; s-- ) {
        if ( 320 * s <= r.w - 16 && logicalH() * s <= r.h - 48 ) { myScale = s; break; }   // room for borders/title bar
      }
    }
  }

  int w, h;
  windowSize(w, h);
  Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (startFullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
  SDLASSERT(window = SDL_CreateWindow("Polanie " POLANIE_VERSION, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags));

  renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
  if ( !renderer ) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  SDLASSERT(renderer);

  SDLASSERT(texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCR_MAXW, 200));

  SDL_ShowCursor(SDL_DISABLE);   // the game draws its own cursor
  sdlReady = true;
  updateScreen(true);
  printLog("Init done (%dx%d, tick %d ms)\n", w, h, tickMs);
}

void myMain();

bool setupDataDirs(const char *cdArg, const char *fdArg, bool reset);   // osdep/datadirs.cpp
void loadDataDirsNoCheck(void);

int main(int argc, char *argv[]) {
  commonInit(argc, argv);
  portOptsLoad();   // before the data-folder setup, which may rewrite polanie.cfg
  if ( skipDataCheck ) loadDataDirsNoCheck();
  else if ( !setupDataDirs(cdDirArg, fdDirArg, resetDataDirs) ) {
    printLog("no game data - exit\n");
    return 1;
  }
  init();
  myMain();
  printLog("end of main\n");
  return 0;
}
