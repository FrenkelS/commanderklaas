/* Commander Klaas
 * Copyright (C) 2026 Frenkel Smeijers
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

////////////////////////////////////////////////////////////////////
//
// Dummy
//
////////////////////////////////////////////////////////////////////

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

char NoBiosKey1(void)
{
	return 0;
}


void NoBiosKey0(void)
{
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


void huge *Z_MallocPtr(uint32_t size)
{
	UNUSED(size);
	return NULL;
}


void huge *increaseHugePointer(void huge *ptr)
{
	UNUSED(ptr);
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
