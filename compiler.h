/*
=====================
=
= Borland Turbo C++ and Borland C++
=
=====================
*/
#if defined __TURBOC__ && __TURBOC__ < 0x0297
#define _disable disable
#define _enable  enable

#define _chain_intr(func) func()

#define _dos_getvect getvect
#define _dos_setvect setvect

#define outpw outport

#define _dos_freemem freemem
int _dos_allocmem(unsigned int size, unsigned int* seg);

void _fmemcpy(void far *__dest, const void far *__src, size_t __n);

typedef unsigned char  uint8_t;
typedef   signed char   int8_t;
typedef unsigned short uint16_t;
typedef   signed short  int16_t;
typedef unsigned long  uint32_t;
typedef   signed long   int32_t;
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

void harderr(int (*handler)());
void hardresume (int __axret);
#endif


/*
=====================
=
= gcc-ia16
=
=====================
*/
#if defined __IA16_SYS_MSDOS
#include <stdint.h>

void harderr(int (*handler)());
void hardresume (int __axret);

#define _chain_intr(func) func()

#define far  __far
#define huge __far

#define interrupt __interrupt

#define O_BINARY 0
#endif
