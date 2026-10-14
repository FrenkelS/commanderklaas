/* Reconstructed Commander Keen 1-3 Source Code
 * Copyright (C) 2021-2026 K1n9_Duk3
 *
 * The code in this file is primarily based on:
 *  Hovertank 3-D Source Code
 *   Copyright (C) 1993-2014 Flat Rock Software
 *  The Catacomb Source Code
 *   Copyright (C) 1993-2014 Flat Rock Software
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

#include "idlib.h"

/*
=============================================================================

		  Library, C section

=============================================================================
*/

#define BLANKCHAR	' '

char	ch,str[80];	// scratch space

inputtype playermode[3];

#ifdef OLDKEYBOARD
volatile boolean		keydown[128];
#endif

int JoyXlow [3], JoyXhigh [3], JoyYlow [3], JoyYhigh [3]/*, buttonflip*/;

int MouseSensitivity;

unsigned char key[8],keyB1,keyB2;

void interrupt far (*oldint9)(void) = NULL;	// always present, but only used when OLDKEYBOARD is defined

char	*demoptr;
enum demoenum indemo;

////////////////////
//
// prototypes
//
////////////////////

static ControlStruct ControlJoystick(int joynum);
static void ExpWinH(int width, int height);
static void ExpWinV(int width, int height);

//=========================================================================


//========
//
// WaitVBL (int number)
//
//========

#define STATUS_REGISTER_1    0x3da

void WaitVBL(int num)
{
	while (num--)
	{
		while (  inp(STATUS_REGISTER_1) & 0x08);
		while (!(inp(STATUS_REGISTER_1) & 0x08));
	}
}


////////////////
//
// CalibrateJoy
// Brings up a dialog and has the user calibrate
// either joystick1 or joystick2
//
////////////////

void CalibrateJoy (int joynum)
{
	int x,y;
	int stage,dx,dy,xl,yl,xh,yh;
	ControlStruct ctr;

#if VERSION < VER_100
	ExpWin (25,9);
#else
	ExpWin (28,9);
#endif

	ReadJoystick(1, &x, &y);
	ReadJoystick(2, &x, &y);

#if VERSION < VER_100
	Print(" Joystick Configuration\n\r");
	Print(" ----------------------\n\r");
#else
	Print("  Joystick Configuration\n\r");
	Print("  ----------------------\n\r");
#endif
	Print("Hold the joystick in the\n\r");
	Print("upper left\n\r");
#if VERSION < VER_100
	Print("corner and hit fire:");
#else
	Print("corner and press button 1:");
#endif
	stage=9;
	do				// wait for a button press
	{
		DrawChar (sx,sy*8,stage);
		WaitVBL (3);
		if (++stage==12)
			stage=9;
		ReadJoystick (joynum,&xl,&yl);
		ctr = ControlJoystick(joynum);
		if (keydown[1])
			goto done;
	} while (ctr.button1!= 1);
	DrawChar(sx,sy*8,BLANKCHAR);
	do                  		// wait for the button release
	{
		ctr = ControlJoystick(joynum);
	} while (ctr.button1);
	WaitVBL (2);			// so the button can't bounce

	Print("\n\n\rHold the joystick in the\n\r");
	Print("lower right\n\r");
#if VERSION < VER_100
	Print("corner and hit fire:");
#else
	Print("corner and press button 1:");
#endif
	do				// wait for a button press
	{
		DrawChar (sx,sy*8,stage);
		WaitVBL (3);
		if (++stage==12)
			stage=9;
		ReadJoystick (joynum,&xh,&yh);
		ctr = ControlJoystick(joynum);
		if (keydown[1])
			goto done;
	} while (ctr.button1!= 1);
	DrawChar (sx,sy*8,BLANKCHAR);
	do                  		// wait for the button release
	{
		ctr = ControlJoystick(joynum);
	} while (ctr.button1);

	//
	// figure out good boundaries
	//

	dx=(xh-xl) / 4;
	dy=(yh-yl) / 4;
	JoyXlow[joynum]=xl+dx;
	JoyXhigh[joynum]=xh-dx;
	JoyYlow[joynum]=yl+dy;
	JoyYhigh[joynum]=yh-dy;
	playermode[1]=joystick1;

done:
	ClearKeys();
}

/////////////////////////////
//
// print a representation of the scan code key
//
////////////////////////////
static void printscan (int sc)
{
 static char chartable[128] =
 {'?','?','1','2','3','4','5','6','7','8','9','0','-','+','?','?',
  'Q','W','E','R','T','Y','U','I','O','P','[',']','|','?','A','S',
  'D','F','G','H','J','K','L',';','"','?','?','?','Z','X','C','V',
  'B','N','M',',','.','/','?','?','?','?','?','?','?','?','?','?',
  '?','?','?','?','?','?','?','?', 15,'?','-', 21,'5', 17,'+','?',
   19,'?','?','?','?','?','?','?','?','?','?','?','?','?','?','?',
  '?','?','?','?','?','?','?','?','?','?','?','?','?','?','?','?',
  '?','?','?','?','?','?','?','?','?','?','?','?','?','?','?','?'};

 sc = sc & 0x7f;

 if (sc==1)
   Print ("ESC");
 else if (sc==0xe)
   Print ("BKSP");
 else if (sc==0xf)
   Print ("TAB");
 else if (sc==0x1d)
   Print ("CTRL");
 else if (sc==0x2A)
   Print ("LSHIFT");
 else if (sc==0x39)
   Print ("SPACE");
 else if (sc==0x3A)
   Print ("CAPSLK");
 else if (sc>=0x3b && sc<=0x44)
 {
   char str[3];
   Print ("F");
   itoa (sc-0x3a,str,10);
   Print (str);
 }
 else if (sc==0x57)
   Print ("F11");
 else if (sc==0x59)
   Print ("F12");
 else if (sc==0x46)
   Print ("SCRLLK");
 else if (sc==0x1c)
   Print ("ENTER");
 else if (sc==0x36)
   Print ("RSHIFT");
 else if (sc==0x37)
   Print ("PRTSC");
 else if (sc==0x38)
   Print ("ALT");
 else if (sc==0x47)
   Print ("HOME");
 else if (sc==0x49)
   Print ("PGUP");
 else if (sc==0x4f)
   Print ("END");
 else if (sc==0x51)
   Print ("PGDN");
 else if (sc==0x52)
   Print ("INS");
 else if (sc==0x53)
   Print ("DEL");
 else if (sc==0x45)
   Print ("NUMLK");
/*
 else if (sc==0x48)
   Print ("UP");
 else if (sc==0x50)
   Print ("DOWN");
 else if (sc==0x4b)
   Print ("LEFT");
 else if (sc==0x4d)
   Print ("RIGHT");
*/
 else
   DrawChar(sx++, sy*8, chartable[sc]);
}

