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
// Atari STE 320x200 16 colors
//
////////////////////////////////////////////////////////////////////

#include <mint/cookie.h>
#include <mint/osbind.h>

#include "keendef.h"


#define SCREENWIDTH_ATARI_ST	40
#define SCREENWIDTH				(SCREENWIDTH_ATARI_ST / 20 * 24)

#define CHAR_SIZE (( 8 / 2) *  8)
#define TILE_SIZE ((16 / 2) * 16)


static volatile uint8_t *VBASEHI  = (void*)0xffff8201;
static volatile uint8_t *VBASEMID = (void*)0xffff8203;
static volatile uint8_t *VBASELO  = (void*)0xffff820d;

static volatile uint8_t *VADDRHI  = (void*)0xffff8205;
static volatile uint8_t *VADDRMID = (void*)0xffff8207;
static volatile uint8_t *VADDRLO  = (void*)0xffff8209;

static volatile uint8_t *LINEWID  = (void*)0xffff820f;
static volatile uint8_t *HSCROLL  = (void*)0xffff8265;


boolean GRPstarted = false;


typedef struct {
	int width;
	int height;
	uint32_t *shape;
} pictypeatarist;

static pictypeatarist pictableatarist[NUMPICS];


typedef struct {
	int width;
	int height;
	uint32_t *shape;
	uint8_t  *mask;
} spritetypeatarist;

static spritetypeatarist spritetableatarist[NUMSPRITES * 4];


static uint32_t *oldtiles[BIGPORTSIZE];
static uint32_t *oldtiles2[BIGPORTSIZE];


static const int16_t palette[16] =
{
	0x000, // black
	0x005, // blue
	0x050, // green
	0x055, // cyan
	0x500, // red
	0x505, // magenta
	0x5a0, // brown
	0x555, // light gray
	0xaaa, // dark gray
	0xaaf, // light blue
	0xafa, // light green
	0xaff, // light cyan
	0xfaa, // light red
	0xfaf, // light magenta
	0xffa, // yellow
	0xfff  // white
};

static const uint8_t linear2ste[16] =
{
	0, 0x8,
	1, 0x9,
	2, 0xa,
	3, 0xb,
	4, 0xc,
	5, 0xd,
	6, 0xe,
	7, 0xf
};

static const uint8_t ste2linear[16] =
{
	0, 2, 4, 6,	8, 0xa, 0xc, 0xe,
	1, 3, 5, 7,	9, 0xb, 0xd, 0xf
};


static uint32_t *chars;		// 8*8 tileset

static int16_t oldrez;
static int16_t oldcolors[16];
static uint8_t *physbase;

static uint8_t *screenptr;
static uint8_t *drawptr;
static uint8_t videomemory[SCREENWIDTH * 264u * sizeof(uint32_t) * 2];
static unsigned int page;
static uint8_t *pages[2];


#define MAXTILES 700
static uint32_t *tile_anim0[MAXTILES];
static uint32_t *tile_anim1[MAXTILES];
static uint32_t *tile_anim2[MAXTILES];
static uint32_t *tile_anim3[MAXTILES];

static uint32_t **animtabletable[4] =
{
	tile_anim0, tile_anim1, tile_anim2, tile_anim3
};

static uint32_t **animtable;


void CheckGraphicsCard(void)
{
	long val;

	if (Getcookie(C__VDO, &val) == C_FOUND)
	{
		if (val >> 16 == 1)
		{
			puts("Atari STE Video hardware detected");
			return;
		}
	}

	puts("Hey, I don't see Atari STE Video hardware here!");
	exit(1);
}


void SetPalette(const uint8_t *pal)
{
	UNUSED(pal);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
}


void SetBorderColor(uint8_t borderColor)
{
	if (borderColor == 3)
		borderColor = 0;

	Setcolor(0, palette[borderColor]);
}


