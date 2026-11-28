
// DOLACZENIE POTRZEBNYCH BIBLIOTEK ------------------------------------------
#include <dos.h>
#include <conio.h>
//#include <graph.h>
#include <stdio.h>
#include <string.h>
#include "mouse.h"
#include <stdlib.h>
#include <i86.h>
#include <dos.h>

//-------------------------------------------------------------
void fli_color();
void fli_black();
void fli_brun();
void fli_copy();
void fli_lc();
void wait_sync();
void move_palette();
void move_screen();
int check_escape();
// DEFINICJA TYPOW -----------------------------------------------------------
// UWAGA: typ 'byte' musi zajmowac w pamieci 8-bitow (bez znaku)
//        typ 'word' musi zajmowac w pamieci 16-bitow (bez znaku)

typedef unsigned char byte;
typedef unsigned short word;
typedef unsigned char boolean;

// ZMIENNE GLOBALNE ----------------------------------------------------------
//extern char* RealVirtualScreen;
byte *myScreen=(unsigned char*)get_DOS_memory(0xA000);//(byte*)RealVirtualScreen;             // wirtualny ekran
byte *source;                   // bufor zrodlowy
byte pal[0x300];                // paleta kolorow
byte *source_ptr;               // znacznik bufora zrodlowego
uint32_t osPitTicks(void); // osdep: 1.193182 MHz counter
long int timer_delay, timer_stop;
long int startTime=0;


void init_timer()
{
  outp(0x43,0x34);
  outp(0x40,0);
  outp(0x40,0);
}

void deinit_timer()
{
  outp(0x43,0x36);
  outp(0x40,0);
  outp(0x40,0);
}
long int read_timer()
{
  // was: BIOS tick at 0000:046C + PIT channel 0 (crashes outside DOS)
  return (long int)(osPitTicks() & 0x7FFFFFFF);
}

void start_timer()
{
  long int t;
  t=read_timer();
  if (t>=0x80000000) startTime=t-0x80000000;
  else startTime=t;
}


void wait_timer(int cframe)
{
  long int t;
  long int te=startTime+cframe*timer_delay;
  if(startTime+cframe*timer_delay>=0x80000000)te=startTime+cframe*timer_delay-0x80000000;
  else te=startTime+cframe*timer_delay;
  do{ t=read_timer();
  }while (t<te);

}
/////////////////////// play /////////////////////////
// Port: rewritten to play both FLI (0xAF11, Autodesk Animator) and FLC
// (0xAF12, Animator Pro: 32-bit sizes, 256-level palette, word deltas) - the
// floppy edition's intro swiat.dat is an FLC. Any key or mouse click skips.
static void fli_color256()
{
  word packets=*(word *)source_ptr, d;
  int col=0;
  source_ptr+=2;
  for (d=0;d<packets;d++)
   {
     col+=*source_ptr*3;
     int len=*(source_ptr+1)*3;
     source_ptr+=2;
     if (len==0) len=0x300;
     for (int i=0;i<len&&col+i<0x300;i++) pal[col+i]=source_ptr[i]>>2;   // 8-bit -> VGA 6-bit
     source_ptr+=len;
     col+=len;
   }
}

static void fli_delta_flc()   // FLC chunk 7 (DELTA_FLC / SS2): word-oriented line deltas
{
  word lines=*(word *)source_ptr;
  source_ptr+=2;
  int y=0;
  while (lines>0 && y<200)
   {
     short op=*(short *)source_ptr;
     source_ptr+=2;
     if (op<0)
      {
        if (op & 0x4000) { y+=-op; continue; }             // skip lines
        myScreen[y*320+319]=(byte)(op & 0xff);            // last pixel of the line
        continue;
      }
     int x=0;
     for (int pk=0;pk<op;pk++)
      {
        x+=*source_ptr++;
        signed char cnt=(signed char)*source_ptr++;
        if (cnt>=0)
         {
           for (int i=0;i<cnt*2 && x+i<320;i++) myScreen[y*320+x+i]=source_ptr[i];
           source_ptr+=cnt*2; x+=cnt*2;
         }
        else
         {
           byte p0=source_ptr[0], p1=source_ptr[1];
           source_ptr+=2;
           for (int i=0;i<-cnt;i++)
            {
              if (x<320) myScreen[y*320+x]=p0;
              if (x+1<320) myScreen[y*320+x+1]=p1;
              x+=2;
            }
         }
      }
     y++;
     lines--;
   }
}

static int flc_skip_requested()
{
  if (kbhit()) { int k=getch(); if (!k) getch(); return 1; }
  if (mouse.Ile(0)||mouse.Ile(1)) return 1;
  return check_escape();
}

