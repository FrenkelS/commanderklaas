#include "keendef.h"


volatile int NBKscan;
int NBKascii;
volatile char keydown[128];
boolean passtobios;

static void interrupt far (*oldint9)(void);


soundtype soundmode;
char huge *SoundData;


static void interrupt far (*oldint8)(void);
static long timecount;
static int intcount; // counter for extraints, call OldInt8 at 0


//========
//
// Int9ISR
// only called by interrupt $9!
//
//=========

static void interrupt far Int9Isr(void)
{
	unsigned char k = inp(0x60); // get the key pressed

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

	if (passtobios)
	{
		_chain_intr(oldint9);
	}
	else
	{
		outp(0x20, 0x20); // we got the interrupt here
	}
}


//========
//
// StartupKbd
//
//========

void StartupKbd(void)
{
	oldint9 = _dos_getvect(9);
	_dos_setvect(9, Int9Isr);
}


//========
//
// ShutdownKbd
//
//========

void ShutdownKbd(void)
{
	int far *flags = MY_FP(0x40, 0x17);

	_dos_setvect(9, oldint9);

	*flags &= 0xfcf0; // clear ctrl/alt/shift flags
}


//========
//
// NoBiosKey
//
//========

static const unsigned char scanascii[128] =
{
	0,27,49,50,51,52,53,54,55,56,57,48,45,61,8,9,113, // 'q'
	119,101,114,116,121,117,105,111,112,91,93,13,0,97,115, // 's'
	100,102,103,104,106,107,108,59,39,96,0,92,122,120,99, // 'c'
	118,98,110,109,44,46,47,0,42,0,32,0,0,0,0,0,0,0,0,0,0,0, // f10
	0,0,1,1,1,45,1,1,1,43,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0, // shift-f10
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, // ctl-home
	0,0,0,0,0,0,0,0
};

int NoBiosKey(int parm)
{
	if (parm)
	{
		// check key ready
		if (NBKscan & 0x80)
		{
			NBKascii = scanascii[(size_t)(NBKscan & 0x7f)];
			if (NBKascii == 0)
			{
				// just a modifier key
				return 0;
			}
			else
			{
				return ((NBKscan & 0x7f) << 8) | NBKascii;
			}
		}
		else
		{
			return 0;
		}
	}
	else
	{
		// read key
		while (true)
		{
			if (NBKscan & 0x80)
			{
				NBKscan &= 0x7f;
				if (scanascii[NBKscan])
				{
					NBKascii = scanascii[NBKscan];
					return (NBKscan << 8) | NBKascii;
				}
			}
		}
	}
}


long getTimecount(void)
{
	return timecount;
}


unsigned int getTimecountAsUint16(void)
{
	return getTimecount();
}


void setTimecount(long tc)
{
	timecount = tc;
}


static void interrupt far UpdateSPKR(void)
{
	timecount++;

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
	oldint8 = _dos_getvect(8);
	intcount = 8;
	_dos_setvect(8, UpdateSPKR);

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

void ShutdownSound(void)
{
	_disable();

	outp(0x43, 0x36); // tell the timer chip we are going to change the speed of timer 0
	outp(0x40, 0x00); // system expects 0000 for rate
	outp(0x40, 0x00);

	_enable();

	_dos_setvect(8, oldint8);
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

	// TODO Implement PlaySound
}


//===========
//
// PauseSound
//
//===========

void PauseSound(void)
{
	// TODO Implement PauseSound
}


//===========
//
// ContinueSound
//
//===========

void ContinueSound(void)
{
	// TODO Implement ContinueSound
}


//========
//
// WaitendSound
// Just waits around until the current sound stops playing
//
//========

void WaitEndSound(void)
{
	// TODO Implement WaitEndSound
}
