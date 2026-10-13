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
#endif
