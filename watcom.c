#if defined __WATCOMC__


#include "idlib.h"


void outport(int __portid, int __value)
{
	UNUSED(__portid);
	UNUSED(__value);

	Quit("Implement me: outport");
}


void outportb(int __portid, unsigned char __value)
{
	UNUSED(__portid);
	UNUSED(__value);

	Quit("Implement me: outportb");
}


void gotoxy(int __x, int __y)
{
	UNUSED(__x);
	UNUSED(__y);

	Quit("Implement me: gotoxy");
}


unsigned char inportb(int __portid)
{
	UNUSED(__portid);

	Quit("Implement me: inportb");

	return 0;
}


void far *farmalloc(unsigned long __nbytes)
{
	UNUSED(__nbytes);

	Quit("Implement me: farmalloc");

	return NULL;
}


void farfree(void far *__block)
{
	UNUSED(__block);

	Quit("Implement me: farfree");
}


void pokeb(unsigned ___segment, unsigned __offset, char __value)
{
	UNUSED(___segment);
	UNUSED(__offset);
	UNUSED(__value);

	Quit("Implement me: pokeb");
}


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
#endif
