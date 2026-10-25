/*
=====================
=
= Borland Turbo C++ and Borland C++
=
=====================
*/
#if defined __TURBOC__
typedef unsigned char  uint8_t;
typedef   signed char   int8_t;
typedef unsigned short uint16_t;
typedef   signed short  int16_t;
typedef unsigned long  uint32_t;
typedef   signed long   int32_t;

#if __TURBOC__ < 0x0297
#define PACKEDATTR_PRE
#define PACKEDATTR_POST

#define _disable disable
#define _enable  enable

#define _chain_intr(func) func()

#define _dos_getvect getvect
#define _dos_setvect setvect

#define outpw outport

#define _dos_freemem freemem
int _dos_allocmem(unsigned int size, unsigned int* seg);

void _fmemcpy(void far *__dest, const void far *__src, size_t __n);
#endif
#endif


/*
=====================
=
= Watcom
=
=====================
*/
#if defined __WATCOMC__
#include <stdint.h>

#define PACKEDATTR_PRE	_Packed
#define PACKEDATTR_POST

void harderr(int (*handler)());
void hardresume(int __axret);

#if defined _M_I386
#define int86  int386
#define int86x int386x
#endif

#endif


/*
=====================
=
= GCC
=
=====================
*/
#if defined __GNUC__
#include <stdint.h>

#define PACKEDATTR_PRE
#define PACKEDATTR_POST __attribute__((packed))

void harderr(int (*handler)());
void hardresume(int __axret);
#endif


/*
=====================
=
= gcc-ia16
=
=====================
*/
#if defined __IA16_SYS_MSDOS
#define _chain_intr(func) func()

#define far  __far
#define huge __far

#define interrupt __interrupt

#define O_BINARY 0
#endif


/*
=====================
=
= DJGPP
=
=====================
*/
#if defined __DJGPP__
#define interrupt
#endif


/*
=====================
=
= 16-bit / 32-bit
=
=====================
*/
#if defined _M_I86 || defined __TURBOC__
// The MK_FP macro breaks when seg is a long int or a far pointer, here's a workaround:
#define MY_FP(seg, ofs) MK_FP((unsigned int)(seg), (ofs))

#define MY_FP_SEG FP_SEG
#if defined __IA16_SYS_MSDOS
#define MY_FP_OFF(p) ((uint16_t)((uint32_t)(p)))
#else
#define MY_FP_OFF FP_OFF
#endif

#else
#define MY_FP(seg, ofs) (void*)(((seg)<<4)+(ofs))

#define MY_FP_SEG(p) (((uint32_t)(p))>>4)
#define MY_FP_OFF(p) (((uint32_t)(p))&15)

#define far
#define huge

#define _fmemcpy memcpy
#endif
