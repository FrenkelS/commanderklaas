/* Reconstructed Commander Keen 1-3 Source Code
 * Copyright (C) 2021-2025 K1n9_Duk3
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

#ifndef __KD_DEF_H__
#define __KD_DEF_H__

#include "idlib.h"

/*
=============================================================================

			GLOBAL CONSTANTS

=============================================================================
*/
#define NUMLEVELS	16
#define MAXTEXTLINES 200

#define EXTRASCORE 20000

// Messie constants for Keen 3:
#define MESSIESPEED 2	// movement speed, in pixels
#define MESSIEMOVES (16/MESSIESPEED)	// must move this many times to pass through one tile

#if (EPISODE == 1)
#define NUMWARPS 3
#elif (EPISODE == 3)
#define NUMWARPS 16
#else
#define NUMWARPS 0
#endif

#define BIGBUFFERSIZE 0x10000


/*
=============================================================================

			TYPES

=============================================================================
*/

// compile-time checks that *should* work for any C/C++ compiler:

#define VERIFY_EXPRESSION(expr, name) typedef char name[(expr)? 1 : -1]
#define VERIFY_SIZE(type, size) VERIFY_EXPRESSION(sizeof(type) == size, type##SizeTest)

/*
If you get a compiler error for any of the following lines, it means the size
check has failed and you need to change the type declaration into
the correct base type for your compiler.
*/
VERIFY_SIZE(uint8_t,  1);
VERIFY_SIZE( int8_t,  1);
VERIFY_SIZE(uint16_t, 2);
VERIFY_SIZE( int16_t, 2);
VERIFY_SIZE(uint32_t, 4);
VERIFY_SIZE( int32_t, 4);

// size checks for IDLIB.H structures:
VERIFY_SIZE(spksndtype, 16);
VERIFY_SIZE(spritetype, 32);
VERIFY_SIZE(pictype, 16);
#if VERSION >= VER_132
VERIFY_SIZE(grheadtype, 54);
#else
VERIFY_SIZE(grheadtype, 48);
#endif
VERIFY_SIZE(LevelDef, 16);

/*
=============================================================================

			      REFRESH

=============================================================================
*/

#define MINTICS	6
#define MAXTICS	15

#define G_T_SHIFT	12
#define G_P_SHIFT	8

#define TILEGLOBAL	(1l << G_T_SHIFT)
#define PIXGLOBAL 	(1l << G_P_SHIFT)

#define TILE_TO_GLOBAL(n)	((int32_t)(n) << G_T_SHIFT)
#define GLOBAL_TO_TILE(n)	((int32_t)(n) >> G_T_SHIFT)
#define PIXEL_TO_GLOBAL(n)	((int32_t)(n) << G_P_SHIFT)
#define GLOBAL_TO_PIXEL(n)	((int32_t)(n) >> G_P_SHIFT)

#if VERSION <= VER_131
#define TILE_ALIGN(x) x = x & ~(TILEGLOBAL-1)
#else
#define TILE_ALIGN(x) (x) &= ~(TILEGLOBAL-1);
#endif

#define PORTTILESWIDE 21
#define PORTTILESHIGH 14
#if VERSION < VER_100
#define BIGPORTSIZE (PORTTILESHIGH*PORTTILESWIDE)
#else
#define BIGPORTSIZE ((PORTTILESHIGH+1)*(PORTTILESWIDE+1))
#endif

typedef struct
{
	int16_t x, y;
	int16_t num;
} drawtype;

/*
=============================================================================

			   COMMANDER KEEN MAIN

=============================================================================
*/

#define WORLDMAP  80	// level number for world map
#define ENDINGMAP 81	// level number for ending sequence
#define TITLEMAP  90	// level number for title screen, main menu, etc.

// origin positions for title screen, order screen, etc. (for TITLEMAP)
#define X_TITLE         (2*TILEGLOBAL)
#define X_ORDER         (22*TILEGLOBAL)
#define X_STORY         (42*TILEGLOBAL)
#define X_ID            (63*TILEGLOBAL)
#define X_HIGH          (84*TILEGLOBAL)
#define X_APOGEE        (104*TILEGLOBAL)

#define Y_TITLE         (2*TILEGLOBAL)
#define Y_ORDER         (2*TILEGLOBAL)
#define Y_STORY         (2*TILEGLOBAL)
#define Y_ID            (2*TILEGLOBAL-(TILEGLOBAL/4))
#define Y_HIGH          (2*TILEGLOBAL)
#define Y_APOGEE        (2*TILEGLOBAL)

