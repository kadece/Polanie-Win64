/*
   TODO:
     Heap corruption
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "dos.h"

//#include <string>
//#include <map>

#define FASSERT(expr, ...) \
  if ( !(expr) ) { \
    fprintf(stderr, "ASSERT %s FAILED AT %s:%u\n", #expr); \
    fprintf(stderr, __VA_ARGS__); \
    abort(); \
  }
#define ASSERT(expr)  FASSERT(expr, "")
//#include <stassert.h>

#define STUB(...) \
  fprintf(stderr, "IGNORE " __VA_ARGS__); \
  fputs("\n\r", stderr)

volatile int myMouseLeft = 0;
volatile int myMouseRight = 0;

char *vscreen = 0;

// ggf. https://github.com/tkchia/libi86 verwenden

static void updateScreen(void) {
  // TODO: show vscreen
}

int getch(void) {
  return 'q';
}

int kbhit(void) {
updateScreen();
  return 0;
}

#include <unistd.h>

void delay(int ms) {
  usleep(ms*1000); 
}

#define mouse_x 100
#define mouse_y 100
#define mouse_b 0

int int386x(int ivec, union REGS *in, union REGS *out, struct SREGS *seg) {
  if ( ivec == 0x33 ) {
    // Mouse ; Doku: http://localhost:8080/helppc/html/int_33.html
    switch(in->h.al) {
      case 0: // Init
        out->w.ax = 0xffff;
        out->w.bx = 2;
        goto Done;

      case 3: // Get Mouse Position and Button Status
        out->w.cx = mouse_x;
        out->w.dx = mouse_y;
        out->w.bx = mouse_b; 
        goto Done;

      case 4: // Set Mouse Cursor Position
        //position_mouse(in->w.cx, in->w.dx); 
        goto Done;

      case 5: // Get Mouse Button Press Information
        out->w.cx = mouse_x;
        out->w.dx = mouse_y;
        out->w.ax = mouse_b;

        switch(in->w.bx) {
          case 0:
            out->w.bx = myMouseLeft;
            myMouseLeft = 0;
            break;

          case 1:
            out->w.bx = myMouseRight;
            myMouseRight = 0;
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

typedef struct {
  uint8_t r, g, b;
} RGB;

void outp(unsigned short port, unsigned char  data) {
  static int palIdx = 0, whichRgb = 0, palCount = 0;
  static RGB rgb;

  switch(port) {
    case 0x3C6:
      palCount = data; 
      return;

    case 0x3C8:
      palIdx = data;
      whichRgb = 0; 
      return;
 
    case 0x3C9:
      switch(whichRgb) {
        case 0: rgb.r = data; whichRgb++; return;
        case 1: rgb.g = data; whichRgb++; return;
        case 2: rgb.b = data;
printLog("setPalColor(%d)\n", palIdx);
//          set_color(palIdx, &rgb); // Crash bei palIdx=0
          //set_palette(pal); // Crash bei palIdx=0
          return;
      }
      break;
  }

  STUB("outp(port=0x%X, data=0x%X)", port, data);
}

typedef void (*AllegroIntHandler)();

void _dos_setvect(int intNr, IntHandler handler) {
  /*
  switch(intNr) {
    case 8: // = System Timer
      install_int((AllegroIntHandler)handler, 18); // std. PC timer alle 18ms
      return;

// Q: notwendig -v
//    case 9: // = Keyboard Int
//      return;
  }
  */
  
  STUB("setvect(intNr=%d)", intNr);
}

static void dummy() {
}

IntHandler _dos_getvect(int intNr) {
  if ( intNr == 8 ) return dummy;
  
  STUB("getvect(intNr=%d)", intNr);
  return 0;
}

// /////////////
/*
const char *myTranslate(const char *str) {
  static std::map<std::string, std::string> transTab;
  static bool first = true;

  if ( first ) {
    first = false;
#include "transtab.inc"
  }

  std::map<std::string, std::string>::iterator it = transTab.find(str);
  if ( it == transTab.end() ) {
    // not found
    return str;
  }

  return (*it).second.c_str();
}

// /////////////
void cprintf(const char *fmt, ...) {
  va_list vl;

  // translate polnish to english
  fmt = myTranslate(fmt);

  va_start(vl, fmt);
  vfprintf(stderr, fmt, vl);
  va_end(vl);
}
*/

// /////////////
static void *dosBuf = 0;

int alloc_DOS_memory( short unsigned nParagraphs, short unsigned &segment, short unsigned &selector) {
  int size = nParagraphs * 16;

  segment = selector = 0xCAFE;
  dosBuf = calloc(1, size+4);
  return 0;
}

IntPtrSize get_DOS_memory( short unsigned segment) {
  if ( segment == 0xA000 ) {
    //return (IntPtrSize)vscreen->line[0];
    return (IntPtrSize)vscreen;
  }
  ASSERT(segment == 0xCAFE);
  return (IntPtrSize)dosBuf;
}

int free_DOS_memory( short unsigned selector) {
  ASSERT(selector == 0xCAFE);
  free(dosBuf);
  dosBuf = 0;
  return 0;
}

#undef main
void myMain();

int main(int argc, char *argv[]) {
  commonInit(argc, argv);
  vscreen = (char*)malloc(320*400);
  printLog("start of main\n");
  myMain();
  printLog("end of main\n");
  return 0;
}

