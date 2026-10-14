#include "idlib.h"

#define MAXTILES 700

static void interrupt far (*oldint8)(void);
static long timecount;
static int intcount; // counter for extraints, call OldInt8 at 0

unsigned int screenseg;
int NBKscan, NBKascii;
soundtype soundmode;
volatile char keydown[128];
boolean passtobios;
unsigned tile_anim0[MAXTILES], tile_anim1[MAXTILES], tile_anim2[MAXTILES], tile_anim3[MAXTILES];
char huge *SoundData;


//====================
//
// VidRefresh
//
//====================

void VidRefresh(void)
{
	Quit("Implement me: VidRefresh");
}


//=============
//
// DrawChar (int xcoord, int ycoord, int charnum)
//
// xcoord in bytes, ycoord in pixels
//
//=============

void DrawChar(int x, int y, int charnum)
{
	UNUSED(x);
	UNUSED(y);
	UNUSED(charnum);

	Quit("Implement me: DrawChar");
}


//=============
//
// DrawTile (int xcoord, int ycoord, int charnum)
//
// xcoord in bytes, ycoord in pixels
//
//=============

void DrawTile(int x, int y, int tilenum)
{
	UNUSED(x);
	UNUSED(y);
	UNUSED(tilenum);

	Quit("Implement me: DrawTile");
}


//============
//
// DrawSprite (int xcoord, int ycoord, int spritenum)
//
// xcoord in bytes, ycoord in pixels
//
//============

void DrawSprite(int xcoord, int ycoord, int spritenum)
{
	UNUSED(xcoord);
	UNUSED(ycoord);
	UNUSED(spritenum);

	Quit("Implement me: DrawSprite");
}


//========
//
// StartupKbd
//
//========

void StartupKbd(void)
{
	// TODO Implement StartupKbd
}


//========
//
// ShutdownKbd
//
//========

void ShutdownKbd(void)
{
	// TODO Implement ShutdownKbd
}


//========
//
// NoBiosKey
//
//========

int NoBiosKey(int parm)
{
	UNUSED(parm);

	Quit("Implement me: NoBiosKey");

	return 0;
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

	Quit("Implement me: PlaySound");
}


//===========
//
// PauseSound
//
//===========

void PauseSound(void)
{
	Quit("Implement me: PauseSound");
}


//===========
//
// ContinueSound
//
//===========

void ContinueSound(void)
{
	Quit("Implement me: ContinueSound");
}


//========
//
// WaitendSound
// Just waits around until the current sound stops playing
//
//========

void WaitEndSound(void)
{
	Quit("Implement me: WaitEndSound");
}


//=========================================================
//
// Name:	VideoID
//
// Function:	Detects the presence of various video subsystems
//
// int VideoID;
//
// Subsystem ID values:
// 	 0  = (none)
// 	 1  = MDA
// 	 2  = CGA
// 	 3  = EGA
// 	 4  = MCGA
// 	 5  = VGA
// 	80h = HGC
// 	81h = HGC+
// 	82h = Hercules InColor
//
//=========================================================

cardtype VideoID(void)
{
	// TODO Implement VideoID
	return VGAcard;
}


//====================================================
//
//	C interface to expand file
//
//====================================================

void RLEExpand(char far *source, char far *dest)
{
	UNUSED(source);
	UNUSED(dest);

	Quit("Implement me: RLEExpand");
}
