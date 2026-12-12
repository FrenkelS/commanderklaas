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
// Atari ST
//
////////////////////////////////////////////////////////////////////

#include <mint/osbind.h>

#include "keendef.h"

void ShutdownGraphics(void);

extern boolean GRPstarted;


#define ACIA_RX_OVERRUN (1<<5)
#define ACIA_RX_DATA    (1<<0)

static volatile uint8_t *pMfpIsra  = (void*)0xfffa0f;
static volatile uint8_t *pMfpIsrb  = (void*)0xfffa11;

static volatile uint8_t *pAciaCtrl = (void*)0xfffc00;
static volatile uint8_t *pAciaData = (void*)0xfffc02;

static volatile int NBKscan;

static void *oldkeyboardisr;


static volatile uint8_t *PSG_REGISTER_INDEX_ADDRESS = (void*)0xff8800;
static volatile uint8_t *PSG_REGISTER_DATA_ADDRESS  = (void*)0xff8802;

#define PSG_R0_TONE_A_PITCH_LOW_BYTE 	0
#define PSG_R1_TONE_A_PITCH_HIGH_BYTE	1
#define PSG_R7_MIXER_MODE				7
#define PSG_R8_VOLUME_CHANNEL_A			8

static uint8_t *SoundData;
static int16_t * volatile sndPtr; // Pointer to frequency of current sound
static volatile uint8_t sndPriority; // current sound's priority

static int16_t *pausesndPtr;
static uint8_t pausepriority;


static volatile long timecount;


