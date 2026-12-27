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
// CGA 320x200 4 colors
//
////////////////////////////////////////////////////////////////////

#include <bios.h>
#include <conio.h>
#include <dos.h>

#include "keendef.h"

void huge *addHugePointer(void huge *ptr, int32_t size);
segment_t Z_MallocSeg(uint32_t size);


#define SCREENWIDTH_CGA	80
#define SCREENWIDTH		(SCREENWIDTH_CGA / 20 * 24)

#define PIXELS_PER_BYTE 4
#define CHAR_SIZE (( 8 / PIXELS_PER_BYTE) *  8)
#define TILE_SIZE ((16 / PIXELS_PER_BYTE) * 16)
#define TILE_SIZE_IN_PARAGRAPHS (TILE_SIZE / 16)

#define NUMBANKS 2


typedef struct {
	int width;
	int height;
	uint8_t far *shape;
} pictypecga;

static pictypecga pictablecga[NUMPICS];


typedef struct {
	int width;
	int height;
	uint8_t far *shape;
	uint8_t far *mask;
} spritetypecga;

static spritetypecga spritetablecga[NUMSPRITES * 2];


static segment_t oldtiles[BIGPORTSIZE];


static const uint8_t ega2cga[16] =
{
	0, // black         0x000000
	0, // blue          0x0000AA
	0, // green         0x00AA00
	1, // cyan          0x00AAAA
	2, // red           0xAA0000
	0, // magenta       0xAA00AA
	2, // brown         0xAA5500
	1, // light gray    0xAAAAAA
	1, // dark gray     0x555555
	1, // light blue    0x5555FF
	2, // light green   0x55FF55
	1, // light cyan    0x55FFFF
	2, // light red     0xFF5555
	2, // light magenta 0xFF55FF
	3, // yellow        0xFFFF55
	3  // white         0xFFFFFF
};


static uint8_t far *chars;		// 8*8 tileset
static pictype huge *pictable;

static boolean renderDirect;

static uint8_t far *screenptr;
static uint8_t far *drawptr;	// back buffer


typedef enum {NOcard,MDAcard,CGAcard,PCjr,Tandy,EGAcard,MCGAcard,VGAcard} cardtype;

static cardtype videocard;


#define MAXTILES 700
static segment_t tile_anim0[MAXTILES], tile_anim1[MAXTILES], tile_anim2[MAXTILES], tile_anim3[MAXTILES];

static segment_t *animtabletable[4] =
{
	tile_anim0, tile_anim1, tile_anim2, tile_anim3
};

static segment_t *animtable;


static cardtype VideoID(void)
{
	union REGS regs;
	uint8_t far* fp;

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

	regs.h.ah = 0x0f;
	int86(0x10, &regs, &regs);
	if (regs.h.al == 7)
		return MDAcard;

	fp = MY_FP(0xffff, 0x000e + __djgpp_conventional_base);
	if (*fp == 0xfd)
		return PCjr;

	if (*fp == 0xff)
	{
		fp = MY_FP(0xfc00, 0 + __djgpp_conventional_base);
		if (*fp == 0x21)
			return Tandy;
	}

	return CGAcard;
}


