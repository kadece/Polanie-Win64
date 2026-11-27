/*
   Compile:
     gcc -g ls-save.c -o ls-save


   Victory prowintion und prowintionA START @ 0x42:
     02 02 02 03 02 02 04 04 03 03 02 04 03 01 01 01 04 01 01 01 05 05 01 05 05
                                            ** ** **    ** ** **       **    
   Polanie CD prowintion und prowintionA START @ 0x59:
     02 02 02 03 02 02 04 04 03 03 02 04 03 03 05 04 04 03 05 05 05 05 05 05 05
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stassert.h>

int beVerbose = 0;

// ///////////
char name[15];
int showInfo(const char *fn) { // return mapLevel
  int mapLevel = -1;
  long size;
  FILE *is;

  PASSERT2(is = fopen(fn, "rb"), fn);
  fseek(is, 0L, SEEK_END);
  size = ftell(is);
  rewind(is);
        
  memset(name, 0, sizeof(name));
  fread(name, 1, 12, is);
 
  printf("%s: %s ", fn, name);
  if ( size == 45628 ) {
    // Victory SaveGame
    printf("VY");
 
    fseek(is, 0x3E, SEEK_SET);
    mapLevel = fgetc(is);

  } else if ( size == 92757 ) {
    // Polanie CD SaveGame
    printf("CD");
 
    // v- Q: stimmt das?
    fseek(is, 0x51, SEEK_SET);
    mapLevel = fgetc(is);

    // prowintion @ 0x59

  } else {
    FASSERT2(0, ("%s: invalid savegame", fn));
  }
  
  printf(" Level %d\n", mapLevel);

  fclose(is);
  return mapLevel;
}

// ///////////
void setName(const char *fn, const char *_name) {
  char name[15];
  FILE *is;
  
  PASSERT2(is = fopen(fn, "rb+"), fn);
 
  memset(name, 0, sizeof(name));
  strcpy(name, _name);
  fwrite(name, 1, 12, is);
  fclose(is);
}

// ///////////
int main(int argc, char *argv[]) {
  const char *nameFmt = 0;
  char moveFile = 0;
  char str[256];
  int i, level;

  if ( argv[1] == 0 || strcmp(argv[1], "-h") == 0 ) {
Usage:
    printf("ls-save [<options>] <save.00x> ... <save.00y>\n"
           "List name and level of polanie SaveGame\n"
           "OPTIONS:\n"
           " -mv # move name; e.g. save001 -> Tom21a.sav\n"
           " -mvln # move to level name; e.g. save001 -> lev21.sav\n"
           " -n <name> # change name; use %%d for level\n"
          );
    return 1;
  }

  for ( i = 1; i < argc; i++ ) {
    if ( strcmp(argv[i], "-mvln") == 0 ) {
      moveFile = 1;
      continue;
    }
 
    if ( strcmp(argv[i], "-mv") == 0 ) {
      moveFile = 2;
      continue;
    }
 
    if ( strcmp(argv[i], "-n") == 0 ) {
      i++;
      nameFmt = argv[i];
      continue;
    }

    level = showInfo(argv[i]);

    if ( nameFmt ) {
      sprintf(str, nameFmt, level);
      setName(argv[i], str);
    }

    if ( moveFile == 1 ) {
      sprintf(str, "lev%d.sav", level);
      rename(argv[i], str);

    } else if ( moveFile == 2 ) {
      sprintf(str, "%s.sav", name);
      rename(argv[i], str);
    }
  }

  return 0;
}

