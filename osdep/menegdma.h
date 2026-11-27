#pragma once

#include <dos.h>
#include "opiswava.h"
class MENEGERDMA
{
 public:
   MENEGERDMA(int count, int port) { }

   static int jest_odtwarzany; // = is playing
   int operator()(int); // play sample
   
   void Init(int, int, int, int);

   int InstalujWAV(const char *fn); // load sample
   int LoadGlobalData(const char *fn, int count);
 
   int PlayWav(const char *fn);
   void EndPlayWav(void);

   void Przerwij_odtwarzanie_DMA(void); // interrupt/stop playing
};

