#if defined __IA16_SYS_MSDOS


#include "idlib.h"


void harderr(int (*handler)())
{
	Quit("Implement me: harderr");
}


void hardresume(int __axret)
{
	Quit("Implement me: hardresume");
}


long filelength(int __handle)
{
	Quit("Implement me: filelength");
	return 0;
}


void movedata(unsigned int __srcseg, unsigned int __srcoff, unsigned int __dstseg, unsigned int __dstoff, size_t __n)
{
	Quit("Implement me: movedata");
}
#endif