/////////////////////////////
//
// calibratekeys
//
////////////////////////////
void CalibrateKeys (void)
{
  char ch;
  int hx,hy,i,select,new;

  ExpWin (22,14);
  Print ("Keyboard Commands\n");
  Print ("-----------------");
  Print ("\n0 north    :");
  Print ("\n1 northeast:");
  Print ("\n2 east     :");
  Print ("\n3 southeast:");
  Print ("\n4 south    :");
  Print ("\n5 southwest:");
  Print ("\n6 west     :");
  Print ("\n7 northwest:");
  Print ("\n8 button1  :");
  Print ("\n9 button2  :");
  Print ("\nModify which action:");
  hx=sx;
  hy=sy;
  for (i=0;i<8;i++)
  {
    sx=26;
    sy=i+7;
    printscan (key[i]);
  }
  sx=26;
  sy=15;
  printscan (keyB1);
  sx=26;
  sy=16;
  printscan (keyB2);

  do
  {
    sx=hx;
    sy=hy;
    ch=Get() % 256;
    if (ch<'0' || ch>'9')
      continue;
    select = ch - '0';
    DrawChar (sx,sy*8,ch);
    select = ch - '0';
    Print ("\n\rPress the new key:");
    ClearKeys ();
    new=-1;
    while (!keydown[++new])
      if (new==0x79)
        new=-1;
      else if (new==0x29)
        new++;				// skip STUPID left shifts!
    ClearKeys();
    Print("\r                  ");
    if (select<8)
      key[select]=new;
    if (select==8)
      keyB1=new;
    if (select==9)
      keyB2=new;
    sy=select+7;
    sx=26;
    Print("        ");
    sx=26;
    printscan (new);
    ch='0';				// so the loop continues
  } while (ch>='0' && ch<='9');
  playermode[1]=keyboard;
}

//=========================================================================

#ifdef OLDKEYBOARD

/*
The older versions of Keen 1-3 (before v1.3) used this keyboard handling code,
the later versions moved the code into the assembly portion and changed it so
that the user can prevent key presses from being passed to the BIOS keyboard
handler by starting the game with "-k" as the first parameter, see KEENMAIN.C.

The C version of this keyboard handling code was taken from PCRLIB_C.C from the
"The Catacomb" source code.
*/

/*
=======================
=
= SetupKBD
= Clears the keydown array and installs the INT 9 ISR if it isn't allready
= hooked up.
=
=======================
*/

void SetupKBD ()
{
 void far *vect = getvect (9);
 int i;

 for (i=0;i<128;i++)			/* clear our key down table */
   keydown[i]= false;

 poke (0x40,0x1c,peek(0x40,0x1a));	/* clear the bios key buffer */

 if ( &Int9ISR != vect ) 		/* is our handler allready set up? */
 {
   oldint9 = vect;
   setvect (9,Int9ISR);
 }
}


/*
=========================
=
= Int9ISR
= Called for every keypress.  Keeps track of which keys are down, and passes
= the key on to DOS after clearing the dos buffer (max 1 char in buffer).
=
=========================
*/

void interrupt Int9ISR ()
{
 int key = inp(0x60);		/* get the key pressed */

 if (key>127)
   keydown [key-128] = false;		/* break scan code */
 else
 {
   keydown [key] = true;		/* make scan code */
   poke (0x40,0x1c,peek(0x40,0x1a));	/* clear the bios key buffer */
 }
asm {
   push ax
   push	bx
   push	cx
   push	dx
   push	si
   push	di
   push	bp
 }
 oldint9 ();				/* give it to DOS */
asm {
   pop	bp
   pop  di
   pop	si
   pop	dx
   pop	cx
   pop	bx
   pop	ax
 }
 outp(0x20,0x20);			/* tell the int manager we got it */
}



/*
===========================
=
= ShutdownKbd
= Sets the int 9 vector back to oldint 9
=
===========================
*/

void ShutdownKbd ()
{
 if (oldint9 != NULL)
   setvect (9,oldint9);
}

#endif

/*
===========================
=
= ControlKBD
=
===========================
*/

static ControlStruct ControlKBD ()
{
 int xmove=0,
     ymove=0;
 ControlStruct action;

 if (keydown [key[north]])
  ymove=-1;
 if (keydown [key[east]])
  xmove=1;
 if (keydown [key[south]])
  ymove=1;
 if (keydown [key[west]])
  xmove=-1;

 if (keydown [key[northeast]])
 {
   ymove=-1;
   xmove=1;
 }
 if (keydown [key[northwest]])
 {
   ymove=-1;
   xmove=-1;
 }
 if (keydown [key[southeast]])
 {
   ymove=1;
   xmove=1;
 }
 if (keydown [key[southwest]])
 {
   ymove=1;
   xmove=-1;
 }

  switch (ymove*3+xmove)
 {
   case -4: action.dir = northwest; break;
   case -3: action.dir = north; break;
   case -2: action.dir = northeast; break;
   case -1: action.dir = west; break;
   case  0: action.dir = nodir; break;
   case  1: action.dir = east; break;
   case  2: action.dir = southwest; break;
   case  3: action.dir = south; break;
   case  4: action.dir = southeast; break;
 }

 action.button1 = keydown [keyB1];
 action.button2 = keydown [keyB2];

 return (action);
}


/*
============================
=
= ControlMouse
=
============================
*/

static ControlStruct ControlMouse ()
{
 int newx,newy,		/* mickeys the mouse has moved */
     xmove = 0,
     ymove = 0;
 ControlStruct action;
 union REGS regs;

 regs.x.ax = 3;
 int86(0x33, &regs, &regs);		/* mouse status */
 newx = regs.x.cx;
 newy = regs.x.dx;
 action.button1 =  regs.x.bx & 1;
 action.button2 = (regs.x.bx & 2) >> 1;

 if ((newx-320)/2>MouseSensitivity)
 {
   xmove = 1;
   newx = newx - MouseSensitivity*2;
 }
 else if ((newx-320)/2<-MouseSensitivity)
 {
   xmove = -1;
   newx = newx + MouseSensitivity*2;
 }
 if ((newy-100)>MouseSensitivity)
 {
   ymove = 1;
   newy = newy - MouseSensitivity;
 }
 else if ((newy-100)<-MouseSensitivity)
 {
   ymove = -1;
   newy = newy + MouseSensitivity;
 }

  regs.x.ax = 4;
  regs.x.cx = newx;
  regs.x.dx = newy;
  int86(0x33, &regs, &regs);		/* set mouse status */

 switch (ymove*3+xmove)
 {
   case -4: action.dir = northwest; break;
   case -3: action.dir = north; break;
   case -2: action.dir = northeast; break;
   case -1: action.dir = west; break;
   case  0: action.dir = nodir; break;
   case  1: action.dir = east; break;
   case  2: action.dir = southwest; break;
   case  3: action.dir = south; break;
   case  4: action.dir = southeast; break;
 }

 return (action);
}