static void SetGraphicsMode(void)
{
	int c;

	Super(0L);

	oldrez = Getrez();
	physbase = Physbase();

	page = 0;
	pages[0] = &videomemory[0];
	pages[1] = &videomemory[SCREENWIDTH * 264u * sizeof(uint32_t)];

	screenptr = pages[0];

	Setscreen(-1L, screenptr, 0);

	for (c = 0; c < 16; c++)
		oldcolors[c] = Setcolor(c, palette[c]);

	*LINEWID = (SCREENWIDTH - SCREENWIDTH_ATARI_ST) * 2;

	GRPstarted = true;
}


void ShutdownGraphics(void)
{
	int c;

	Setscreen(-1L, physbase, oldrez);
	for (c = 0; c < 16; c++)
		Setcolor(c, oldcolors[c]);

	*HSCROLL = 0;
	*LINEWID = 0;
}


static void ega2atarist(uint32_t *d, uint8_t *src, int32_t planesize, size_t n)
{
	uint8_t *bptr = src;
	uint8_t *gptr = bptr + planesize;
	uint8_t *rptr = gptr + planesize;
	uint8_t *iptr = rptr + planesize;

	uint8_t *dst = (uint8_t*)d;

	while (n--)
	{
		*dst++ = *bptr++;
		*dst++ = *gptr++;
		*dst++ = *rptr++;
		*dst++ = *iptr++;
	}
}


////////////////////////////////////////////////////////////////////
//
// LoadGraphics
//
////////////////////////////////////////////////////////////////////

