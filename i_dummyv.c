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
// Dummy video code
//
////////////////////////////////////////////////////////////////////

#include "keendef.h"


void CheckGraphicsCard(void)
{
}


void SetPalette(const uint8_t far *pal)
{
	UNUSED(pal);
}


void SetBorderColor(uint8_t borderColor)
{
	UNUSED(borderColor);
}


////////////////////////////////////////////////////////////////////
//
// LoadGraphics
//
////////////////////////////////////////////////////////////////////

void LoadGraphics(void)
{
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
	UNUSED(xcoord);
	UNUSED(ycoord);
	UNUSED(picnum);
}


////////////////////////////////////////////////////////////////////
//
// Fade screen out
//
////////////////////////////////////////////////////////////////////

void FadeOut(void)
{
}


////////////////////////////////////////////////////////////////////
//
// Fade screen in
//
////////////////////////////////////////////////////////////////////

void FadeIn(void)
{
}


void clearPageCounter(void)
{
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
}


//====================
//
// RF_ForceRefresh
// Forces refresh to redraw all tiles
//
//====================

void RF_ForceRefresh(void)
{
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
}


void DoDrawPicFile(void far *buffer)
{
	UNUSED(buffer);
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
}
