/*
   TODO:

   DONE:
     Sound Output
     Mouse
     Keyboard

   FIXED
     even scale => mouse didn't work (e.g. scale=2)
     Key Shift pause game
     xBRZ works!!!
     Crash because there was 2 global screen variables
     Fixed with #define in dos.h
*/
#define VERSION "1.3b"

int fps = 10;
//int fps = 16;

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "dos.h"

//#include <string>
//#include <map>

#include <time.h>
#include <SDL.h>

#include "xbrz.h"

#undef ASSERT
#define FASSERT(expr, ...) \
  if ( !(expr) ) { \
    fprintf(stderr, "ASSERT %s FAILED AT %s:%u\n", #expr); \
    fprintf(stderr, __VA_ARGS__); \
    abort(); \
  }
#define ASSERT(expr)  FASSERT(expr, "")

#define SDLASSERT(expr)   \
   do { \
     if ( !(expr) ) { \
       fprintf(stderr, "SDL-ERROR: %s: %s\n", SDL_GetError(), #expr); \
       exit(-1); \
     } \
   } while ( 0 );

#define STUB(...) \
  fprintf(stderr, "IGNORE " __VA_ARGS__); \
  fputs("\n\r", stderr)

static void init(void);

int licznik = 0;
extern clock_t myStartClock;
extern bool showMouseEvents;
extern int myScale;
extern bool xBrzScaling;

static SDL_Color pal[256];
static SDL_Surface *screen = 0;
static SDL_Surface *vscreen = 0;
static bool palChanged = false;

static void updateScreen(bool force = false) {
  SDL_Rect rec = {0, 0, 320, 200};
  static uint32_t last = 0;
  uint32_t cur = SDL_GetTicks();

  if ( !screen ) return;

  cur -= last;
  //if ( !force && cur < 10 ) { // update every 10ms
  if ( !force && cur < (1000/fps) ) { // update every 10ms
    return;
  }
  last = SDL_GetTicks();
  
  if ( palChanged ) {
    palChanged = false;
    SDL_SetColors(vscreen, pal, 0, 256);
  }

  SDL_UnlockSurface(vscreen);

  if ( myScale == 1 ) {
    SDL_BlitSurface(vscreen, &rec, screen, &rec);

  } else {
    static SDL_Surface *vscreen32 = 0;

    if ( !vscreen32 ) {
      SDLASSERT(vscreen32 = SDL_CreateRGBSurface(SDL_SWSURFACE, 320, 200, screen->format->BitsPerPixel, screen->format->Rmask, screen->format->Gmask, screen->format->Bmask, screen->format->Amask));
      //SDLASSERT(vscreen32 = SDL_CreateRGBSurface(SDL_SWSURFACE, 320, 200, 32, 0xff000000, 0x00ff0000, 0x0000ff00, 0x000000ff)); // <- komplett falsch
    }
    
    SDL_BlitSurface(vscreen, &rec, vscreen32, &rec);

    SDL_LockSurface(screen);
    SDL_LockSurface(vscreen32);
    xbrz::scale(myScale, (uint32_t*)vscreen32->pixels, (uint32_t*)screen->pixels, 320, 200, xbrz::ColorFormat::RGB);
    SDL_UnlockSurface(vscreen32);
    SDL_UnlockSurface(screen);
  }
  SDL_UpdateRect(screen, 0, 0, 0, 0); // show changes  

  SDL_LockSurface(vscreen); 
}

// /////////////
static void changeVideoMode(void) {
  SDLASSERT(screen = SDL_SetVideoMode(320*myScale, 200*myScale, 32, SDL_SWSURFACE | SDL_RESIZABLE));
  printf("change video mode to %dx%dx%d (scale=%d)\n", 320*myScale, 200*myScale, screen->format->BitsPerPixel, myScale);
}

// /////////////
volatile int myMouseLeftButtonPressCount = 0;
volatile int myMouseRightButtonPressCount = 0;

// /////////////
static Uint32 updateTimer(Uint32 interval, void *param) {
  licznik++;
  return 18;
}

// /////////////
static int myEventFilter(const SDL_Event *event) {
  if ( event->type == SDL_MOUSEBUTTONDOWN ) {
    if ( event->button.button == SDL_BUTTON_LEFT ) myMouseLeftButtonPressCount++;
    if ( event->button.button == SDL_BUTTON_RIGHT ) myMouseRightButtonPressCount++;
  }

  return 1; // always add to queue
}

// /////////////
static bool hasKeyEvent = false;
static SDL_Event keyEvent;

static bool handleKeyPress(const SDL_Event *evt) { // return true: ignore key press, handled internal
  switch(evt->key.keysym.sym) {
    case SDLK_LSHIFT: case SDLK_RSHIFT:
    case SDLK_LALT: case SDLK_RALT:
    case SDLK_LCTRL: case SDLK_RCTRL:
      break;

    case SDLK_F1: // <- TODO: print help
      break;
 
    case SDLK_F2:
      if ( myScale ) {
        myScale--;
        changeVideoMode(); 
      }
      break;
 
    case SDLK_F3:
      if ( myScale < 6 ) {
        myScale++;
        changeVideoMode(); 
      }
      break;

    case SDLK_F4:
      xBrzScaling = !xBrzScaling;
      //printf("xBRZ scaling %s\n", xBrzScaling ? "on" : "off");
      printf("xBRZ scaling always on\n");
      break;
    
    case SDLK_F7:
      if ( fps ) fps--;
      printf("FPS %d\n", fps);
      break;

    case SDLK_F8:
      fps++;
      printf("FPS %d\n", fps);
      break;

    default:
      return false;
  }

  return true;
}

int kbhit(void) {
  SDL_Event event;

  updateScreen();

  if ( hasKeyEvent ) return 1;

  while ( SDL_PollEvent(&event) ) { // <- remove Event from Event-Queue!!!
    if ( event.type == SDL_KEYDOWN ) {
      if ( !handleKeyPress(&event) ) {
        hasKeyEvent = true;
        keyEvent = event;
        return 1;
      }
    }
  }

  return 0;
}

int getch(void) {
  SDL_Event event;
  int shiftPressed, key;

  updateScreen(true);
  if ( hasKeyEvent ) {
    hasKeyEvent = false;
    event = keyEvent;
  } else {
    do {
      SDLASSERT(SDL_WaitEvent(&event) != 0);
    } while ( event.type != SDL_KEYDOWN );
  }
  
  if ( handleKeyPress(&event) ) return 0;
  key = event.key.keysym.unicode;
  shiftPressed = event.key.keysym.mod & (KMOD_LSHIFT | KMOD_RSHIFT);
  switch(event.key.keysym.sym) {
    case SDLK_1: if ( shiftPressed ) key = '!'; else key = '1'; break;
    case SDLK_2: if ( shiftPressed ) key = '@'; else key = '2'; break;
    case SDLK_3: if ( shiftPressed ) key = '#'; else key = '3'; break;
    case SDLK_4: if ( shiftPressed ) key = '$'; else key = '4'; break;
    case SDLK_5: if ( shiftPressed ) key = '%'; else key = '5'; break;
    case SDLK_6: if ( shiftPressed ) key = '^'; else key = '6'; break;
    case SDLK_7: if ( shiftPressed ) key = '&'; else key = '7'; break;
    case SDLK_8: if ( shiftPressed ) key = '*'; else key = '8'; break;
    case SDLK_9: if ( shiftPressed ) key = '('; else key = '9'; break;
    case SDLK_0: if ( shiftPressed ) key = ')'; else key = '0'; break;
  }
//fprintf(stderr, "getch: key=0x%lX sym=0x%lX scan=0x%lX unicode=0x%lX\n", key, event.key.keysym.sym, event.key.keysym.scancode, event.key.keysym.unicode);

//  if ( key & 0xff ) {
//    key &= 0xff;
//  }

  return key;
}

void delay(int ms) {
  SDL_Delay(ms);
}

#define ensureRange(var, min, max) \
  if ( var > max ) var = max; \
  if ( var < min ) var = min;

int int386x(int ivec, union REGS *in, union REGS *out, struct SREGS *seg) {
  if ( ivec == 0x33 ) {
    // Mouse ; Docs: http://localhost:8080/helppc/html/int_33.html
    int mouse_x, mouse_y, mouse_b; 

    mouse_b = SDL_GetMouseState(&mouse_x, &mouse_y);

    mouse_x *= 2; mouse_x /= myScale;
    mouse_y /= myScale;
    
    if ( showMouseEvents ) {
      static int old = -1;

      if ( old != mouse_b ) {
        clock_t diff = clock() - myStartClock;
        long ms = diff / (CLOCKS_PER_SEC/1000);

        old = mouse_b;
        printf("MouseEvent @%d/%d button=%d ms=%ld\n", mouse_x, mouse_y, mouse_b, (long)ms);
      }
    }

    switch(in->h.al) {
      case 0: // Init
        out->w.ax = 0xffff;
        out->w.bx = 2;
        goto Done;

      case 3: // Get Mouse Position and Button Status
        out->w.cx = mouse_x;
        out->w.dx = mouse_y;
        out->w.bx = mouse_b;

//        ensureRange(out->w.cx, 0, 640-1);
//        ensureRange(out->w.dx, 0, 200-1);
        goto Done;

      case 4: // Set Mouse Cursor Position
//printf("warp mouse: %d/%d\n", in->w.cx, in->w.dx);
//        SDL_WarpMouse(in->w.cx, in->w.dx); 
        goto Done;

      case 5: // Get Mouse Button Press Information
        out->w.cx = mouse_x;
        out->w.dx = mouse_y;
        out->w.ax = mouse_b;

//        ensureRange(out->w.cx, 0, 640-1);
//        ensureRange(out->w.dx, 0, 200-1);
        switch(in->w.bx) {
          case 0:
            out->w.bx = myMouseLeftButtonPressCount;
            myMouseLeftButtonPressCount = 0;
            break;

          case 1:
            out->w.bx = myMouseRightButtonPressCount;
            myMouseRightButtonPressCount = 0;
            break;
        }

        goto Done;
    }
  }

  if ( ivec == 0x10 ) {
    if ( in->h.ah == 0 ) {
      // ignore set screen resolution
      goto Done;
    }
  }

  STUB("int386x(ivec=0x%X, eax=0x%lX)", ivec, in->x.eax);
  return 0;

Done:
  return out->w.ax;
}

unsigned char inp(unsigned short _port) {
  STUB("inp(port=0x%X)", _port);
  // TODO
  return 0;
}

void outp(unsigned short port, unsigned char  data) {
  static int palIdx = 0, whichRgb = 0, palCount = 0;

  switch(port) {
    case 0x3C6:
      palCount = data; 
      updateScreen();
      return;

    case 0x3C8:
      palIdx = data;
      whichRgb = 0; 
      return;
 
    case 0x3C9:
      switch(whichRgb) {
        case 0: palChanged = true; pal[palIdx].r = data << 2; whichRgb++; return;
        case 1: palChanged = true; pal[palIdx].g = data << 2; whichRgb++; return;
        case 2: palChanged = true; pal[palIdx].b = data << 2;
          return;
      }
      break;
  }

  STUB("outp(port=0x%X, data=0x%X)", port, data);
}

// /////////////
static void *dosBuf = 0;

int alloc_DOS_memory( short unsigned nParagraphs, short unsigned &segment, short unsigned &selector) {
//printf("alloc_DOS_memory\n");
  int size = nParagraphs * 16;

  segment = selector = 0xCAFE;
  dosBuf = calloc(1, size+4);
  return 0;
}

IntPtrSize get_DOS_memory( short unsigned segment) {
  init();
  if ( segment == 0xA000 ) {
//printf("get_DOS_memory(0x%X)\n", segment);
    return (IntPtrSize)vscreen->pixels;
  }
  ASSERT(segment == 0xCAFE);
  return (IntPtrSize)dosBuf;
}

int free_DOS_memory( short unsigned selector) {
//printf("free_DOS_memory(0x%X)\n", selector);
  ASSERT(selector == 0xCAFE);
  free(dosBuf);
  dosBuf = 0;
  return 0;
}

static void init(void) {
  static bool initialized = false;

  if ( initialized ) return;
  initialized = true; 
  printf("Init\n");

  SDLASSERT(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_AUDIO | SDL_INIT_EVENTTHREAD) == 0);

printf("vscreen alloc\n");
  SDLASSERT(vscreen = SDL_CreateRGBSurface(SDL_SWSURFACE, 320, 400, 8, 0, 0, 0, 0)); // +200 Lines save area for overwrites according to valgrind

  SDL_EnableKeyRepeat(SDL_DEFAULT_REPEAT_DELAY, SDL_DEFAULT_REPEAT_INTERVAL);
  SDL_EventState(SDL_IGNORE, SDL_ACTIVEEVENT);
  //SDL_EventState(SDL_IGNORE, SDL_SYSWMEVENT);

  //SDLASSERT(screen = SDL_SetVideoMode(320, 200, 8, SDL_SWSURFACE | SDL_RESIZABLE));

  SDL_SetEventFilter(myEventFilter); 
  SDLASSERT(SDL_AddTimer(18, updateTimer, 0) != 0); // std. PC timer every 18ms
  SDL_LockSurface(vscreen); 
  printf("Init done\n");
}

#undef main
void myMain();

int main(int argc, char *argv[]) {
  commonInit(argc, argv);
  SDL_ShowCursor(SDL_DISABLE);
  SDL_WM_SetCaption("Polanie", "Polanie");
  SDL_EnableUNICODE(1); 
  changeVideoMode();
  myMain();
  printf("end of main\n");
  return 0;
}

