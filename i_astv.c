#include <mint/osbind.h>

#include "keendef.h"


#define SCREENWIDTH_TANDY	160
#define SCREENWIDTH			(SCREENWIDTH_TANDY / 20 * 24)

#define PIXELS_PER_BYTE 2
#define CHAR_SIZE (( 8 / PIXELS_PER_BYTE) *  8)


typedef struct {
	int width;
	int height;
	uint8_t far *shape;
} pictypeatarist;

static pictypeatarist pictableatarist[NUMPICS];

static int16_t oldrez;
static int16_t oldcolors[16];
static uint8_t *physbase;

static uint8_t far *chars;		// 8*8 tileset
static pictype huge *pictable;

static boolean renderDirect;

static uint8_t drawptr[SCREENWIDTH * 256u];	// back buffer


static segment_t oldtiles[BIGPORTSIZE];


static const int16_t palette[16] =
{
	0x000, // black
	0x005, // blue
	0x050, // green
	0x055, // cyan
	0x500, // red
	0x505, // magenta
	0x520, // brown
	0x555, // light gray
	0x222, // dark gray
	0x227, // light blue
	0x272, // light green
	0x277, // light cyan
	0x722, // light red
	0x727, // light magenta
	0x772, // yellow
	0x777  // white
};


void CheckGraphicsCard(void)
{
	// Do nothing
}


void SetPalette(const uint8_t far *pal)
{
	UNUSED(pal);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
}


void SetBorderColor(uint8_t borderColor)
{
	if (borderColor == 3)
		borderColor = 0;

	// TODO
}


static void SetGraphicsMode(void)
{
	int c;

	oldrez = Getrez();
	Setscreen(-1L, -1L, 0);

	for (c = 0; c < 16; c++)
		oldcolors[c] = Setcolor(c, palette[c]);

	physbase = Physbase();

	renderDirect = true;
}


void ShutdownGraphics(void)
{
	int c;

	Setscreen(-1L, -1L, oldrez);
	for (c = 0; c < 16; c++)
		Setcolor(c, oldcolors[c]);
}


