#if defined __IA16_SYS_MSDOS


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


long filelength(int __handle)
{
	UNUSED(__handle);
	Quit("Implement me: filelength");
	return 0;
}


void movedata(unsigned int __srcseg, unsigned int __srcoff, unsigned int __dstseg, unsigned int __dstoff, size_t __n)
{
	UNUSED(__srcseg);
	UNUSED(__srcoff);
	UNUSED(__dstseg);
	UNUSED(__dstoff);
	UNUSED(__n);
	Quit("Implement me: movedata");
}
#endif
