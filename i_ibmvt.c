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


typedef struct {
	int width;
	int height;
	uint8_t far *shape;
	uint8_t far *mask;
} spritetypetandy;

static spritetypetandy spritetabletandy[NUMSPRITES];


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

static boolean renderDirect;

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

	renderDirect = true;
}


static void planar2chunky(uint8_t far *dst, uint8_t far *src, int32_t planesize, size_t n)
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

			*dst++ = ch | cl;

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
			uint8_t ch = ((m & 0x80) >> 3) ? 0xf0 : 0;
			uint8_t cl = ((m & 0x40) >> 6) ? 0x0f : 0;

			*dst++ = ch | cl;

			m <<= 2;
		}
	}
}


////////////////////////////////////////////////////////////////////
//
// LoadGraphics
//
////////////////////////////////////////////////////////////////////

#define TILE_SIZE ((16 / 2) * 16)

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

	strcpy(filename, "EGALATCH.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (grhead->compression)
		latchbuffer = bloadinLZW(filename);
	else
#endif
		latchbuffer = bloadin(filename);

	chars = Z_MallocPtr(grhead->numTile8s * (8 / 2) * 8);
	planar2chunky(&chars[0], MY_FP(MY_FP_SEG(latchbuffer) + grhead->offTile8s / 16, 0), grhead->latchsize, grhead->numTile8s * (8 / 2) * 8 / 4);

	tiles = Z_MallocPtr(grhead->numTile16s * TILE_SIZE);
	planar2chunky(&tiles[0], MY_FP(MY_FP_SEG(latchbuffer) + grhead->offTile16s / 16, 0), grhead->latchsize, grhead->numTile16s * TILE_SIZE / 4);

	pictable = MY_FP(MY_FP_SEG(grhead), grhead->picinfoOff);

	for (i = 0; i < grhead->numPics; i++)
	{
		pictabletandy[i].width  = pictable[i].width * 8 / 2;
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
		spritetabletandy[i].width  = spritetable[i * 4].width * 8 / 2;
		spritetabletandy[i].height = spritetable[i * 4].height;
		spritetabletandy[i].shape  = Z_MallocPtr(spritetabletandy[i].width * spritetabletandy[i].height);
		spritetabletandy[i].mask   = Z_MallocPtr(spritetabletandy[i].width * spritetabletandy[i].height);
		planar2chunky(spritetabletandy[i].shape, MY_FP(MY_FP_SEG(spritebuffer) + spritetable[i * 4].shapeseg, spritetable[i * 4].shapeoff), grhead->spritesize, spritetable[i * 4].width * spritetable[i * 4].height);
		planar2chunkymasked(spritetabletandy[i].mask, addHugePointer(MY_FP(MY_FP_SEG(spritebuffer) + spritetable[i * 4].shapeseg, spritetable[i * 4].shapeoff), 4 * grhead->spritesize), spritetable[i * 4].width * spritetable[i * 4].height);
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
	int h;
	uint8_t far *src = pictabletandy[picnum].shape;

	if (renderDirect)
	{
		for (h = 0; h < pictabletandy[picnum].height; h++)
		{
			uint8_t far *dst = MY_FP(0xb800, (ycoord / 4) * SCREENWIDTH_TANDY + (ycoord & 3) * 0x2000 + xcoord * 8 / 2 - (2 * 16 / 2) + __djgpp_conventional_base);
			_fmemcpy(dst, src, pictabletandy[picnum].width);
			src += pictabletandy[picnum].width;
			ycoord++;
		}
	}
	else
	{
		uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / 2];
		
		for (h = 0; h < pictabletandy[picnum].height; h++)
		{
			_fmemcpy(dst, src, pictabletandy[picnum].width);
			dst += SCREENWIDTH;
			src += pictabletandy[picnum].width;
		}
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


static uint16_t EGApage;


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


void clearPageCounter(void)
{
	EGApage = 0;
}


//====================
//
// VidRefresh
//
//====================

static void VidRefresh(int ox, int oy)
{
	unsigned int i;
	unsigned int screenstart;
	uint8_t far *src;
	uint8_t far *dst;

	renderDirect = false;

	// VidInitDraw
	screenstart  = 2 * (16 / 2);
	screenstart += (ox & 15) / 2;
	screenstart += (oy & 15) * SCREENWIDTH + SCREENWIDTH * 2 * 16;

	EGApage ^= 1;
	drawptr = EGApage == 0 ? pageA000 : pageA300;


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
// blit buffer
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

	renderDirect = true;
}


/*
=====================
=
= RF_Refresh
=
=====================
*/

extern int16_t coverlist[600];
extern int16_t *coverlistptr;

void RF_Refresh(void)
{
	register int16_t *ptr;

	VidRefresh(originx >> 8, originy >> 8);
	ptr = coverlist;
	if (EGApage)
	{
		while (ptr < coverlistptr)
		{
			oldtiles[*ptr] = -1;
			ptr++;
		}
	}
	else
	{
		while (ptr < coverlistptr)
		{
			oldtiles2[*ptr] = -1;
			ptr++;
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
	uint8_t far *src = &chars[charnum * (8 / 2) * 8];

	if (renderDirect)
	{
		for (h = 0; h < 8; h++)
		{
			uint8_t far *dst = MY_FP(0xb800, (ycoord / 4) * SCREENWIDTH_TANDY + (ycoord & 3) * 0x2000 + xcoord * 8 / 2 - (2 * 16 / 2) + __djgpp_conventional_base);
			_fmemcpy(dst, src, 8 / 2);
			src += 8 / 2;
			ycoord++;
		}
	}
	else
	{
		uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / 2];

		for (h = 0; h < 8; h++)
		{
			_fmemcpy(dst, src, 8 / 2);
			dst += SCREENWIDTH;
			src += 8 / 2;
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
	int spritenumbase  = spritenum >> 2;
	int spritenumshift = spritenum & 3; 
	uint8_t far *src = spritetabletandy[spritenumbase].shape;
	uint8_t far *msk = spritetabletandy[spritenumbase].mask;

	if (renderDirect)
	{
		for (h = 0; h < spritetabletandy[spritenumbase].height; h++)
		{
			uint8_t far *dst = MY_FP(0xb800, (ycoord / 4) * SCREENWIDTH_TANDY + (ycoord & 3) * 0x2000 + xcoord * 8 / 2 + spritenumshift - (2 * 16 / 2) + __djgpp_conventional_base);

			for (w = 0; w < spritetabletandy[spritenumbase].width; w++)
			{
				*dst = (*dst & *msk) | *src;
				src++;
				msk++;
				dst++;
			}
			ycoord++;
		}
	}
	else
	{
		uint8_t far *dst = &screenptr[ycoord * SCREENWIDTH + xcoord * 8 / 2 + spritenumshift];

		for (h = 0; h < spritetabletandy[spritenumbase].height; h++)
		{
			for (w = 0; w < spritetabletandy[spritenumbase].width; w++)
			{
				*dst = (*dst & *msk) | *src;
				src++;
				msk++;
				dst++;
			}
			dst += SCREENWIDTH - spritetabletandy[spritenumbase].width;
		}
	}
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

		if (renderDirect)
		{
			// start drawing
			for (h = 0; h < 16; h++)
			{
				uint8_t far *dst = MY_FP(0xb800, (ycoord / 4) * SCREENWIDTH_TANDY + (ycoord & 3) * 0x2000 + xcoord * 8 / 2 - (2 * 16 / 2) + __djgpp_conventional_base);
				_fmemcpy(dst, src, 16 / 2);
				src += 16 / 2;
				ycoord++;
			}
		}
		else
		{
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
	int ycoord;

	uint8_t far *bptr = buffer;
	uint8_t far *gptr = bptr + 0x2000;
	uint8_t far *rptr = gptr + 0x2000;
	uint8_t far *iptr = rptr + 0x2000;

	for (ycoord = 0; ycoord < 200; ycoord++)
	{
		int w;
		uint8_t far *dst = MY_FP(0xb800, (ycoord / 4) * SCREENWIDTH_TANDY + (ycoord & 3) * 0x2000 + __djgpp_conventional_base);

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
	const uint16_t constblocksize = ((maxY - minY) * 8 / 4) * SCREENWIDTH_TANDY;

	switch (dir)
	{
	case 0:	// move graphics down (scroll up)
		minY *= SCREENWIDTH_TANDY * 8 / 4;

		for (bank = 0; bank < 4; bank++)
		{
			src = MY_FP(0xb800 + bank * 0x200, minY + SCREENWIDTH_TANDY * 8 / 4 + __djgpp_conventional_base);
			dst = MY_FP(0xb800 + bank * 0x200, minY + __djgpp_conventional_base);
			blocksize = constblocksize;
			while (blocksize--)
			{
				*dst++ = *src++;
			}
		}
		break;

	case 1:	// move graphics up (scroll down)
		maxY *= SCREENWIDTH_TANDY * 8 / 4;
		maxY += SCREENWIDTH_TANDY * 8 / 4 - 1;

		for (bank = 0; bank < 4; bank++)
		{
			src = MY_FP(0xb800 + bank * 0x200, maxY - SCREENWIDTH_TANDY * 8 / 4 + __djgpp_conventional_base);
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