#define SCREENTIME      2400    // # of tics to wait (about 145 tics per second)


typedef enum
{
	nothing,
	keenobj,
#if (EPISODE == 1)
	yorpobj,
	gargobj,
	vorticonobj,
	butlerobj,
	tankobj,
	classtype_7,
	chainobj,
	volatileobj,	// used as a marker - objects of the following types are removed when off-screen
	shotobj,
	enemyshotobj,
	icechunkobj,
	splashobj,
	deadobj,
	iceballobj,
#elif (EPISODE == 2)
	gruntobj,
	youthobj,
	eliteobj,
	scrubobj,
	guardobj,
	platformobj,
	sparkobj,
	volatileobj,	// used as a marker - objects of the following types are removed when off-screen
	shotobj,
	enemyshotobj,
	splashobj,
	deadobj,
#elif (EPISODE == 3)
	gruntobj,
	youthobj,
	womanobj,
	meepobj,
	ninjaobj,
	foobobj,
	ballobj,
	jackobj,
	platformobj,
	classtype_11,
	heartobj,
	sparkobj,
	volatileobj,	// used as a marker - objects of the following types are removed when off-screen
	shotobj,
	enemyshotobj,
	meepwaveobj,
	splashobj,
	deadobj,
#endif
	NUMCLASSTYPES
} classtype;

typedef struct objstruct
{
	classtype obclass;
	boolean active;
	int32_t x, y;
	int32_t left, top, right, bottom;
	int16_t xmove, ymove;
	int16_t xspeed, yspeed;
	int16_t health;
	int16_t baseshape, shapenum;
	int16_t temp1, temp2, temp3, temp4;
	void (*think)(void);
	void (*contact)(struct objstruct*, struct objstruct*);
} objtype;
typedef void (*objcontact)(struct objstruct*, struct objstruct*);	// for typecasting


// Note:
// SHADOW KNIGHTS also uses something very similar to the following struct and
// it has the error message "PObj list overflow!" associated with it. I don't
// know what the P in "PObj" actually stands for.
typedef enum
{
	POBJ_NOTHING,
	POBJ_OPENDOOR,
	POBJ_BRIDGE,
	POBJ_CANNON,
#if (EPISODE == 1)
	POBJ_BLOCKFALL,
#endif
	POBJ_BORDERFLASH,
#if (EPISODE == 2)
	POBJ_TANTALUSEXPLOSION,
#elif (EPISODE == 3)
	POBJ_TURRET,
	POBJ_ARM,
	POBJ_FOOT,
	POBJ_DESTROYARMS,
	POBJ_DESTROYMACHINE,
#endif
	NUMPCLASSTYPES
} pobjclass;

typedef struct pobjstruct
{
	int32_t x, y;
	pobjclass type;
	int16_t temp1, temp2, temp3, temp4, temp5, temp6,
		temp7, temp8, temp9, temp10, temp11, temp12;
	void (*think)(struct pobjstruct*);
} pobjtype;
typedef void (*pobjthink)(struct pobjstruct*);	// for typecasting

enum
{
	CITY_LONDON,
	CITY_CAIRO,
	CITY_SYDNEY,
	CITY_NEWYORK,
	CITY_PARIS,
	CITY_ROME,
	CITY_MOSCOW,
	CITY_WASHINGTONDC,
	NUMCITIES
};

#define BLOCK_NONE  0
#define BLOCK_LEFT  1
#define BLOCK_DOWN  2
#define BLOCK_RIGHT 4
#define BLOCK_UP    8

typedef struct
{
	int16_t x, y;
	int16_t type;
} entrancetype;

typedef struct
{
	int32_t x, y;
	int16_t tag;
} warptype;

#define NUMKEYS 4

typedef PACKEDATTR_PRE struct
{
	int16_t gotJoystick, gotVacuum, gotEverclear, gotPogo, gotBattery;
	int16_t keys[NUMKEYS];
	int16_t leveldone[NUMLEVELS];
	int16_t lives;
	int16_t ammo;
	int32_t score;
	int32_t worldx, worldy;
	int32_t worldoriginx, worldoriginy;
	int16_t citySaved[NUMCITIES];
#if VERSION >= VER_100
	int16_t _unused;
#endif
} PACKEDATTR_POST gametype;

VERIFY_SIZE(gametype, 92);