static void ega2atarist(uint8_t *dst, uint8_t *src, int32_t planesize, size_t n)
{
	uint8_t far *bptr = src;
	uint8_t far *gptr = bptr + planesize;
	uint8_t far *rptr = gptr + planesize;
	uint8_t far *iptr = rptr + planesize;
	size_t j;

	for (j = 0; j < n; j++)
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
	grheadtype far *grhead;
	unsigned int i;
	void huge *latchbuffer;
	//segment_t tileseg;		// 16*16 tileset
	//void huge *spritebuffer;

	strcpy(filename, "EGAHEAD.");
	strcat(filename, _extension);

	grhead = (grheadtype far*)bloadin(filename);

	strcpy(filename, "EGALATCH.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (SHORT(grhead->compression))
		latchbuffer = bloadinLZW(filename);
	else
#endif
		latchbuffer = bloadin(filename);

	// TODO chars = Z_MallocPtr(grhead->numTile8s * CHAR_SIZE);
	// TODO planar2chunky(&chars[0], MY_FP(MY_FP_SEG(latchbuffer) + grhead->offTile8s / 16, 0), grhead->latchsize, grhead->numTile8s * (8 / 8) * 8);

	// TODO tileseg = Z_MallocSeg((uint32_t)grhead->numTile16s * TILE_SIZE);
	// TODO planar2chunky(MY_FP(tileseg, 0), MY_FP(MY_FP_SEG(latchbuffer) + grhead->offTile16s / 16, 0), grhead->latchsize, grhead->numTile16s * (16 / 8) * 16);

	pictable = MY_FP(MY_FP_SEG(grhead), SHORT(grhead->picinfoOff));

	for (i = 0; i < SHORT(grhead->numPics); i++)
	{
		pictableatarist[i].width  = SHORT(pictable[i].width);
		pictableatarist[i].height = SHORT(pictable[i].height);
		pictableatarist[i].shape  = Z_MallocPtr(pictableatarist[i].width * pictableatarist[i].height * 4);
		ega2atarist(pictableatarist[i].shape, MY_FP(MY_FP_SEG(latchbuffer) + LONG(grhead->offPics) / 16, SHORT(pictable[i].shapeoff)), LONG(grhead->latchsize), pictableatarist[i].width * pictableatarist[i].height);
	}

	// latch buffer is no longer needed:
	Z_FreePtr(latchbuffer);

	SetGraphicsMode();

	// set border color to (dark) cyan:
	SetBorderColor(3);

	// display the "ONE MOMENT" pic while we're loading the remaining graphics:
	// TODO DrawPic(15 + (2 * 16 / 8), 76, ONEMOMENPIC);
	DrawPic(15, 76, ONEMOMENPIC);

	// TODO strcpy(filename, "EGASPRIT.");
	// TODO strcat(filename, _extension);

//#ifdef USE_LZW
//	if (grhead->compression)
//		spritebuffer = bloadinLZW(filename);
//	else
//#endif
//		spritebuffer = bloadin(filename);
//
	spritetable = MY_FP(MY_FP_SEG(grhead), SHORT(grhead->sprinfoOff));
//
//	for (i = 0; i < grhead->numSprites; i++)
//	{
//		spritetableatarist[i].width  = spritetable[i * 4].width * 8 / PIXELS_PER_BYTE;
//		spritetableatarist[i].height = spritetable[i * 4].height;
//		spritetableatarist[i].shape  = Z_MallocPtr(spritetableatarist[i].width * spritetableatarist[i].height);
//		spritetableatarist[i].mask   = Z_MallocPtr(spritetableatarist[i].width * spritetableatarist[i].height);
//		planar2chunky(spritetableatarist[i].shape, MY_FP(MY_FP_SEG(spritebuffer) + spritetable[i * 4].shapeseg, spritetable[i * 4].shapeoff), grhead->spritesize, spritetable[i * 4].width * spritetable[i * 4].height);
//		planar2chunkymasked(spritetableatarist[i].mask, addHugePointer(MY_FP(MY_FP_SEG(spritebuffer) + spritetable[i * 4].shapeseg, spritetable[i * 4].shapeoff), 4 * grhead->spritesize), spritetable[i * 4].width * spritetable[i * 4].height);
//	}
//
//	Z_FreePtr(spritebuffer);
//
//	for (i = 0; i < grhead->numTile16s; i++)
//	{
//		switch (nexttile[i])
//		{
//		case 1:
//			tile_anim0[i] = tile_anim1[i] = tile_anim2[i] = tile_anim3[i] = tileseg + i * TILE_SIZE_IN_PARAGRAPHS;
//			break;
//
//		case 2:
//			tile_anim0[i] = tile_anim2[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim1[i] = tile_anim3[i] = tileseg + (i + 1) * TILE_SIZE_IN_PARAGRAPHS;
//			i++;
//			tile_anim0[i] = tile_anim2[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim1[i] = tile_anim3[i] = tileseg + (i - 1) * TILE_SIZE_IN_PARAGRAPHS;
//			break;
//
//		case 4:
//			tile_anim0[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim1[i] = tileseg + (i + 1) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim2[i] = tileseg + (i + 2) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim3[i] = tileseg + (i + 3) * TILE_SIZE_IN_PARAGRAPHS;
//			i++;
//			tile_anim0[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim1[i] = tileseg + (i + 1) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim2[i] = tileseg + (i + 2) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim3[i] = tileseg + (i - 1) * TILE_SIZE_IN_PARAGRAPHS;
//			i++;
//			tile_anim0[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim1[i] = tileseg + (i + 1) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim2[i] = tileseg + (i - 2) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim3[i] = tileseg + (i - 1) * TILE_SIZE_IN_PARAGRAPHS;
//			i++;
//			tile_anim0[i] = tileseg + (i + 0) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim1[i] = tileseg + (i - 3) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim2[i] = tileseg + (i - 2) * TILE_SIZE_IN_PARAGRAPHS;
//			tile_anim3[i] = tileseg + (i - 1) * TILE_SIZE_IN_PARAGRAPHS;
//			break;
//		}
//	}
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

	if (renderDirect)
	{
		for (h = 0; h < pictableatarist[picnum].height; h++)
		{
			for (w = 0; w < pictableatarist[picnum].width; w++)
			{
				uint8_t *dst = &physbase[(ycoord + h) * 160 + 4 * (xcoord + w) - 3 * ((xcoord + w) & 1)];
				movep(*src++, dst);
			}
		}
	}
	else
	{
		Quit("Implement me: %s %i", __FILE__, __LINE__);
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

	for (k = 0; k < 8; k++)
	{
		WaitVBL(3);

		for (i = 0; i < 16; i++)
		{
			int c = palette[i];
			int r = ((c >> 8) & 7) - k;
			int g = ((c >> 4) & 7) - k;
			int b = ((c >> 0) & 7) - k;

			if (r < 0) r = 0;
			if (g < 0) g = 0;
			if (b < 0) b = 0;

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
	Quit("Implement me: %s %i", __FILE__, __LINE__);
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
	Quit("Implement me: %s %i", __FILE__, __LINE__);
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


//=============
//
// DrawChar (int xcoord, int ycoord, int charnum)
//
// xcoord in bytes, ycoord in pixels
//
//=============

void DrawChar(int xcoord, int ycoord, int charnum)
{
	UNUSED(xcoord);
	UNUSED(ycoord);
	UNUSED(charnum);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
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
	Quit("Implement me: %s %i", __FILE__, __LINE__);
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
	UNUSED(xcoord);
	UNUSED(ycoord);
	UNUSED(tilenum);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
}


void DoDrawPicFile(void far *buffer)
{
	UNUSED(buffer);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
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
	UNUSED(minY);
	UNUSED(maxY);
	UNUSED(dir);
	Quit("Implement me: %s %i", __FILE__, __LINE__);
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
