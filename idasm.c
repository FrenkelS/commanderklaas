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

static int rndindex;

void InitRndT(boolean randomize)
{
	if (randomize)
	{
		union REGS regs;
		regs.h.ah = 0x2c;
		int86(0x21, &regs, &regs);
		rndindex = regs.h.dl;
	}
	else
	{
		rndindex = 0;
	}
}


//=================================================
//
// int RandomT (void)
// Return a random # between 0-255
// Exit : AX = value
//
//=================================================

static unsigned char rndtable[256] =
{
	  0,   8, 109, 220, 222, 241, 149, 107,  75, 248, 254, 140,  16,  66,
	 74,  21, 211,  47,  80, 242, 154,  27, 205, 128, 161,  89,  77,  36,
	 95, 110,  85,  48, 212, 140, 211, 249,  22,  79, 200,  50,  28, 188,
	 52, 140, 202, 120,  68, 145,  62,  70, 184, 190,  91, 197, 152, 224,
	149, 104,  25, 178, 252, 182, 202, 182, 141, 197,   4,  81, 181, 242,
	145,  42,  39, 227, 156, 198, 225, 193, 219,  93, 122, 175, 249,   0,
	175, 143,  70, 239,  46, 246, 163,  53, 163, 109, 168, 135,   2, 235,
	 25,  92,  20, 145, 138,  77,  69, 166,  78, 176, 173, 212, 166, 113,
	 94, 161,  41,  50, 239,  49, 111, 164,  70,  60,   2,  37, 171,  75,
	136, 156,  11,  56,  42, 146, 138, 229,  73, 146,  77,  61,  98, 196,
	135, 106,  63, 197, 195,  86,  96, 203, 113, 101, 170, 247, 181, 113,
	 80, 250, 108,   7, 255, 237, 129, 226,  79, 107, 112, 166, 103, 241,
	 24, 223, 239, 120, 198,  58,  60,  82, 128,   3, 184,  66, 143, 224,
	145, 224,  81, 206, 163,  45,  63,  90, 168, 114,  59,  33, 159,  95,
	 28, 139, 123,  98, 125, 196,  15,  70, 194, 253,  54,  14, 109, 226,
	 71,  17, 161,  93, 186,  87, 244, 138,  20,  52, 123, 251,  26,  36,
	 17,  46,  52, 231, 232,  76,  31, 221,  84,  37, 216, 165, 212, 106,
	197, 242,  98,  43,  39, 175, 254, 145, 190,  84, 118, 222, 187, 136,
	120, 163, 236, 249
};

int RndT(void)
{
	rndindex = (rndindex + 1) & 0xff;
	return rndtable[rndindex];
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