#define HIGHSCORE_NUMENTRIES 7
#define HIGHSCORE_NAMELENGTH 12
typedef struct
{
	int32_t scores[HIGHSCORE_NUMENTRIES];
	int16_t gotJoystick[HIGHSCORE_NUMENTRIES];
	int16_t gotBattery[HIGHSCORE_NUMENTRIES];
	int16_t gotEverclear[HIGHSCORE_NUMENTRIES];
	int16_t gotVacuum[HIGHSCORE_NUMENTRIES];
#if VERSION >= VER_100
	int16_t citiesSaved[HIGHSCORE_NUMENTRIES];
	int16_t _unused[HIGHSCORE_NUMENTRIES];
#endif
	char names[HIGHSCORE_NUMENTRIES][HIGHSCORE_NAMELENGTH+1];
} highscoretype;

VERIFY_SIZE(highscoretype, 204);


typedef enum
{
	ex_nothing, ex_completed, ex_warped, ex_tantalus
} exittype;

#if VERSION <= VER_110
#define MAXOBJECTS	60
#else
#define MAXOBJECTS	80
#endif
#define MAXPOBJECTS	16

typedef struct
{
	uint16_t off, len;
} linetype;


#define MAXANIMS 10

typedef struct
{
	boolean used;
	int16_t x, y;
	int16_t speed;
	int16_t animdelay;
	int16_t shapenums[4];
	int16_t dirptr;	// actually a (near) pointer to int8_t, but treated as a number 
	int16_t dirindex;
	int16_t frame;
	int16_t ID;
} animtype;


/*
=============================================================================

			   INCLUDED DATA

=============================================================================
*/

extern uint8_t far endscreen[];

extern int nexttile[], intile[],
	northwall[], eastwall[],
	southwall[], westwall[];

/*
=============================================================================

			   KEENMAIN.C

=============================================================================
*/

extern uint32_t lasttimecount;
extern int32_t monxmax, monymax, originxmin, originymin;
extern int32_t playerxmax, playerymax, originxmax, originymax;
extern int16_t ox, oy;	// tile origin
extern int32_t originx, originy;	// origin in global units
extern uint16_t tilesshown;

extern gametype gamestate;

extern boolean cheatmode;
extern int32_t lastextra;
extern boolean resetgame;
extern exittype LevelDone;
extern int16_t cyclespeed;
extern uint16_t tics;
extern objtype obon;

extern int16_t numobj;
extern objtype objlist[MAXOBJECTS];
extern int16_t pobjcount;
extern pobjtype pobjlist[MAXPOBJECTS];

extern boolean lightson;
extern int16_t lastdir;
extern ControlStruct ctrl, ctrl2;
extern int16_t ankhtime;
extern int16_t levelnum;

extern boolean SNDstarted,KBDstarted;	// whether int handlers were started

extern char huge *helptextPtr;
extern char huge *storytxtPtr;
extern char huge *endtextPtr;
extern char huge *previewsPtr;

extern int32_t worldkeenx, worldkeeny, worldCamX, worldCamY, oldx, oldy;

#if (EPISODE == 3)
extern warptype warps[];
#endif
#if (EPISODE == 3)
extern int32_t messiexmove, messieymove, messiex, messiey;
extern int16_t messiecount, messieshape, messiecooldown;
extern int16_t messieoldtilex, messieoldtiley, messiestate;
#endif

extern boolean restoredGame, forcemenu;
extern int16_t LevelNumber;
extern uint16_t infoBlockMask;

extern linetype *textLineOffsets;
extern char huge *textdataPtr;
extern int16_t textWindowX, textWindowMinY, textVisibleLines, textWindowMaxY;

extern warptype warpspots[];

extern linetype line_offsets[MAXTEXTLINES];

extern boolean canSave;
extern highscoretype highscores;
/*
=============================================================================

=============================================================================
*/

void RF_Clear(void);
void RF_Refresh(void);
boolean RF_PlaceSprite(int32_t x, int32_t y, int16_t shapenum);
boolean RF_PlaceTile(int32_t x, int32_t y, int16_t tilenum);

void ReadLevel(int16_t number);
void DrawPicFile(char *filename);
void DoDrawPicFile(void far *buffer);
void SaveScreenshot(void);
boolean DoFkeys(void);
void GivePoints(int16_t toadd);
void ShowStatusScreen(void);
void HandleUserKeys(void);
void Quit(char *error, ...);

/*
=============================================================================

			   KEENACTS.C

=============================================================================
*/