void LoadGraphics(void)
{
	char filename[13];
	grheadtype *grhead;
	pictype *pictable;
	int spritebuffersize;
	unsigned int i;
	int picbuffersize;
	uint8_t *spritetmpbuffer;
	uint32_t *tiles;		// 16*16 tileset
	uint8_t *pictmpbuffer;
	uint8_t *latchbuffer;
	uint8_t *spritebuffer;

	strcpy(filename, "EGAHEAD.");
	strcat(filename, _extension);

	grhead = (grheadtype*)bloadin(filename);

	spritetable = (spritetype*)((uint8_t*)grhead + SHORT(grhead->sprinfoOff));
	pictable    = (pictype*)   ((uint8_t*)grhead + SHORT(grhead->picinfoOff));

	spritebuffersize = 0;
	for (i = 0; i < SHORT(grhead->numSprites) * 4; i++)
	{
		spritetable[i].width  = SHORT(spritetable[i].width);
		spritetable[i].height = SHORT(spritetable[i].height);
		spritetable[i].xl     = SHORT(spritetable[i].xl);
		spritetable[i].xh     = SHORT(spritetable[i].xh);
		spritetable[i].yl     = SHORT(spritetable[i].yl);
		spritetable[i].yh     = SHORT(spritetable[i].yh);

		spritebuffersize += spritetable[i].width * spritetable[i].height * 5;
	}

	picbuffersize = 0;
	for (i = 0; i < SHORT(grhead->numPics); i++)
	{
		picbuffersize += SHORT(pictable[i].width) * SHORT(pictable[i].height) * 4;
	}

	spritetmpbuffer = Z_MallocPtr(spritebuffersize);
	tiles           = Z_MallocPtr(SHORT(grhead->numTile16s) * TILE_SIZE);
	pictmpbuffer    = Z_MallocPtr(picbuffersize);
	chars           = Z_MallocPtr(SHORT(grhead->numTile8s)  * CHAR_SIZE);

	strcpy(filename, "EGALATCH.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (SHORT(grhead->compression))
		latchbuffer = bloadinLZW(filename);
	else
#endif
		latchbuffer = bloadin(filename);

	ega2atarist(chars, latchbuffer + LONG(grhead->offTile8s),  LONG(grhead->latchsize), SHORT(grhead->numTile8s)  * ( 8 / 8) *  8);
	ega2atarist(tiles, latchbuffer + LONG(grhead->offTile16s), LONG(grhead->latchsize), SHORT(grhead->numTile16s) * (16 / 8) * 16);

	for (i = 0; i < SHORT(grhead->numPics); i++)
	{
		pictableatarist[i].width  = SHORT(pictable[i].width);
		pictableatarist[i].height = SHORT(pictable[i].height);
		pictableatarist[i].shape  = (uint32_t*)pictmpbuffer;
		pictmpbuffer += pictableatarist[i].width * pictableatarist[i].height * 4;
		ega2atarist(pictableatarist[i].shape, latchbuffer + LONG(grhead->offPics) + SHORT(pictable[i].shapeoff), LONG(grhead->latchsize), pictableatarist[i].width * pictableatarist[i].height);
	}

	// latch buffer is no longer needed:
	Z_FreePtr(latchbuffer);

	SetGraphicsMode();

	// display the "ONE MOMENT" pic while we're loading the remaining graphics:
	DrawPic(15, 76, ONEMOMENPIC);

	strcpy(filename, "EGASPRIT.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (grhead->compression)
		spritebuffer = bloadinLZW(filename);
	else
#endif
		spritebuffer = bloadin(filename);

	for (i = 0; i < SHORT(grhead->numSprites); i++)
	{
		int p;

		spritetableatarist[i * 4 + 0].width  = spritetable[i * 4 + 0].width;
		spritetableatarist[i * 4 + 0].height = spritetable[i * 4 + 0].height;
		spritetableatarist[i * 4 + 0].shape  = (uint32_t*)spritetmpbuffer;
		spritetmpbuffer += spritetableatarist[i * 4 + 0].width * spritetableatarist[i * 4 + 0].height * sizeof(uint32_t);
		spritetableatarist[i * 4 + 0].mask   = spritetmpbuffer;
		spritetmpbuffer += spritetableatarist[i * 4 + 0].width * spritetableatarist[i * 4 + 0].height;
		ega2atarist(spritetableatarist[i * 4 + 0].shape, spritebuffer + SHORT(spritetable[i * 4 + 0].shapeseg) * 16 + SHORT(spritetable[i * 4 + 0].shapeoff), LONG(grhead->spritesize),      spritetableatarist[i * 4 + 0].width * spritetableatarist[i * 4 + 0].height);
		memcpy(     spritetableatarist[i * 4 + 0].mask,  spritebuffer + SHORT(spritetable[i * 4 + 0].shapeseg) * 16 + SHORT(spritetable[i * 4 + 0].shapeoff) + LONG(grhead->spritesize) * 4, spritetableatarist[i * 4 + 0].width * spritetableatarist[i * 4 + 0].height);

		spritetableatarist[i * 4 + 1].width  = spritetable[i * 4 + 1].width;
		spritetableatarist[i * 4 + 1].height = spritetable[i * 4 + 1].height;
		spritetableatarist[i * 4 + 1].shape  = (uint32_t*)spritetmpbuffer;
		spritetmpbuffer += spritetableatarist[i * 4 + 1].width * spritetableatarist[i * 4 + 1].height * sizeof(uint32_t);
		spritetableatarist[i * 4 + 1].mask   = spritetmpbuffer;
		spritetmpbuffer += spritetableatarist[i * 4 + 1].width * spritetableatarist[i * 4 + 1].height;

		for (p = 0; p < 4; p++)
		{
			uint8_t *src = ((uint8_t*)spritetableatarist[i * 4 + 0].shape) + p;
			uint8_t *dst = ((uint8_t*)spritetableatarist[i * 4 + 1].shape) + p;
			int height;

			for (height = 0; height < spritetableatarist[i * 4 + 0].height; height++)
			{
				int width;
				uint8_t carry = 0;

				// copy the pixel data:
				for (width = 0; width < spritetableatarist[i * 4 + 0].width; width++)
				{
					*dst = *src;
					src += sizeof(uint32_t);
					dst += sizeof(uint32_t);
				}

				*dst = 0;
				dst -= spritetableatarist[i * 4 + 0].width * sizeof(uint32_t);

				// shift pixel data two bits/pixels to the right:
				for (width = 0; width < spritetableatarist[i * 4 + 1].width; width++)
				{
					uint8_t al = *dst;
					uint8_t newcarry = al & 3;
					al = (al >> 2) | (carry << 6);
					carry = newcarry;
					*dst = al;
					dst += sizeof(uint32_t);
				}
			}
		}

		{
			uint8_t *src = spritetableatarist[i * 4 + 0].mask;
			uint8_t *dst = spritetableatarist[i * 4 + 1].mask;
			int height;

			for (height = 0; height < spritetableatarist[i * 4 + 0].height; height++)
			{
				int width;
				uint8_t carry = 3;

				// copy the mask data:
				memcpy(dst, src, spritetableatarist[i * 4 + 0].width);
				src += spritetableatarist[i * 4 + 0].width;

				dst[spritetableatarist[i * 4 + 0].width] = 0xff;

				// shift mask data two bits/pixels to the right:
				for (width = 0; width < spritetableatarist[i * 4 + 1].width; width++)
				{
					uint8_t al = *dst;
					uint8_t newcarry = al & 3;
					al = (al >> 2) | (carry << 6);
					carry = newcarry;
					*dst++ = al;
				}
			}
		}

		spritetableatarist[i * 4 + 2].width  = spritetable[i * 4 + 2].width;
		spritetableatarist[i * 4 + 2].height = spritetable[i * 4 + 2].height;
		spritetableatarist[i * 4 + 2].shape  = (uint32_t*)spritetmpbuffer;
		spritetmpbuffer += spritetableatarist[i * 4 + 2].width * spritetableatarist[i * 4 + 2].height * sizeof(uint32_t);
		spritetableatarist[i * 4 + 2].mask   = spritetmpbuffer;
		spritetmpbuffer += spritetableatarist[i * 4 + 2].width * spritetableatarist[i * 4 + 2].height;

		for (p = 0; p < 4; p++)
		{
			uint8_t *src = ((uint8_t*)spritetableatarist[i * 4 + 1].shape) + p;
			uint8_t *dst = ((uint8_t*)spritetableatarist[i * 4 + 2].shape) + p;
			int height;

			for (height = 0; height < spritetableatarist[i * 4 + 1].height; height++)
			{
				int width;
				uint8_t carry = 0;

				// copy the pixel data:
				for (width = 0; width < spritetableatarist[i * 4 + 1].width; width++)
				{
					*dst = *src;
					src += sizeof(uint32_t);
					dst += sizeof(uint32_t);
				}

				dst -= spritetableatarist[i * 4 + 2].width * sizeof(uint32_t);

				// shift pixel data two bits/pixels to the right:
				for (width = 0; width < spritetableatarist[i * 4 + 2].width; width++)
				{
					uint8_t al = *dst;
					uint8_t newcarry = al & 3;
					al = (al >> 2) | (carry << 6);
					carry = newcarry;
					*dst = al;
					dst += sizeof(uint32_t);
				}
			}
		}

		{
			uint8_t *src = spritetableatarist[i * 4 + 1].mask;
			uint8_t *dst = spritetableatarist[i * 4 + 2].mask;
			int height;

			for (height = 0; height < spritetableatarist[i * 4 + 1].height; height++)
			{
				int width;
				uint8_t carry = 3;

				// copy the mask data:
				memcpy(dst, src, spritetableatarist[i * 4 + 1].width);
				src += spritetableatarist[i * 4 + 1].width;

				// shift mask data two bits/pixels to the right:
				for (width = 0; width < spritetableatarist[i * 4 + 2].width; width++)
				{
					uint8_t al = *dst;
					uint8_t newcarry = al & 3;
					al = (al >> 2) | (carry << 6);
					carry = newcarry;
					*dst++ = al;
				}
			}
		}

		spritetableatarist[i * 4 + 3].width  = spritetable[i * 4 + 3].width;
		spritetableatarist[i * 4 + 3].height = spritetable[i * 4 + 3].height;
		spritetableatarist[i * 4 + 3].shape  = (uint32_t*)spritetmpbuffer;
		spritetmpbuffer += spritetableatarist[i * 4 + 3].width * spritetableatarist[i * 4 + 3].height * sizeof(uint32_t);
		spritetableatarist[i * 4 + 3].mask   = spritetmpbuffer;
		spritetmpbuffer += spritetableatarist[i * 4 + 3].width * spritetableatarist[i * 4 + 3].height;

		for (p = 0; p < 4; p++)
		{
			uint8_t *src = ((uint8_t*)spritetableatarist[i * 4 + 2].shape) + p;
			uint8_t *dst = ((uint8_t*)spritetableatarist[i * 4 + 3].shape) + p;
			int height;

			for (height = 0; height < spritetableatarist[i * 4 + 2].height; height++)
			{
				int width;
				uint8_t carry = 0;

				// copy the pixel data:
				for (width = 0; width < spritetableatarist[i * 4 + 2].width; width++)
				{
					*dst = *src;
					src += sizeof(uint32_t);
					dst += sizeof(uint32_t);
				}

				dst -= spritetableatarist[i * 4 + 3].width * sizeof(uint32_t);

				// shift pixel data two bits/pixels to the right:
				for (width = 0; width < spritetableatarist[i * 4 + 3].width; width++)
				{
					uint8_t al = *dst;
					uint8_t newcarry = al & 3;
					al = (al >> 2) | (carry << 6);
					carry = newcarry;
					*dst = al;
					dst += sizeof(uint32_t);
				}
			}
		}

		{
			uint8_t *src = spritetableatarist[i * 4 + 2].mask;
			uint8_t *dst = spritetableatarist[i * 4 + 3].mask;
			int height;

			for (height = 0; height < spritetableatarist[i * 4 + 2].height; height++)
			{
				int width;
				uint8_t carry = 3;

				// copy the mask data:
				memcpy(dst, src, spritetableatarist[i * 4 + 2].width);
				src += spritetableatarist[i * 4 + 2].width;

				// shift mask data two bits/pixels to the right:
				for (width = 0; width < spritetableatarist[i * 4 + 3].width; width++)
				{
					uint8_t al = *dst;
					uint8_t newcarry = al & 3;
					al = (al >> 2) | (carry << 6);
					carry = newcarry;
					*dst++ = al;
				}
			}
		}
	}

	Z_FreePtr(spritebuffer);

	for (i = 0; i < SHORT(grhead->numTile16s); i++)
	{
		switch (nexttile[i])
		{
		case 1:
			tile_anim0[i] = tile_anim1[i] = tile_anim2[i] = tile_anim3[i] = tiles + i * TILE_SIZE / sizeof(uint32_t);
			break;

		case 2:
			tile_anim0[i] = tile_anim2[i] = tiles + (i + 0) * TILE_SIZE / sizeof(uint32_t);
			tile_anim1[i] = tile_anim3[i] = tiles + (i + 1) * TILE_SIZE / sizeof(uint32_t);
			i++;
			tile_anim0[i] = tile_anim2[i] = tiles + (i + 0) * TILE_SIZE / sizeof(uint32_t);
			tile_anim1[i] = tile_anim3[i] = tiles + (i - 1) * TILE_SIZE / sizeof(uint32_t);
			break;

		case 4:
			tile_anim0[i] = tiles + (i + 0) * TILE_SIZE / sizeof(uint32_t);
			tile_anim1[i] = tiles + (i + 1) * TILE_SIZE / sizeof(uint32_t);
			tile_anim2[i] = tiles + (i + 2) * TILE_SIZE / sizeof(uint32_t);
			tile_anim3[i] = tiles + (i + 3) * TILE_SIZE / sizeof(uint32_t);
			i++;
			tile_anim0[i] = tiles + (i + 0) * TILE_SIZE / sizeof(uint32_t);
			tile_anim1[i] = tiles + (i + 1) * TILE_SIZE / sizeof(uint32_t);
			tile_anim2[i] = tiles + (i + 2) * TILE_SIZE / sizeof(uint32_t);
			tile_anim3[i] = tiles + (i - 1) * TILE_SIZE / sizeof(uint32_t);
			i++;
			tile_anim0[i] = tiles + (i + 0) * TILE_SIZE / sizeof(uint32_t);
			tile_anim1[i] = tiles + (i + 1) * TILE_SIZE / sizeof(uint32_t);
			tile_anim2[i] = tiles + (i - 2) * TILE_SIZE / sizeof(uint32_t);
			tile_anim3[i] = tiles + (i - 1) * TILE_SIZE / sizeof(uint32_t);
			i++;
			tile_anim0[i] = tiles + (i + 0) * TILE_SIZE / sizeof(uint32_t);
			tile_anim1[i] = tiles + (i - 3) * TILE_SIZE / sizeof(uint32_t);
			tile_anim2[i] = tiles + (i - 2) * TILE_SIZE / sizeof(uint32_t);
			tile_anim3[i] = tiles + (i - 1) * TILE_SIZE / sizeof(uint32_t);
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
	int i, k;

	for (k = 0; k < 16; k++)
	{
		WaitVBL((k & 1) ? 1 : 2);

		for (i = 0; i < 16; i++)
		{
			int c = palette[i];
			int r = ste2linear[(c >> 8) & 0xf] - k;
			int g = ste2linear[(c >> 4) & 0xf] - k;
			int b = ste2linear[(c >> 0) & 0xf] - k;

			if (r < 0) r = 0;
			if (g < 0) g = 0;
			if (b < 0) b = 0;

			r = linear2ste[r];
			g = linear2ste[g];
			b = linear2ste[b];

			c = (r << 8) | (g << 4) | (b << 0);
			Setcolor(i, c);
		}
	}
}


////////////////////////////////////////////////////////////////////
//
// Fade screen in
//
////////////////////////////////////////////////////////////////////

void FadeIn(void)
{
	int i, k;

	for (k = 0; k < 16; k++)
	{
		WaitVBL(1);

		for (i = 0; i < 16; i++)
		{
			int c = palette[i];
			int r = ste2linear[(c >> 8) & 0xf];
			int g = ste2linear[(c >> 4) & 0xf];
			int b = ste2linear[(c >> 0) & 0xf];

			if (k < r) r = k;
			if (k < g) g = k;
			if (k < b) b = k;

			r = linear2ste[r];
			g = linear2ste[g];
			b = linear2ste[b];

			c = (r << 8) | (g << 4) | (b << 0);
			Setcolor(i, c);
		}
	}
}


static void movep(uint32_t d, uint8_t *a)
{
#if defined C_ONLY
	a[0] = (d >> 24) & 0xff;
	a[2] = (d >> 16) & 0xff;
	a[4] = (d >>  8) & 0xff;
	a[6] = (d >>  0) & 0xff;
#else
	__asm__ (
		"movep.l %[d], 0(%[a])"
		:
		: [d]"d"(d), [a]"a"(a)
	);
#endif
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
	int w, h;
	uint32_t *src = (uint32_t*)pictableatarist[picnum].shape;

	for (h = 0; h < pictableatarist[picnum].height; h++)
	{
		for (w = 0; w < pictableatarist[picnum].width; w++)
		{
			uint8_t *dst = &screenptr[(ycoord + h) * SCREENWIDTH * sizeof(uint32_t) + 4 * (xcoord + w) - 3 * ((xcoord + w) & 1)];
			movep(*src++, dst);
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
	uint32_t *src = &chars[charnum * CHAR_SIZE / sizeof(uint32_t)];
	uint8_t  *dst = &screenptr[ycoord * SCREENWIDTH * sizeof(uint32_t) + 4 * xcoord - 3 * (xcoord & 1)];

	movep(*src++, dst);
	dst += SCREENWIDTH * sizeof(uint32_t);
	movep(*src++, dst);
	dst += SCREENWIDTH * sizeof(uint32_t);
	movep(*src++, dst);
	dst += SCREENWIDTH * sizeof(uint32_t);
	movep(*src++, dst);
	dst += SCREENWIDTH * sizeof(uint32_t);
	movep(*src++, dst);
	dst += SCREENWIDTH * sizeof(uint32_t);
	movep(*src++, dst);
	dst += SCREENWIDTH * sizeof(uint32_t);
	movep(*src++, dst);
	dst += SCREENWIDTH * sizeof(uint32_t);
	movep(*src, dst);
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
	uint8_t *src = (uint8_t*)spritetableatarist[spritenum].shape;
	uint8_t *msk =           spritetableatarist[spritenum].mask;

	for (h = 0; h < spritetableatarist[spritenum].height; h++)
	{
		for (w = 0; w < spritetableatarist[spritenum].width; w++)
		{
			uint8_t *dst = &screenptr[(ycoord + h) * SCREENWIDTH * sizeof(uint32_t) + 4 * (xcoord + w) - 3 * ((xcoord + w) & 1)];

			*dst = (*dst & *msk) | *src;
			src++;
			dst += 2;

			*dst = (*dst & *msk) | *src;
			src++;
			dst += 2;

			*dst = (*dst & *msk) | *src;
			src++;
			dst += 2;

			*dst = (*dst & *msk) | *src;
			src++;
			dst += 2;

			msk++;
		}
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
	uint32_t *src = animtable[tilenum];
	int h;

	for (h = 0; h < 16; h++)
	{
		uint8_t *dst;
		dst = &screenptr[(ycoord + h) * SCREENWIDTH * sizeof(uint32_t) + 4 *  xcoord      - 3 * ( xcoord      & 1)];
		movep(*src++, dst);
		dst = &screenptr[(ycoord + h) * SCREENWIDTH * sizeof(uint32_t) + 4 * (xcoord + 1) - 3 * ((xcoord + 1) & 1)];
		movep(*src++, dst);
	}
}


static void DrawTile16(uint32_t *src, uint8_t *dst)
{
	int h;

	for (h = 0; h < 16; h++)
	{
		movep(*src++, dst);
		dst++;
		movep(*src++, dst);
		dst += SCREENWIDTH * sizeof(uint32_t) - 1;
	}
}


static void DrawPage(uint16_t *viewporttoplefttile)
{
	int h;
	int w;
	int _tileoff = 0;
	uint8_t *dst = &drawptr[(2 * 16 * SCREENWIDTH + 2 * (16 / 8)) * sizeof(uint32_t)];
	uint32_t **oldtilesptr = page == 0 ? &oldtiles2[0] : &oldtiles[0];

	for (h = 0; h < PORTTILESHIGH; h++)
	{
		for (w = 0; w < PORTTILESWIDE; w++)
		{
			uint32_t *src = animtable[viewporttoplefttile[_tileoff]];
			if (src != oldtilesptr[_tileoff])
			{
				oldtilesptr[_tileoff] = src;
				DrawTile16(src, dst);
			}
			_tileoff++;
			dst += (16 / 8) * sizeof(uint32_t);
		}
		viewporttoplefttile += mapwwide - PORTTILESWIDE;
		dst += (16 * SCREENWIDTH - (16 / 8) * PORTTILESWIDE) * sizeof(uint32_t);
	}
}


void clearPageCounter(void)
{
	page = 0;
}


//====================
//
// VidRefresh
//
//====================

static void VidRefresh(int pox, int poy)
{
	unsigned int screenstart;
	int screenpan;
	uint16_t *viewporttoplefttile;
	unsigned int i;

	// VidInitDraw
	screenstart  = 2 * (16 / 8);
	screenstart += (poy & 15) * SCREENWIDTH + SCREENWIDTH * 2 * 16;
	screenstart *= sizeof(uint32_t);

	screenpan = pox & 15;

	page ^= 1;
	drawptr = pages[page];
	screenstart += SCREENWIDTH * 264u * page * sizeof(uint32_t);


	viewporttoplefttile = &mapplane[0][(poy >> 4) * mapwwide + (pox >> 4)];

	animtable = animtabletable[((getTimecountAsUint16_t() >> cyclespeed) & 6) >> 1];

//
// refresh background tiles
//
	DrawPage(viewporttoplefttile);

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
// run user refresh vector (if not NULL)
//
	screenptr = &videomemory[screenstart & ~((16 * 8 / 8) * sizeof(uint32_t) - 1)];
	if (uservect != NULL)
	{
		uservect();
	}


//
// page flip
//
	WaitVBL(1);

	*VBASEHI  = ((uint32_t)&videomemory[screenstart] >> 16) & 0xff;
	*VBASEMID = ((uint32_t)&videomemory[screenstart] >>  8) & 0xff;
	*VBASELO  = ((uint32_t)&videomemory[screenstart] >>  0) & 0xff;

	*HSCROLL = screenpan;
	*LINEWID = screenpan ? (SCREENWIDTH - SCREENWIDTH_ATARI_ST) * 2 - 4 : (SCREENWIDTH - SCREENWIDTH_ATARI_ST) * 2;

	*VADDRHI  = ((uint32_t)&videomemory[screenstart] >> 16) & 0xff;
	*VADDRMID = ((uint32_t)&videomemory[screenstart] >>  8) & 0xff;
	*VADDRLO  = ((uint32_t)&videomemory[screenstart] >>  0) & 0xff;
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
	int16_t *ptr;

	VidRefresh(originx >> 8, originy >> 8);
	ptr = coverlist;
	if (page)
	{
		while (ptr < coverlistptr)
		{
			oldtiles[*ptr] = NULL;
			ptr++;
		}
	}
	else
	{
		while (ptr < coverlistptr)
		{
			oldtiles2[*ptr] = NULL;
			ptr++;
		}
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
	memset(oldtiles,  0, sizeof(oldtiles));
	memset(oldtiles2, 0, sizeof(oldtiles2));
}


void DoDrawPicFile(void *buffer)
{
	int x, y;

	uint8_t *bptr = buffer;
	uint8_t *gptr = bptr + 0x2000;
	uint8_t *rptr = gptr + 0x2000;
	uint8_t *iptr = rptr + 0x2000;

	uint8_t *dst;

	unsigned int screenstart = (2 * (16 / 8) + SCREENWIDTH * 2 * 16 + SCREENWIDTH * 264u * page) * sizeof(uint32_t);

	screenptr = &videomemory[screenstart & ~((16 * 8 / 8) * sizeof(uint32_t) - 1)];

	WaitVBL(1);

	*VBASEHI  = ((uint32_t)&videomemory[screenstart] >> 16) & 0xff;
	*VBASEMID = ((uint32_t)&videomemory[screenstart] >>  8) & 0xff;
	*VBASELO  = ((uint32_t)&videomemory[screenstart] >>  0) & 0xff;

	*HSCROLL = 0;
	*LINEWID = (SCREENWIDTH - SCREENWIDTH_ATARI_ST) * 2;

	*VADDRHI  = ((uint32_t)&videomemory[screenstart] >> 16) & 0xff;
	*VADDRMID = ((uint32_t)&videomemory[screenstart] >>  8) & 0xff;
	*VADDRLO  = ((uint32_t)&videomemory[screenstart] >>  0) & 0xff;

	dst = screenptr + 2 * (16 / 8) * sizeof(uint32_t);

	for (y = 0; y < 200; y++)
	{
		for (x = 0; x < 40 / 2; x++)
		{
			dst[0] = *bptr++;
			dst[2] = *gptr++;
			dst[4] = *rptr++;
			dst[6] = *iptr++;

			dst[1] = *bptr++;
			dst[3] = *gptr++;
			dst[5] = *rptr++;
			dst[7] = *iptr++;

			dst += 2 * sizeof(uint32_t);
		}
		dst += (SCREENWIDTH - SCREENWIDTH_ATARI_ST) * sizeof(uint32_t);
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
	uint32_t *src;
	uint32_t *dst;
	uint32_t *pb = (uint32_t*)screenptr;
	unsigned int blocksize = ((maxY - minY) * 8) * SCREENWIDTH;

	switch (dir)
	{
	case 0:	// move graphics down (scroll up)
		minY *= SCREENWIDTH * 8;

		src = &pb[minY + SCREENWIDTH * 8];
		dst = &pb[minY];
		while (blocksize--)
		{
			*dst++ = *src++;
		}
		break;

	case 1:	// move graphics up (scroll down)
		maxY *= SCREENWIDTH * 8;
		maxY += SCREENWIDTH * 8 - 1;

		src = &pb[maxY - SCREENWIDTH * 8];
		dst = &pb[maxY];
		while (blocksize--)
		{
			*dst-- = *src--;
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
	Quit("Implement me: %s %i", __FILE__, __LINE__);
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
	Quit("Implement me: %s %i", __FILE__, __LINE__);
}
