#include <mint/osbind.h>

#include "keendef.h"


#define ACIA_RX_OVERRUN (1<<5)
#define ACIA_RX_DATA    (1<<0)
static volatile uint8_t *pAciaCtrl = (void*)0xfffc00;
static volatile uint8_t *pAciaData = (void*)0xfffc02;
static volatile uint8_t *pMfpIsrb  = (void*)0xfffa11;

static volatile int NBKscan;

static void *oldkeyboardisr;


__attribute__((interrupt)) static void I_KeyboardISR(void)
{
	uint8_t aciaCtrl = *pAciaCtrl;
	if (aciaCtrl & ACIA_RX_OVERRUN)
	{
		// Handle RX overrun
		*pAciaData;
	}
	else
	{
		while (aciaCtrl & ACIA_RX_DATA)
		{
			uint8_t k = *pAciaData;
			aciaCtrl = *pAciaCtrl;
			if (k >= 0xf6)
			{
				char packetSize;
				switch (k)
				{
					case 0xf6: packetSize = (Kbdvbase())->kbstate; break;
					case 0xf7: packetSize = 4; break;
					case 0xf8:
					case 0xf9:
					case 0xfa:
					case 0xfb: packetSize = 2; break;
					case 0xfc: packetSize = 6; break;
					case 0xfd: packetSize = 2; break;
					case 0xfe:
					case 0xff: packetSize = 1; break;
				}
				while (packetSize--)
				{
					*pAciaData;
					aciaCtrl = *pAciaCtrl;
				}
			}
			else
			{
				if (k & 0x80)
				{
					// key released
					keydown[k & 0x7f] = false;
				}
				else
				{
					// key down
					NBKscan = k | 0x80; // high bit set after press, cleared after NoBiosKey gets it
					keydown[k] = true;
				}
			}
		}
	}

	// Clear interrupt
	*pMfpIsrb &= ~(1<<6);
}


//========
//
// StartupKbd
//
//========

void StartupKbd(void)
{
	Super(0L);
	oldkeyboardisr = *(void**)0x118;
	*(void**)0x118 = I_KeyboardISR;
}


//========
//
// ShutdownKbd
//
//========

static void ShutdownKbd(void)
{
	*(void**)0x118 = oldkeyboardisr;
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


long getTimecount(void)
{
	static long timecount;
	// TODO
	return timecount++;
}


unsigned int getTimecountAsUint16_t(void)
{
	return getTimecount();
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

void *Z_MallocPtr(uint32_t size)
{
	void *ptr = malloc(size);
	if (!ptr)
	{
		Quit("Out of memory!");
	}
	return ptr;
}


void Z_FreePtr(void *ptr)
{
	free(ptr);
}


void *increaseHugePointer(void *ptr)
{
	uint8_t *p = ptr;
	return p + 1;
}


void *addHugePointer(void *ptr, int32_t size)
{
	UNUSED(ptr);
	UNUSED(size);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
	return NULL;
}


void *normalizeFarPointer(void *ptr)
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
		printf("\n");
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
