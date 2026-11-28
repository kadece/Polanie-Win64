// Checks at start-up that the game data is the one this port needs (Polanie CD
// data, plus optional files from the 1996 floppy edition) and tells the player
// exactly what is missing, instead of crashing later in a campaign.
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <string>
#include "dos.h"

#define PAGE_URL "https://kadece.github.io/Polanie-Win64/"

static long fileSize(const char *fn) {
  FILE *f = myFopen(fn, "rb");
  if ( !f ) return -1;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fclose(f);
  return n;
}

static uint32_t fileHash(const char *fn) {   // FNV-1a 32
  FILE *f = myFopen(fn, "rb");
  if ( !f ) return 0;
  uint32_t h = 2166136261u;
  unsigned char buf[65536];
  size_t n;
  while ( (n = fread(buf, 1, sizeof buf, f)) > 0 )
    for ( size_t i = 0; i < n; i++ ) h = (h ^ buf[i]) * 16777619u;
  fclose(f);
  return h;
}

#define HASH_GRAF_CD 0xf15a4ddeu
#define HASH_GRAF_FD 0x158801f3u

// returns an empty string when everything needed is there; otherwise a message (UTF-8)
std::string checkGameData(void) {
  std::string missing, warn;
  char line[256];

  struct Req { const char *fn; long size; } req[] = {
    {"graf.dat", 990000}, {"pic.dat", 2266880}, {"pal.dat", 10752}, {"font.dat", 32326},
    {"data/sound.dat", 3681170},
    {"levels/level.dat", 131420}, {"levels/level.ini", -1}, {"levels/level2.ini", -1},
    {"levels/level.26", -1}, {"levels/level.52", -1},
  };
  for ( size_t i = 0; i < sizeof req / sizeof req[0]; i++ ) {
    long s = fileSize(req[i].fn);
    if ( s < 0 ) {
      snprintf(line, sizeof line, "  - brak pliku %s\n", req[i].fn);
      missing += line;
    } else if ( req[i].size > 0 && s != req[i].size ) {
      snprintf(line, sizeof line, "  - %s ma %ld bajtów, powinien mieć %ld\n", req[i].fn, s, req[i].size);
      missing += line;
    }
  }

  if ( fileSize("graf.dat") == 990000 ) {
    uint32_t h = fileHash("graf.dat");
    if ( h == HASH_GRAF_FD ) missing += "  - graf.dat pochodzi z wersji dyskietkowej (1996); potrzebny jest graf.dat z wersji CD\n";
    else if ( h != HASH_GRAF_CD ) printLog("datacheck: graf.dat has an unknown checksum %08x\n", h);
  }

  if ( fileSize("graf/graf.001") < 0 ) warn += "muzyka (graf/graf.001-019), ";
  if ( fileSize("data/w001.dat") < 0 ) warn += "dźwięki data/w001-w055, ";
  if ( fileSize("swiat.dat") < 0 ) warn += "intro (swiat.dat), ";
  if ( fileSize("graf_fd.dat") < 0 || fileSize("pal_fd.dat") < 0 ) warn += "portrety (graf_fd.dat i pal_fd.dat), ";
  if ( !warn.empty() ) printLog("datacheck: optional floppy-edition files missing: %s\n", warn.c_str());

  if ( missing.empty() ) return "";

  return "Brakuje plików gry albo pochodzą z innego wydania:\n\n" + missing +
         "\nTen port potrzebuje danych z wersji Polanie CD (1997), np. z paczki "
         "„Polanie CD – wersja okrojona” (polanie_cd.zip, 5 674 623 bajtów) ze strony fanów "
         "polanie.prv.pl. Rozpakuj ją do katalogu z grą.\n\n"
         "Szczegóły: " PAGE_URL;
}