/*
===============================
=
= ReadJoystick
= Just return the resistance count of the joystick
=
===============================
*/

void ReadJoystick (int joynum,int *xcount,int *ycount)
{
 int portval,a1,a2,xbit,ybit;

 if (joynum==1)
 {
  xbit=1;
  ybit=2;
 }
 else
 {
  xbit=4;
  ybit=8;
 }

 *xcount = 0;
 *ycount = 0;

 outp(0x201,inp(0x201));	/* start the signal pulse */

 _disable();

 do
 {
   portval = inp(0x201);
   a1 = (portval & xbit) != 0;
   a2 = (portval & ybit) != 0;
   *xcount+=a1;
   *ycount+=a2;
 } while ((a1+a2!=0) && (*xcount<500) && (*ycount<500));

 _enable();
}


/*
=============================
=
= ControlJoystick (joy# = 1 / 2)
=
=============================
*/

static ControlStruct ControlJoystick (int joynum)
{
 int joyx = 0,joyy = 0,		/* resistance in joystick */
     xmove = 0,
     ymove = 0,
     buttons;
 ControlStruct action;

 ReadJoystick (joynum,&joyx,&joyy);
 if ( (joyx>500) | (joyy>500) )
 {
   joyx=JoyXlow [joynum] + 1;	/* no joystick connected, do nothing */
   joyy=JoyYlow [joynum] + 1;
 }

 if (joyx > JoyXhigh [joynum])
   xmove = 1;
 else if (joyx < JoyXlow [joynum])
   xmove = -1;
 if (joyy > JoyYhigh [joynum])
   ymove = 1;
 else if (joyy < JoyYlow [joynum])
   ymove = -1;

 switch (ymove*3+xmove)
 {
   case -4: action.dir = northwest; break;
   case -3: action.dir = north; break;
   case -2: action.dir = northeast; break;
   case -1: action.dir = west; break;
   case  0: action.dir = nodir; break;
   case  1: action.dir = east; break;
   case  2: action.dir = southwest; break;
   case  3: action.dir = south; break;
   case  4: action.dir = southeast; break;
 }

 buttons = inp(0x201);	/* Get all four button status */
 if (joynum == 1)
 {
   action.button1 = ((buttons & 0x10) == 0);
   action.button2 = ((buttons & 0x20) == 0);
 }
 else
 {
   action.button1 = ((buttons & 0x40) == 0);
   action.button2 = ((buttons & 0x80) == 0);
 }
 return (action);
}


/*
=============================
=
= ControlPlayer
=
= Expects a 1 or a 2
=
=============================
*/

ControlStruct ControlPlayer (int player)
{
 ControlStruct ret;
 int val;

 if (indemo == notdemo || indemo == recording)
 {
   switch (playermode[player])
   {
     case keyboard : ret = ControlKBD (); break;
     case mouse    : ret = ControlMouse (); break;
     case joystick1: ret = ControlJoystick(1); break;
     case joystick2: ret = ControlJoystick(2); break;
     case demo: break;
   }

   //
   // recording a demo?
   //
   if (indemo == recording)
   {
     val = (ret.dir << 2) | (ret.button2 << 1) | ret.button1;
     *demoptr++=val;
   }


 }

 else

 //
 // get the command from the demo buffer
 //
 {
   val = *demoptr++;

   ret.button1 = val & 1;
   ret.button2 = (val & 2) >> 1;
   ret.dir = (dirtype) ( (val & (4+8+16+32) ) >> 2);
 }

 return (ret);
}


#define DRAWCHAR(x,y,n) DrawChar(x,(y)*8,n)

/*
=============================================================================
**
** Miscellaneous library routines
**
=============================================================================
*/


///////////////////////////////
//
// ClearKeys
// Clears out the bios buffer and zeros out the keydown array
//
///////////////////////////////

void ClearKeys (void)
{
#ifdef OLDKEYBOARD
  int i;
  while (bioskey (1))
    bioskey(0);

  for (i=0;i<128;i++)
    keydown [i]=0;
#else
#if VERSION == VER_130
	NBKscan=NBKascii=lastkey=0;
#else
  NBKscan=NBKascii=0;
#endif
  memset ((void*)keydown,0,sizeof(keydown));
#endif
}


//==========================================================================

/*
===========================================
=
= Allocate a block aligned on a paragraph
=
===========================================
*/

static void far *lastparalloc;	// global variable of the last block, so it can be freed right


#if defined __TURBOC__ && __TURBOC__ < 0x0297
static int _dos_allocmem(unsigned int size, unsigned int* seg)
{
	int r = allocmem(size, seg);
	if (r == -1)
		return 0;
	else
		return r;
}


#define _dos_freemem freemem
#endif


static void far *Z_Malloc(long size)
{
	unsigned int seg;
	int r = _dos_allocmem((size + 15) / 16, &seg);
	if (r == 0)
		return MY_FP(seg, 0);
	else
		return NULL;
}


static void Z_Free(void far *ptr)
{
	_dos_freemem(FP_SEG(ptr));
}


#if VERSION <= VER_100
void freelastparalloc(void)
{
	Z_Free(lastparalloc);
}
#endif


void huge *paralloc (long size)
{
	unsigned int seg;

/* allocate a block with extra space */
	int r = _dos_allocmem((size + 15) / 16, &seg);
	if (r != 0)
	//
	// not enough memory!
	//
	{
#if VERSION <= VER_100
		Quit ("Out of memory!");
#else
		Quit ("Out of memory!  Try unloading your TSRs!");
#endif
	}

	lastparalloc = MY_FP(seg, 0);
	return lastparalloc;
}

//==========================================================================

/*
==============================================
=
= Load a *LARGE* file into a FAR buffer!
= by John Romero (C) 1990 PCRcade
=
==============================================
*/

#if defined __TURBOC__ && __TURBOC__ < 0x0297
void _fmemcpy(void far *dst, const void far *src, size_t size)
{
	movedata(FP_SEG(src), FP_OFF(src), FP_SEG(dst), FP_OFF(dst), size);
}
#endif


#define BUFFERSIZE 512

static void _ffread(void huge* ptr, long size, FILE* fp)
{
	char huge* dest = ptr;
	char buffer[BUFFERSIZE];

	while (size >= BUFFERSIZE)
	{
		fread(buffer, BUFFERSIZE, 1, fp);
		_fmemcpy(dest, &buffer[0], BUFFERSIZE);
		dest += BUFFERSIZE;
		size -= BUFFERSIZE;
	}

	if (size > 0)
	{
		fread(buffer, size, 1, fp);
		_fmemcpy(dest, &buffer[0], size);
	}
}


