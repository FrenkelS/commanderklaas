#include "keendef.h"


//========
//
// StartupKbd
//
//========

void StartupKbd(void)
{
}


int GetNBKscan(void)
{
	return 0;
}


void ClearNBKscan(void)
{
}


//========
//
// NoBiosKey
//
//========

int NoBiosKey1(void)
{
	return 0;
}


int NoBiosKey0(void)
{
	return 0;
}


char NoBiosKey0Lo(void)
{
	return 0;
}


long getTimecount(void)
{
	return 0;
}


unsigned int getTimecountAsUint16_t(void)
{
	return 0;
}


void setTimecount(long tc)
{
	UNUSED(tc);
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
}


//===========
//
// PauseSound
//
//===========

void PauseSound(void)
{
}


//===========
//
// ContinueSound
//
//===========

void ContinueSound(void)
{
}


//========
//
// WaitendSound
// Just waits around until the current sound stops playing
//
//========

void WaitEndSound(void)
{
}


//========
//
// WaitVBL (int number)
// waits for no sync, then sync
//
//========

void WaitVBL(int num)
{
	UNUSED(num);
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
	UNUSED(xcount);
	UNUSED(ycount);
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

void Z_FreePtr(void far *ptr)
{
	UNUSED(ptr);
}


void Z_FreeSeg(segment_t seg)
{
	UNUSED(seg);
}


void huge *Z_MallocPtr(uint32_t size)
{
	UNUSED(size);
	return NULL;
}


segment_t Z_MallocSeg(uint32_t size)
{
	UNUSED(size);
	return 0;
}


void huge *increaseHugePointer(void huge *ptr)
{
	UNUSED(ptr);
	return NULL;
}


void huge *addHugePointer(void huge *ptr, int32_t size)
{
	UNUSED(ptr);
	UNUSED(size);
	return NULL;
}


void far *normalizeFarPointer(void far *ptr)
{
	UNUSED(ptr);
	return NULL;
}


unsigned long GetSystemTime(void)
{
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
	return 0;
}


/*
=====================
=
= Quit
=
=====================
*/

void Quit(char *error, ...)
{
	UNUSED(error);
}
