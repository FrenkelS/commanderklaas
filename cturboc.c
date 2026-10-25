#if defined __TURBOC__


#include "idlib.h"


#if __TURBOC__ < 0x0297
void _fmemcpy(void far *dst, const void far *src, size_t size)
{
	movedata(FP_SEG(src), FP_OFF(src), FP_SEG(dst), FP_OFF(dst), size);
}
#endif


#endif
