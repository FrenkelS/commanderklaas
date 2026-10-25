#if defined __TURBOC__


#include <dos.h>

#include "idlib.h"


#if __TURBOC__ < 0x0297
int _dos_allocmem(unsigned int size, unsigned int* seg)
{
	int r = allocmem(size, seg);
	if (r == -1)
		return 0;
	else
		return r;
}


void _fmemcpy(void far *dst, const void far *src, size_t size)
{
	movedata(FP_SEG(src), FP_OFF(src), FP_SEG(dst), FP_OFF(dst), size);
}
#endif


#endif
