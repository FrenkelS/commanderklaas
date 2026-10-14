#include "keendef.h"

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


static void DrawPage0(void)
{
	// TODO Implement DrawPage0
}


static void DrawPage1(void)
{
	// TODO Implement DrawPage1
}


//====================
//
// VidRefresh
//
//====================

#define STATUS_REGISTER_1    0x3da

extern unsigned int drawseg;
extern unsigned int spritesshown, picsshown, tilesshown;
extern drawtype spritelist[500], tilelist[100], piclist[10];
extern unsigned int screenstart;
extern int screenpan;

unsigned int screenofs;

static unsigned int *animtable;

static unsigned int *animtabletable[4] =
{
	tile_anim0, tile_anim1, tile_anim2, tile_anim3
};

void VidRefresh(void)
{
	int i;
	unsigned int bx;
	unsigned int es;
	unsigned int oldscreenseg;

	outpw(GC_INDEX, GC_MODE + 1 * 256);

// Note:
// The code assumes that SC_MAPMASK is set to 15 (all planes).
// Might be better to set that here, too, just to be safe.

	screenofs = 0; // screenofs is not used by the unwound refresh

	bx = ((originy >> 8) >> 4) * mapbwide + ((originx >> 8) >> 5) + FP_OFF(mapplane);
	es = FP_SEG(mapplane); // ES:BX points to top-left tile in viewport
		
	animtable = animtabletable[(((unsigned int)timecount) >> cyclespeed) & 3];

//
// refresh background tiles
//
	if (EGApage == 0)
		DrawPage0();
	else
		DrawPage1();

	oldscreenseg = screenseg;
	screenseg = drawseg;

//
// draw sprites (if any)
//
	for (i = 0; i < spritesshown; i++)
	{
		DrawSprite(spritelist[i].x, spritelist[i].y, spritelist[i].num);
	}

//
// draw foreground tiles (if any)
//
	for (i = 0; i < tilesshown; i++)
	{
		DrawTile(tilelist[i].x, tilelist[i].y, tilelist[i].num);
	}

//
// draw pics (if any)
//
	for (i = 0; i < picsshown; i++)
	{
		DrawPic(piclist[i].x, piclist[i].y, piclist[i].num);
	}

//
// run user refresh vector (if not NULL)
//
	screenseg = oldscreenseg;
	if (uservect != NULL)
	{
		uservect();
	}


// Note: This code is a bit buggy. Since the CRTC start address consists of two
// bytes that can't be written simultaneously, it is possible that the video
// card "latches" (i.e., "reads") the start address for the next refresh in
// between these two port writes, meaning it combines the high byte of the new
// address with the low byte of the old address, causing the video card to
// display the wrong memory region for one refresh. Since the start address
// gets "latched" at the beginning of the vertical retrace, the code should
// check the status register and wait for an active display signal (no vertical
// or horizontal retrace bits set) before writing the new CRTC start address.
// This code will definitely need to be modified if you want to add AdLib music,
// since the interrupt-driven music playback code could cause this code to
// "miss" the VBL before the panning register is updated. You will most likely
// need to have two different versions to handle the delay before/after setting
// the panning register correctly. Check out the "Foray in the Forest 2.0"
// source code for my recommended solution.

//
// set CRTC start
//
	outp(CRTC_INDEX, CRTC_STARTHIGH);
	outp(CRTC_INDEX + 1, screenstart >> 8);
	outp(CRTC_INDEX, CRTC_STARTLOW);
	outp(CRTC_INDEX + 1, screenstart & 0xff);

	while (inp(STATUS_REGISTER_1) & 0x08)
	{
	}

//
// set CRTC start ... again (why?)
//
	outp(CRTC_INDEX, CRTC_STARTHIGH);
	outp(CRTC_INDEX + 1, screenstart >> 8);
	outp(CRTC_INDEX, CRTC_STARTLOW);
	outp(CRTC_INDEX + 1, screenstart & 0xff);

	while (!(inp(STATUS_REGISTER_1) & 0x08))
	{
	}

	inp(STATUS_REGISTER_1);

//
// set horizontal panning
//
	outp(ATR_INDEX, ATR_PELPAN | 0x20);
	outp(ATR_INDEX, screenpan);
}


//=============
//
// DrawChar (int xcoord, int ycoord, int charnum)
//
// xcoord in bytes, ycoord in pixels
//
//=============

extern const unsigned int EGAylookup[264];

void DrawChar(int xcoord, int ycoord, int charnum)
{
	volatile unsigned char al;
	unsigned char far *src = MY_FP(FP_SEG(charptr), charnum * 8); // segment for all tile8s
	unsigned char far *dst = MY_FP(screenseg, EGAylookup[ycoord] + xcoord); // screen destination

	outpw(GC_INDEX, GC_MODE + 1 * 256); // set write mode 1

	al = *src++;
	*dst = 0;
	dst += SCREENWIDTH;
	al = *src++;
	*dst = 0;
	dst += SCREENWIDTH;
	al = *src++;
	*dst = 0;
	dst += SCREENWIDTH;
	al = *src++;
	*dst = 0;
	dst += SCREENWIDTH;
	al = *src++;
	*dst = 0;
	dst += SCREENWIDTH;
	al = *src++;
	*dst = 0;
	dst += SCREENWIDTH;
	al = *src++;
	*dst = 0;
	dst += SCREENWIDTH;
	al = *src++;
	*dst = 0;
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
	// TODO Implement NoBiosKey
	return _bios_keybrd(parm);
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
