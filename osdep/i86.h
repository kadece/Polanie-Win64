#pragma once

// from: http://www.delorie.com/djgpp/doc/libc/libc_486.html

#include <stdint.h>

typedef uintptr_t IntPtrSize;

#define FP_OFF(ptr)  ((uint32_t)((uint64_t)(ptr)))
#define FP_SEG(ptr)  ((uint16_t)(((uint64_t)(ptr)) >> 32))

struct DWORDREGS {
  unsigned long edi;
  unsigned long esi;
  unsigned long ebp;
  unsigned long cflag;
  unsigned long ebx;
  unsigned long edx;
  unsigned long ecx;
  unsigned long eax;
  unsigned short eflags;
};

struct DWORDREGS_W {
  unsigned long di;
  unsigned long si;
  unsigned long bp;
  unsigned long cflag;
  unsigned long bx;
  unsigned long dx;
  unsigned long cx;
  unsigned long ax;
  unsigned short flags;
};

struct WORDREGS {
  unsigned short di, _upper_di;
  unsigned short si, _upper_si;
  unsigned short bp, _upper_bp;
  unsigned short cflag, _upper_cflag;
  unsigned short bx, _upper_bx;
  unsigned short dx, _upper_dx;
  unsigned short cx, _upper_cx;
  unsigned short ax, _upper_ax;
  unsigned short flags;
};

struct BYTEREGS {
  unsigned short di, _upper_di;
  unsigned short si, _upper_si;
  unsigned short bp, _upper_bp;
  unsigned long cflag;
  unsigned char bl;
  unsigned char bh;
  unsigned short _upper_bx;
  unsigned char dl;
  unsigned char dh;
  unsigned short _upper_dx;
  unsigned char cl;
  unsigned char ch;
  unsigned short _upper_cx;
  unsigned char al;
  unsigned char ah;
  unsigned short _upper_ax;
  unsigned short flags;
};

union REGS {
  struct DWORDREGS d;
//#ifdef _NAIVE_DOS_REGS
//  struct WORDREGS x;
//#else
//#ifdef _BORLAND_DOS_REGS
  struct DWORDREGS x;
//#else
//  struct DWORDREGS_W x;
//#endif
//#endif
  struct WORDREGS w;
  struct BYTEREGS h;
};

// http://www.delorie.com/djgpp/doc/libc/libc_487.html

struct SREGS {
  unsigned short es;
  unsigned short ds;
  unsigned short fs;
  unsigned short gs;
  unsigned short cs;
  unsigned short ss;
};

// from: http://www.delorie.com/djgpp/doc/libc/libc_485.html
int int386x(int ivec, union REGS *in, union REGS *out,
            struct SREGS *seg);

// from: http://www.delorie.com/djgpp/doc/libc/libc_484.html
//int int386(int ivec, union REGS *in, union REGS *out);
#define int386(ivec, in, out) int386x(ivec, in, out, 0)

// renamed: MinGW <intrin.h> declares its own inp/outp
#define inp(port) dos_inp(port)
#define outp(port, data) dos_outp(port, data)
unsigned char dos_inp(unsigned short _port);

// from: http://www.delorie.com/djgpp/doc/libc/libc_604.html
void dos_outp(unsigned short _port, unsigned char  _data);

