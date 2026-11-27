/*
   DONE:
     Option if somebody want's not xBRZ scaling
     Crash because there was 2 global screen variables
     Fixed with #define in dos.h
*/
#define VERSION "1.3c"

//int fps = 25
int fps = 16;

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#ifdef __GNUC__
// v- https://www.keil.com/support/man/docs/armclang_ref/armclang_ref_chr1383738546439.htm
// v- It's only working this way!!! What a crap ...
static void myInit(void) __attribute__((constructor(1)));

#else
// might not work no Windoze

static void myInit(void);

class Init {
public:
  Init() { myInit(); }
};

Init init;
#endif

#include "dos.h"

//#include <string>
//#include <map>

#include <time.h>
#include <allegro.h>

#include "xbrz.h"

extern const char *videoOpt;

#undef ASSERT
#define FASSERT(expr, ...) \
  if ( !(expr) ) { \
    printLog("ASSERT %s FAILED AT %s:%u\n", #expr); \
    printLog(__VA_ARGS__); \
    abort(); \
  }
#define ASSERT(expr)  FASSERT(expr, "")

#define ALASSERT(expr)  if ( !(expr) ) { \
   printLog("ALLEGRO-ERROR at %s: %s\n", #expr, allegro_error); \
   abort(); \
}

#define STUB(...) \
  printLog("IGNORE " __VA_ARGS__); \
  printLog("\n\r")

int licznik = 0;
extern clock_t myStartClock;
extern bool showMouseEvents;
extern int myScale;
extern bool xBrzScaling;

volatile int myMouseLeftButtonPressCount = 0;
volatile int myMouseRightButtonPressCount = 0;

static PALETTE pal;
static BITMAP *vscreen = 0;
static bool palChanged = false;

// ggf. https://github.com/tkchia/libi86 verwenden

volatile long updateTimerCounter = 0;
static void updateTimer() {
  licznik++; 
  updateTimerCounter++; 
}

static void updateScreen(bool force = false) {
  static clock_t last = 0;
  clock_t cur = clock();

  cur -= last;

  if ( !force && cur < (CLOCKS_PER_SEC/fps) ) { // update every *ms
  //if ( cur < (CLOCKS_PER_SEC/100) ) { // update every 10ms => fps=100
  //if ( cur < (CLOCKS_PER_SEC/10) ) { // update every 100ms => fps=10
  //if ( cur < (CLOCKS_PER_SEC/2) ) { // update every 500ms (too slow) => fps=2
//fputc('.', stderr);
    return;
  }
//fputc('U', stderr);
  //wrong> last = cur;
  last = clock();
  
  /*
  if ( !updateTimerCounter ) {
    return;
  }
  updateTimerCounter = 0;
  */

  if ( palChanged ) {
    palChanged = false;
    set_palette(pal);
  }

  static BITMAP *vscreen32 = 0;

  if ( !vscreen32 ) {
    ALASSERT(vscreen32 = create_bitmap_ex(32, 320, 200));
  }

  blit(vscreen, vscreen32, 0, 0, 0, 0, 320, 200);

  if ( !xBrzScaling || myScale == 1 ) {
    //stretch_blit(vscreen, screen, 0, 0, 320, 200, 0, 0, SCREEN_W, SCREEN_H);
    stretch_blit(vscreen32, screen, 0, 0, 320, 200, 0, 0, SCREEN_W, SCREEN_H);

  } else {
    //blit(vscreen, vscreen32, 0, 0, 0, 0, 320, 200);
    xbrz::scale(myScale, (uint32_t*)vscreen32->line[0], (uint32_t*)screen->line[0], 320, 200, xbrz::ColorFormat::RGB);

    // v- mark all lines dirty
    for ( int i = 0; i < SCREEN_H; i++ ) {
      bmp_write_line(screen, i); 
    }
    bmp_unwrite_line(screen); 
  }
}

/* Correct way but not handled that good in battle.cpp -v
int getch(void) {
  static int next = 0;
  int key;

  if ( next ) {
    key = next >> 8;
    next = 0;
    return key & 0xff;
  }

  updateScreen();
  key = readkey();
printLog("readkey: key=0x%lX\n", key);
  if ( (key & 0xff) == 0 ) {
    next = key;
    return 0;
  }

  return key & 0xff;
}
*/

// ///////////////
static void changeVideoMode(void) {
  int depth = get_color_depth();
  char strCard[10];
  int card = GFX_AUTODETECT_WINDOWED;

  if ( videoOpt ) {
    strncpy(strCard, videoOpt, 4);
    strcat(strCard, "    ");
    card = AL_ID(strCard[0], strCard[1], strCard[2], strCard[3]);
  
    printLog("use card %c%c%c%c\n", strCard[0], strCard[1], strCard[2], strCard[3]);
  }
  
  printLog("Desktop Depth: %d\n", desktop_color_depth());

  //if ( xBrzScaling ) { set_color_depth(32); }
  set_color_depth(32);
  ALASSERT(set_gfx_mode(card, 320*myScale, 200*myScale, 0, 0) == 0);

  printLog("change resolution to %dx%dx%d (scale=%d)\n", SCREEN_W, SCREEN_H, bitmap_color_depth(screen), myScale);
  set_color_depth(depth);
  palChanged = true; 
}

// ///////////////
int getch(void) {
  int key;

  updateScreen(true);
  key = readkey();

  switch(key >> 8) {
    case KEY_F1: // <- TODO: print help
      break;
 
    case KEY_F2:
      if ( myScale ) {
        myScale--;
        changeVideoMode(); 
      }
      break;
 
    case KEY_F3:
      if ( myScale < 6 ) {
        myScale++;
        changeVideoMode(); 
      }
      break;

    case KEY_F4:
      xBrzScaling = !xBrzScaling;
      printLog("xBRZ scaling %s\n", xBrzScaling ? "on" : "off");
      break;
    
    case KEY_F7:
      if ( fps ) fps--;
      printf("FPS %d\n", fps);
      break;

    case KEY_F8:
      fps++;
      printf("FPS %d\n", fps);
      break;

    case KEY_1: if ( key_shifts & KB_SHIFT_FLAG ) key = '!'; else key = '1'; break;
    case KEY_2: if ( key_shifts & KB_SHIFT_FLAG ) key = '@'; else key = '2'; break;
    case KEY_3: if ( key_shifts & KB_SHIFT_FLAG ) key = '#'; else key = '3'; break;
    case KEY_4: if ( key_shifts & KB_SHIFT_FLAG ) key = '$'; else key = '4'; break;
    case KEY_5: if ( key_shifts & KB_SHIFT_FLAG ) key = '%'; else key = '5'; break;
    case KEY_6: if ( key_shifts & KB_SHIFT_FLAG ) key = '^'; else key = '6'; break;
    case KEY_7: if ( key_shifts & KB_SHIFT_FLAG ) key = '&'; else key = '7'; break;
    case KEY_8: if ( key_shifts & KB_SHIFT_FLAG ) key = '*'; else key = '8'; break;
    case KEY_9: if ( key_shifts & KB_SHIFT_FLAG ) key = '('; else key = '9'; break;
    case KEY_0: if ( key_shifts & KB_SHIFT_FLAG ) key = ')'; else key = '0'; break;
  }
printLog("key=0x%lX\n", (long)key);

  if ( key & 0xff ) {
    key &= 0xff;
  }
  
  return key;
}


int kbhit(void) {
  updateScreen();
  return keypressed();
}

void delay(int ms) {
  rest(ms);
}

#define ensureRange(var, min, max) \
  if ( var > max ) var = max; \
  if ( var < min ) var = min;

int int386x(int ivec, union REGS *in, union REGS *out, struct SREGS *seg) {
  if ( ivec == 0x33 ) {
    // Mouse ; Docs: http://localhost:8080/helppc/html/int_33.html

    if ( showMouseEvents ) {
      static int old = -1;

      if ( old != mouse_b ) {
        clock_t diff = clock() - myStartClock;
        long ms = diff / (CLOCKS_PER_SEC/1000);

        old = mouse_b;
        printLog("MouseEvent @%d/%d button=%d ms=%ld\n", mouse_x, mouse_y, mouse_b, (long)ms);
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
        position_mouse(in->w.cx, in->w.dx); 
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
  static unsigned char palIdx = 0, whichRgb = 0;

  switch(port) {
    case 0x3C6:
      //palCount = data; 
      updateScreen();
      return;

    case 0x3C8:
      palIdx = data;
      whichRgb = 0; 
      return;
 
    case 0x3C9:
      switch(whichRgb) {
        case 0: palChanged = true; pal[palIdx].r = data; whichRgb++; return;
        case 1: palChanged = true; pal[palIdx].g = data; whichRgb++; return;
        case 2: palChanged = true; pal[palIdx].b = data;
          return;
      }
      break;
  }

  STUB("outp(port=0x%X, data=0x%X)", port, data);
}

// /////////////
static void *dosBuf = 0;

int alloc_DOS_memory( short unsigned nParagraphs, short unsigned &segment, short unsigned &selector) {
//printLog("alloc_DOS_memory\n");
  int size = nParagraphs * 16;

  segment = selector = 0xCAFE;
  dosBuf = calloc(1, size+4);
  return 0;
}

IntPtrSize get_DOS_memory( short unsigned segment) {
  if ( segment == 0xA000 ) {
//printLog("get_DOS_memory(0x%X)\n", segment);
    return (IntPtrSize)vscreen->line[0];
  }
  ASSERT(segment == 0xCAFE);
  return (IntPtrSize)dosBuf;
}

int free_DOS_memory( short unsigned selector) {
//printLog("free_DOS_memory(0x%X)\n", selector);
  ASSERT(selector == 0xCAFE);
  free(dosBuf);
  dosBuf = 0;
  return 0;
}

// /////////////
void myMouseCallback(int flags) {
  if ( flags & MOUSE_FLAG_LEFT_DOWN ) myMouseLeftButtonPressCount++;
  if ( flags & MOUSE_FLAG_RIGHT_DOWN ) myMouseRightButtonPressCount++;
}
END_OF_FUNCTION(myMouseCallback)

static void myInit(void) {
  printLog("Polanie from https://polanie.prv.pl/. Modified and ported by Thomas Strasser / saufnix@gmx.at v" VERSION "\n");
  printLog("Init\n");
  allegro_init();

  install_timer(); 
  install_keyboard();
  install_mouse();
  
  set_color_depth(8);
  changeVideoMode(); 
  //set_color_depth(8);
  //ALASSERT(set_gfx_mode(GFX_AUTODETECT_WINDOWED, 320, 200, 0, 0) == 0);
  //set_color_depth(8);
  
  memcpy(pal, desktop_palette, sizeof(PALETTE));
  set_palette(desktop_palette);

printLog("vscreen alloc\n");
  //ALASSERT(vscreen = create_bitmap_ex(8, 320, 200));
  ALASSERT(vscreen = create_bitmap_ex(8, 320, 400)); // +200 Lines save area for overwrites according to valgrind

  LOCK_VARIABLE(myMouseLeftButtonPressCount);
  LOCK_VARIABLE(myMouseRightButtonPressCount);
  LOCK_FUNCTION(myMouseCallback);
  mouse_callback = myMouseCallback;

  install_int(updateTimer, 18); // std. PC timer every 18ms
  printLog("Init done\n");
}

#undef main
void myMain();

int main(int argc, char *argv[]) {
  commonInit(argc, argv);
  if ( myScale != 2 ) {
    changeVideoMode(); 
  }
  myMain();
  printLog("end of main\n");
  mouse_callback = 0;
  set_gfx_mode(GFX_TEXT, 80, 25, 0, 0); 
  return 0;
}
END_OF_MAIN()

