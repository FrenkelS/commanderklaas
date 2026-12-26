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
// Tandy 1000 320x200 16 colors
//
////////////////////////////////////////////////////////////////////

#include <bios.h>
#include <conio.h>
#include <dos.h>

#include "keendef.h"

void huge *addHugePointer(void huge *ptr, int32_t size);
segment_t Z_MallocSeg(uint32_t size);


#define SCREENWIDTH_TANDY	160
#define SCREENWIDTH			(SCREENWIDTH_TANDY / 20 * 24)

#define PIXELS_PER_BYTE 2
#define CHAR_SIZE (( 8 / PIXELS_PER_BYTE) *  8)
#define TILE_SIZE ((16 / PIXELS_PER_BYTE) * 16)
#define TILE_SIZE_IN_PARAGRAPHS (TILE_SIZE / 16)

#define NUMBANKS 4


typedef struct {
	int width;
	int height;
	uint8_t far *shape;
} pictypetandy;

static pictypetandy pictabletandy[NUMPICS];


typedef struct {
	int width;
	int height;
	uint8_t far *shape;
	uint8_t far *mask;
} spritetypetandy;

static spritetypetandy spritetabletandy[NUMSPRITES];


static segment_t oldtiles[BIGPORTSIZE];


static const uint8_t colors[4][17]=
{{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
 {0,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,3},
 {0,0,0,0,0,0,0,0,8,9,10,11,12,13,14,15,3},
 {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,3}};


static uint8_t far *chars;		// 8*8 tileset
static pictype huge *pictable;

static boolean renderDirect;

static uint8_t far *screenptr;
static uint8_t far *drawptr;	// back buffer


#define MAXTILES 700
static segment_t tile_anim0[MAXTILES], tile_anim1[MAXTILES], tile_anim2[MAXTILES], tile_anim3[MAXTILES];

static segment_t *animtabletable[4] =
{
	tile_anim0, tile_anim1, tile_anim2, tile_anim3
};

static segment_t *animtable;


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
	int i;

	for (i = 0; i < 16; i++)
	{
		outp(0x3da, 0x10 + i);
		outp(0x3de, pal[i]);
	}
}


void SetBorderColor(uint8_t borderColor)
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

	drawptr = Z_MallocPtr(SCREENWIDTH * 264u);

	renderDirect = true;
}


static void planar2chunky(uint8_t huge *dst, uint8_t far *src, int32_t planesize, size_t n)
{
	uint8_t far *bptr = src;
	uint8_t far *gptr = addHugePointer(bptr, planesize);
	uint8_t far *rptr = addHugePointer(gptr, planesize);
	uint8_t far *iptr = addHugePointer(rptr, planesize);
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

			*dst = ch | cl;
			dst = increaseHugePointer(dst);

			b <<= 2;
			g <<= 2;
			r <<= 2;
			i <<= 2;
		}
	}
}


static void planar2chunkymasked(uint8_t far *dst, uint8_t far *src, size_t n)
{
	size_t j;
	int tb;

	for (j = 0; j < n; j++)
	{
		uint8_t m = *src++;

		for (tb = 0; tb < 4; tb++)
		{
			uint8_t ch = m & 0x80 ? 0xf0 : 0;
			uint8_t cl = m & 0x40 ? 0x0f : 0;

			*dst++ = ch | cl;

			m <<= 2;
		}
	}
}


static boolean canSpriteBeSmaller(unsigned int i)
{
	int c = 0;
	int m = 0xff;
	int y;

	for (y = 0; y < spritetabletandy[i].height; y++)
	{
		c |= spritetabletandy[i].shape[y * spritetabletandy[i].width + spritetabletandy[i].width - 1];
		m &= spritetabletandy[i].mask[ y * spritetabletandy[i].width + spritetabletandy[i].width - 1];
	}

	return c == 0 && m == 0xff;
}


