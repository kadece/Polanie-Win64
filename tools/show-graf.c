/*
   Compile:
     gcc show-graf.c $(sdl-config --cflags --libs) -o show-graf

   Load / Save/ ... Menu (no text):
    Pic#1
    Pic#16

   Options Menu
    Pic#13 with text
    Pic#28

   Main Menu (with text):
    Pic#2
    Pic#17

   Mission Menu (with text):
    Pic#10
    Pic#24

   Overview Map with Difficult Level Text
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include <stassert.h>

int beVerbose = 0;

SDL_Surface *screen;

FILE *palStream = 0;
FILE *grafStream = 0;

// ///////////
void loadPalette(int nr) {
  long whence = nr*768;
  SDL_Color pal[256];
  int i;

  PASSERT(fseek(palStream, whence, 0) == 0);
  
  for ( i = 0; i < 256; i++ ) {
    pal[i].r = fgetc(palStream) << 1;
    pal[i].g = fgetc(palStream) << 1;
    pal[i].b = fgetc(palStream) << 1;
  }

  SDL_SetColors(screen, pal, 0, 256); 
}

// ///////////
#define loadPic(nr) LoadToScreen13h(nr, 1)
int LoadToScreen13h(int offset,int line)
{
    char *VirtualScreen;
    int i=0,j=1;
    int Offset=offset*33000;
    short size;

    if(grafStream==NULL)return 1;
         
    fseek(grafStream,Offset,0);
    fread(&size,2,1,grafStream);
    fread(&size,2,1,grafStream);
    fread(&size,2,1,grafStream);
    if(line)j=0;

    SDL_LockSurface(screen); 
    VirtualScreen = screen->pixels;

    for(i=0;i<99+j;i++)
    {
        size=fread((void*)(VirtualScreen+(line*320)+(i*320)),1,319,grafStream);
        if(size!=319)j=2;
    }    
    SDL_UnlockSurface(screen); 
    
    return j;
}

// ///////////
char *getFn(int picNr, int palNr, const char *ext) {
  static char fn[256];

  sprintf(fn, "pic%02dpal%02d.%s", picNr, palNr, ext);
  return fn;
}

// ///////////
int fileExists(const char *fn) {
  FILE *is;

  if ( (is = fopen(fn, "rb")) ) {
    fclose(is);
    return 1;
  }

  return 0;
}

// ///////////
void importBmp(int picNr, int *pPalNr) {
  SDL_Surface *bmp;
  const unsigned char *srcData;
  const char *fn;
  int palNr;
  int x, y;

  for ( palNr = 0; palNr < 20; palNr++ ) {
    fn = getFn(picNr, palNr, "bmp");
    if ( fileExists(fn) ) {
      goto Found;
    }
  }

  printf("no import picture found\n");
  return;

Found:
  *pPalNr = palNr;
  loadPalette(palNr);
  printf("import from %s\n", fn);

  SDLASSERT(bmp = SDL_LoadBMP(fn));
  ASSERT(bmp->format->BytesPerPixel == 1);
  ASSERT(bmp->w == 320);
  ASSERT(bmp->h == 100);

  fseek(grafStream, (picNr*33000)+6, 0);

  SDL_LockSurface(bmp); 
  srcData = bmp->pixels;
  for ( y = 0; y < 100; y++ ) {
    for ( x = 0; x < 319; x++ ) {
      Uint8 r, g, b;
      int destPixel;

      SDL_GetRGB(*srcData, bmp->format, &r, &g, &b);
      destPixel = SDL_MapRGB(screen->format, r, g, b);
      fputc(destPixel, grafStream);
      srcData++;
    }
    srcData++;
  }
  SDL_UnlockSurface(bmp);
  SDL_FreeSurface(bmp); 
}


// ///////////
/*
// not neccesary -v
void extract(const char *fn) {
  unsigned char used[256];
  unsigned char *data;
  int nUsed = 0;
  FILE *os;
  int x, y;

  memset(used, 0, 256);
  PASSERT2(os = fopen(fn, "wb"), fn);

  SDL_LockSurface(screen); 
  data = screen->pixels;
  for ( y = 0; y < 100; y++ ) {
    for ( x = 0; x < 320; x++ ) {
      used[*data] = 1;
      data++;
    }
  }

  nUsed = 0;
  for ( x = 0; x < 256; x++ ) {
    if ( used[x] ) nUsed++;
  }
printf("used colors: %d\n", nUsed);

  data = screen->pixels;
  for ( y = 0; y < 100; y++ ) {
    for ( x = 0; x < 320; x++ ) {
      fprintf(os, "%02X", *data);
      data++;
    }
    fputs("\n", os);
  }
  SDL_UnlockSurface(screen); 
  
  fclose(os);
}
*/

