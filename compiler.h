/* Commander Klaas
 * Copyright (C) 2026 Frenkel Smeijers
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

/*
=====================
=
= Borland Turbo C++ and Borland C++
=
=====================
*/
#if defined __TURBOC__
#include <io.h>

#define _M_I86 1

#define LITTLE_ENDIAN 1234
#define BYTE_ORDER LITTLE_ENDIAN

typedef unsigned char  uint8_t;
typedef   signed char   int8_t;
typedef unsigned short uint16_t;
typedef   signed short  int16_t;
typedef unsigned long  uint32_t;
typedef   signed long   int32_t;

typedef long off_t;

#define PACKEDATTR_PRE
#define PACKEDATTR_POST

#define _Noreturn


#if __TURBOC__ < 0x0297
#define outpw outport

void _fmemcpy(void far *__dest, const void far *__src, size_t __n);
#endif


#if __TURBOC__ <= 0x0297
#define _disable disable
#define _enable  enable

#define _chain_intr(func) func()

#define _dos_getvect getvect
#define _dos_setvect setvect

#define _dos_freemem freemem
int _dos_allocmem(unsigned int size, segment_t* seg);
#endif


#else
// No Borland
#include <stdint.h>
#include <unistd.h>
#endif


/*
=====================
=
= Watcom
=
=====================
*/
#if defined __WATCOMC__
#include <endian.h>

#define bioskey _bios_keybrd

#define PACKEDATTR_PRE	_Packed
#define PACKEDATTR_POST

#define _Noreturn __declspec(aborts)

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
#define PACKEDATTR_PRE
#define PACKEDATTR_POST __attribute__((packed))

void harderr(int (*handler)());
void hardresume(int __axret);
#endif


/*
=====================
=
= Atari ST
=
=====================
*/
#if defined __atarist__
#include <endian.h>
#include <support.h>

char *itoa(int  value, char *buffer, int radix);
char *ltoa(long value, char *buffer, int radix);

#define O_BINARY 0
#endif


/*
=====================
=
= gcc-ia16
=
=====================
*/
#if defined __IA16_SYS_MSDOS
#include <machine/endian.h>

#define bioskey _bios_keybrd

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
#include <dpmi.h>
#include <go32.h>
#include <machine/endian.h>
#include <sys/nearptr.h>

#define _M_I386 1

//DJGPP doesn't inline inp, outp and outpw,
//but it does inline inportb, outportb and outportw
#define inp(port)			inportb(port)
#define outp(port,data)		outportb(port,data)
#define outpw(port,data)	outportw(port,data)

#define ltoa itoa

#define interrupt

#define replaceInterrupt(OldInt,NewInt,vector,handler)				\
_go32_dpmi_get_protected_mode_interrupt_vector(vector, &OldInt);	\
																	\
NewInt.pm_selector = _go32_my_cs(); 								\
NewInt.pm_offset = (int32_t)handler;								\
_go32_dpmi_allocate_iret_wrapper(&NewInt);							\
_go32_dpmi_set_protected_mode_interrupt_vector(vector, &NewInt)

#define restoreInterrupt(vector,OldInt,NewInt)						\
_go32_dpmi_set_protected_mode_interrupt_vector(vector, &OldInt);	\
_go32_dpmi_free_iret_wrapper(&NewInt);

#define _chain_intr(OldInt)		\
asm								\
(								\
	"cli \n"					\
	"pushfl \n"					\
	"lcall *%0"					\
	:							\
	: "m" (OldInt.pm_offset)	\
)
#else
// No DJGPP
#define replaceInterrupt(OldInt,NewInt,vector,handler)	\
OldInt = _dos_getvect(vector);							\
_dos_setvect(vector, handler)

#define restoreInterrupt(vector,OldInt,NewInt)	_dos_setvect(vector,OldInt)

#define __djgpp_nearptr_enable()
#define __djgpp_conventional_base 0
#endif


/*
=====================
=
= 16-bit / 32-bit
=
=====================
*/
#if defined _M_I86
// The MK_FP macro breaks when seg is a long int or a far pointer, here's a workaround:
#define MY_FP(seg, ofs) MK_FP((unsigned int)(seg), (ofs))

#define MY_FP_SEG FP_SEG
#if defined __IA16_SYS_MSDOS
#define MY_FP_OFF(p) ((uint16_t)((uint32_t)(p)))
#else
#define MY_FP_OFF FP_OFF
#endif

void _ffread( void huge *ptr, long size, int n, FILE *fp);
void _ffwrite(void huge *ptr, long size, int n, FILE *fp);
#else

#if defined __DJGPP__ || defined __WATCOMC__
#define MY_FP(seg, ofs) (void*)(((seg)<<4)+(ofs))

#define MY_FP_SEG(p) (((uint32_t)(p))>>4)
#define MY_FP_OFF(p) (((uint32_t)(p))&15)
#endif

#define far
#define huge

#define _fmemcpy memcpy
#define _ffread  fread
#define _ffwrite fwrite
#endif


/*
=====================
=
= Endianness
=
=====================
*/
#if BYTE_ORDER == LITTLE_ENDIAN
#define SHORT(x)	(x)
#define LONG(x)		(x)
#endif

#if BYTE_ORDER == BIG_ENDIAN
#define SHORT	__builtin_bswap16
#define LONG	__builtin_bswap32
#endif
