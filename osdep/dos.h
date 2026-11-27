#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "printlog.h"
#include "i86.h"

#define tr(expr)  expr
#define __far
#define __interrupt
void delay(int ms);

FILE *myFopen(const char *pathname, const char *mode); // handle different filename cases + convert \\ -> /
int myFclose(FILE *stream); // handle 0-Pointer

void myDump(const char *fn, const void *data, int dataSize);

typedef void (*IntHandler)();

void _dos_setvect(int intNr, IntHandler handler);
IntHandler _dos_getvect(int intNr);

int alloc_DOS_memory( short unsigned size, short unsigned &segment, short unsigned &selector);
IntPtrSize get_DOS_memory( short unsigned segment);
int free_DOS_memory( short unsigned selector);

// v- in common
void commonInit(int argc, char *argv[]);

