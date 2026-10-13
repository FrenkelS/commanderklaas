#include "idlib.h"

#define MAXTILES 700

long timecount;
unsigned int screenseg;
int NBKscan, NBKascii;
soundtype soundmode;
volatile char keydown[128];
boolean passtobios;
unsigned tile_anim0[MAXTILES], tile_anim1[MAXTILES], tile_anim2[MAXTILES], tile_anim3[MAXTILES];
char huge *SoundData;


//====================
//
// RF_ForceRefresh
// Forces refresh to redraw all tiles (both pages)
//
//====================

void RF_ForceRefresh(void)
{
	Quit("Implement me: RF_ForceRefresh");
}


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
// DrawPic (int xcoord, int ycoord, int picnum)
//
// xcoord in bytes, ycoord in pixels
//
//============

void DrawPic(int x, int y, int picnum)
{
	UNUSED(x);
	UNUSED(y);
	UNUSED(picnum);

	Quit("Implement me: DrawPic");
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
	Quit("Implement me: StartupKbd");
}


//========
//
// ShutdownKbd
//
//========

void ShutdownKbd(void)
{
	Quit("Implement me: ShutdownKbd");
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
	Quit("Implement me: StartupSound");
}


//========
//
// ShutdownSound
//
//========

void ShutdownSound(void)
{
	Quit("Implement me: ShutdownSound");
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


//=================================================
//
// InitRnd (boolean randomize)
// if randomize is false, the counter is set to 0
//
//=================================================

void InitRnd(boolean randomize)
{
	UNUSED(randomize);

	Quit("Implement me: InitRnd");
}


//=================================================
//
// unsigned Random (unsigned maxval)
// Return a random # between 0-?
//
//=================================================

int Rnd(int max)
{
	UNUSED(max);

	Quit("Implement me: Rnd");

	return 0;
}


//=================================================
//
// InitRndT (boolean randomize)
// Init table based RND generator
// if randomize is false, the counter is set to 0
//
//=================================================

void InitRndT(boolean randomize)
{
	UNUSED(randomize);

	Quit("Implement me: InitRndT");
}


//=================================================
//
// int RandomT (void)
// Return a random # between 0-255
// Exit : AX = value
//
//=================================================

int RndT(void)
{
	Quit("Implement me: RndT");
	return 0;
}


//========
//
// WaitVBL (int number)
//
//========

void WaitVBL(int num)
{
	UNUSED(num);

	Quit("Implement me: WaitVBL");
}


//====================
//
// EGAplane
// Sets read/write mode 0 and selects the given plane (0-3)
// for reading and writing
//
//====================

void EGAplane(int plane)
{
	UNUSED(plane);

	Quit("Implement me: EGAplane");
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