void LoadFile(char *filename,char huge *buffer)
{
	int handle;
	long length;
	struct stat fileinfo;
	FILE *fp;

	handle = open(filename, O_BINARY);
	fstat(handle, &fileinfo);
	length = fileinfo.st_size;
	close(handle);

	fp = fopen(filename, "rb");
	_ffread(buffer, length, fp);
	fclose(fp);
}

//===========================================================================

/*
==============================================
=
= Save a *LARGE* file far a FAR buffer!
= by John Romero (C) 1990 PCRcade
=
==============================================
*/

void SaveFile(char *filename,char huge *buffer, long size)
{
#if defined __WATCOMC__ || defined __IA16_SYS_MSDOS
	UNUSED(filename);
	UNUSED(buffer);
	UNUSED(size);

	Quit("Implement me: SaveFile");
#else
 unsigned int handle,buf1,buf2,foff1,foff2;

 buf1=FP_OFF(buffer);
 buf2=FP_SEG(buffer);

asm		mov	WORD PTR foff1,0  		// file offset = 0 (start)
asm		mov	WORD PTR foff2,0

asm		mov	dx,filename
asm		mov	ax,3c00h		// CREATE w/handle (read only)
asm		xor	cx,cx
asm		int	21h
asm		jc	out

asm		mov	handle,ax
asm		cmp	word ptr size+2,0	// larger than 1 segment?
asm		je	L2

L1:

asm		push	ds
asm		mov	bx,handle
asm		mov	cx,8000h
asm		mov	dx,buf1
asm		mov	ax,buf2
asm		mov	ds,ax
asm		mov	ah,40h			// WRITE w/handle
asm		int	21h
asm		pop	ds

asm		add	buf2,800h		// bump ptr up 1/2 segment
asm		sub	WORD PTR size,8000h		// done yet?
asm		sbb	WORD PTR size+2,0
asm		cmp	WORD PTR size+2,0
asm		ja	L1
asm		cmp	WORD PTR size,8000h
asm		jae	L1

L2:

asm		push	ds
asm		mov	bx,handle
asm		mov	cx,WORD PTR size
asm		mov	dx,buf1
asm		mov	ax,buf2
asm		mov	ds,ax
asm		mov	ah,40h			// WRITE w/handle
asm		int	21h
asm		pop	ds
asm		jmp	out

out:

asm		mov	bx,handle		// CLOSE w/handle
asm		mov	ah,3eh
asm		int	21h
#endif
}

//==========================================================================


/*
====================================
=
= bloadin
= Paraligns just enough space and bloads in the
= specified file, returning a pointer to the start
=
====================================
*/

void huge *bloadin (char *filename)
{
 int handle;
 long length;
 char huge *location;
 struct stat fileinfo;

 if ( (handle = open (filename,O_BINARY)) != -1 )
   {
    fstat(handle, &fileinfo);
    length = fileinfo.st_size;
    location = paralloc (length);
    close (handle);
    LoadFile (filename,location);
    return location;
   }
 else
   return NULL;
}


/*==================================================================================*/

/*
============================================================================

			  GRAPHIC ROUTINES

============================================================================
*/

/*
** Graphic routines
*/

void huge *charptr;		// 8*8 tileset
void huge *tileptr;		// 16*16 tileset
void huge *picptr;		// any size picture set
//void huge *spriteptr;		// any size masked and hit rect sprites


/*
============================================================================

			MID LEVEL GRAPHIC ROUTINES

============================================================================
*/


int win_xl,win_yl,win_xh,win_yh;

int sx,sy,leftedge;

int screencenterx = 19,screencentery = 11;


//////////////////////////
//
// DrawWindow
// draws a bordered window and homes the cursor
//
//////////////////////////

void DrawWindow (int xl, int yl, int xh, int yh)
{
 int x,y;
 win_xl=xl;
 win_yl=yl;
 win_xh=xh;
 win_yh=yh;		// so the window can be erased

 DRAWCHAR (xl,yl,1);
 for (x=xl+1;x<xh;x++)
   DRAWCHAR (x,yl,2);
 DRAWCHAR (xh,yl,3);
 for (y=yl+1;y<yh;y++)
 {
   DRAWCHAR (xl,y,4);
   for (x=xl+1;x<xh;x++)
     DRAWCHAR (x,y,BLANKCHAR);
   DRAWCHAR (xh,y,5);
 }
 DRAWCHAR (xl,yh,6);
 for (x=xl+1;x<xh;x++)
   DRAWCHAR (x,yh,7);
 DRAWCHAR (xh,yh,8);

 sx = leftedge = xl+1;
 sy = yl+1;
}


/////////////////////////////
//
// CenterWindow
// Centers a DrawWindow of the given size
//
/////////////////////////////

void CenterWindow (int width, int height)
{
  int xl = screencenterx-width/2;
  int yl = screencentery-height/2;

  DrawWindow (xl,yl,xl+width+1,yl+height+1);
}


/////////////////////
//
// CharBar
//
/////////////////////
void CharBar (int xl, int yl, int xh, int yh, int ch)
{
  int x,y;

  for (y=yl;y<=yh;y++)
    for (x=xl;x<=xh;x++)
      DRAWCHAR (x,y,ch);
}



///////////////////////////////
//
// ExpWin {h / v}
// Grows the window outward
//
///////////////////////////////
void ExpWin (int width, int height)
{
  if (width > 2)
  {
    if (height >2)
      ExpWin (width-2,height-2);
    else
      ExpWinH (width-2,height);
  }
  else
    if (height >2)
      ExpWinV (width,height-2);

  WaitVBL (1);
  CenterWindow (width,height);
}

static void ExpWinH (int width, int height)
{
  if (width > 2)
    ExpWinH (width-2,height);

  WaitVBL (1);
  CenterWindow (width,height);
}

void ExpWinV (int width, int height)
{
  if (height >2)
    ExpWinV (width,height-2);

  WaitVBL (1);
  CenterWindow (width,height);
}


/////////////////////////
//
// Get
// Flash a cursor at sx,sy and waits for a user NoBiosKey
//
/////////////////////////

int Get (void)
{
 int cycle,key;

#ifdef OLDKEYBOARD

#define CHECKKEY() bioskey(1)
#define GETKEY() bioskey(0)

#else

#if VERSION == VER_130
#define CHECKKEY() NoBiosKey(1)
#else
#define CHECKKEY() (NoBiosKey(1) & 0xFF)
#endif
#define GETKEY() NoBiosKey(0)

#endif

 do
 {
   cycle = 9;
   while (!(key = CHECKKEY()) && cycle<13)
   {
     DRAWCHAR (sx,sy,cycle++);
     WaitVBL (5);
   }
 } while (key == 0);
 DRAWCHAR (sx,sy,' ');
 return GETKEY();		// take it out of the buffer
}

/*
===========================================================================

		 CHARACTER BASED PRINTING ROUTINES

===========================================================================
*/