#if (EPISODE == 2)

void SpawnGrunt(int16_t x, int16_t y);
void SpawnYouth(int16_t x, int16_t y);
void SpawnElite(int16_t x, int16_t y);
void SpawnScrub(int16_t x, int16_t y);
void SpawnGuard(int16_t x, int16_t y);
void SpawnPlatformX(int16_t x, int16_t y);
void SpawnSpark(int16_t x, int16_t y);
void GruntWalk(void);
void GruntJump(void);
void GruntStand(void);
void GruntContact(objtype *ob, objtype *hit);
void YouthWalk(void);
void YouthJump(void);
void YouthContact(objtype *ob, objtype *hit);
void EliteWalk(void);
void EliteShoot(void);
void EliteJump(void);
void EliteContact(objtype *ob, objtype *hit);
void ScrubWalkLeft(void);
void ScrubWalkDown(void);
void ScrubWalkRight(void);
void ScrubWalkUp(void);
void ScrubFall(void);
void ScrubContact(objtype *ob, objtype *hit);
void GuardMove(void);
void GuardShoot(void);
void GuardStand(void);
void GuardContact(objtype *ob, objtype *hit);
void PlatformMove(void);
void PlatformTurn(void);
void SparkThink(void);
void SparkContact(objtype *ob, objtype *hit);
void ExplodeTile(int16_t x, int16_t y, int16_t newtile);
void TantalusExplode(pobjtype *pob);
void KeenFrozen(void);
void ShowMessage(void);
void TheEarthExplodes(void);

#elif (EPISODE == 3)

void SpawnGrunt(int16_t x, int16_t y);
void SpawnYouth(int16_t x, int16_t y);
void SpawnWoman(int16_t x, int16_t y);
void SpawnMeep(int16_t x, int16_t y);
void SpawnNinja(int16_t x, int16_t y);
void SpawnFoob(int16_t x, int16_t y);
void SpawnBall(int16_t x, int16_t y);
void SpawnJack(int16_t x, int16_t y);
void SpawnPlatformX(int16_t x, int16_t y);
void SpawnPlatformY(int16_t x, int16_t y);
void SpawnTurretE(int16_t x, int16_t y);
void SpawnTurretS(int16_t x, int16_t y);
void SpawnSpark(int16_t x, int16_t y);
void SpawnHeart(int16_t x, int16_t y);
void SpawnArm(int16_t x, int16_t y);
void SpawnFoot(int16_t x, int16_t y, int16_t dir);
void GruntWalk(void);
void GruntJump(void);
void GruntStand(void);
void GruntContact(objtype *ob, objtype *hit);
void YouthWalk(void);
void YouthJump(void);
void YouthContact(objtype *ob, objtype *hit);
void WomanWalk(void);
void WomanShoot(void);
void SpawnWomanShot(int32_t x, int32_t y, int16_t xspeed);
void WomanShotThink(void);
void WomanShotContact(objtype *ob, objtype *hit);
void WomanContact(objtype *ob, objtype *hit);
void MeepWalk(void);
void MeepSing(void);
void MeepContact(objtype *ob, objtype *hit);
void MeepWaveThink(void);
void NinjaStand(void);
void NinjaJump(void);
void NinjaContact(objtype *ob, objtype *hit);
void FoobWalk(void);
void FoobRun(void);
void FoobYell(void);
void FoobContact(objtype *ob, objtype *hit);
void JackThink(void);
void BallThink(void);
void PlatformThink(void);
void PlatformTurn(void);
void TankShotThink(void);
void TurretEThink(pobjtype *pob);
void TurretSThink(pobjtype *pob);
void SparkThink(void);
void SparkContact(objtype *ob, objtype *hit);
void HeartThink(void);
void HeartContact(objtype *ob, objtype *hit);
void ExplodeTile(int16_t x, int16_t y, int16_t newtile);
void DestroyArms(pobjtype *pob);
void DestroyManglingMachine(pobjtype *pob);
void ArmThink(pobjtype *pob);
void FootThink(pobjtype *pob);
void FootIdle(pobjtype *pob);
void KeenFrozen(void);
void ShowMessage(void);
void KeenWindow(int16_t width, int16_t height);
void MortWindow(int16_t width, int16_t height);
boolean BossDelay(int16_t vbls);
boolean BossTypeText(char *text);
void BossLevelIntro(void);
void PhotoFlash(void);

void UpdateMessie(objtype *keen);

