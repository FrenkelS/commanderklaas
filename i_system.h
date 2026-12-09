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

typedef enum {false,true} boolean;


typedef enum
{
	north,
	northeast,
	east,
	southeast,
	south,
	southwest,
	west,
	northwest,
	nodir
} dirtype;


typedef struct
{
	dirtype dir;
	boolean button1;
	boolean button2;
} ControlStruct;


void StartupKbd(void);
int GetNBKscan(void);
void ClearNBKscan(void);
char NoBiosKey1(void);
void NoBiosKey0(void);
char NoBiosKey0Lo(void);

long getTimecount(void);
unsigned int getTimecountAsUint16_t(void);
void setTimecount(long tc);

void StartupSound(void);
void PlaySound(int sound);
void PauseSound(void);
void ContinueSound(void);
void WaitEndSound(void);

void WaitVBL(int num);

ControlStruct ControlMouse(void);
void ReadJoystick(int16_t joynum, int16_t *xcount, int16_t *ycount);
int GetJoystickButtons(void);

void huge *Z_MallocPtr(uint32_t size);
void Z_FreePtr(void far *ptr);
void huge *increaseHugePointer(void huge *ptr);
void far *normalizeFarPointer(void far *ptr);

unsigned long GetSystemTime(void);

int ErrorHandler(void);

_Noreturn void Quit(char *error, ...);