int play(char *s)
{
  FILE *fh=myFopen(s,"rb");
  if (!fh) return 0;

  byte hdr[128];
  if (fread(hdr,128,1,fh)!=1) { myFclose(fh); return 0; }
  word magic=*(word *)(hdr+4);
  word frames=*(word *)(hdr+6);
  bool isFlc=(magic==0xAF12);
  if (magic!=0xAF11 && !isFlc) { myFclose(fh); return 0; }
  uint32_t speed=isFlc ? *(uint32_t *)(hdr+16) : *(word *)(hdr+16);
  double ms=isFlc ? (double)speed : speed*1000.0/70.0;      // FLC: ms, FLI: 1/70 s
  if (ms<10) ms=70;
  timer_delay=(long int)(ms*1193.182);
  uint32_t first=isFlc ? *(uint32_t *)(hdr+80) : 0;
  fseek(fh, first ? (long)first : 128L, SEEK_SET);

  init_timer();
  memset(myScreen,0,64000);
  memset(pal,0,0x300);
  size_t bufSize=0x10000;
  source=(byte*)malloc(bufSize);
  int err=1, current_frame=0;
  boolean escape=0;
  start_timer();

  while (!escape && current_frame<frames && err)
   {
     byte fh16[16];
     if (fread(fh16,16,1,fh)!=1) break;
     uint32_t fsize=*(uint32_t *)fh16;
     word ftype=*(word *)(fh16+4);
     word chunks=*(word *)(fh16+6);
     if (fsize<16) break;
     uint32_t body=fsize-16;
     if (ftype!=0xF1FA)                     // prefix chunk etc.: skip
      {
        fseek(fh,body,SEEK_CUR);
        continue;
      }
     if (body>bufSize) { bufSize=body+1024; source=(byte*)realloc(source,bufSize); if(!source){err=0;break;} }
     if (body && fread(source,body,1,fh)!=1) { err=0; break; }

     boolean pal_changed=0;
     byte *chunk_start=source, *end=source+body;
     for (word c=0;c<chunks && chunk_start+6<=end;c++)
      {
        uint32_t csize=*(uint32_t *)chunk_start;
        word ctype=*(word *)(chunk_start+4);
        source_ptr=chunk_start+6;
        if (csize<6 || chunk_start+csize>end) break;
        switch (ctype)
         {
           case 4:  pal_changed=1; fli_color256(); break;
           case 7:  fli_delta_flc(); break;
           case 11: pal_changed=1; fli_color(); break;
           case 12: fli_lc(); break;
           case 13: fli_black(); break;
           case 15: fli_brun(); break;
           case 16: fli_copy(); break;
           default: break;                  // 18 = postage stamp, ignore
         }
        chunk_start+=csize;
      }
     if (pal_changed) move_palette();
     wait_timer(current_frame);
     escape=flc_skip_requested();
     current_frame++;
   }

  // smooth fade-out of the animation's own palette (also after skipping)
  byte full[0x300];
  memcpy(full,pal,0x300);
  for (int step=15;step>=0;step--)
   {
     for (int i=0;i<0x300;i++) pal[i]=full[i]*step/16;
     move_palette();
     delay(15);
   }
  memset(myScreen,0,64000);

  myFclose(fh);
  deinit_timer();
  free(source);
  source=0;
  return err;
}



void fli_color()
{
  word *packets, d, col_start=0, col_length;

  packets=(word *) source_ptr;                  // odczytanie ilosci pakietow
  source_ptr+=2;
  for (d=1;d<=*packets;d++)                     // przetwarzanie kolejnych pakietow
   {
     col_start+=*source_ptr*3;                  // *source_ptr - ile kolorow ominac
     col_length=*(source_ptr+1)*3;              // *source_ptr - ile kolorow zdefiniowac
     source_ptr+=2;
     if (col_length==0) col_length=0x300;       // 0 oznacza 0x100
     memcpy(&pal[col_start],source_ptr,col_length);// skopiowanie wzorcow do tablicy pal
     source_ptr+=col_length;                    // uaktualnienie pozycji wskaznika
     col_start+=col_length;                     // uaktualnienie aktualnego wzorca kolorow
   }
}

// OBSLUGA FLI_LC ------------------------------------------------------------
/* FLI_LC zawiera roznice pomiedzy klatka poprzednia a klatka aktualna.
   Format bloku FLI_LC:
     word line_skip (ilosc linii ekranu do ominiecia; pierwsza modyfik. linia)
     word lines_to_change (ilosc linii ekranu do modyfikacji)
     kazda linia:
        byte packets (ilosc pakietow)
        kazdy pakiet:
          byte skip_count (ile punktow w linii ominac)
          byte size_count (ile punktow w linii zmodyfikowac)
          jesli bit 7 size_count = 0 to
             ? screen_data (dane do przeslania na ekran; rozmiar: size_count)
          jesli bit 7 size_count = 1 to
             byte fill_value (wartosc, ktora wypelnia sie nastepne punkty
                              ekranu; ilosc punktow oblicza sie na podstawie
                              wzoru: size_count=(size_count^0xFF)+1 lub
                              traktujac size_count jak bajt ze znakiem
                              ilosc punktow = abs(size_count)
*/

