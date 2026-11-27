#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

//extern FILE *logStream;
////#define printLog(...)  fprintf(logStream, __VA_ARGS__); fflush(logStream);
//#define printLog(...)  fprintf(stderr, __VA_ARGS__); fflush(stderr);

void printLog(const char *fmt, ...);
void showMessage(char type, const char *msg, ...); // type = '!' = Error, type = 'i' = Info

#define perror(Msg)  printLog("%s: %s\n", Msg, strerror(errno))

#define I printLog("pass %s:%u\n", __FILE__, __LINE__);