void CheckGraphicsCard(void)
{
	videocard = VideoID();
	if (videocard == CGAcard)
	{
		puts("CGA card detected");
	}
	else if (videocard != MDAcard)
	{
		puts("CGA compatible card detected");
	}
	else
	{
		int i;
		puts("Hey, I don't see a CGA here!  Do you want to run the program ");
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
	UNUSED(pal);
	Quit("Implement me: SetPalette");
}


static void I_SetPaletteNonCGA(uint8_t paletteRegisterNumber, uint8_t color)
{
	union REGS regs;

	if (color > 7)
		color |= 0x10;

	regs.h.ah = 0x10;
	regs.h.al = 0x00;
	regs.h.bl = paletteRegisterNumber;
	regs.h.bh = color;
	int86(0x10, &regs, &regs);
}


void SetBorderColor(uint8_t borderColor)
{
	if (borderColor == 3)
		borderColor = 0;

	if (videocard == CGAcard)
	{
		outp(0x3d9, borderColor | 0x10);
	}
	else
	{
		I_SetPaletteNonCGA(0, borderColor);
	}
}


static void SetGraphicsMode(void)
{
	union REGS regs;

	__djgpp_nearptr_enable();

	// start graphics mode:
	regs.h.ah = 0;
	regs.h.al = 4;
	int86(0x10, &regs, &regs);

	if (videocard == CGAcard)
	{
		outp(0x3d8, 0x0e); // mode control: 320x200 graphics mode, alternate red/cyan/white palette
		outp(0x3d9, 0x10); // color control: brighter version of the current palette
	}
	else
	{
		I_SetPaletteNonCGA(2, 12);
	}

	drawptr = Z_MallocPtr(SCREENWIDTH * 264u);

	renderDirect = true;
}


static void planar2chunky(uint8_t far *dst, uint8_t far *src, int32_t planesize, size_t n)
{
	uint8_t far *bptr = src;
	uint8_t far *gptr = addHugePointer(bptr, planesize);
	uint8_t far *rptr = addHugePointer(gptr, planesize);
	uint8_t far *iptr = addHugePointer(rptr, planesize);
	size_t j;
	int cb;

	for (j = 0; j < n; j++)
	{
		uint8_t b = *bptr++;
		uint8_t g = *gptr++;
		uint8_t r = *rptr++;
		uint8_t i = *iptr++;

		for (cb = 0; cb < 2; cb++)
		{
			uint8_t c3 = ((b & 0x80) >> 7)
			           | ((g & 0x80) >> 6)
			           | ((r & 0x80) >> 5)
			           | ((i & 0x80) >> 4);

			uint8_t c2 = ((b & 0x40) >> 6)
			           | ((g & 0x40) >> 5)
			           | ((r & 0x40) >> 4)
			           | ((i & 0x40) >> 3);

			uint8_t c1 = ((b & 0x20) >> 5)
			           | ((g & 0x20) >> 4)
			           | ((r & 0x20) >> 3)
			           | ((i & 0x20) >> 2);

			uint8_t c0 = ((b & 0x10) >> 4)
			           | ((g & 0x10) >> 3)
			           | ((r & 0x10) >> 2)
			           | ((i & 0x10) >> 1);

			*dst++ = (ega2cga[c3] << 6)
			       | (ega2cga[c2] << 4)
			       | (ega2cga[c1] << 2)
			       | (ega2cga[c0] << 0);

			b <<= 4;
			g <<= 4;
			r <<= 4;
			i <<= 4;
		}
	}
}


static void planar2chunkymasked(uint8_t far *dst, uint8_t far *src, size_t n)
{
	size_t j;
	int cb;

	for (j = 0; j < n; j++)
	{
		uint8_t m = *src++;

		for (cb = 0; cb < 2; cb++)
		{
			uint8_t c3 = m & 0x80 ? 0xc0 : 0;
			uint8_t c2 = m & 0x40 ? 0x30 : 0;
			uint8_t c1 = m & 0x20 ? 0x0c : 0;
			uint8_t c0 = m & 0x10 ? 0x03 : 0;

			*dst++ = c3 | c2 | c1 | c0;

			m <<= 4;
		}
	}
}


static boolean canSpriteBeSmaller(unsigned int i)
{
	int c = 0;
	int m = 0xff;
	int y;

	for (y = 0; y < spritetablecga[i].height; y++)
	{
		c |= spritetablecga[i].shape[y * spritetablecga[i].width + spritetablecga[i].width - 1];
		m &= spritetablecga[i].mask[ y * spritetablecga[i].width + spritetablecga[i].width - 1];
	}

	return c == 0 && m == 0xff;
}


static void makeSpriteSmaller(unsigned int i)
{
	uint8_t far *oldshape = spritetablecga[i].shape;
	uint8_t far *oldmask  = spritetablecga[i].mask;
	int w, h;
	uint8_t far *srcs;
	uint8_t far *srcm;
	uint8_t far *dsts;
	uint8_t far *dstm;

	spritetablecga[i].width--;
	spritetablecga[i].shape = Z_MallocPtr(spritetablecga[i].width * spritetablecga[i].height);
	spritetablecga[i].mask  = Z_MallocPtr(spritetablecga[i].width * spritetablecga[i].height);

	w = spritetablecga[i].width;

	srcs = oldshape;
	srcm = oldmask;
	dsts = spritetablecga[i].shape;
	dstm = spritetablecga[i].mask;

	for (h = 0; h < spritetablecga[i].height; h++)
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
	int w, h;
	uint8_t far *srcs;
	uint8_t far *srcm;
	uint8_t far *dsts;
	uint8_t far *dstm;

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
		pictablecga[i].width  = pictable[i].width * 8 / PIXELS_PER_BYTE;
		pictablecga[i].height = pictable[i].height;
		pictablecga[i].shape  = Z_MallocPtr(pictablecga[i].width * pictablecga[i].height);
		planar2chunky(pictablecga[i].shape, MY_FP(MY_FP_SEG(latchbuffer) + grhead->offPics / 16, pictable[i].shapeoff), grhead->latchsize, pictable[i].width * pictable[i].height);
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
		spritetablecga[i * 2 + 0].width  = spritetable[i * 4].width * 8 / PIXELS_PER_BYTE;
		spritetablecga[i * 2 + 0].height = spritetable[i * 4].height;
		spritetablecga[i * 2 + 0].shape  = Z_MallocPtr(spritetablecga[i * 2 + 0].width * spritetablecga[i * 2 + 0].height);
		spritetablecga[i * 2 + 0].mask   = Z_MallocPtr(spritetablecga[i * 2 + 0].width * spritetablecga[i * 2 + 0].height);
		planar2chunky(spritetablecga[i * 2 + 0].shape, MY_FP(MY_FP_SEG(spritebuffer) + spritetable[i * 4].shapeseg, spritetable[i * 4].shapeoff), grhead->spritesize, spritetable[i * 4].width * spritetable[i * 4].height);
		planar2chunkymasked(spritetablecga[i * 2 + 0].mask, addHugePointer(MY_FP(MY_FP_SEG(spritebuffer) + spritetable[i * 4].shapeseg, spritetable[i * 4].shapeoff), 4 * grhead->spritesize), spritetable[i * 4].width * spritetable[i * 4].height);

		if (canSpriteBeSmaller(i * 2 + 0))
		{
			makeSpriteSmaller(i * 2 + 0);
		}

		// create shifted copy of the sprite
		spritetablecga[i * 2 + 1].width  = spritetablecga[i * 2 + 0].width + 1;
		spritetablecga[i * 2 + 1].height = spritetablecga[i * 2 + 0].height;
		spritetablecga[i * 2 + 1].shape  = Z_MallocPtr(spritetablecga[i * 2 + 1].width * spritetablecga[i * 2 + 1].height);
		spritetablecga[i * 2 + 1].mask   = Z_MallocPtr(spritetablecga[i * 2 + 1].width * spritetablecga[i * 2 + 1].height);

		srcs = spritetablecga[i * 2 + 0].shape;
		srcm = spritetablecga[i * 2 + 0].mask;
		dsts = spritetablecga[i * 2 + 1].shape;
		dstm = spritetablecga[i * 2 + 1].mask;

		for (h = 0; h < spritetablecga[i * 2 + 0].height; h++)
		{
			uint8_t sp = 0x00;
			uint8_t mp = 0xf0;
			for (w = 0; w < spritetablecga[i * 2 + 0].width; w++)
			{
				uint8_t s = *srcs++;
				uint8_t m = *srcm++;
				*dsts++ = sp | (s >> 4);
				*dstm++ = mp | (m >> 4);
				sp = s << 4;
				mp = m << 4;
			}
			*dsts++ = sp | 0x00;
			*dstm++ = mp | 0x0f;
		}

		if (canSpriteBeSmaller(i * 2 + 1))
		{
			makeSpriteSmaller(i * 2 + 1);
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
	if (videocard == CGAcard)
	{
		WaitVBL(1);

		outp(0x3d8, 0x0e); // mode control: 320x200 graphics mode, alternate red/cyan/white palette
		outp(0x3d9, 0x10); // color control: brighter version of the current palette

		WaitVBL(17);

		outp(0x3d9, 0x00); // color control: darker version of the current palette

		WaitVBL(8);

		outp(0x3d8, 0x06); // mode control: Video Serializers Disabled
	}
	else
	{
		WaitVBL(1);

		I_SetPaletteNonCGA(1, 11);
		I_SetPaletteNonCGA(2, 12);
		I_SetPaletteNonCGA(3, 15);

		WaitVBL(17);

		I_SetPaletteNonCGA(1, 3);
		I_SetPaletteNonCGA(2, 4);
		I_SetPaletteNonCGA(3, 7);

		WaitVBL(8);

		I_SetPaletteNonCGA(1, 0);
		I_SetPaletteNonCGA(2, 0);
		I_SetPaletteNonCGA(3, 0);
	}
}


////////////////////////////////////////////////////////////////////
//
// Fade screen in
//
////////////////////////////////////////////////////////////////////

void FadeIn(void)
{
	if (videocard == CGAcard)
	{
		WaitVBL(1);

		outp(0x3d8, 0x06); // mode control: Video Serializers Disabled

		WaitVBL(8);

		outp(0x3d8, 0x0e); // mode control: Video Serializers Enabled

		WaitVBL(8);

		outp(0x3d9, 0x10); // color control: brighter version of the current palette
	}
	else
	{
		WaitVBL(1);

		I_SetPaletteNonCGA(1, 0);
		I_SetPaletteNonCGA(2, 0);
		I_SetPaletteNonCGA(3, 0);

		WaitVBL(8);

		I_SetPaletteNonCGA(1, 3);
		I_SetPaletteNonCGA(2, 4);
		I_SetPaletteNonCGA(3, 7);

		WaitVBL(8);

		I_SetPaletteNonCGA(1, 11);
		I_SetPaletteNonCGA(2, 12);
		I_SetPaletteNonCGA(3, 15);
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
	uint8_t far *src = pictablecga[picnum].shape;

	if (renderDirect)
	{
		for (h = 0; h < pictablecga[picnum].height; h++)
		{
			uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_CGA + (ycoord & (NUMBANKS - 1)) * 0x2000 + xcoord * 8 / PIXELS_PER_BYTE - (2 * 16 / PIXELS_PER_BYTE) + __djgpp_conventional_base);
			_fmemcpy(dst, src, pictablecga[picnum].width);
			src += pictablecga[picnum].width;
			ycoord++;
		}
	}
	else
	{
		uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / PIXELS_PER_BYTE];
		
		for (h = 0; h < pictablecga[picnum].height; h++)
		{
			_fmemcpy(dst, src, pictablecga[picnum].width);
			dst += SCREENWIDTH;
			src += pictablecga[picnum].width;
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
			uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_CGA + (ycoord & (NUMBANKS - 1)) * 0x2000 + xcoord * 8 / PIXELS_PER_BYTE - (2 * 16 / PIXELS_PER_BYTE) + __djgpp_conventional_base);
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
	int spriteindex  = ((spritenum >> 2) << 1) | (spritenum & 1);
	int spriteshift = (spritenum & 3) >> 1; 
	uint8_t far *src = spritetablecga[spriteindex].shape;
	uint8_t far *msk = spritetablecga[spriteindex].mask;

	// renderDirect
	for (h = 0; h < spritetablecga[spriteindex].height; h++)
	{
		uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_CGA + (ycoord & (NUMBANKS - 1)) * 0x2000 + xcoord * 8 / PIXELS_PER_BYTE + spriteshift - (2 * 16 / PIXELS_PER_BYTE) + __djgpp_conventional_base);

		for (w = 0; w < spritetablecga[spriteindex].width; w++)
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
	int spriteindex  = ((spritenum >> 2) << 1) | (spritenum & 1);
	int spriteshift = (spritenum & 3) >> 1; 
	uint8_t far *src = spritetablecga[spriteindex].shape;
	uint8_t far *msk = spritetablecga[spriteindex].mask;
	uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / PIXELS_PER_BYTE + spriteshift];

	// !renderDirect
	for (h = 0; h < spritetablecga[spriteindex].height; h++)
	{
		for (w = 0; w < spritetablecga[spriteindex].width; w++)
		{
			*dst = (*dst & *msk) | *src;
			src++;
			msk++;
			dst++;
		}
		dst += SCREENWIDTH - spritetablecga[spriteindex].width;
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
		uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_CGA + (ycoord & (NUMBANKS - 1)) * 0x2000 + xcoord * 8 / PIXELS_PER_BYTE - (2 * 16 / PIXELS_PER_BYTE) + __djgpp_conventional_base);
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
		_fmemcpy(dst, src, SCREENWIDTH_CGA);
		dst += 0x2000;
		src += SCREENWIDTH;

		_fmemcpy(dst, src, SCREENWIDTH_CGA);
		dst -= 0x2000 - SCREENWIDTH_CGA;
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
		uint8_t far *dst = MY_FP(0xb800, (ycoord / NUMBANKS) * SCREENWIDTH_CGA + (ycoord & (NUMBANKS - 1)) * 0x2000 + __djgpp_conventional_base);

		for (w = 0; w < 320 / 8; w++)
		{
			int cb;
			uint8_t b = *bptr++;
			uint8_t g = *gptr++;
			uint8_t r = *rptr++;
			uint8_t i = *iptr++;

			for (cb = 0; cb < 2; cb++)
			{
				uint8_t c3 = ((b & 0x80) >> 7)
				           | ((g & 0x80) >> 6)
				           | ((r & 0x80) >> 5)
				           | ((i & 0x80) >> 4);

				uint8_t c2 = ((b & 0x40) >> 6)
				           | ((g & 0x40) >> 5)
				           | ((r & 0x40) >> 4)
				           | ((i & 0x40) >> 3);

				uint8_t c1 = ((b & 0x20) >> 5)
				           | ((g & 0x20) >> 4)
				           | ((r & 0x20) >> 3)
				           | ((i & 0x20) >> 2);

				uint8_t c0 = ((b & 0x10) >> 4)
				           | ((g & 0x10) >> 3)
				           | ((r & 0x10) >> 2)
				           | ((i & 0x10) >> 1);

				*dst++ = (ega2cga[c3] << 6)
				       | (ega2cga[c2] << 4)
				       | (ega2cga[c1] << 2)
				       | (ega2cga[c0] << 0);

				b <<= 4;
				g <<= 4;
				r <<= 4;
				i <<= 4;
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
	const uint16_t constblocksize = ((maxY - minY) * 8 / NUMBANKS) * SCREENWIDTH_CGA;

	switch (dir)
	{
	case 0:	// move graphics down (scroll up)
		minY *= SCREENWIDTH_CGA * 8 / NUMBANKS;

		for (bank = 0; bank < NUMBANKS; bank++)
		{
			src = MY_FP(0xb800 + bank * 0x200, minY + SCREENWIDTH_CGA * 8 / NUMBANKS + __djgpp_conventional_base);
			dst = MY_FP(0xb800 + bank * 0x200, minY + __djgpp_conventional_base);
			blocksize = constblocksize;
			while (blocksize--)
			{
				*dst++ = *src++;
			}
		}
		break;

	case 1:	// move graphics up (scroll down)
		maxY *= SCREENWIDTH_CGA * 8 / NUMBANKS;
		maxY += SCREENWIDTH_CGA * 8 / NUMBANKS - 1;

		for (bank = 0; bank < NUMBANKS; bank++)
		{
			src = MY_FP(0xb800 + bank * 0x200, maxY - SCREENWIDTH_CGA * 8 / NUMBANKS + __djgpp_conventional_base);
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

	// SetPalette(&colors[3][0]);
	Quit("Implement me: TurnLightsOn");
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

	//SetPalette(&colors[1][0]);
	Quit("Implement me: TurnLightsOff");
}