void fli_lc()
{
  word *start_line, *lines_to_change, line_address, d, p;
  byte packets, c, skip_count, size_count, fill_value;

  start_line=(word *) source_ptr;               // pierwsza linia do modyfikacji
  lines_to_change=(word *) (source_ptr+2);      // ilosc linii do modyfikacji
  source_ptr+=4;                                // uaktualnienie wskaznika
  line_address=*start_line*320;                 // adres linii w buforze
  for (d=1;d<=*lines_to_change;d++)             // petla: kolejne linie
   {
     packets=*source_ptr++;                     // ilosc pakietow
     p=line_address;                            // p - pomocniczy wskaznik
     for (c=1;c<=packets;c++)                   // petla: kolejne pakiety
      {
        skip_count=*source_ptr++;               // ile bajtow ominac
        size_count=*source_ptr++;               // ile bajtow sklopiowac/wypelnic
        p+=skip_count;                          // ominiecie bajtow
        if (!(size_count & 0x80))               // kopiowanie czy wypelnianie?
         {
           memcpy(&myScreen[p],source_ptr,size_count);    // kopiowanie
           source_ptr+=size_count;                      // uaktualnienie wskaznika
         }
        else
         {
           size_count=(size_count^0xFF)+1;              // wypelnianie; size_count=abs(size_count)
           fill_value=*source_ptr++;                    // wartosc wypelniajaca
           memset(&myScreen[p],fill_value,size_count);    // wypelnianie
         }
        p+=size_count;                          // uaktualnienie wskaznika p
      }
     line_address+=320;                         // nastepna linia
   }
}

// OBSLUGA FLI_BLACK ---------------------------------------------------------
/* FLI_BLACK czysci ekran; nie zawiera zadnych danych
*/

void fli_black()
{
  memset(myScreen,0,64000);
}

// OBSLUGA FLI_BRUN ----------------------------------------------------------
/* FLI_BRUN powinien wystepowac tylko w 1-szej klatce animacji .FLI. Podobny
   w strukturze do FLI_LC zawiera informacje tworzace obraz pierwotny; czesto
   wystepuje w jednej klatce z FLI_COLOR;
   Format FLI_BRUN:
     (ilosc modyfikowanych linii const=200; pierwsza modyfikowana linia const=0)
     kazda linia:
        byte packets (ilosc pakietow)
        kazdy pakiet:
           byte size_count (ile punktow w linii zmodyfikowac)
           jesli bit 7 size_count = 1 to
              ? screen_data (bajty do przeslania na ekran; ilosc obliczana t.j.
                             w przypadku FLI_LC gdy bit 7 size_count = 0)
*/

void fli_brun()
{
  word line_address=0, d, p;
  byte packets, c, size_count, fill_value;

  for (d=1;d<=200;d++)                          // 200 kolejnych linii
   {
     packets=*source_ptr++;                     // ilosc pakietow
     p=line_address;                            // p - pomocniczy wskaznik
     for (c=1;c<=packets;c++)                   // petla: kolejna pakiety
      {
        size_count=*source_ptr++;               // ile bajtow kopiowac/wypelniac
        if (size_count & 0x80)                  // kopiowanie czy wypelnianie?
         {
           size_count=(size_count^0xFF)+1;      // kopiowanie; size_count=abs(size_count)
           memcpy(&myScreen[p],source_ptr,size_count);    // kopiowanie
           source_ptr+=size_count;              // uaktualnienie size_count
         }
        else
         {
           fill_value=*source_ptr++;            // wypelnianie; bajt wypelniajacy
           memset(&myScreen[p],fill_value,size_count);    // wypelnianie
         }
        p+=size_count;                          // uaktualnienie wskaznika p
      }
     line_address+=320;                         // nastepna linia
   }
}

// OBSLUGA FLI_COPY ----------------------------------------------------------
/*
    FLI_COPY zawiera 64000 bajtow do skopiowania na ekran
*/

void fli_copy()
{
  memcpy(myScreen,source_ptr,64000);
}

// OCZEKIWANIE NA SYNCHRONIZACJE PIONOWA -------------------------------------

void wait_sync()
{
  while (inp(0x3DA) & 8);               // oczekiwanie na poczatek synchr.
  while (!(inp(0x3DA) & 8));            // oczekiwanie na koniec synchr.
}

// AKTUALIZACJA PALETY -------------------------------------------------------

void move_palette()
{
  word d;

  for (d=0;d<0x100;d++)
   {
     outp(0x3C8,d);                     // przeslanie nr rejestru
     outp(0x3C9,pal[d*3]);              // przeslanie R
     outp(0x3C9,pal[d*3+1]);            // przeslanie G
     outp(0x3C9,pal[d*3+2]);            // przeslanie B
   }
}

// AKTUALIZACJA EKRANU -------------------------------------------------------

void move_screen()
{
  memcpy((void*)get_DOS_memory(0xA000),(void*)myScreen,64000);         // przeslanie bufora do pamieci ekranu
}

// SPRAWDZENIE NACISNIECIA ESCAPE'A ------------------------------------------

int check_escape()
{
  if (inp(0x60)==1) return(1); else return(0);
  /*if(kbhit())
  {
      int key=getch();
      if(key==27)return 1;
  }
  return 0;*/
}

// KONIEC PLIKU