__attribute__((interrupt)) static void I_KeyboardISR(void)
{
	static char packetSize = 0;

	uint8_t aciaCtrl = *pAciaCtrl;

	if (aciaCtrl & ACIA_RX_OVERRUN)
	{
		// Handle RX overrun
		*pAciaData;
		packetSize = 0;
	}
	else
	{
		if (aciaCtrl & ACIA_RX_DATA)
		{
			uint8_t k = *pAciaData;

			if (packetSize == 0)
			{
				if (k >= 0xf6)
				{
					switch (k)
					{
						case 0xf6: packetSize = (Kbdvbase())->kbstate; break;
						case 0xf7: packetSize = 5; break;
						case 0xf8:
						case 0xf9:
						case 0xfa:
						case 0xfb: packetSize = 2; break;
						case 0xfc: packetSize = 6; break;
						case 0xfd: packetSize = 2; break;
						case 0xfe:
						case 0xff: packetSize = 1; break;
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
			else
			{
				packetSize--;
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
	return timecount;
}


unsigned int getTimecountAsUint16_t(void)
{
	return getTimecount();
}


void setTimecount(long tc)
{
	Jdisint(13);

	timecount = tc;

	Jenabint(13);
}


inline static void write_PSG(uint8_t registerIndex, uint8_t registerValue)
{
	*PSG_REGISTER_INDEX_ADDRESS = registerIndex;
	*PSG_REGISTER_DATA_ADDRESS  = registerValue;
}


__attribute__((interrupt)) static void UpdateSPKR(void)
{
	timecount++;

	// play the speaker
	if (sndPtr == NULL)
	{
		write_PSG(PSG_R0_TONE_A_PITCH_LOW_BYTE,  0);
		write_PSG(PSG_R1_TONE_A_PITCH_HIGH_BYTE, 0);
	}
	else
	{
		int16_t frequency = *sndPtr++;
		if (frequency == 0)
		{
			// a zero frequency is no sound, but don't stop
			write_PSG(PSG_R0_TONE_A_PITCH_LOW_BYTE,  0);
			write_PSG(PSG_R1_TONE_A_PITCH_HIGH_BYTE, 0);
		}
		else if (frequency == -1)
		{
			// a -1 frequency is end of sound

			write_PSG(PSG_R8_VOLUME_CHANNEL_A, 0b00000000); // volume channel A, OFF

			sndPtr      = NULL;
			sndPriority = 0;
		}
		else
		{
			// play frequency
			if (ctrls.soundmode == off)
			{
				write_PSG(PSG_R8_VOLUME_CHANNEL_A, 0b00000000); // volume channel A, OFF
			}
			else
			{
				// now write 12 bits value into R0 and R1
				write_PSG(PSG_R0_TONE_A_PITCH_LOW_BYTE,  (frequency >> 0) & 0xff); // first 8 bits into R0. PSG_APITCHLOW = 0 (R0)
				write_PSG(PSG_R1_TONE_A_PITCH_HIGH_BYTE, (frequency >> 8) & 0xff); // last  4 bits into R1, so let's ignore first 8 bits. PSG_APITCHHIGH = 1 (R1)
			}
		}
	}

	// Clear interrupt
	*pMfpIsra &= ~(1 << 5);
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
	spksndtype *sndData;
	int i;

#ifdef SOUNDSLINKED
	{
		extern char _sounds[];
		SoundData = _sounds;
	}
#else
	strcpy(str, "SOUNDS.");
	strcat(str, _extension);
	SoundData = bloadin(str);
#endif

	sndData = (spksndtype*)SoundData;

	for (i = 1; i < LASTSOUND; i++)
	{
		sndData[i].start = SHORT(sndData[i].start);

		int16_t *ptr = (int16_t*)&SoundData[sndData[i].start];
		while (*ptr != -1)
		{
			if (*ptr == 0)
			{
				*ptr++ = 0;
			}
			else
			{
				int16_t tmp = *ptr;
				*ptr++ = (2000000 / 16) / (1193181 / SHORT(tmp));
			}
		}
	}

	sndPtr      = NULL;
	sndPriority = 0;

	Super(0L);

	write_PSG(PSG_R7_MIXER_MODE, 0b00111110); // activate (0) only Tone on channel A, yes activation is 0!
	write_PSG(PSG_R8_VOLUME_CHANNEL_A, 0b00000000); // volume channel A, OFF

	// 6 -> 100
	// 2457600 / (100 * 169) ~= 145.6 Hz
	Xbtimer(XB_TIMERA, 6, 169, UpdateSPKR);
}


//========
//
// ShutdownSound
//
//========

static void ShutdownSound(void)
{
	Xbtimer(XB_TIMERA, 0, 0, NULL);

	write_PSG(PSG_R8_VOLUME_CHANNEL_A, 0b00000000); // volume channel A, OFF
	write_PSG(PSG_R7_MIXER_MODE, 0b00111111); // mixer, deactivate (1 !) all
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
	spksndtype *sndData = (spksndtype*)SoundData;

	uint8_t prio = sndData[sound].priority;
	if (prio >= sndPriority)
	{
		uint8_t *ptr = &SoundData[sndData[sound].start];
		sndPriority = prio;

		Jdisint(13);

		sndPtr = (int16_t*)ptr;

		write_PSG(PSG_R8_VOLUME_CHANNEL_A, 0b00000111); // volume channel A, ON

		Jenabint(13);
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
	pausesndPtr   = (int16_t*)sndPtr;
	pausepriority = sndPriority;

	Jdisint(13);

	write_PSG(PSG_R8_VOLUME_CHANNEL_A, 0b00000000); // volume channel A, OFF

	sndPtr      = NULL;
	sndPriority = 0;

	Jenabint(13);
}


//===========
//
// ContinueSound
//
//===========

void ContinueSound(void)
{
	// restore the old values
	Jdisint(13);

	sndPtr      = pausesndPtr;
	sndPriority = pausepriority;

	write_PSG(PSG_R8_VOLUME_CHANNEL_A, 0b00000111); // volume channel A, ON

	Jenabint(13);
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

void WaitVBL(int num)
{
	while (num--)
	{
		Vsync();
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
	*ycount = 500;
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
	return 0xff;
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


void *normalizeFarPointer(void *ptr)
{
	return ptr;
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

void Quit(char *error, ...)
{
	if (GRPstarted)
	{
		ShutdownGraphics();
	}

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