/////////////////////////
//
// Print
// Prints a string at sx,sy.  No clipping!!!
//
/////////////////////////

void Print (const char *str)
{
  unsigned char ch;

  while ((ch=*str++) != 0)
    if (ch == '\n')
    {
      sy++;
      sx=leftedge;
    }
    else if (ch == '\r')
      sx=leftedge;
    else
      DRAWCHAR (sx++,sy,ch);
}


///////////////////////////
//
// PrintInt
// Converts the value to a string and Prints it
//
///////////////////////////

void PrintInt (int val)
{
  itoa(val,str,10);
  Print (str);
}


////////////////////////////////////////////////////////////////////
//
// Verify a file's existence
//
////////////////////////////////////////////////////////////////////
long Verify(char *filename)
{
 int handle;
 long size;
 struct stat fileinfo;

 if ((handle=open(filename,O_BINARY))==-1) return 0;
 fstat(handle, &fileinfo);
 size = fileinfo.st_size;
 close(handle);
 return size;
}


////////////////////////////////////////////////////////////////////
//
// center Print
//
////////////////////////////////////////////////////////////////////
void PrintC(char *string)
{
 sx=1+screencenterx-(strlen(string)/2);
 Print(string);
}




////////////////////////////////////////////////////////////////////
//
// line Input routine
//
////////////////////////////////////////////////////////////////////
int Input(char *string,int max)
{
	char key;
	int count=0,loop;

	do {
		key=toupper(Get()&0xff);
		if ((key==127 || key==8)&&count>0)
		{
			count--;
			DRAWCHAR(sx,sy,BLANKCHAR);
			sx--;
		}

		if (key>=' ' && key<='z' && count<max)
		{
			*(string+count++)=key;
			DRAWCHAR(sx++,sy,key);
		}

	} while (key!=27 && key!=13);

	for (loop=count;loop<max;loop++) *(string+loop)=0;

	if (key==13) return 1;
	return 0;
}

/*
===========================================================================

			     GAME ROUTINES

===========================================================================
*/

int level/*,bestlevel*/;

char *_extension = "PCR";

//unsigned far *mapplane[4];		// points into map
//int	mapbwide,mapwwide,mapwidthextra,mapheight;


////////////////////////
//
// loadctrls
// Tries to load the control panel settings
// creates a default if not present
//
////////////////////////

void LoadCtrls (void)
{
  int handle;

  strcpy (str,"CTLPANEL.");
  strcat (str,_extension);
  if ((handle = open(str, O_RDONLY | O_BINARY, S_IWRITE | S_IREAD)) == -1)
  //
  // set up default control panel settings
  //
  {
    soundmode=spkr;
    playermode[1] = keyboard;
    playermode[2] = joystick1;

    JoyXlow [1] = JoyXlow [2] = 20;
    JoyXhigh[1] = JoyXhigh[2] = 60;
    JoyYlow [1] = JoyYlow [2] = 20;
    JoyYhigh[1] = JoyYhigh[2] = 60;
    MouseSensitivity = 5;

    key[0] = 0x48;
    key[1] = 0x49;
    key[2] = 0x4d;
    key[3] = 0x51;
    key[4] = 0x50;
    key[5] = 0x4f;
    key[6] = 0x4b;
    key[7] = 0x47;
    keyB1 = 0x1d;
    keyB2 = 0x38;
  }
  else
  {
    read(handle, &soundmode, sizeof(soundmode));
    read(handle, &playermode, sizeof(playermode));
    read(handle, &JoyXlow, sizeof(JoyXlow));
    read(handle, &JoyYlow, sizeof(JoyYlow));
    read(handle, &JoyXhigh, sizeof(JoyXhigh));
    read(handle, &JoyYhigh, sizeof(JoyYhigh));
    read(handle, &MouseSensitivity, sizeof(MouseSensitivity));
    read(handle, &key, sizeof(key));
    read(handle, &keyB1, sizeof(keyB1));
    read(handle, &keyB2, sizeof(keyB2));

    close(handle);
  }
}

void SaveCtrls (void)
{
  int handle;

  strcpy (str,"CTLPANEL.");
  strcat (str,_extension);

  if ((handle = open(str, O_WRONLY | O_BINARY | O_CREAT | O_TRUNC, S_IREAD | S_IWRITE)) == -1)
    return;

  write(handle, &soundmode, sizeof(soundmode));
  write(handle, &playermode, sizeof(playermode));
  write(handle, &JoyXlow, sizeof(JoyXlow));
  write(handle, &JoyYlow, sizeof(JoyYlow));
  write(handle, &JoyXhigh, sizeof(JoyXhigh));
  write(handle, &JoyYhigh, sizeof(JoyYhigh));
  write(handle, &MouseSensitivity, sizeof(MouseSensitivity));
  write(handle, &key, sizeof(key));
  write(handle, &keyB1, sizeof(keyB1));
  write(handle, &keyB2, sizeof(keyB2));

  close(handle);
}


/*
============================================================================

	    LZW COMPRESSION routines

============================================================================
*/

#ifdef USE_LZW

#define LZW_STACKSIZE 4002

static unsigned long lzw_bitbuffer;
static int lzw_codelen, lzw_maxcodelen, lzw_bitsavail;
static unsigned lzw_maxcode, lzw_tablesize;
static char huge *lzw_dest;
static char huge *lzw_compbuf;
static unsigned char lzw_stack[LZW_STACKSIZE];
static unsigned huge *lzw_codes;
static unsigned char huge *lzw_values;

static unsigned LZW_ReadCode(void);
static unsigned char * LZW_ExpandCode(unsigned char *stackptr, unsigned code);
static void LZW_Decompress(void);

static void huge * bloadinLZW(char *filename)
{
	int handle;
	long length, complength;
	char huge *dest;
	char huge *buffer;
	struct stat fileinfo;

	length = 0;
	complength = 0;

	handle = open(filename, O_BINARY);	// BUG? result isn't checked!
	read(handle, &length, sizeof(length));
	read(handle, &lzw_maxcodelen, sizeof(lzw_maxcodelen));
	close(handle);	// BUG? why close and then re-open the file?

	lzw_dest = paralloc(length);	// this quits if allocation failed
	dest = lzw_dest;	// this quits if allocation failed

	handle = open(filename, O_BINARY);	// BUG? result isn't checked!
	fstat(handle, &fileinfo);
	complength = fileinfo.st_size;
	close(handle);

	lzw_compbuf = Z_Malloc(complength);
#if VERSION > VER_100
	if (lzw_compbuf == NULL)
		Quit("Out of memory!  Try unloading your TSRs!");
#endif
	buffer = lzw_compbuf;

	LoadFile(filename, lzw_compbuf);

	switch (lzw_maxcodelen)
	{
	case 14:
		lzw_tablesize = 18041;
		break;
	case 13:
		lzw_tablesize = 9029;
		break;
	case 12:
		lzw_tablesize = 5021;
		break;
	}
	lzw_codelen = 9;
	lzw_maxcode = (1 << lzw_codelen)-1;
	lzw_codes = Z_Malloc(lzw_tablesize*sizeof(unsigned));
#if VERSION > VER_100
	if (lzw_codes == NULL)
		Quit("Out of memory!  Try unloading your TSRs!");
#endif
	lzw_values = Z_Malloc(lzw_tablesize);
#if VERSION > VER_100
	if (lzw_values == NULL)
		Quit("Out of memory!  Try unloading your TSRs!");
#endif
	lzw_bitsavail = 0;
	lzw_bitbuffer = 0;

	LZW_Decompress();

	Z_Free((void far *)lzw_codes);
	Z_Free((void far *)lzw_values);
	Z_Free((void far *)buffer);

	return dest;
}


