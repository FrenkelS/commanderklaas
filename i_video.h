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

void CheckGraphicsCard(void);

void SetPalette(const uint8_t far *pal);
void SetBorderColor(uint8_t borderColor);

void LoadGraphics(void);

void DrawPic(int xcoord, int ycoord, int picnum);

void FadeOut(void);
void FadeIn(void);

void clearPageCounter(void);

void RF_Refresh(void);
void RF_ForceRefresh(void);

void DrawChar(int xcoord, int ycoord, int charnum);
void DrawSprite(int xcoord, int ycoord, int spritenum);
void DrawTile(int xcoord, int ycoord, int tilenum);

void DoDrawPicFile(void far *buffer);

void ScrollTextWindow(int16_t minY, int16_t maxY, int16_t dir);

void TurnLightsOn(void);
void TurnLightsOff(void);