// ///////////
int main(int argc, char *argv[]) {
  const char *palFn = "data/pal.dat";
  const char *grafFn = "data/graf.dat";
  const char *fn;
  SDL_Event event;
  int palNr = 0;
  int picNr = 0;
  int i;

  for ( i = 1; i < argc; i++ ) {
    if ( strcmp(argv[i], "-h") == 0 ) {
Usage:
      printf("usage: %s [<picNr>] [<graf.dat>]\n", argv[0]);
      exit(1);
    
    } else if ( isdigit(argv[i][0]) ) {
      picNr = atoi(argv[i]);
    
    } else {
      grafFn = argv[i];
      //FASSERT2(0, ("invalid option \"%s\"; see -h for help\n", argv[i]));
    }
  }

  if ( picNr < 0 ) goto Usage;

  PASSERT2(palStream = fopen(palFn, "rb"), palFn);
  PASSERT2(grafStream = fopen(grafFn, "r+"), grafFn);
  
  SDLASSERT(SDL_Init(SDL_INIT_VIDEO) == 0);
  SDLASSERT(screen = SDL_SetVideoMode(320, 100, 8, SDL_SWSURFACE | SDL_RESIZABLE));
  loadPalette(palNr);
  loadPic(picNr); 
  
  SDL_UpdateRect(screen, 0, 0, 0, 0); // Aenderungen anzeigen
  
  while ( SDL_WaitEvent(&event) != 0 ) {
    switch(event.type) {
      case SDL_QUIT:
        goto Quit;

      case SDL_VIDEOEXPOSE:
      Redraw:
        loadPic(picNr); 
        SDL_UpdateRect(screen, 0, 0, 0, 0); // Aenderungen anzeigen
      PrintStatus:
        printf("Pic#%d Pal#%d\n", picNr, palNr);
        break;

      case SDL_KEYDOWN: {
        // printf("Unicode: 0x%X\n", event.key.keysym.unicode);

        switch(event.key.keysym.sym) {
          case 0x1b: case 'q':
            goto Quit;

          case 's':
            fn = getFn(picNr, palNr, "bmp");
            printf("Save as %s\n", fn);
            SDL_SaveBMP(screen, fn);
            break;
 
          /*
          case 'e':
            fn = getFn(picNr, "dmp");
            printf("Save as %s\n", fn);
            extract(fn);
            break;
          */

          case 'i':
            importBmp(picNr, &palNr); 
            goto Redraw;

          case 'n': case '>':
            palNr++;
            loadPalette(palNr);
            goto PrintStatus;
 
          case 'p': case '<':
            if ( palNr ) palNr--;
            loadPalette(palNr);
            goto PrintStatus;

          case 0x114:
          case '-':
            if ( picNr ) picNr--;
            goto Redraw;
 
          case 0x113:
          case '+':
            picNr++;
            goto Redraw;

          default:
            printf("Sym: 0x%X\n", event.key.keysym.sym);
        }
        break;
      }
    }
Done:
    ;
  }
  
Quit:
  SDL_Quit();
  exit(0);
  return 0; // keep Compiler happy
}