static char huge *increaseHugePointer(char huge *ptr)
{
	unsigned long linearAddress = ((unsigned long)FP_SEG(ptr) << 4) + FP_OFF(ptr);
	linearAddress++;
	return MY_FP(linearAddress >> 4, linearAddress & 15);
}


#define RESETCODE	0x100
#define STOPCODE	0x101
#define STARTCODE	0x102

static void LZW_Decompress(void)
{
	unsigned char *ptr;
	unsigned code, nextcode, prevcode, prevval;
	boolean fresh;

	nextcode = STARTCODE;
	fresh = true;
	lzw_compbuf += 6;	// skip expanded length and max code length

	while ((code = LZW_ReadCode()) != STOPCODE)
	{
		if (fresh)
		{
			fresh = false;
			prevval = prevcode = code;
			*lzw_dest = prevcode;
			lzw_dest = increaseHugePointer(lzw_dest);
		}
		else if (code == RESETCODE)
		{
			fresh = true;
			lzw_codelen = 9;
			nextcode = STARTCODE;
			lzw_maxcode = (1 << lzw_codelen)-1;
		}
		else
		{
			if (code >= nextcode)
			{
				lzw_stack[0] = prevval;
				ptr = LZW_ExpandCode(&lzw_stack[1], prevcode);
			}
			else
			{
				ptr = LZW_ExpandCode(&lzw_stack[0], code);
			}
			prevval = *ptr;
			while (ptr >= lzw_stack)
			{
				*lzw_dest = *ptr--;
				lzw_dest = increaseHugePointer(lzw_dest);
			}

			if (nextcode <= lzw_maxcode)
			{
				lzw_codes[nextcode] = prevcode;
				lzw_values[nextcode] = prevval;
				nextcode++;

				if (nextcode == lzw_maxcode && lzw_codelen < lzw_maxcodelen)
				{
					//lzw_codelen++;
					lzw_maxcode = (1 << ++lzw_codelen)-1;
				}
			}
			prevcode = code;
		}
	}
}

static unsigned char * LZW_ExpandCode(unsigned char *stackptr, unsigned code)
{
	int count = 0;

	while (code > 0xFF)
	{
		*stackptr++ = lzw_values[code];
		code = lzw_codes[code];
		if (count++ >= LZW_STACKSIZE-2)	// -2 because we add another code at the end and we might have started at index 1
		{
			// this is mostly safe for Keen 1-3, but using Quit() would be better
			printf("Error during code expansion!\n");
			exit(1);
		}
	}
	*stackptr = code;

	return stackptr;
}

static unsigned LZW_ReadCode(void)
{
	unsigned code;
	int val;

	// fill the bit buffer:
	while (lzw_bitsavail <= 24)
	{
		val = *lzw_compbuf & 0xFF;
		lzw_compbuf++;

		lzw_bitbuffer |= (unsigned long)val << (24-lzw_bitsavail);
		lzw_bitsavail += 8;
	}

	// get the code from the bit buffer (bitbuffer must be unsigned!):
	code = lzw_bitbuffer >> (32-lzw_codelen);

	// shift the used bits out of the bit buffer:
	lzw_bitbuffer <<= lzw_codelen;
	lzw_bitsavail -= lzw_codelen;

	return code;
}

#endif

////////////////////////////////////////////////////////////////////
//
// Fade EGA screen in
//
////////////////////////////////////////////////////////////////////
 char colors[4][17]=
{{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3},
 {0,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,3},
 {0,0,0,0,0,0,0,0,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,3},
 {0,1,2,3,4,5,6,7,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,3}};


void FadeIn(void)
{
	union REGS regs;
	struct SREGS sregs;

	WaitVBL(1);
	sregs.es  = FP_SEG(&colors[0]);
	regs.x.dx = FP_OFF(&colors[0]);
	regs.x.ax = 0x1002;
	int86x(0x10, &regs, &regs, &sregs);
	WaitVBL(8);
	sregs.es  = FP_SEG(&colors[1]);
	regs.x.dx = FP_OFF(&colors[1]);
	regs.x.ax = 0x1002;
	int86x(0x10, &regs, &regs, &sregs);
	WaitVBL(8);
	sregs.es  = FP_SEG(&colors[3]);
	regs.x.dx = FP_OFF(&colors[3]);
	regs.x.ax = 0x1002;
	int86x(0x10, &regs, &regs, &sregs);
}

////////////////////////////////////////////////////////////////////
//
// Fade EGA screen out
//
////////////////////////////////////////////////////////////////////
void FadeOut(void)
{
	union REGS regs;
	struct SREGS sregs;

	WaitVBL(1);
	sregs.es  = FP_SEG(&colors[3]);
	regs.x.dx = FP_OFF(&colors[3]);
	regs.x.ax = 0x1002;
	int86x(0x10, &regs, &regs, &sregs);
	WaitVBL(8);
	sregs.es  = FP_SEG(&colors[2]);
	regs.x.dx = FP_OFF(&colors[2]);
	regs.x.ax = 0x1002;
	int86x(0x10, &regs, &regs, &sregs);
	WaitVBL(8);
	sregs.es  = FP_SEG(&colors[1]);
	regs.x.dx = FP_OFF(&colors[1]);
	regs.x.ax = 0x1002;
	int86x(0x10, &regs, &regs, &sregs);
	WaitVBL(8);
	sregs.es  = FP_SEG(&colors[0]);
	regs.x.dx = FP_OFF(&colors[0]);
	regs.x.ax = 0x1002;
	int86x(0x10, &regs, &regs, &sregs);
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
	_disable();

	outpw(GC_INDEX, GC_MODE); // set read / write mode 0

	outp(GC_INDEX, 4); // read map select
	outp(GC_INDEX + 1, plane); // read from this plane number

	outp(SC_INDEX, SC_MAPMASK);
	outp(SC_INDEX + 1, 1 << plane); // write to this plane only

	_enable();
}


//============
//
// DrawPic (int xcoord, int ycoord, int picnum)
//
// xcoord in bytes, ycoord in pixels
//
//============


