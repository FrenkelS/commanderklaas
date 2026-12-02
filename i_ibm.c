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
// IBM PC
//
////////////////////////////////////////////////////////////////////

#include <conio.h>
#include <dos.h>

#include "keendef.h"


static volatile int NBKscan;


#if defined __DJGPP__ 
static _go32_dpmi_seginfo oldint9, newint9;
#else
static void interrupt far (*oldint9)(void);
#endif


static uint8_t far *SoundData;
static int16_t far * volatile sndPtr; // Pointer to frequency of current sound
static volatile uint8_t sndPriority; // current sound's priority

static int16_t far *pausesndPtr;
static uint8_t pausepriority;
static int pauseintcount;

#if defined __DJGPP__ 
static _go32_dpmi_seginfo oldint8, newint8;
#else
static void interrupt far (*oldint8)(void);
#endif

static volatile long timecount; // fast timer tics since startup
static volatile int intcount; // counter for extraints, call OldInt8 at 0


//========
//
// Int9ISR
// only called by interrupt $9!
//
//=========

static void interrupt far Int9Isr(void)
{
	uint8_t k = inp(0x60); // get the key pressed
	uint8_t temp;

	if (k & 0x80)
	{
		// key released
		k &= 0x7f;
		keydown[(size_t)k] = false;
	}
	else
	{
		// key down
		NBKscan = k | 0x80; // high bit set after press, cleared after NoBiosKey gets it
		keydown[(size_t)k] = true;
	}

	// Tell the XT keyboard controller to clear the key
	outp(0x61, (temp = inp(0x61)) | 0x80);
	outp(0x61, temp);

	outp(0x20, 0x20); // we got the interrupt here
}


//========
//
// StartupKbd
//
//========

void StartupKbd(void)
{
	replaceInterrupt(oldint9, newint9, 9, Int9Isr);
}


//========
//
// ShutdownKbd
//
//========

static void ShutdownKbd(void)
{
	uint16_t far *flags = MY_FP(0x40, 0x17 + __djgpp_conventional_base);

	restoreInterrupt(9, oldint9, newint9);

	*flags &= 0xfcf0; // clear ctrl/alt/shift flags
}


int GetNBKscan(void)
{
	return NBKscan;
}


void ClearNBKscan(void)
{
	NBKscan = 0;
}


//========
//
// NoBiosKey
//
//========

// 0 is just a modifier key
static const char scanascii[128] =
{
	0,27,49,50,51,52,53,54,55,56,57,48,45,61,8,9,113, // 'q'
	119,101,114,116,121,117,105,111,112,91,93,13,0,97,115, // 's'
	100,102,103,104,106,107,108,59,39,96,0,92,122,120,99, // 'c'
	118,98,110,109,44,46,47,0,42,0,32,0,0,0,0,0,0,0,0,0,0,0, // f10
	0,0,1,1,1,45,1,1,1,43,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0, // shift-f10
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, // ctl-home
	0,0,0,0,0,0,0,0
};

char NoBiosKey1(void)
{
	// check key ready
	if (NBKscan & 0x80)
	{
		return scanascii[NBKscan & 0x7f];
	}
	else
	{
		return 0;
	}
}


void NoBiosKey0(void)
{
	// read key
	while (true)
	{
		if (NBKscan & 0x80)
		{
			NBKscan &= 0x7f;
			if (scanascii[NBKscan])
			{
				return;
			}
		}
	}
}


char NoBiosKey0Lo(void)
{
	// read key
	while (true)
	{
		if (NBKscan & 0x80)
		{
			NBKscan &= 0x7f;
			if (scanascii[NBKscan])
			{
				return scanascii[NBKscan];
			}
		}
	}
}


#if defined _M_I86
#define BUFFERSIZE 512

void _ffread(void huge *ptr, long size, int n, FILE *fp)
{
	char huge* dest = ptr;
	char buffer[BUFFERSIZE];

	size *= n;

	while (size >= BUFFERSIZE)
	{
		fread(buffer, BUFFERSIZE, 1, fp);
		_fmemcpy(dest, &buffer[0], BUFFERSIZE);
		dest += BUFFERSIZE;
		size -= BUFFERSIZE;
	}

	if (size > 0)
	{
		fread(buffer, size, 1, fp);
		_fmemcpy(dest, &buffer[0], size);
	}
}


void _ffwrite(void huge *ptr, long size, int n, FILE *fp)
{
	char huge* src = ptr;
	char buffer[BUFFERSIZE];

	size *= n;

	while (size >= BUFFERSIZE)
	{
		_fmemcpy(&buffer[0], src, BUFFERSIZE);
		src  += BUFFERSIZE;
		size -= BUFFERSIZE;
		fwrite(buffer, BUFFERSIZE, 1, fp);
	}

	if (size > 0)
	{
		_fmemcpy(&buffer[0], src, size);
		fwrite(buffer, size, 1, fp);
	}
}
#endif