static void makeSpriteSmaller(unsigned int i)
{
	uint8_t far *oldshape = spritetabletandy[i].shape;
	uint8_t far *oldmask  = spritetabletandy[i].mask;
	int w, h;
	uint8_t far *srcs;
	uint8_t far *srcm;
	uint8_t far *dsts;
	uint8_t far *dstm;

	spritetabletandy[i].width--;
	spritetabletandy[i].shape = Z_MallocPtr(spritetabletandy[i].width * spritetabletandy[i].height);
	spritetabletandy[i].mask  = Z_MallocPtr(spritetabletandy[i].width * spritetabletandy[i].height);

	w = spritetabletandy[i].width;

	srcs = oldshape;
	srcm = oldmask;
	dsts = spritetabletandy[i].shape;
	dstm = spritetabletandy[i].mask;

	for (h = 0; h < spritetabletandy[i].height; h++)
	{
		_fmemcpy(dsts, srcs, w);
		_fmemcpy(dstm, srcm, w);
		dsts += w;
		dstm += w;
		srcs += w + 1;
		srcm += w + 1;
	}

	Z_FreePtr(oldshape);
	Z_FreePtr(oldmask);
}


////////////////////////////////////////////////////////////////////
//
// LoadGraphics
//
////////////////////////////////////////////////////////////////////

