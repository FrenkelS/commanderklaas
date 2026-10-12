#include "idlib.h"

#define MAXTILES 700

long timecount;
unsigned int screenseg;
int NBKscan, NBKascii;
soundtype soundmode;
char keydown[128];
boolean passtobios;
unsigned tile_anim0[MAXTILES], tile_anim1[MAXTILES], tile_anim2[MAXTILES], tile_anim3[MAXTILES];
char huge *SoundData;

void VidRefresh(void) {}
void RLEExpand(char far *source, char far *dest) {}
void RF_ForceRefresh(void) {}
int NoBiosKey(int parm) {return 0;}
void PauseSound(void) {}
void ContinueSound(void) {}
void PlaySound(int sound) {}
void DrawSprite(int xcoord, int ycoord, int spritenum) {}
void DrawTile(int x, int y, int tilenum) {}
void ShutdownKbd(void) {}
void ShutdownSound(void) {}
cardtype VideoID(void) {return 0;}
void InitRndT(boolean randomize) {}
void InitRnd(boolean randomize) {}
void StartupSound(void) {}
void StartupKbd(void) {}
int RndT(void) {return 0;}
int Rnd(int max) {return 0;}
void WaitEndSound(void) {}
void WaitVBL(int num) {}
void DrawChar(int x, int y, int charnum) {}
void EGAplane(int plane) {}
void DrawPic(int x, int y, int picnum) {}
