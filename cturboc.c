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

#if defined __TURBOC__


#include <dos.h>

#include "idlib.h"


#if __TURBOC__ < 0x0297
void _fmemcpy(void far *dst, const void far *src, size_t size)
{
	movedata(MY_FP_SEG(src), MY_FP_OFF(src), MY_FP_SEG(dst), MY_FP_OFF(dst), size);
}
#endif


#if __TURBOC__ <= 0x0297
int _dos_allocmem(unsigned int size, segment_t* seg)
{
	int r = allocmem(size, seg);
	if (r == -1)
		return 0;
	else
		return r;
}
#endif

#endif