long getTimecount(void)
{
	return timecount;
}


unsigned int getTimecountAsUint16_t(void)
{
	return getTimecount();
}


void setTimecount(long tc)
{
	_disable();

	timecount = tc;

	_enable();
}


static void interrupt far UpdateSPKR(void)
{
	timecount++;

	// play the speaker
	if (sndPtr == NULL)
	{
		outp(0x61, inp(0x61) & 0xfc); // turn speaker off
	}
	else
	{
		int16_t frequency = *sndPtr++;
		if (frequency == 0)
		{
			// a zero frequency is no sound, but don't stop
			outp(0x61, inp(0x61) & 0xfc); // turn speaker off
		}
		else if (frequency == -1)
		{
			// a -1 frequency is end of sound
			sndPtr      = NULL;
			sndPriority = 0;

			outp(0x61, inp(0x61) & 0xfd); // turn speaker off
		}
		else
		{
			// play frequency
			if (ctrls.soundmode == off)
			{
				outp(0x61, inp(0x61) & 0xfc); // turn speaker off
			}
			else
			{
				outp(0x43, 0xb6); // write to channel 2 (speaker) timer
				outp(0x42, (frequency >> 0) & 0xff);
				outp(0x42, (frequency >> 8) & 0xff);

				outp(0x61, inp(0x61) | 3); // turn speaker on to timer
			}
		}
	}

	// see if it is time for a BIOS int 8...
	intcount--;
	if (intcount == 0)
	{
		intcount = 8; // reset interrupt counter
		_chain_intr(oldint8); // call the old BIOS timer routine
	}
	else
	{
		outp(0x20, 0x20); // we got the interrupt here
	}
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
#ifdef SOUNDSLINKED
	{
		extern char far _sounds[];
		SoundData = _sounds;
	}
#else
	strcpy(str, "SOUNDS.");
	strcat(str, _extension);
	SoundData = bloadin(str);
#endif

	sndPtr      = NULL;
	sndPriority = 0;

	outp(0x61, inp(0x61) & 0xfd); // turn speaker off

	replaceInterrupt(oldint8, newint8, 8, UpdateSPKR);

	intcount = 8;

	_disable();

	outp(0x43, 0x36); // tell the timer chip we are going to change the speed of timer 0
	outp(0x40, 0x00);
	outp(0x40, 0x20);

	_enable();
}


//========
//
// ShutdownSound
//
//========

static void ShutdownSound(void)
{
	_disable();

	outp(0x43, 0x36); // tell the timer chip we are going to change the speed of timer 0
	outp(0x40, 0x00); // system expects 0000 for rate
	outp(0x40, 0x00);

	_enable();

	restoreInterrupt(8, oldint8, newint8);

	outp(0x61, inp(0x61) & 0xfd); // turn speaker off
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
	spksndtype far *sndData = (spksndtype far*)SoundData;

	uint8_t prio = sndData[sound].priority;
	if (prio >= sndPriority)
	{
		uint8_t far *ptr = &SoundData[sndData[sound].start];
		sndPriority = prio;

		_disable();

		sndPtr = (int16_t far*)ptr;

		_enable();
	}
}


//===========
//
// PauseSound
//
//===========

void PauseSound(void)
{
	// save off the current values
	pausesndPtr   = (int16_t far*)sndPtr;
	pausepriority = sndPriority;
	pauseintcount = intcount;

	_disable();

	sndPtr      = NULL;
	sndPriority = 0;

	outp(0x61, inp(0x61) & 0xfd); // turn speaker off

	_enable();
}


//===========
//
// ContinueSound
//
//===========

void ContinueSound(void)
{
	// restore the old values
	_disable();

	sndPtr      = pausesndPtr;
	sndPriority = pausepriority;
	intcount    = pauseintcount;

	_enable();
}


//========
//
// WaitendSound
// Just waits around until the current sound stops playing
//
//========

void WaitEndSound(void)
{
	while (sndPtr != NULL)
	{
		// wait until the timer interrupt sets sndPtr to NULL
	}
}


//========
//
// WaitVBL (int number)
// waits for no sync, then sync
//
//========

#define STATUS_REGISTER_1    0x3da