#endif

void RemoveThink(void);
void BadThink(void);
void BadContact(objtype *ob, objtype *hit);
objtype *FindFreeObj(void);
pobjtype *FindFreePObj(void);
boolean ObjectsCollide(objtype *ob1, objtype *ob2);
void UpdateObonHitbox(void);
void UpdateObjHitbox(objtype *ob);
void AccelerateX(int16_t amount);
void AccelerateY(int16_t max, int16_t amount);
void DoGravity(void);
int16_t MoveObon(void);
int16_t ClipMoveObon(void);
void RideObj(objtype *ob, objtype *plat);
void PushObj(objtype *ob, objtype *solid);
boolean RemoveInactive(void);
void NullThink(void);
void PlayerCheckMapBorders(void);
void ScrollScreen(void);
void TurnLightsOn(void);
void TurnLightsOff(void);
void ToggleSwitch(void);
void KeenWalk(void);
void KeenStartJump(void);
void KeenJump(void);
void KeenShoot(void);
void KeenPogoAir(void);
void KeenPogoGround(void);
void KeenExit(void);
void KeenDead(void);
void HurtKeen(void);
void KillKeen(void);
void PlayerCheckTiles(void);
void KeenContact(objtype *ob, objtype *hit);
void SpawnPlayerShot(int32_t x, int32_t y);
void ShotSplash(void);
void ShotThink(void);
void ShotContact(objtype *ob, objtype *hit);
void DeadThink(void);
void DyingThink(void);
void SpawnEnemyShot(int32_t x, int32_t y, int16_t xspeed);
void EnemyShotContact(objtype *ob, objtype *hit);
void BorderFlash(pobjtype *pob);
void BridgeCreate(pobjtype *pob);
void BridgeRemove(pobjtype *pob);
exittype LevelLoop(int16_t currentlevel);

#define NullContact	((objcontact)NullThink)
#define NullPThink	((pobjthink)NullThink)

/*
=============================================================================

			   KEENMENU.C

=============================================================================
*/

extern int16_t storyanim[];

void DemoLoop(void);
int ErrorHandler(void);
void WorldMap(void);
void ScanWorldMap(void);
void EraseWindow(void);
void TypeText(char *text);
void DoFinale(void);
void WarpToSecretLevel(void);
void CheckHighScore(void);
void ShowLives(void);
void GetPlayerPosition(int32_t *xglobal, int32_t *yglobal);
void MenuLoop(void);
boolean MainMenuLoop(int16_t screen);
void DrawMainMenu(void);
void DrawMainMenuScreen(void);

/*
=============================================================================

			   KEENSCRN.C

=============================================================================
*/

void Previews(void);
void ShowAboutId(void);
void DrawTitlePics(void);
void DrawTitleScreen(void);
void DrawAboutId(void);
void DrawIdScreen(void);
void DrawHighscores(void);
void DrawScoreScreen(void);
void ShowScoreScreen(void);
void SaveMenu(void);
boolean RestoreMenu(void);
void ShowStoryText(void);
void ShowHelpText(void);
void DrawTextEx(boolean useGrey, int16_t x, int16_t y, char *text);
void DrawTextWindow(void);
void DrawTextScreen(char huge *textPtr, int16_t minY, int16_t maxY);
void ShowText(char huge *textPtr, int16_t minY, int16_t maxY);
void DrawApogeePic(void);
void DrawIntroPics(void);
void ShowApogeeIntro(void);
void ShowOrderingScreen(boolean timed);
void DrawOrderingInfo(void);
void DrawOrderingScreen(void);
void PrintGrey(char *text);

/*
=============================================================================

			   WRLDKEEN.C

=============================================================================
*/

boolean ClipMapKeen(objtype *ob);
void ControlMapKeen(ControlStruct ctrl, objtype *ob);
boolean CheckMapKeenTiles(int16_t num, objtype *ob, int16_t spotX, int16_t spotY);
void Ack(void);

/*
=============================================================================

			   TEXTVIEW.C

=============================================================================
*/

void DrawTextLines(int16_t x, int16_t y, char huge *textPtr, linetype *lineoffs, uint16_t numlines);
void PrepareText(char huge *textPtr);
uint16_t GetLineOffsets(char huge *textPtr, linetype *lineoffs, uint16_t width, uint16_t maxlines);
void ScrollTextWindow(int16_t minY, int16_t maxY, int16_t dir);

void PlayAnimation(int16_t *data);

#endif