////////////////////
//
// YLOOKUP has the offsets from screen mem of each screen line (multiples of 8)
//
////////////////////

static const unsigned int EGAylookup[264] =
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


void DrawPic(int xcoord, int ycoord, int picnum)
{
	int picwidth  = pictable[picnum].width;
	int picheight = pictable[picnum].height;
	int picxcoord = xcoord;

	char far *src = MY_FP(FP_SEG(picptr), FP_OFF(pictable[picnum].shapeptr));

	_disable();

	// wrtie to all planes
	outp(SC_INDEX, SC_MAPMASK);
	outp(SC_INDEX + 1, 15);

	// set write mode 1
	outp(GC_INDEX, GC_MODE);
	outp(GC_INDEX + 1, 1);

	_enable();

	while (picheight--)
	{
		char far *dst = MY_FP(screenseg, EGAylookup[ycoord] + picxcoord);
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
// LoadGraphics
//
////////////////////////////////////////////////////////////////////

char far *spriteSourceOffset;
char far *spriteDestOffset;

spritetype image;
spritetype huge *spritetable;
pictype huge *pictable;

int numchars,numtiles,numpics,numsprites;

void huge *charptr;
void huge *tileptr;
void huge *picptr;
unsigned int egasprites[5];	// spriteptr for each plane

#if VERSION >= VER_134
long latchsize;
#endif

void LoadGraphics(void)
{
	long spriteplanesize;
	int i, plane, p;
	boolean compression;
	unsigned size, width, height;
	unsigned char extrabits;
	grheadtype far *grhead;
	void huge *spritebuffer;
	void huge *latchbuffer;
	void far *spritebufferstart;
	void far *latchbufferstart;
	unsigned bufseg;
	char filename[13] = "?GAPICS.";
	unsigned char far *planesrc[5];
	unsigned char far *planedst[5];
	union REGS regs;
	volatile char far *ptr;
	unsigned char far *src;
	unsigned char far *dst;
	unsigned char al;
	int cx;
	unsigned char carry = 0;
	unsigned char newcarry;

	strcpy(filename, "EGAHEAD.");
	strcat(filename, _extension);

	grhead = (grheadtype far*)bloadin(filename);
	compression = grhead->compression;
	numchars = grhead->numTile8s;
	numtiles = grhead->numTile16s;
	numpics = grhead->numPics;
	numsprites = grhead->numSprites;
	spritetable = MY_FP(FP_SEG(grhead) + grhead->sprinfoStart/16, FP_OFF(grhead));

	spriteplanesize = 0;
	for (i = 0; i < grhead->numSprites*4; i++)
	{
		spriteplanesize += spritetable[i].width * spritetable[i].height;
	}
	for (i = 0; i < 5; i++)
	{
		egasprites[i] = FP_SEG(paralloc(spriteplanesize));
	}

	strcpy(filename, "EGALATCH.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (compression)
		latchbuffer = bloadinLZW(filename);
	else
#endif
		latchbuffer = bloadin(filename);
	latchbufferstart = lastparalloc;

	// start graphics mode:
	regs.x.ax = 0xD;
	int86(0x10, &regs, &regs);

	screenseg = 0xA000;
#if VERSION >= VER_100
	ptr = MY_FP(screenseg, 0x2000);
	for (i = 0; i < 4; i++)
	{
		EGAplane(i);
		*ptr = 0;
	}
#endif

	// set virtual screen width:
	outp(CRTC_INDEX, CRTC_OFFSET);
	outp(CRTC_INDEX+1, SCREENWIDTH/2);

	// set read/write mode 0:
	outpw(GC_INDEX, GC_MODE);
	
#if VERSION >= VER_134
	latchsize = grhead->latchsize;
#define LATCHSIZE latchsize
#else
#define LATCHSIZE (grhead->latchsize)
#endif

	// move EGALATCH data into EGA memory:
	for (i = 0; i < 4; i++)
	{
		bufseg = FP_SEG(latchbuffer) + (LATCHSIZE*i)/16;
		outpw(SC_INDEX, SC_MAPMASK | ((1 << i) << 8));	// write to EGA plane i
		movedata(bufseg, 0, 0xA700, 0, LATCHSIZE);
	}

	charptr = MY_FP(grhead->offTile8s/16 + 0xA700, 0);
	tileptr = MY_FP(grhead->offTile16s/16 + 0xA700, 0);
	picptr = MY_FP(grhead->offPics/16 + 0xA700, 0);
	pictable = MY_FP(FP_SEG(grhead) + grhead->picinfoStart/16, FP_OFF(grhead));

	// latch buffer is no longer needed:
	Z_Free(latchbufferstart);

	// set border color to (dark) cyan:
	regs.h.ah = 0x10;
	regs.h.al = 1;
	regs.h.bh = 3;
	int86(0x10, &regs, &regs);

	// display the "ONE MOMENT" pic while we're loading the remaining graphics:
	DrawPic(15, 76, ONEMOMENPIC);
	outpw(GC_INDEX, GC_MODE);

	strcpy(filename, "EGASPRIT.");
	strcat(filename, _extension);

#ifdef USE_LZW
	if (compression)
		spritebuffer = bloadinLZW(filename);
	else
#endif
		spritebuffer = bloadin(filename);
	spritebufferstart = lastparalloc;

	spriteDestOffset = spriteSourceOffset = 0;
	for (i = 0; i < numsprites; i++)
	{
		size = spritetable[i*4].width * spritetable[i*4].height;
		spriteSourceOffset = spritetable[i*4].shapeptr;
		spritetable[i*4].shapeptr = spriteDestOffset;

		//
		// copy the unshifted sprite data:
		//
		for (plane = 0; plane < 5; plane++)
		{
			planesrc[plane] = MY_FP(FP_SEG(spriteSourceOffset)+FP_SEG(spritebuffer)+(grhead->spritesize*plane)/16, FP_OFF(spriteSourceOffset));
			planedst[plane] = MY_FP(FP_SEG(spriteDestOffset)+egasprites[plane], FP_OFF(spriteDestOffset));

			movedata(FP_SEG(planesrc[plane]), FP_OFF(planesrc[plane]), FP_SEG(planedst[plane]), FP_OFF(planedst[plane]), size);
		}
		spriteDestOffset = MY_FP(FP_SEG(spriteDestOffset), FP_OFF(spriteDestOffset) + size);

		//
		// create 1st shifted copy of the sprite:
		//
		size = (spritetable+i*4)[1].width * (spritetable+i*4)[1].height;
		(spritetable+i*4)[1].shapeptr = spriteDestOffset;
		for (p = 0; p < 5; p++)
		{
			planedst[p] = MY_FP(FP_SEG((void far*)spriteDestOffset)+egasprites[p], FP_OFF(spriteDestOffset));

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
		spriteDestOffset = MY_FP(FP_SEG(spriteDestOffset), FP_OFF(spriteDestOffset) + size);

		//
		// create 2nd shifted copy of the sprite:
		//
		size = (spritetable+i*4)[2].width * (spritetable+i*4)[2].height;
		(spritetable+i*4)[2].shapeptr = spriteDestOffset;
		for (p = 0; p < 5; p++)
		{
			planedst[p] = MY_FP(FP_SEG((void far*)spriteDestOffset)+egasprites[p], FP_OFF(spriteDestOffset));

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
		spriteDestOffset = MY_FP(FP_SEG(spriteDestOffset), FP_OFF(spriteDestOffset) + size);

		//
		// create 3rd shifted copy of the sprite:
		//
		size = (spritetable+i*4)[3].width * (spritetable+i*4)[3].height;
		(spritetable+i*4)[3].shapeptr = spriteDestOffset;
		for (p = 0; p < 5; p++)
		{
			planedst[p] = MY_FP(FP_SEG((void far*)spriteDestOffset)+egasprites[p], FP_OFF(spriteDestOffset));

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
		spriteDestOffset = MY_FP(FP_SEG(spriteDestOffset), FP_OFF(spriteDestOffset) + size);
	}

	Z_Free(spritebufferstart);
}


/*
============================================================================

	    RLEW COMPRESSION routines

============================================================================
*/

#define RLETAG 0xFEFE

/*
======================
=
= RLEWexpand
=
======================
*/

void RLEWExpand (unsigned far *source, unsigned far *dest)
{
  long length;
  unsigned value,count,i;
  unsigned far *end;

  length = *(long far *)source;
  end = dest + (length)/2;

  source+=2;		// skip length words
//
// expand it
//
  do
  {
    value = *source++;
    if (value != RLETAG)
    //
    // uncompressed
    //
      *dest++=value;
    else
    {
    //
    // compressed string
    //
      count = *source++;
      value = *source++;

      for (i=1;i<=count;i++)
        *dest++ = value;
    }
  } while (dest<end);

}


#ifndef USE_LZW
char lzw_stack[2];
#endif


//============================================================================
//
//                           RANDOM ROUTINES
//
//============================================================================

//=================================================
//
// InitRnd (boolean randomize)
// if randomize is false, the counter is set to 0
//
//=================================================

static int indexi;
static int indexj;
static int LastRnd;

// the table (which is constantly changed)
static int RndArray[17] =
{
	1,1,2,3,5,8,13,21,54,75,129,204,323,527,850,1377,2227
};

void InitRnd(boolean randomize)
{
	LastRnd =  0;
	indexi  = 17;
	indexj  =  5;

	if (randomize)
	{
		union REGS regs;
		regs.h.ah = 0x2c;
		int86(0x21, &regs, &regs); // GetSystemTime
		RndArray[16] = regs.x.dx;
		RndArray[ 4] = regs.x.dx ^ regs.x.cx; // init w/seconds values
	}

	Rnd(0xffff); // warm up generator!
}


//=================================================
//
// unsigned Random (unsigned maxval)
// Return a random # between 0-?
//
//=================================================

int Rnd(int max)
{
	int ax = max;

	// create a mask to cut down on the # of SUBTRACTS!
	unsigned int dx = 0xffff; // full-mask
	while (true)
	{
		unsigned int carry = ax & 0x8000;
		ax <<= 1;

		if (carry)
			break;

		dx >>= 1;
	}

	// this routine was converted from the Random macro on Merlin GS
	ax = RndArray[indexi - 1] + RndArray[indexj - 1] + 1;
	RndArray[indexi - 1] = ax;

	ax += LastRnd;
	LastRnd = ax;

	indexi--;
	if (indexi == 0)
		indexi = 17;

	indexj--;
	if (indexj == 0)
		indexj = 17;

	ax &= dx; // AND our mask!
	if (ax > max)
		ax >>= 1;

	return ax;
}


//=================================================
//
// InitRndT (boolean randomize)
// Init table based RND generator
// if randomize is false, the counter is set to 0
//
//=================================================

static int rndindex;

void InitRndT(boolean randomize)
{
	if (randomize)
	{
		union REGS regs;
		regs.h.ah = 0x2c;
		int86(0x21, &regs, &regs);
		rndindex = regs.h.dl;
	}
	else
	{
		rndindex = 0;
	}
}


//=================================================
//
// int RandomT (void)
// Return a random # between 0-255
// Exit : AX = value
//
//=================================================

static const unsigned char rndtable[256] =
{
	  0,   8, 109, 220, 222, 241, 149, 107,  75, 248, 254, 140,  16,  66,
	 74,  21, 211,  47,  80, 242, 154,  27, 205, 128, 161,  89,  77,  36,
	 95, 110,  85,  48, 212, 140, 211, 249,  22,  79, 200,  50,  28, 188,
	 52, 140, 202, 120,  68, 145,  62,  70, 184, 190,  91, 197, 152, 224,
	149, 104,  25, 178, 252, 182, 202, 182, 141, 197,   4,  81, 181, 242,
	145,  42,  39, 227, 156, 198, 225, 193, 219,  93, 122, 175, 249,   0,
	175, 143,  70, 239,  46, 246, 163,  53, 163, 109, 168, 135,   2, 235,
	 25,  92,  20, 145, 138,  77,  69, 166,  78, 176, 173, 212, 166, 113,
	 94, 161,  41,  50, 239,  49, 111, 164,  70,  60,   2,  37, 171,  75,
	136, 156,  11,  56,  42, 146, 138, 229,  73, 146,  77,  61,  98, 196,
	135, 106,  63, 197, 195,  86,  96, 203, 113, 101, 170, 247, 181, 113,
	 80, 250, 108,   7, 255, 237, 129, 226,  79, 107, 112, 166, 103, 241,
	 24, 223, 239, 120, 198,  58,  60,  82, 128,   3, 184,  66, 143, 224,
	145, 224,  81, 206, 163,  45,  63,  90, 168, 114,  59,  33, 159,  95,
	 28, 139, 123,  98, 125, 196,  15,  70, 194, 253,  54,  14, 109, 226,
	 71,  17, 161,  93, 186,  87, 244, 138,  20,  52, 123, 251,  26,  36,
	 17,  46,  52, 231, 232,  76,  31, 221,  84,  37, 216, 165, 212, 106,
	197, 242,  98,  43,  39, 175, 254, 145, 190,  84, 118, 222, 187, 136,
	120, 163, 236, 249
};

int RndT(void)
{
	rndindex = (rndindex + 1) & 0xff;
	return rndtable[rndindex];
}


//====================
//
// VidInitDraw
//
//====================

extern unsigned long originx, originy;

unsigned int drawseg;
int screenpan;
unsigned int screenstart;

void VidInitDraw(void)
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
