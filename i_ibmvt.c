#include <bios.h>
#include <conio.h>
#include <dos.h>

#include "keendef.h"


#define SCREENWIDTH			192
#define SCREENWIDTH_TANDY	160

#define SC_INDEX	0x3C4
#define SC_MAPMASK	2

#define GC_INDEX	0x3CE
#define GC_READMAP	4
#define GC_MODE		5


typedef struct {
	int width;
	int height;
	uint8_t far *shape;
} pictypetandy;

static pictypetandy pictabletandy[NUMPICS];


static int32_t latchsize;


extern uint16_t spritesshown, picsshown, tilesshown;
extern drawtype spritelist[500], tilelist[100], piclist[10];

extern int16_t oldtiles[BIGPORTSIZE], oldtiles2[BIGPORTSIZE];


static const uint8_t colors[4][17]=
{{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
 {0,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,3},
 {0,0,0,0,0,0,0,0,8,9,10,11,12,13,14,15,3},
 {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,3}};


spritetype image;
spritetype huge *spritetable;
static uint8_t far *drawptr;
static uint8_t far *chars;		// 8*8 tileset
static uint8_t far *tiles;		// 16*16 tileset
static pictype huge *pictable;
static segment_t picseg;		// any size picture set
static segment_t egasprites[5];	// spriteptr for each plane

static uint8_t far *screenptr;
static uint8_t far *pageA000;
static uint8_t far *pageA300;

static uint16_t far *viewporttoplefttile;

#define MAXTILES 700
static unsigned int tile_anim0[MAXTILES], tile_anim1[MAXTILES], tile_anim2[MAXTILES], tile_anim3[MAXTILES];

static unsigned int *animtabletable[4] =
{
	tile_anim0, tile_anim1, tile_anim2, tile_anim3
};

static unsigned int *animtable;


static boolean isTandy(void)
{
	uint8_t far* fp;

	__djgpp_nearptr_enable();

	fp = MY_FP(0xffff, 0x000e + __djgpp_conventional_base);

	if (*fp == 0xff)
	{
		fp = MY_FP(0xfc00, 0 + __djgpp_conventional_base);
		if (*fp == 0x21)
			return true;
	}

	return false;
}


void CheckGraphicsCard(void)
{
	if (isTandy())
	{
		puts("Tandy graphics hardware detected");
	}
	else
	{
		int i;
		puts("Hey, I don't see Tandy graphics hardware here!  Do you want to run the program ");
		puts("anyway (Y = go ahead, N = quit to dos) ?");
		ClearKeys();
		i = toupper(bioskey(0) & 0xFF);
		if (i != 'Y')
		{
			exit(1);
		}
	}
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


static void SetGraphicsMode(void)
{
	union REGS regs;

	// start graphics mode:
	regs.h.ah = 0;
	regs.h.al = 9;
	int86(0x10, &regs, &regs);

	pageA000 = Z_MallocPtr(SCREENWIDTH * 256u);
	pageA300 = Z_MallocPtr(SCREENWIDTH * 256u);
}


static void planar2chunky(uint8_t far *dst, uint8_t far *src, size_t n)
{
	uint8_t far *bptr = src;
	uint8_t far *gptr = addHugePointer(bptr, latchsize);
	uint8_t far *rptr = addHugePointer(gptr, latchsize);
	uint8_t far *iptr = addHugePointer(rptr, latchsize);
	size_t j;
	int tb;

	for (j = 0; j < n; j++)
	{
		uint8_t b = *bptr++;
		uint8_t g = *gptr++;
		uint8_t r = *rptr++;
		uint8_t i = *iptr++;

		for (tb = 0; tb < 4; tb++)
		{
			uint8_t ch = ((b & 0x80) >> 3)
			           | ((g & 0x80) >> 2)
			           | ((r & 0x80) >> 1)
			           | ((i & 0x80) >> 0);

			uint8_t cl = ((b & 0x40) >> 6)
			           | ((g & 0x40) >> 5)
			           | ((r & 0x40) >> 4)
			           | ((i & 0x40) >> 3);

			*dst++ = ch | cl;

			b <<= 2;
			g <<= 2;
			r <<= 2;
			i <<= 2;
		}
	}
}


////////////////////////////////////////////////////////////////////
//
// LoadGraphics
//
////////////////////////////////////////////////////////////////////

#define TILE_SIZE ((16 / 2) * 16)

static void DrawPicDirect(int xcoord, int ycoord, int picnum);

void LoadGraphics(void)
{
	char filename[13];
	grheadtype far *grhead;
	int i;
	void huge *latchbuffer;
	void huge *spritebuffer;

	strcpy(filename, "EGAHEAD.");
	strcat(filename, _extension);

	grhead = (grheadtype far*)bloadin(filename);
	latchsize = grhead->latchsize;
	spritetable = MY_FP(MY_FP_SEG(grhead), grhead->sprinfoOff);

	strcpy(filename, "EGALATCH.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (grhead->compression)
		latchbuffer = bloadinLZW(filename);
	else
#endif
		latchbuffer = bloadin(filename);

	chars = Z_MallocPtr(grhead->numTile8s * (8 / 2) * 8);
	planar2chunky(&chars[0], MY_FP(MY_FP_SEG(latchbuffer) + grhead->offTile8s / 16, 0), grhead->numTile8s * (8 / 2) * 8 / 4);

	tiles = Z_MallocPtr(grhead->numTile16s * TILE_SIZE);
	planar2chunky(&tiles[0], MY_FP(MY_FP_SEG(latchbuffer) + grhead->offTile16s / 16, 0), grhead->numTile16s * TILE_SIZE / 4);

	pictable = MY_FP(MY_FP_SEG(grhead), grhead->picinfoOff);

	for (i = 0; i < grhead->numPics; i++)
	{
		pictabletandy[i].width  = pictable[i].width * 8 / 2;
		pictabletandy[i].height = pictable[i].height;
		pictabletandy[i].shape  = Z_MallocPtr(pictabletandy[i].width * pictabletandy[i].height);
		planar2chunky(pictabletandy[i].shape, MY_FP(MY_FP_SEG(latchbuffer) + grhead->offPics / 16, pictable[i].shapeoff), pictable[i].width * pictable[i].height);
	}

	// latch buffer is no longer needed:
	Z_FreePtr(latchbuffer);

	SetGraphicsMode();

	// set border color to (dark) cyan:
	SetBorderColor(3);

	// display the "ONE MOMENT" pic while we're loading the remaining graphics:
	DrawPicDirect(15, 76, ONEMOMENPIC);

	strcpy(filename, "EGASPRIT.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (grhead->compression)
		spritebuffer = bloadinLZW(filename);
	else
#endif
		spritebuffer = bloadin(filename);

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
	int h;
	uint8_t far *src = pictabletandy[picnum].shape;
	uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / 2];

	for (h = 0; h < pictabletandy[picnum].height; h++)
	{
		_fmemcpy(dst, src, pictabletandy[picnum].width);
		dst += SCREENWIDTH;
		src += pictabletandy[picnum].width;
	}
}


void DrawPicDirect(int xcoord, int ycoord, int picnum)
{
	int h;
	uint8_t far *src = pictabletandy[picnum].shape;
	uint8_t far *dst = MY_FP(0xb800, ycoord * SCREENWIDTH_TANDY / 4 + xcoord * 8 / 2 + __djgpp_conventional_base);

	for (h = 0; h < pictabletandy[picnum].height / 4; h++)
	{
		_fmemcpy(dst, src, pictabletandy[picnum].width);
		dst += 0x2000;
		src += pictabletandy[picnum].width;

		_fmemcpy(dst, src, pictabletandy[picnum].width);
		dst += 0x2000;
		src += pictabletandy[picnum].width;

		_fmemcpy(dst, src, pictabletandy[picnum].width);
		dst += 0x2000;
		src += pictabletandy[picnum].width;

		_fmemcpy(dst, src, pictabletandy[picnum].width);
		dst -= 0x6000 - SCREENWIDTH_TANDY;
		src += pictabletandy[picnum].width;
	}
}


////////////////////////////////////////////////////////////////////
//
// Fade EGA screen out
//
////////////////////////////////////////////////////////////////////

void FadeOut(void)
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


////////////////////////////////////////////////////////////////////
//
// Fade EGA screen in
//
////////////////////////////////////////////////////////////////////

void FadeIn(void)
{
	WaitVBL(1);

	SetPalette(&colors[0][0]);

	WaitVBL(8);

	SetPalette(&colors[1][0]);

	WaitVBL(8);

	SetPalette(&colors[3][0]);
}


static void DrawTile16(unsigned int si, unsigned int di)
{
	int h;
	uint8_t far *src = &tiles[si];
	uint8_t far *dst = &drawptr[di];

	for (h = 0; h < 16; h++)
	{
		_fmemcpy(dst, src, 16 / 2);
		dst += SCREENWIDTH;
		src += 16 / 2;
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
				DrawTile16(si, 2 * 16 * SCREENWIDTH + 2 * (16 / 2) + _drawoff);
			}
			_tileoff++;
			_drawoff += (16 / 2);
		}
		viewporttoplefttile += mapwwide - PORTTILESWIDE;
		_drawoff += 16 * SCREENWIDTH - (16 / 2) * PORTTILESWIDE;
	}
}


//====================
//
// VidRefresh
//
//====================

void VidRefresh(int ox, int oy)
{
	unsigned int screenstart;
	int screenpan;
	unsigned int i;
	uint8_t far *src;
	uint8_t far *dst;

	// VidInitDraw
	screenstart = 2 * (16 / 2);
	if (ox & 8) // scrolled more than 8 pixels to the right?
		screenstart += (16 / 2) / 2;

	screenpan = ox & 7;

	EGApage ^= 1;
	drawptr = EGApage == 0 ? pageA000 : pageA300;

	screenstart += (oy & 15) * SCREENWIDTH + SCREENWIDTH * 2 * 16;
	screenstart += screenpan / 2;


	viewporttoplefttile = &mapplane[0][(oy >> 4) * mapwwide + (ox >> 4)];

	animtable = animtabletable[((getTimecountAsUint16_t() >> cyclespeed) & 6) >> 1];

//
// refresh background tiles
//
	DrawPage();

	screenptr = drawptr;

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
	screenptr = &drawptr[screenstart & 0xffc0];
	if (uservect != NULL)
	{
		uservect();
	}


//
// page flip
//

	src = &drawptr[screenstart];
	dst = MY_FP(0xb800, 0 + __djgpp_conventional_base);

	for (i = 0; i < 200 / 4; i++)
	{
		_fmemcpy(dst, src, SCREENWIDTH_TANDY);
		dst += 0x2000;
		src += SCREENWIDTH;

		_fmemcpy(dst, src, SCREENWIDTH_TANDY);
		dst += 0x2000;
		src += SCREENWIDTH;

		_fmemcpy(dst, src, SCREENWIDTH_TANDY);
		dst += 0x2000;
		src += SCREENWIDTH;

		_fmemcpy(dst, src, SCREENWIDTH_TANDY);
		dst -= 0x6000 - SCREENWIDTH_TANDY;
		src += SCREENWIDTH;
	}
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
	int h;
	uint8_t far *src = &chars[charnum * (8 / 2) * 8];
	uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / 2];

	for (h = 0; h < 8; h++)
	{
		_fmemcpy(dst, src, 8 / 2);
		dst += SCREENWIDTH;
		src += 8 / 2;
	}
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
// TODO DrawSprite

//	int plane = 0;
//
//	unsigned char far *d = MY_FP(screenseg, ylookup[ycoord] + xcoord + __djgpp_conventional_base);
//	unsigned char far *m = MY_FP(egasprites[4], spritetable[spritenum].shapeoff);
//
//	outpw(GC_INDEX, GC_MODE); // write mode 0
//
//	for (plane = 0; plane < 4; plane++)
//	{
//		// draw the plane's data
//		int h = spritetable[spritenum].height;
//
//		unsigned char far *msk = m;
//		unsigned char far *src = MY_FP(egasprites[plane], spritetable[spritenum].shapeoff);
//		volatile unsigned char far *dst = d;
//
//		outp(GC_INDEX, GC_READMAP);
//		outp(GC_INDEX + 1, plane);
//
//		outp(SC_INDEX, SC_MAPMASK);
//		outp(SC_INDEX + 1, 1 << plane);
//
//		while (h--)
//		{
//			int w = spritetable[spritenum].width; // 1 <= w <= 8
//			while (w--)
//			{
//				*dst = (*dst & *msk) | *src;
//				src++;
//				msk++;
//				dst++;
//			}
//			dst += SCREENWIDTH - spritetable[spritenum].width;
//		}
//	}
//
////
//// drawing done
////
//	outpw(GC_INDEX, GC_MODE + 1 * 256); // write mode 1
//	outpw(SC_INDEX, SC_MAPMASK + 15 * 256);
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
		int h;

		unsigned char far *src = &tiles[animtable[tilenum]]; // convert tile number to memory address (and handle animation)
		unsigned char far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / 2]; // screen destination

		// start drawing
		for (h = 0; h < 16; h++)
		{
			_fmemcpy(dst, src, 16 / 2);
			dst += SCREENWIDTH;
			src += 16 / 2;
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
Quit("Implement me: %i", __LINE__);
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
Quit("Implement me: %i", __LINE__);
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
		//_fmemcpy(MY_FP(screenseg, screenoff + __djgpp_conventional_base), MY_FP(segBlue,      picoff), 40);

		outpw(SC_INDEX, SC_MAPMASK + 2 * 256);
		//_fmemcpy(MY_FP(screenseg, screenoff + __djgpp_conventional_base), MY_FP(segGreen,     picoff), 40);

		outpw(SC_INDEX, SC_MAPMASK + 4 * 256);
		//_fmemcpy(MY_FP(screenseg, screenoff + __djgpp_conventional_base), MY_FP(segRed,       picoff), 40);

		outpw(SC_INDEX, SC_MAPMASK + 8 * 256);
		//_fmemcpy(MY_FP(screenseg, screenoff + __djgpp_conventional_base), MY_FP(segIntensity, picoff), 40);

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
Quit("Implement me: %i", __LINE__);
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

		//src = MY_FP(screenseg, minY + SCREENWIDTH * 8 + __djgpp_conventional_base);
		//dst = MY_FP(screenseg, minY + __djgpp_conventional_base);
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

		//src = MY_FP(screenseg, maxY - SCREENWIDTH * 8 + __djgpp_conventional_base);
		//dst = MY_FP(screenseg, maxY + __djgpp_conventional_base);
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
