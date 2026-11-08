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
int NoBiosKey1(void);
int NoBiosKey0(void);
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

void Z_FreePtr(void far *ptr);
void Z_FreeSeg(segment_t seg);
void huge *Z_MallocPtr(uint32_t size);
segment_t Z_MallocSeg(uint32_t size);
void huge *increaseHugePointer(void huge *ptr);
void huge *addHugePointer(void huge *ptr, int32_t size);
void far *normalizeFarPointer(void far *ptr);

unsigned long GetSystemTime(void);

int ErrorHandler(void);

void Quit(char *error, ...);
