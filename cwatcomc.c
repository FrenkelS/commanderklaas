#if defined __WATCOMC__


#include <dos.h>

#include "idlib.h"


void harderr(int (*handler)())
{
	_harderr((void far*)handler);
}


void hardresume(int __axret)
{
	_hardresume(__axret);
}
#endif