void WaitVBL(int num)
{
	while (num--)
	{
		while (  inp(STATUS_REGISTER_1) & 0x08);
		while (!(inp(STATUS_REGISTER_1) & 0x08));
	}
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
 int newx,newy,		/* mickeys the mouse has moved */
     xmove = 0,
     ymove = 0;
 ControlStruct action;
 union REGS regs;

 regs.h.ah = 0;
 regs.h.al = 3;
 int86(0x33, &regs, &regs);		/* mouse status */
#if defined __TURBOC__
 newx = regs.x.cx;
 newy = regs.x.dx;
 action.button1 =  regs.x.bx & 1;
 action.button2 = (regs.x.bx & 2) >> 1;
#else
 newx = regs.w.cx;
 newy = regs.w.dx;
 action.button1 =  regs.w.bx & 1;
 action.button2 = (regs.w.bx & 2) >> 1;
#endif

 if ((newx - 320) / 2 > ctrls.MouseSensitivity)
 {
   xmove = 1;
   newx = newx - ctrls.MouseSensitivity * 2;
 }
 else if ((newx - 320) / 2 < -ctrls.MouseSensitivity)
 {
   xmove = -1;
   newx = newx + ctrls.MouseSensitivity * 2;
 }
 if ((newy - 100) > ctrls.MouseSensitivity)
 {
   ymove = 1;
   newy = newy - ctrls.MouseSensitivity;
 }
 else if ((newy - 100) < -ctrls.MouseSensitivity)
 {
   ymove = -1;
   newy = newy + ctrls.MouseSensitivity;
 }

  regs.h.ah = 0;
  regs.h.al = 4;
#if defined __TURBOC__
  regs.x.cx = newx;
  regs.x.dx = newy;
#else
  regs.w.cx = newx;
  regs.w.dx = newy;
#endif
  int86(0x33, &regs, &regs);		/* set mouse status */

 switch (ymove*3+xmove)
 {
   case -4: action.dir = northwest; break;
   case -3: action.dir = north; break;
   case -2: action.dir = northeast; break;
   case -1: action.dir = west; break;
   case  0: action.dir = nodir; break;
   case  1: action.dir = east; break;
   case  2: action.dir = southwest; break;
   case  3: action.dir = south; break;
   case  4: action.dir = southeast; break;
 }

 return (action);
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
 int portval,a1,a2,xbit,ybit;

 if (joynum==1)
 {
  xbit=1;
  ybit=2;
 }
 else
 {
  xbit=4;
  ybit=8;
 }

 *xcount = 0;
 *ycount = 0;

 outp(0x201,inp(0x201));	/* start the signal pulse */

 _disable();

 do
 {
   portval = inp(0x201);
   a1 = (portval & xbit) != 0;
   a2 = (portval & ybit) != 0;
   *xcount+=a1;
   *ycount+=a2;
 } while ((a1+a2!=0) && (*xcount<500) && (*ycount<500));

 _enable();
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
	return inp(0x201);
}


//==========================================================================


/*
===========================================
=
= Allocate a block aligned on a paragraph
=
===========================================
*/

segment_t Z_MallocSeg(uint32_t size)
{
#if defined _M_I386
	uint8_t *ptr = malloc(size + 16);

	int x;

	if (!ptr)
	{
		Quit("Out of memory!  Try unloading your TSRs!");
	}

	x = 0xf - ((uint32_t)ptr & 0xf);
	ptr += x;
	*ptr = x;
	ptr++;

	return MY_FP_SEG(ptr);
#else
	segment_t seg;

/* allocate a block with extra space */
	int r = _dos_allocmem((size + 15) / 16, &seg);
	if (r != 0)
	//
	// not enough memory!
	//
	{
#if VERSION <= VER_100
		Quit ("Out of memory!");
#else
		Quit ("Out of memory!  Try unloading your TSRs!");
#endif
	}

	return seg;
#endif
}


void huge *Z_MallocPtr(uint32_t size)
{
	segment_t seg = Z_MallocSeg(size);
	return MY_FP(seg, 0);
}


void Z_FreePtr(void far *ptr)
{
#if defined _M_I386
	uint8_t *p = ptr;
	int x;

	p--;

	x = *p;
	p -= x;

	free(p);
#else
	_dos_freemem(MY_FP_SEG(ptr));
#endif
}


void huge *increaseHugePointer(void huge *ptr)
{
#if defined _M_I386
	uint8_t *p = ptr;
	return p + 1;
#else
	uint32_t linearAddress = ((uint32_t)MY_FP_SEG(ptr) << 4) + MY_FP_OFF(ptr);
	linearAddress++;
	return MY_FP(linearAddress >> 4, linearAddress & 15);
#endif
}


void huge *addHugePointer(void huge *ptr, int32_t size)
{
#if defined _M_I386
	uint8_t *p = ptr;
	return p + size;
#else
	uint32_t linearAddress = ((uint32_t)MY_FP_SEG(ptr) << 4) + MY_FP_OFF(ptr);
	linearAddress += size;
	return MY_FP(linearAddress >> 4, linearAddress & 15);
#endif
}


void far *normalizeFarPointer(void far *ptr)
{
#if defined _M_I386
	return ptr;
#else
	uint32_t linearAddress = ((uint32_t)MY_FP_SEG(ptr) << 4) + MY_FP_OFF(ptr);
	return MY_FP(linearAddress >> 4, linearAddress & 15);
#endif
}


