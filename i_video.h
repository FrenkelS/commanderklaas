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
