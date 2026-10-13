#if defined __WATCOMC__


#include "idlib.h"


void harderr(int (*handler)())
{
	UNUSED(handler);

	Quit("Implement me: harderr");
}


void hardresume(int __axret)
{
	UNUSED(__axret);

	Quit("Implement me: hardresume");
}


void pokeb(unsigned ___segment, unsigned __offset, char __value)
{
	UNUSED(___segment);
	UNUSED(__offset);
	UNUSED(__value);

	Quit("Implement me: pokeb");
}


void farfree(void far *__block)
{
	_dos_freemem(FP_SEG(__block));
}


void far *farmalloc(unsigned long __nbytes)
{
	unsigned int seg;

	int r = _dos_allocmem((__nbytes + 15) / 16, &seg);
	if (r == 0)
		return MY_FP(seg, 0);
	else
		return NULL;
}
#endif