unsigned long GetSystemTime(void)
{
	union REGS regs;
	uint32_t hour;
	uint32_t minute;
	uint32_t second;
	uint32_t centisecond;

	regs.h.ah = 0x2c;
	int86(0x21, &regs, &regs);

	hour        = regs.h.ch;
	minute      = regs.h.cl;
	second      = regs.h.dh;
	centisecond = regs.h.dl;

	return (hour << 24) | (minute << 16) | (second << 8) | centisecond;
}


/*
=====================
=
= ErrorHandler
=
=====================
*/

#if VERSION >= VER_100
int ErrorHandler(void)
{
	enum {IGNORE=0, RETRY, ABORT};

	char scan = 0;
	int16_t videomode;
	int32_t orgx, orgy;
	uint8_t palette[17] = {0, 1, 2, 3, 4, 5, 6, 7, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 3};
	union REGS regs;

	orgx = originx;
	orgy = originy;
	TILE_ALIGN(originx);
	TILE_ALIGN(originy);

	// get video mode:
	regs.h.ah = 0x0F;
	int86(0x10, &regs, &regs);
	videomode = regs.h.al;

	if (videomode == 0xD)	// 320x200 (16 colors) graphics mode
	{
		RF_Refresh();
		DrawWindow(4, 0, 43, 5);
		Print("DISK ERROR!  I am having some problems\n");
		Print("accessing the disk drive. Put the disk\n");
		Print("back in (if it's out) and press a key\n");
		Print("to retry, or ESC to abort:");

		// apply palette (in case screen was faded out):
		SetPalette(&palette[0]);

		scan = GetChar();

		originx = orgx;
		originy = orgy;
		RF_Refresh();
	}
	else	// assuming we're in text mode
	{
#if VERSION <= VER_100
		printf("DISK ERROR!  I am having some problems\n");
		printf("accessing the disk drive. Please reset\n");
		printf("your computer, because things might not\n");
		printf("work correctly now.");
		
		replaceInterrupt(0x24, olderror, newerror);
		// BUG: interrupt handlers for timer (sound) and keyboard haven't been
		// restored when this code aborts, leaving the system in a bad state.
#else
		printf("DISK ERROR!  I am having some problems\n");
		printf("accessing the disk drive.\n");

		// shut down subsystems for a clean abort:
		if (KBDstarted)
		{
			ShutdownKbd();
		}
		if (SNDstarted)
		{
			ShutdownSound();
		}
#endif

		hardresume(ABORT);
	}

	if (scan != CHAR_ESCAPE)	// didn't hit Escape?
	{
		hardresume(RETRY);
	}
	else
	{
		// change to text mode (and clear screen):
		regs.h.ah = 0;
		regs.h.al = 3;
		int86(0x10, &regs, &regs);

#if VERSION <= VER_100
		printf("Please reset your computer. Programs will not load correctly now.\n");
		
		replaceInterrupt(0x24, olderror, newerror);
		// BUG: interrupt handlers for timer (sound) and keyboard haven't been
		// restored when this code aborts, leaving the system in a bad state.
#else
		printf("Aborting.\n");

		// shut down subsystems for a clean abort:
		if (KBDstarted)
		{
			ShutdownKbd();
		}
		if (SNDstarted)
		{
			ShutdownSound();
		}
#endif

		hardresume(ABORT);
	}
	return RETRY;
}
#endif


/*
=====================
=
= Quit
=
=====================
*/

void Quit(char *error, ...)
{
	union REGS regs;

	// change to text mode (and clear the screen):
	regs.h.ah = 0;
	regs.h.al = 3;
	int86(0x10, &regs, &regs);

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

#if VERSION >= VER_134
	if (!*error)
	{
		clrscr();
		_fmemcpy(MY_FP(0xB800, 0 + __djgpp_conventional_base), endscreen, 4000);

		regs.h.ah = 2;
		regs.h.bh = 0;
		regs.h.dl = 1;
		regs.h.dh = 20;
		int86(0x10, &regs, &regs);

		exit(0);
	}
	// BUG: version 1.34 doesn't actually exit to DOS here when an error message
	// was passed to the Quit function. That's NOT how this was supposed to work.
#else
#if VERSION < VER_100
	if (!levelnum)
#elif VERSION <= VER_120
	if (!*error && !levelnum)
#else
	if (!*error)
#endif
	{
		_fmemcpy(MY_FP(0xB800, 0 + __djgpp_conventional_base), endscreen, 4000);
	}

	regs.h.ah = 2;
	regs.h.bh = 0;
	regs.h.dl = 1;
	regs.h.dh = 23;
	int86(0x10, &regs, &regs);

	exit(0);
#endif
}