void LoadGraphics(void)
{
	char filename[13];
	grheadtype far *grhead;
	unsigned int i;
	void huge *latchbuffer;
	segment_t tileseg;		// 16*16 tileset
	void huge *spritebuffer;

	strcpy(filename, "EGAHEAD.");
	strcat(filename, _extension);

	grhead = (grheadtype far*)bloadin(filename);

	strcpy(filename, "EGALATCH.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (grhead->compression)
		latchbuffer = bloadinLZW(filename);
	else
#endif
		latchbuffer = bloadin(filename);

	chars = Z_MallocPtr(grhead->numTile8s * CHAR_SIZE);
	planar2chunky(&chars[0], MY_FP(MY_FP_SEG(latchbuffer) + grhead->offTile8s / 16, 0), grhead->latchsize, grhead->numTile8s * (8 / 8) * 8);

	tileseg = Z_MallocSeg((uint32_t)grhead->numTile16s * TILE_SIZE);
	planar2chunky(MY_FP(tileseg, 0), MY_FP(MY_FP_SEG(latchbuffer) + grhead->offTile16s / 16, 0), grhead->latchsize, grhead->numTile16s * (16 / 8) * 16);

	pictable = MY_FP(MY_FP_SEG(grhead), grhead->picinfoOff);

	for (i = 0; i < grhead->numPics; i++)
	{
		pictabletandy[i].width  = pictable[i].width * 8 / PIXELS_PER_BYTE;
		pictabletandy[i].height = pictable[i].height;
		pictabletandy[i].shape  = Z_MallocPtr(pictabletandy[i].width * pictabletandy[i].height);
		planar2chunky(pictabletandy[i].shape, MY_FP(MY_FP_SEG(latchbuffer) + grhead->offPics / 16, pictable[i].shapeoff), grhead->latchsize, pictable[i].width * pictable[i].height);
	}

	// latch buffer is no longer needed:
	Z_FreePtr(latchbuffer);

	SetGraphicsMode();

	// set border color to (dark) cyan:
	SetBorderColor(3);

	// display the "ONE MOMENT" pic while we're loading the remaining graphics:
	DrawPic(15 + (2 * 16 / 8), 76, ONEMOMENPIC);

	strcpy(filename, "EGASPRIT.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (grhead->compression)
		spritebuffer = bloadinLZW(filename);
	else
#endif
		spritebuffer = bloadin(filename);

	spritetable = MY_FP(MY_FP_SEG(grhead), grhead->sprinfoOff);

	for (i = 0; i < grhead->numSprites; i++)
	{
		spritetabletandy[i].width  = spritetable[i * 4].width * 8 / PIXELS_PER_BYTE;
		spritetabletandy[i].height = spritetable[i * 4].height;
		spritetabletandy[i].shape  = Z_MallocPtr(spritetabletandy[i].width * spritetabletandy[i].height);
		spritetabletandy[i].mask   = Z_MallocPtr(spritetabletandy[i].width * spritetabletandy[i].height);
		planar2chunky(spritetabletandy[i].shape, MY_FP(MY_FP_SEG(spritebuffer) + spritetable[i * 4].shapeseg, spritetable[i * 4].shapeoff), grhead->spritesize, spritetable[i * 4].width * spritetable[i * 4].height);
		planar2chunkymasked(spritetabletandy[i].mask, addHugePointer(MY_FP(MY_FP_SEG(spritebuffer) + spritetable[i * 4].shapeseg, spritetable[i * 4].shapeoff), 4 * grhead->spritesize), spritetable[i * 4].width * spritetable[i * 4].height);

		while (canSpriteBeSmaller(i))
		{
			makeSpriteSmaller(i);
		}
	}

	Z_FreePtr(spritebuffer);

	for (i = 0; i < grhead->numTile16s; i++)
	{
		switch (nexttile[i])
		{
		case 1:
			tile_anim0[i] = tile_anim1[i] = tile_anim2[i] = tile_anim3[i] = tileseg + i * TILE_SIZE_IN_PARAGRAPHS;
			break;

		case 2:
			tile_anim0[i] = tile_anim2[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim1[i] = tile_anim3[i] = tileseg + (i + 1) * TILE_SIZE_IN_PARAGRAPHS;
			i++;
			tile_anim0[i] = tile_anim2[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim1[i] = tile_anim3[i] = tileseg + (i - 1) * TILE_SIZE_IN_PARAGRAPHS;
			break;

		case 4:
			tile_anim0[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim1[i] = tileseg + (i + 1) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim2[i] = tileseg + (i + 2) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim3[i] = tileseg + (i + 3) * TILE_SIZE_IN_PARAGRAPHS;
			i++;
			tile_anim0[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim1[i] = tileseg + (i + 1) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim2[i] = tileseg + (i + 2) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim3[i] = tileseg + (i - 1) * TILE_SIZE_IN_PARAGRAPHS;
			i++;
			tile_anim0[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim1[i] = tileseg + (i + 1) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim2[i] = tileseg + (i - 2) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim3[i] = tileseg + (i - 1) * TILE_SIZE_IN_PARAGRAPHS;
			i++;
			tile_anim0[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim1[i] = tileseg + (i - 3) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim2[i] = tileseg + (i - 2) * TILE_SIZE_IN_PARAGRAPHS;
			tile_anim3[i] = tileseg + (i - 1) * TILE_SIZE_IN_PARAGRAPHS;
			break;
		}
	}
}


////////////////////////////////////////////////////////////////////
//
// Fade screen out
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
// Fade screen in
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

	if (renderDirect)
	{
		for (h = 0; h < pictabletandy[picnum].height; h++)
		{
			uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_TANDY + (ycoord & (NUMBANKS - 1)) * 0x2000 + xcoord * 8 / PIXELS_PER_BYTE - (2 * 16 / PIXELS_PER_BYTE) + __djgpp_conventional_base);
			_fmemcpy(dst, src, pictabletandy[picnum].width);
			src += pictabletandy[picnum].width;
			ycoord++;
		}
	}
	else
	{
		uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / PIXELS_PER_BYTE];

		for (h = 0; h < pictabletandy[picnum].height; h++)
		{
			_fmemcpy(dst, src, pictabletandy[picnum].width);
			dst += SCREENWIDTH;
			src += pictabletandy[picnum].width;
		}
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
	uint8_t far *src = &chars[charnum * CHAR_SIZE];

	if (renderDirect)
	{
		for (h = 0; h < 8; h++)
		{
			uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_TANDY + (ycoord & (NUMBANKS - 1)) * 0x2000 + xcoord * 8 / PIXELS_PER_BYTE - (2 * 16 / PIXELS_PER_BYTE) + __djgpp_conventional_base);
			_fmemcpy(dst, src, 8 / PIXELS_PER_BYTE);
			src += 8 / PIXELS_PER_BYTE;
			ycoord++;
		}
	}
	else
	{
		uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / PIXELS_PER_BYTE];

		for (h = 0; h < 8; h++)
		{
			_fmemcpy(dst, src, 8 / PIXELS_PER_BYTE);
			dst += SCREENWIDTH;
			src += 8 / PIXELS_PER_BYTE;
		}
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
	int w, h;
	int spriteindex = spritenum >> 2;
	int spriteshift = spritenum & 3; 
	uint8_t far *src = spritetabletandy[spriteindex].shape;
	uint8_t far *msk = spritetabletandy[spriteindex].mask;

	// renderDirect
	for (h = 0; h < spritetabletandy[spriteindex].height; h++)
	{
		uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_TANDY + (ycoord & (NUMBANKS - 1)) * 0x2000 + xcoord * 8 / PIXELS_PER_BYTE + spriteshift - (2 * 16 / PIXELS_PER_BYTE) + __djgpp_conventional_base);

		for (w = 0; w < spritetabletandy[spriteindex].width; w++)
		{
			*dst = (*dst & *msk) | *src;
			src++;
			msk++;
			dst++;
		}
		ycoord++;
	}
}


static void DrawSpriteNotDirect(int xcoord, int ycoord, int spritenum)
{
	int w, h;
	int spriteindex = spritenum >> 2;
	int spriteshift = spritenum & 3; 
	uint8_t far *src = spritetabletandy[spriteindex].shape;
	uint8_t far *msk = spritetabletandy[spriteindex].mask;
	uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / PIXELS_PER_BYTE + spriteshift];

	// !renderDirect
	for (h = 0; h < spritetabletandy[spriteindex].height; h++)
	{
		for (w = 0; w < spritetabletandy[spriteindex].width; w++)
		{
			*dst = (*dst & *msk) | *src;
			src++;
			msk++;
			dst++;
		}
		dst += SCREENWIDTH - spritetabletandy[spriteindex].width;
	}
}


//=============
//
// DrawTile (int xcoord, int ycoord, int tilenum)
//
// xcoord in bytes, ycoord in pixels
//
//=============

void DrawTile(int xcoord, int ycoord, int tilenum)
{
	int h;
	uint8_t far *src = MY_FP(animtable[tilenum], 0); // convert tile number to memory address (and handle animation)

	// renderDirect
	// start drawing
	for (h = 0; h < 16; h++)
	{
		uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_TANDY + (ycoord & (NUMBANKS - 1)) * 0x2000 + xcoord * 8 / PIXELS_PER_BYTE - (2 * 16 / PIXELS_PER_BYTE) + __djgpp_conventional_base);
		_fmemcpy(dst, src, 16 / PIXELS_PER_BYTE);
		src += 16 / PIXELS_PER_BYTE;
		ycoord++;
	}
}


static void DrawTileNotDirect(int xcoord, int ycoord, int tilenum)
{
	int h;
	uint8_t far *src = MY_FP(animtable[tilenum], 0); // convert tile number to memory address (and handle animation)
	uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / PIXELS_PER_BYTE]; // screen destination

	// !renderDirect
	// start drawing
	for (h = 0; h < 16; h++)
	{
		_fmemcpy(dst, src, 16 / PIXELS_PER_BYTE);
		dst += SCREENWIDTH;
		src += 16 / PIXELS_PER_BYTE;
	}
}


static void DrawTile16(segment_t si, unsigned int di)
{
	int h;
	uint8_t far *src = MY_FP(si, 0);
	uint8_t far *dst = &drawptr[di];

	for (h = 0; h < 16; h++)
	{
		_fmemcpy(dst, src, 16 / PIXELS_PER_BYTE);
		dst += SCREENWIDTH;
		src += 16 / PIXELS_PER_BYTE;
	}
}


static void DrawPage(uint16_t far *viewporttoplefttile)
{
	int h;
	int w;
	int _tileoff = 0;
	unsigned int _drawoff = 0;

	for (h = 0; h < PORTTILESHIGH; h++)
	{
		for (w = 0; w < PORTTILESWIDE; w++)
		{
			segment_t si = animtable[viewporttoplefttile[_tileoff]];
			if (si != oldtiles[_tileoff])
			{
				oldtiles[_tileoff] = si;
				DrawTile16(si, 2 * 16 * SCREENWIDTH + 2 * (16 / PIXELS_PER_BYTE) + _drawoff);
			}
			_tileoff++;
			_drawoff += (16 / PIXELS_PER_BYTE);
		}
		viewporttoplefttile += mapwwide - PORTTILESWIDE;
		_drawoff += 16 * SCREENWIDTH - (16 / PIXELS_PER_BYTE) * PORTTILESWIDE;
	}
}


void clearPageCounter(void)
{
	// Do nothing
}


//====================
//
// VidRefresh
//
//====================

static void VidRefresh(int pox, int poy)
{
	unsigned int i;
	unsigned int screenstart;
	uint16_t far *viewporttoplefttile;
	uint8_t far *src;
	uint8_t far *dst;

	renderDirect = false;

	// VidInitDraw
	screenstart  = 2 * (16 / PIXELS_PER_BYTE);
	screenstart += (pox & 15) / PIXELS_PER_BYTE;
	screenstart += (poy & 15) * SCREENWIDTH + SCREENWIDTH * 2 * 16;


	viewporttoplefttile = &mapplane[0][(poy >> 4) * mapwwide + (pox >> 4)];

	animtable = animtabletable[((getTimecountAsUint16_t() >> cyclespeed) & 6) >> 1];

//
// refresh background tiles
//
	DrawPage(viewporttoplefttile);

	screenptr = &drawptr[0];

//
// draw sprites (if any)
//
	for (i = 0; i < spritesshown; i++)
	{
		DrawSpriteNotDirect(spritelist[i].x, spritelist[i].y, spritelist[i].num);
	}

//
// draw foreground tiles (if any)
//
	for (i = 0; i < tilesshown; i++)
	{
		DrawTileNotDirect(tilelist[i].x, tilelist[i].y, tilelist[i].num);
	}

//
// run user refresh vector (if not NULL)
//
	screenptr = &drawptr[screenstart & ~((16 * 8 / PIXELS_PER_BYTE) - 1)];
	if (uservect != NULL)
	{
		uservect();
	}


//
// blit buffer
//
	src = &drawptr[screenstart];
	dst = MY_FP(0xb800, 0 + __djgpp_conventional_base);

	for (i = 0; i < 200 / NUMBANKS; i++)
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

	renderDirect = true;
}


/*
=====================
=
= RF_Refresh
=
=====================
*/

void RF_Refresh(void)
{
	register int16_t *ptr;

	VidRefresh(originx >> 8, originy >> 8);
	ptr = coverlist;

	while (ptr < coverlistptr)
	{
		oldtiles[*ptr] = -1;
		ptr++;
	}
}


//====================
//
// RF_ForceRefresh
// Forces refresh to redraw all tiles
//
//====================

void RF_ForceRefresh(void)
{
	memset(oldtiles, 0xff, sizeof(oldtiles));
}


void DoDrawPicFile(void far *buffer)
{
	int ycoord;

	uint8_t far *bptr = buffer;
	uint8_t far *gptr = bptr + 0x2000;
	uint8_t far *rptr = gptr + 0x2000;
	uint8_t far *iptr = rptr + 0x2000;

	unsigned int screenstart = 2 * (16 / PIXELS_PER_BYTE) + SCREENWIDTH * 2 * 16;
	screenptr = &drawptr[screenstart & ~((16 * 8 / PIXELS_PER_BYTE) - 1)];

	for (ycoord = 0; ycoord < 200; ycoord++)
	{
		int w;
		uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_TANDY + (ycoord & (NUMBANKS - 1)) * 0x2000 + __djgpp_conventional_base);

		for (w = 0; w < 320 / 8; w++)
		{
			int tb;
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
	uint8_t far *src;
	uint8_t far *dst;
	int bank;
	uint16_t blocksize;
	const uint16_t constblocksize = ((maxY - minY) * 8 / NUMBANKS) * SCREENWIDTH_TANDY;

	switch (dir)
	{
	case 0:	// move graphics down (scroll up)
		minY *= SCREENWIDTH_TANDY * 8 / NUMBANKS;

		for (bank = 0; bank < NUMBANKS; bank++)
		{
			src = MY_FP(0xb800 + bank * 0x200, minY + SCREENWIDTH_TANDY * 8 / NUMBANKS + __djgpp_conventional_base);
			dst = MY_FP(0xb800 + bank * 0x200, minY + __djgpp_conventional_base);
			blocksize = constblocksize;
			while (blocksize--)
			{
				*dst++ = *src++;
			}
		}
		break;

	case 1:	// move graphics up (scroll down)
		maxY *= SCREENWIDTH_TANDY * 8 / NUMBANKS;
		maxY += SCREENWIDTH_TANDY * 8 / NUMBANKS - 1;

		for (bank = 0; bank < NUMBANKS; bank++)
		{
			src = MY_FP(0xb800 + bank * 0x200, maxY - SCREENWIDTH_TANDY * 8 / NUMBANKS + __djgpp_conventional_base);
			dst = MY_FP(0xb800 + bank * 0x200, maxY + __djgpp_conventional_base);
			blocksize = constblocksize;
			while (blocksize--)
			{
				*dst-- = *src--;
			}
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
