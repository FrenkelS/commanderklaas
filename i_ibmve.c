#include <bios.h>
#include <conio.h>
#include <dos.h>

#include "keendef.h"


#define SC_INDEX	0x3C4
#define SC_MAPMASK	2

#define CRTC_INDEX	0x3D4
#define CRTC_STARTHIGH	12
#define CRTC_STARTLOW	13
#define CRTC_OFFSET	19

#define GC_INDEX	0x3CE
#define GC_READMAP	4
#define GC_MODE		5

#define ATR_INDEX	0x3c0
#define ATR_PELPAN	19


extern uint16_t spritesshown, picsshown, tilesshown;
extern drawtype spritelist[500], tilelist[100], piclist[10];

extern int16_t oldtiles[BIGPORTSIZE], oldtiles2[BIGPORTSIZE];


static const uint8_t colors[4][17]=
{{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
 {0,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,3},
 {0,0,0,0,0,0,0,0,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,3},
 {0,1,2,3,4,5,6,7,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,3}};


static const uint8_t palette[3 * 16]=
{0x00, 0x00, 0x00,
 0x00, 0x00, 0x2a,
 0x00, 0x2a, 0x00,
 0x00, 0x2a, 0x2a,
 0x2a, 0x00, 0x00,
 0x2a, 0x00, 0x2a,
 0x2a, 0x15, 0x00,
 0x2a, 0x2a, 0x2a,
 0x15, 0x15, 0x15,
 0x15, 0x15, 0x3f,
 0x15, 0x3f, 0x15,
 0x15, 0x3f, 0x3f,
 0x3f, 0x15, 0x15,
 0x3f, 0x15, 0x3f,
 0x3f, 0x3f, 0x15,
 0x3f, 0x3f, 0x3f};


////////////////////
//
// YLOOKUP has the offsets from screen mem of each screen line (multiples of 8)
//
////////////////////

static const unsigned int ylookup[264] =
{
	   0,  48,  96, 144, 192, 240, 288, 336, 384, 432, 480, 528, 576, 624,
	 672, 720, 768, 816, 864, 912, 960,1008,1056,1104,1152,1200,1248,1296,
	1344,1392,1440,1488,1536,1584,1632,1680,1728,1776,1824,1872,1920,1968,
	2016,2064,2112,2160,2208,2256,2304,2352,2400,2448,2496,2544,2592,2640,
	2688,2736,2784,2832,2880,2928,2976,3024,3072,3120,3168,3216,3264,3312,
	3360,3408,3456,3504,3552,3600,3648,3696,3744,3792,3840,3888,3936,3984,
	4032,4080,4128,4176,4224,4272,4320,4368,4416,4464,4512,4560,4608,4656,
	4704,4752,4800,4848,4896,4944,4992,5040,5088,5136,5184,5232,5280,5328,
	5376,5424,5472,5520,5568,5616,5664,5712,5760,5808,5856,5904,5952,6000,
	6048,6096,6144,6192,6240,6288,6336,6384,6432,6480,6528,6576,6624,6672,
	6720,6768,6816,6864,6912,6960,7008,7056,7104,7152,7200,7248,7296,7344,
	7392,7440,7488,7536,7584,7632,7680,7728,7776,7824,7872,7920,7968,8016,
	8064,8112,8160,8208,8256,8304,8352,8400,8448,8496,8544,8592,8640,8688,
	8736,8784,8832,8880,8928,8976,9024,9072,9120,9168,9216,9264,9312,9360,
	9408,9456,9504,9552,9600,9648,9696,9744,9792,9840,9888,9936,9984,10032,
	10080,10128,10176,10224,10272,10320,10368,10416,10464,10512,10560,10608,10656,10704,
	10752,10800,10848,10896,10944,10992,11040,11088,11136,11184,11232,11280,11328,11376,
	11424,11472,11520,11568,11616,11664,11712,11760,11808,11856,11904,11952,12000,12048,
	12096,12144,12192,12240,12288,12336,12384,12432,12480,12528,12576,12624
};


spritetype image;
spritetype huge *spritetable;
static segment_t drawseg;
static unsigned int screenstart;
static int screenpan;
static segment_t charseg;		// 8*8 tileset
static segment_t tileseg;		// 16*16 tileset
static pictype huge *pictable;
static segment_t picseg;		// any size picture set
static segment_t egasprites[5];	// spriteptr for each plane

static segment_t screenseg;


typedef enum {NOcard,MDAcard,CGAcard,EGAcard,MCGAcard,VGAcard,
	      HGCcard=0x80,HGCPcard,HICcard} cardtype;

static cardtype videocard;


static uint16_t far *viewporttoplefttile;

#define MAXTILES 700
static unsigned int tile_anim0[MAXTILES], tile_anim1[MAXTILES], tile_anim2[MAXTILES], tile_anim3[MAXTILES];

static unsigned int *animtabletable[4] =
{
	tile_anim0, tile_anim1, tile_anim2, tile_anim3
};

static unsigned int *animtable;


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

static cardtype VideoID(void)
{
	union REGS regs;

	regs.h.ah = 0x12;
	regs.h.al = 0x00;
	regs.h.bl = 0x32;
	int86(0x10, &regs, &regs);

	if (regs.h.al == 0x12)
	{
		regs.h.ah = 0x1a;
		regs.h.al = 0x00;
		regs.h.bl = 0;
		int86(0x10, &regs, &regs);
		return (0x0a <= regs.h.bl && regs.h.bl <= 0x0c) ? MCGAcard : VGAcard;
	}

	regs.h.ah = 0x12;
	regs.h.bl = 0x10;
	int86(0x10, &regs, &regs);
	if (regs.h.bl & 3)
		return EGAcard;

	return NOcard;
}


void CheckGraphicsCard(void)
{
	videocard = VideoID();
#if VERSION < VER_100
	if (videocard != EGAcard && videocard != VGAcard)
	{
		puts("Sorry, you need an EGA or VGA graphic card to play Commander Keen.");
		puts("Buy one!");
		exit(1);
	}
#else
	if (videocard == EGAcard)
	{
		puts("EGA card detected");
	}
	else if (videocard == VGAcard)
	{
		puts("VGA card detected");
	}
	else
	{
		int i;
		puts("Hey, I don't see an EGA or VGA card here!  Do you want to run the program ");
		puts("anyway (Y = go ahead, N = quit to dos) ?");
		ClearKeys();
		i = toupper(bioskey(0) & 0xFF);
		if (i != 'Y')
		{
			exit(1);
		}
	}
#endif
}


void SetPalette(const uint8_t far *pal)
{
#if defined __DJGPP__
	__dpmi_regs regs;

	dosmemput(pal, 17, __tb);

	regs.x.es = MY_FP_SEG(__tb);
	regs.x.dx = MY_FP_OFF(__tb);
	regs.x.ax = 0x1002;
	__dpmi_int(0x10, &regs);
#elif defined __WATCOMC__ && defined _M_I386
	union REGS regs;
	struct SREGS sregs;

	sregs.es   = FP_SEG(pal);
	regs.x.edx = FP_OFF(pal);
	regs.w.ax  = 0x1002;
	int386x(0x10, &regs, &regs, &sregs);
#else
	union REGS regs;
	struct SREGS sregs;

	sregs.es  = MY_FP_SEG(pal);
	regs.x.dx = MY_FP_OFF(pal);
	regs.x.ax = 0x1002;
	int86x(0x10, &regs, &regs, &sregs);
#endif
}


static void SetBorderColor(uint8_t borderColor)
{
	union REGS regs;

	regs.h.ah = 0x10;
	regs.h.al = 1;
	regs.h.bh = borderColor;
	int86(0x10, &regs, &regs);
}


//====================
//
// EGAplane
// Sets read/write mode 0 and selects the given plane (0-3)
// for reading and writing
//
//====================

static void EGAplane(int plane)
{
	outpw(GC_INDEX, GC_MODE); // set read / write mode 0

	outp(GC_INDEX, 4); // read map select
	outp(GC_INDEX + 1, plane); // read from this plane number

	outp(SC_INDEX, SC_MAPMASK);
	outp(SC_INDEX + 1, 1 << plane); // write to this plane only
}


static void SetGraphicsMode(void)
{
	union REGS regs;
	volatile char far *ptr;
	int plane;

	__djgpp_nearptr_enable();

	// start graphics mode:
	regs.h.ah = 0;
	regs.h.al = 0xD;
	int86(0x10, &regs, &regs);

	// set default colors
	SetPalette(&colors[3][0]);

#if VERSION >= VER_100
	ptr = MY_FP(0xA000, 0x2000 + __djgpp_conventional_base);
	for (plane = 0; plane < 4; plane++)
	{
		EGAplane(plane);
		*ptr = 0;
	}
#endif

	// set virtual screen width:
	outpw(CRTC_INDEX, CRTC_OFFSET + (SCREENWIDTH / 2) * 256);

	// set read/write mode 0:
	outpw(GC_INDEX, GC_MODE);
}


////////////////////////////////////////////////////////////////////
//
// LoadGraphics
//
////////////////////////////////////////////////////////////////////

#define TILE_SIZE ((16 / 8) * 16)

static void DrawPicDirect(int xcoord, int ycoord, int picnum);

void LoadGraphics(void)
{
	long spriteplanesize;
	int i, plane, p;
	boolean compression;
	unsigned int size, width, height;
	unsigned char extrabits;
	grheadtype far *grhead;
	void huge *spritebuffer;
	void huge *latchbuffer;
	void huge *latchptr;
	char filename[13] = "?GAPICS.";
	unsigned char far *planesrc[5];
	unsigned char far *planedst[5];
	unsigned char far *src;
	unsigned char far *dst;
	unsigned char al;
	int cx;
	unsigned char carry = 0;
	unsigned char newcarry;
	uint16_t spriteSourceOff;
	uint16_t spriteSourceSeg;
	uint16_t spriteDestOff;

#if VERSION >= VER_134
	long latchsize;
#endif

	strcpy(filename, "EGAHEAD.");
	strcat(filename, _extension);

	grhead = (grheadtype far*)bloadin(filename);
	compression = grhead->compression;
	spritetable = MY_FP(MY_FP_SEG(grhead), grhead->sprinfoOff);

	spriteplanesize = 0;
	for (i = 0; i < grhead->numSprites*4; i++)
	{
		spriteplanesize += spritetable[i].width * spritetable[i].height;
	}
	for (i = 0; i < 5; i++)
	{
		egasprites[i] = Z_MallocSeg(spriteplanesize);
	}

	strcpy(filename, "EGALATCH.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (compression)
		latchbuffer = bloadinLZW(filename);
	else
#endif
		latchbuffer = bloadin(filename);

	SetGraphicsMode();

#if VERSION >= VER_134
	latchsize = grhead->latchsize;
#define LATCHSIZE latchsize
#else
#define LATCHSIZE (grhead->latchsize)
#endif

	// move EGALATCH data into EGA memory:
	latchptr = MY_FP(MY_FP_SEG(latchbuffer), 0);
	for (i = 0; i < 4; i++)
	{
		outp(SC_INDEX, SC_MAPMASK);	// write to EGA plane i
		outp(SC_INDEX + 1, 1 << i);
		_fmemcpy(MY_FP(0xA700, 0 + __djgpp_conventional_base), latchptr, LATCHSIZE);
		latchptr = addHugePointer(latchptr, LATCHSIZE);
	}

	charseg  = grhead->offTile8s  / 16 + 0xA700;
	tileseg  = grhead->offTile16s / 16 + 0xA700;
	picseg   = grhead->offPics    / 16 + 0xA700;
	pictable = MY_FP(MY_FP_SEG(grhead), grhead->picinfoOff);

	// latch buffer is no longer needed:
	Z_FreePtr(latchbuffer);

	// set border color to (dark) cyan:
	SetBorderColor(3);

	// display the "ONE MOMENT" pic while we're loading the remaining graphics:
	DrawPicDirect(15, 76, ONEMOMENPIC);
	outpw(GC_INDEX, GC_MODE);

	strcpy(filename, "EGASPRIT.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (compression)
		spritebuffer = bloadinLZW(filename);
	else
#endif
		spritebuffer = bloadin(filename);

	spriteDestOff = 0;
	for (i = 0; i < grhead->numSprites; i++)
	{
		size = spritetable[i*4].width * spritetable[i*4].height;
		spriteSourceOff = spritetable[i*4].shapeoff;
		spriteSourceSeg = spritetable[i*4].shapeseg;
		spritetable[i*4].shapeoff = spriteDestOff;

		//
		// copy the unshifted sprite data:
		//
		for (plane = 0; plane < 5; plane++)
		{
			planesrc[plane] = MY_FP(spriteSourceSeg + MY_FP_SEG(spritebuffer) + (grhead->spritesize * plane) / 16, spriteSourceOff);
			planedst[plane] = MY_FP(egasprites[plane], spriteDestOff);

			_fmemcpy(planedst[plane], planesrc[plane], size);
		}
		spriteDestOff += size;

		//
		// create 1st shifted copy of the sprite:
		//
		size = (spritetable+i*4)[1].width * (spritetable+i*4)[1].height;
		(spritetable+i*4)[1].shapeoff = spriteDestOff;
		for (p = 0; p < 5; p++)
		{
			planedst[p] = MY_FP(egasprites[p], spriteDestOff);

			width  = spritetable[i*4].width;
			height = spritetable[i*4].height;
			extrabits = (p == 4) * 0xFF;

			// create a copy of the image shifted 2 pixels to the right:
			src = planesrc[p];
			dst = planedst[p];

			while (height--)
			{
				// copy the pixel data:
				cx = width;
				while (cx--)
				{
					*dst++ = *src++;
				}
				*dst++ = extrabits;

				// shift pixel data one bit/pixel to the right:
				dst -= (width + 1);

				al = (extrabits >> 1) | (carry << 7);
				carry = extrabits & 1;

				cx = width + 1;
				while (cx--)
				{
					al = *dst;
					newcarry = al & 1;
					al = (al >> 1) | (carry << 7);
					carry = newcarry;
					*dst++ = al;
				}

				// shift pixel data another pixel to the right:
				dst -= (width + 1);

				al = (extrabits >> 1) | (carry << 7);
				carry = extrabits & 1;

				cx = width + 1;
				while (cx--)
				{
					al = *dst;
					newcarry = al & 1;
					al = (al >> 1) | (carry << 7);
					carry = newcarry;
					*dst++ = al;
				}
			}

			planesrc[p] = planedst[p];	// next shift copies the shifted data we just created
		}
		spriteDestOff += size;

		//
		// create 2nd shifted copy of the sprite:
		//
		size = (spritetable+i*4)[2].width * (spritetable+i*4)[2].height;
		(spritetable+i*4)[2].shapeoff = spriteDestOff;
		for (p = 0; p < 5; p++)
		{
			planedst[p] = MY_FP(egasprites[p], spriteDestOff);

			width  = (spritetable+i*4)[2].width;
			height = (spritetable+i*4)[2].height;
			extrabits = (p == 4) * 0xFF;

			// create a copy of the image shifted 2 pixels to the right:
			src = planesrc[p];
			dst = planedst[p];

			while (height--)
			{
				// copy the pixel data:
				cx = width;
				while (cx--)
				{
					*dst++ = *src++;
				}

				// shift pixel data one bit/pixel to the right:
				dst -= width;

				al = (extrabits >> 1) | (carry << 7);
				carry = extrabits & 1;

				cx = width;
				while (cx--)
				{
					al = *dst;
					newcarry = al & 1;
					al = (al >> 1) | (carry << 7);
					carry = newcarry;
					*dst++ = al;
				}

				// shift pixel data another pixel to the right:
				dst -= width;

				al = (extrabits >> 1) | (carry << 7);
				carry = extrabits & 1;

				cx = width;
				while (cx--)
				{
					al = *dst;
					newcarry = al & 1;
					al = (al >> 1) | (carry << 7);
					carry = newcarry;
					*dst++ = al;
				}
			}

			planesrc[p] = planedst[p];	// next shift copies the shifted data we just created
		}
		spriteDestOff += size;

		//
		// create 3rd shifted copy of the sprite:
		//
		size = (spritetable+i*4)[3].width * (spritetable+i*4)[3].height;
		(spritetable+i*4)[3].shapeoff = spriteDestOff;
		for (p = 0; p < 5; p++)
		{
			planedst[p] = MY_FP(egasprites[p], spriteDestOff);

			width  = (spritetable+i*4)[3].width;
			height = (spritetable+i*4)[3].height;
			extrabits = (p == 4) * 0xFF;

			// create a copy of the image shifted 2 pixels to the right:
			src = planesrc[p];
			dst = planedst[p];

			while (height--)
			{
				// copy the pixel data:
				cx = width;
				while (cx--)
				{
					*dst++ = *src++;
				}

				// shift pixel data one bit/pixel to the right:
				dst -= width;

				al = (extrabits >> 1) | (carry << 7);
				carry = extrabits & 1;

				cx = width;
				while (cx--)
				{
					al = *dst;
					newcarry = al & 1;
					al = (al >> 1) | (carry << 7);
					carry = newcarry;
					*dst++ = al;
				}

				// shift pixel data another pixel to the right:
				dst -= width;

				al = (extrabits >> 1) | (carry << 7);
				carry = extrabits & 1;

				cx = width;
				while (cx--)
				{
					al = *dst;
					newcarry = al & 1;
					al = (al >> 1) | (carry << 7);
					carry = newcarry;
					*dst++ = al;
				}
			}

			planesrc[p] = planedst[p];	// not actually required here...
		}
		spriteDestOff += size;
	}

	Z_FreePtr(spritebuffer);

	for (i = 0; i < grhead->numTile16s; i++)
	{
		switch (nexttile[i])
		{
		case 1:
			tile_anim0[i] = tile_anim1[i] = tile_anim2[i] = tile_anim3[i] = i * TILE_SIZE;
			break;

		case 2:
			tile_anim0[i] = tile_anim2[i] = (i + 0) * TILE_SIZE;
			tile_anim1[i] = tile_anim3[i] = (i + 1) * TILE_SIZE;
			i++;
			tile_anim0[i] = tile_anim2[i] = (i + 0) * TILE_SIZE;
			tile_anim1[i] = tile_anim3[i] = (i - 1) * TILE_SIZE;
			break;

		case 4:
			tile_anim0[i] = (i + 0) * TILE_SIZE;
			tile_anim1[i] = (i + 1) * TILE_SIZE;
			tile_anim2[i] = (i + 2) * TILE_SIZE;
			tile_anim3[i] = (i + 3) * TILE_SIZE;
			i++;
			tile_anim0[i] = (i + 0) * TILE_SIZE;
			tile_anim1[i] = (i + 1) * TILE_SIZE;
			tile_anim2[i] = (i + 2) * TILE_SIZE;
			tile_anim3[i] = (i - 1) * TILE_SIZE;
			i++;
			tile_anim0[i] = (i + 0) * TILE_SIZE;
			tile_anim1[i] = (i + 1) * TILE_SIZE;
			tile_anim2[i] = (i - 2) * TILE_SIZE;
			tile_anim3[i] = (i - 1) * TILE_SIZE;
			i++;
			tile_anim0[i] = (i + 0) * TILE_SIZE;
			tile_anim1[i] = (i - 3) * TILE_SIZE;
			tile_anim2[i] = (i - 2) * TILE_SIZE;
			tile_anim3[i] = (i - 1) * TILE_SIZE;
			break;
		}
	}
}


//============
//
// DrawPic (int xcoord, int ycoord, int picnum)
//
// xcoord in bytes, ycoord in pixels
//
//============

void DrawPic(int xcoord, int ycoord, int picnum)
{
	int picwidth  = pictable[picnum].width;
	int picheight = pictable[picnum].height;
	int picxcoord = xcoord;

	char far *src = MY_FP(picseg, pictable[picnum].shapeoff + __djgpp_conventional_base);

	// write to all planes
	outpw(SC_INDEX, SC_MAPMASK + 15 * 256);

	// set write mode 1
	outpw(GC_INDEX, GC_MODE + 1 * 256);

	while (picheight--)
	{
		char far *dst = MY_FP(screenseg, ylookup[ycoord] + picxcoord + __djgpp_conventional_base);
		int cx = picwidth;
		while (cx--)
		{
			volatile char al = *src++;
			*dst++ = 0;
		}

		ycoord++;
	}
}


static void DrawPicDirect(int xcoord, int ycoord, int picnum)
{
	int picwidth  = pictable[picnum].width;
	int picheight = pictable[picnum].height;
	int picxcoord = xcoord;

	char far *src = MY_FP(picseg, pictable[picnum].shapeoff + __djgpp_conventional_base);

	// write to all planes
	outpw(SC_INDEX, SC_MAPMASK + 15 * 256);

	// set write mode 1
	outpw(GC_INDEX, GC_MODE + 1 * 256);

	while (picheight--)
	{
		char far *dst = MY_FP(0xA000, ylookup[ycoord] + picxcoord + __djgpp_conventional_base);
		int cx = picwidth;
		while (cx--)
		{
			volatile char al = *src++;
			*dst++ = 0;
		}

		ycoord++;
	}
}


////////////////////////////////////////////////////////////////////
//
// Fade EGA screen out
//
////////////////////////////////////////////////////////////////////

void FadeOut(void)
{
	if (videocard == VGAcard)
	{
		int i, k;

		for (k = 0; k < 32 * 3; k += 3)
		{
			WaitVBL(1);

			outp(0x3c8, 0);
			for (i = 0; i < 3 * 8; i++)
			{
				int c = palette[i] - k;
				if (c < 0)
					c = 0;
				outp(0x3c9, c);
			}

			outp(0x3c8, 0x18);
			for (i = 3 * 8; i < 3 * 16; i++)
			{
				int c = palette[i] - k;
				if (c < 0)
					c = 0;
				outp(0x3c9, c);
			}
		}
	}
	else
	{
		WaitVBL(1);

		SetPalette(&colors[3][0]);

		WaitVBL(8);

		SetPalette(&colors[2][0]);

		WaitVBL(8);

		SetPalette(&colors[1][0]);

		WaitVBL(8);

		SetPalette(&colors[0][0]);
	}
}


////////////////////////////////////////////////////////////////////
//
// Fade EGA screen in
//
////////////////////////////////////////////////////////////////////

void FadeIn(void)
{
	if (videocard == VGAcard)
	{
		int i, k;

		for (k = 0; k < 24 * 3; k += 3)
		{
			WaitVBL(1);

			outp(0x3c8, 0);
			for (i = 0; i < 3 * 8; i++)
			{
				int c = k;
				if (c > palette[i])
					c = palette[i];
				outp(0x3c9, c);
			}

			outp(0x3c8, 0x18);
			for (i = 3 * 8; i < 3 * 16; i++)
			{
				int c = k;
				if (c > palette[i])
					c = palette[i];
				outp(0x3c9, c);
			}
		}
	}
	else
	{
		WaitVBL(1);

		SetPalette(&colors[0][0]);

		WaitVBL(8);

		SetPalette(&colors[1][0]);

		WaitVBL(8);

		SetPalette(&colors[3][0]);
	}
}


//====================
//
// VidInitDraw
//
//====================

static void VidInitDraw(void)
{
	screenstart = 4;
	if ((unsigned int)originx & 0x800) // scrolled more than 8 pixels to the right?
		screenstart++;

	screenpan = (originx >> 8) & 7;

	EGApage ^= 1;
	if (EGApage == 0)
		drawseg = 0xA000;
	else
	{
		drawseg = 0xA300;
		screenstart += 0x3000;
	}

	screenstart += ((originy >> 8) & 15) * SCREENWIDTH + SCREENWIDTH * 2 * 16;
	screenseg = 0xA000 + (screenstart >> 4);
}


static void DrawTile16(unsigned int si, unsigned int di)
{
	int i;
	unsigned char far *src = MY_FP(tileseg, si + __djgpp_conventional_base);
	unsigned char far *dst = MY_FP(drawseg, di + __djgpp_conventional_base);

	for (i = 0; i < 16; i++)
	{
		volatile unsigned char al;
		al = *src++;
		*dst++ = 0;
		al = *src++;
		*dst++ = 0;
		dst += SCREENWIDTH - 2;
	}
}


static void DrawPage(void)
{
	int h;
	int w;
	int _tileoff = 0;
	int _drawoff = 0;
	int16_t *oldtilesptr = EGApage == 0 ? &oldtiles2[0] : &oldtiles[0];

	for (h = 0; h < PORTTILESHIGH; h++)
	{
		for (w = 0; w < PORTTILESWIDE; w++)
		{
			unsigned int si;
			si = viewporttoplefttile[_tileoff];
			si = animtable[si];
			if (si != oldtilesptr[_tileoff])
			{
				oldtilesptr[_tileoff] = si;
				DrawTile16(si, 2 * 16 * SCREENWIDTH + 2 * (16 / 8) + _drawoff);
			}
			_tileoff++;
			_drawoff += (16 / 8);
		}
		viewporttoplefttile += mapwwide - PORTTILESWIDE;
		_drawoff += 16 * SCREENWIDTH - (16 / 8) * PORTTILESWIDE;
	}
}


//====================
//
// VidRefresh
//
//====================

void VidRefresh(void)
{
	unsigned int i;
	segment_t oldscreenseg;

	VidInitDraw();

	outpw(GC_INDEX, GC_MODE + 1 * 256);

// Note:
// The code assumes that SC_MAPMASK is set to 15 (all planes).
// Might be better to set that here, too, just to be safe.

	viewporttoplefttile = &mapplane[0][((originy >> 8) >> 4) * mapwwide + ((originx >> 8) >> 4)];
		
	animtable = animtabletable[((getTimecountAsUint16_t() >> cyclespeed) & 6) >> 1];

//
// refresh background tiles
//
	DrawPage();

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

	WaitVBL(1);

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

void DrawChar(int xcoord, int ycoord, int charnum)
{
	volatile unsigned char al;
	unsigned char far *src = MY_FP(charseg, charnum * 8 + __djgpp_conventional_base); // segment for all tile8s
	unsigned char far *dst = MY_FP(screenseg, ylookup[ycoord] + xcoord + __djgpp_conventional_base); // screen destination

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


//============
//
// DrawSprite (int xcoord, int ycoord, int spritenum)
//
// xcoord in bytes, ycoord in pixels
//
//============

void DrawSprite(int xcoord, int ycoord, int spritenum)
{
	int plane = 0;

	unsigned char far *d = MY_FP(screenseg, ylookup[ycoord] + xcoord + __djgpp_conventional_base);
	unsigned char far *m = MY_FP(egasprites[4], spritetable[spritenum].shapeoff);

	outpw(GC_INDEX, GC_MODE); // write mode 0

	for (plane = 0; plane < 4; plane++)
	{
		// draw the plane's data
		int h = spritetable[spritenum].height;

		unsigned char far *msk = m;
		unsigned char far *src = MY_FP(egasprites[plane], spritetable[spritenum].shapeoff);
		volatile unsigned char far *dst = d;

		outp(GC_INDEX, GC_READMAP);
		outp(GC_INDEX + 1, plane);

		outp(SC_INDEX, SC_MAPMASK);
		outp(SC_INDEX + 1, 1 << plane);

		while (h--)
		{
			int w = spritetable[spritenum].width; // 1 <= w <= 8
			while (w--)
			{
				*dst = (*dst & *msk) | *src;
				src++;
				msk++;
				dst++;
			}
			dst += SCREENWIDTH - spritetable[spritenum].width;
		}
	}

//
// drawing done
//
	outpw(GC_INDEX, GC_MODE + 1 * 256); // write mode 1
	outpw(SC_INDEX, SC_MAPMASK + 15 * 256);
}


//=============
//
// DrawTile (int xcoord, int ycoord, int charnum)
//
// xcoord in bytes, ycoord in pixels
//
//=============

void DrawTile(int xcoord, int ycoord, int tilenum)
{
	if (tilenum & 0x8000)
	{
		// masked
		Quit("Implement me: DrawTile masked");
	}
	else
	{
		int i;
		volatile unsigned char al;

		unsigned char far *src = MY_FP(tileseg, animtable[tilenum] + __djgpp_conventional_base); // convert tile number to memory address (and handle animation)
		unsigned char far *dst = MY_FP(screenseg, ylookup[ycoord] + xcoord + __djgpp_conventional_base); // screen destination

		outpw(SC_INDEX, SC_MAPMASK + 15 * 256); // write to all planes
		outpw(GC_INDEX, GC_MODE + 1 * 256); // write mode 1

		// start drawing
		for (i = 0; i < 16; i++)
		{
			al = *src++;
			*dst++ = 0;
			al = *src++;
			*dst++ = 0;
			dst += SCREENWIDTH - 2;
		}
	}
}


/*
=====================
=
= BorderFlash
=
=====================
*/

void BorderFlash(pobjtype *pob)
{
	pob->temp1 = pob->temp1 + tics;
	if (pob->temp1 > 300)
	{
		// set border color to cyan:
		SetBorderColor(3);

		// remove flasher object:
		pob->type = POBJ_NOTHING;
	}
	else
	{
		// flip border color (brown and cyan):
		if ((getTimecountAsUint16_t() >> 6) & 1)
		{
			// set border color to brown:
			SetBorderColor(14);
		}
		else
		{
			// set border color to cyan:
			SetBorderColor(3);
		}
	}
}


void DoDrawPicFile(void far *buffer)
{
	int y;

	segment_t segBlue      = MY_FP_SEG(buffer);
	segment_t segGreen     = segBlue  + 0x200;
	segment_t segRed       = segGreen + 0x200;
	segment_t segIntensity = segRed   + 0x200;

	int picoff    = 0;
	int screenoff = 4;

	outpw(GC_INDEX, GC_MODE);	// read mode 0
	for (y = 0; y < 200; y++)
	{
		outpw(SC_INDEX, SC_MAPMASK + 1 * 256);
		_fmemcpy(MY_FP(screenseg, screenoff + __djgpp_conventional_base), MY_FP(segBlue,      picoff), 40);

		outpw(SC_INDEX, SC_MAPMASK + 2 * 256);
		_fmemcpy(MY_FP(screenseg, screenoff + __djgpp_conventional_base), MY_FP(segGreen,     picoff), 40);

		outpw(SC_INDEX, SC_MAPMASK + 4 * 256);
		_fmemcpy(MY_FP(screenseg, screenoff + __djgpp_conventional_base), MY_FP(segRed,       picoff), 40);

		outpw(SC_INDEX, SC_MAPMASK + 8 * 256);
		_fmemcpy(MY_FP(screenseg, screenoff + __djgpp_conventional_base), MY_FP(segIntensity, picoff), 40);

		picoff    += 40;
		screenoff += SCREENWIDTH;
	}
	outpw(SC_INDEX, SC_MAPMASK + 15 * 256);
}


/*
=====================
=
= ScrollTextWindow
=
=====================
*/

// Note: This routine scrolls the full width of the video buffer up or down 
// by one character (8 pixels), so it's important to make sure the text window
// always fills the entire width of the displayed screen area.
void ScrollTextWindow(int16_t minY, int16_t maxY, int16_t dir)
{
	unsigned char far *src;
	unsigned char far *dst;
	uint16_t blocksize;

	blocksize = ((maxY-minY)*8) * SCREENWIDTH;
	switch (dir)
	{
	case 0:	// move graphics down (scroll up)
		outpw(GC_INDEX, GC_MODE + 1 * 256);
		outpw(SC_INDEX, SC_MAPMASK + 15 * 256);
		minY *= SCREENWIDTH*8;

		src = MY_FP(screenseg, minY + SCREENWIDTH * 8 + __djgpp_conventional_base);
		dst = MY_FP(screenseg, minY + __djgpp_conventional_base);
		while (blocksize--)
		{
			volatile unsigned char al = *src++;
			*dst++ = 0;
		}
		break;

	case 1:	// move graphics up (scroll down)
		outpw(GC_INDEX, GC_MODE + 1 * 256);
		outpw(SC_INDEX, SC_MAPMASK + 15 * 256);
		maxY *= SCREENWIDTH*8;
		maxY += SCREENWIDTH*8 - 1;

		src = MY_FP(screenseg, maxY - SCREENWIDTH * 8 + __djgpp_conventional_base);
		dst = MY_FP(screenseg, maxY + __djgpp_conventional_base);
		while (blocksize--)
		{
			volatile unsigned char al = *src--;
			*dst-- = 0;
		}
		break;
	}
}


/*
=====================
=
= TurnLightsOn
=
=====================
*/

void TurnLightsOn(void)
{
	lightson = true;
	WaitVBL(1);

	SetPalette(&colors[3][0]);
}


/*
=====================
=
= TurnLightsOff
=
=====================
*/

void TurnLightsOff(void)
{
	lightson = false;
	WaitVBL(1);

	SetPalette(&colors[1][0]);
}


/*
=====================
=
= SaveScreenshot
=
=====================
*/

#if VER_100 <= VERSION && VERSION <= VER_120
void SaveScreenshot(void)
{
	int16_t y;

#if VERSION <= VER_100
#define BUFFER picbuf
#else
#define BUFFER bigbuffer
#endif

	outpw(GC_INDEX, GC_MODE);	// read mode 0
	outpw(GC_INDEX, GC_READMAP);
	for (y=0; y<200; y++)
	{
		_fmemcpy(MY_FP(MY_FP_SEG(BUFFER), y*40         ), MY_FP(screenseg, y*48+4 + __djgpp_conventional_base, 40);
	}
	outpw(GC_INDEX, GC_READMAP + 1 * 256);
	for (y=0; y<200; y++)
	{
		_fmemcpy(MY_FP(MY_FP_SEG(BUFFER), y*40 + 0x2000), MY_FP(screenseg, y*48+4 + __djgpp_conventional_base, 40);
	}
	outpw(GC_INDEX, GC_READMAP + 2 * 256);
	for (y=0; y<200; y++)
	{
		_fmemcpy(MY_FP(MY_FP_SEG(BUFFER), y*40 + 0x4000), MY_FP(screenseg, y*48+4 + __djgpp_conventional_base, 40);
	}
	outpw(GC_INDEX, GC_READMAP + 3 * 256);
	for (y=0; y<200; y++)
	{
		_fmemcpy(MY_FP(MY_FP_SEG(BUFFER), y*40 + 0x6000), MY_FP(screenseg, y*48+4 + __djgpp_conventional_base, 40);
	}
	SaveFile("KEENSCRN.PIC", BUFFER, 0x8000);
#undef BUFFER
}
#endif
