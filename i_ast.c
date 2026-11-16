#include <mint/osbind.h>

#include "keendef.h"


//========
//
// StartupKbd
//
//========

void StartupKbd(void)
{
	// TODO
}


//========
//
// ShutdownKbd
//
//========

static void ShutdownKbd(void)
{
}


int GetNBKscan(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return 0;
}


void ClearNBKscan(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
}


//========
//
// NoBiosKey
//
//========

int NoBiosKey1(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return 0;
}


int NoBiosKey0(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return 0;
}


char NoBiosKey0Lo(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return 0;
}


long getTimecount(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return 0;
}


unsigned int getTimecountAsUint16_t(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return 0;
}


void setTimecount(long tc)
{
	UNUSED(tc);
	// TODO
}


//========
//
// StartupSound
//
// Sets up the new INT 8 ISR and various internal pointers.
// Assumes that the calling program has pointer SoundData to something
// meaningful...
//
//========

void StartupSound(void)
{
	// TODO
}


//========
//
// ShutdownSound
//
//========

static void ShutdownSound(void)
{
}


//===========
//
// PlaySound (soundnum)
//
// If the sound's priority is >= the current priority, SoundPtr, SndPriority,
// and the timer speed are changed
//
// Hacked for sound blaster support!
//
//===========

void PlaySound(int sound)
{
	UNUSED(sound);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
}


//===========
//
// PauseSound
//
//===========

void PauseSound(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
}


//===========
//
// ContinueSound
//
//===========

void ContinueSound(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
}


//========
//
// WaitendSound
// Just waits around until the current sound stops playing
//
//========

void WaitEndSound(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
}


//========
//
// WaitVBL (int number)
// waits for no sync, then sync
//
//========

void WaitVBL(int num)
{
	while (num--)
		Vsync();
}


/*
============================
=
= ControlMouse
=
============================
*/

ControlStruct ControlMouse(void)
{
	ControlStruct action;
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return action;
}


/*
===============================
=
= ReadJoystick
= Just return the resistance count of the joystick
=
===============================
*/

void ReadJoystick(int16_t joynum, int16_t *xcount, int16_t *ycount)
{
	UNUSED(joynum);
	UNUSED(ycount);

	*xcount = 500;
}


/*
===============================
=
= GetJoystickButtons
= Get all four button status
=
===============================
*/

int GetJoystickButtons(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return 0;
}


//==========================================================================


/*
===========================================
=
= Allocate a block aligned on a paragraph
=
===========================================
*/

static unsigned int _dos_allocmem(unsigned int __size, segment_t *__seg)
{
	uint8_t *ptr = malloc(__size * 16 + 15);

	// align ptr
	ptr = (uint8_t *)((((uint32_t)ptr) + 15) & ~15);

	*__seg = MY_FP_SEG(ptr);

	return 0;
}


void Z_FreePtr(void far *ptr)
{
	Z_FreeSeg(MY_FP_SEG(ptr));
}


void Z_FreeSeg(segment_t seg)
{
	// TODO fix memory leak
	UNUSED(seg);
}


void huge *Z_MallocPtr(uint32_t size)
{
	segment_t seg = Z_MallocSeg(size);
	return MY_FP(seg, 0);
}


segment_t Z_MallocSeg(uint32_t size)
{
	segment_t seg;

/* allocate a block with extra space */
	int r = _dos_allocmem((size + 15) / 16, &seg);
	if (r != 0)
	//
	// not enough memory!
	//
	{
		Quit ("Out of memory!  Try unloading your TSRs!");
	}

	return seg;
}


void huge *increaseHugePointer(void huge *ptr)
{
	uint8_t *p = ptr;
	return p + 1;
}


void huge *addHugePointer(void huge *ptr, int32_t size)
{
	UNUSED(ptr);
	UNUSED(size);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return NULL;
}


void far *normalizeFarPointer(void far *ptr)
{
	UNUSED(ptr);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return NULL;
}


unsigned long GetSystemTime(void)
{
	// TODO
	return 0;
}


/*
=====================
=
= ErrorHandler
=
=====================
*/

int ErrorHandler(void)
{
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return 0;
}


/*
=====================
=
= Quit
=
=====================
*/

void ShutdownGraphics(void);

void Quit(char *error, ...)
{
	ShutdownGraphics();

	if (!*error)
	{
		SaveCtrls();
	}
	else
	{
		va_list argptr;
		va_start(argptr, error);
		vprintf(error, argptr);
		va_end(argptr);
	}

	if (KBDstarted)
	{
		ShutdownKbd();
	}
	if (SNDstarted)
	{
		ShutdownSound();
	}

	exit(0);
}
