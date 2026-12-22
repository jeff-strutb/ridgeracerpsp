/* The Rally-X mini game's set up, shut down and screen set up (retail 0x0e7768 to 0x0e79b0).
   The game's package (g_rallyXCommonPackage) holds the texture "RallyXTex" and the six maps Map1 to Map6;
   the maps are kept in g_rallyXMaps for the game. The screen set up turns the screen's flag word
   into the state bits passed to RallyXStep, then writes the first display list commands for the
   sprites (through the list cursor of 0x0e79b0) and reports whether the two sound flags are set. */

void BeginCallList();
void EndCallList();
unsigned int *NextCallListStart();
void CloseCallList(unsigned int *p);

class CPackage {
public:
    void *FindFile(const char *name);
};
extern CPackage g_rallyXCommonPackage;

extern "C" {
void RallyXBegin(void *arg);
void *EnterTextureFile(void *file, int id);
int FrameMicroseconds(int id);
int RallyXStep(int bits);
void SelectTexture(int id);
void GuTexFilter(int a, int b);
void GuEnable(int n);
void RallyXDraw(void);
void RallyXEnd(void);
void ReleaseTexture(int id);
unsigned int *GetSpriteListCursor(void);
void SetSpriteListCursor(unsigned int *p);
}

extern int g_mainLoopJob;        /* the game's texture-set id */
extern int g_rallyXRandomSeed;   /* seeded from the frame time (RallyXMaze.cpp steps it) */
extern void *g_rallyXMaps[6];   /* the six maps */
extern int g_padReader;       /* the screen flag word */
extern signed char g_rallyXDemo;
extern signed char g_rallyXGameEnded;

/* @implements 0x0e7768 us RallyXStart
   WHAT IT DOES: Loads the game's texture "RallyXTex" from the package and uses it for the
   texture set, then loads the six maps into g_rallyXMaps, sets up the screen with the argument
   and stores the texture-set result in g_rallyXRandomSeed. */
void RallyXStart(void *arg)
{
    void *tex = g_rallyXCommonPackage.FindFile("RallyXTex");

    EnterTextureFile(tex, 0x5000000);
    g_rallyXMaps[0] = g_rallyXCommonPackage.FindFile("Map1");
    g_rallyXMaps[1] = g_rallyXCommonPackage.FindFile("Map2");
    g_rallyXMaps[2] = g_rallyXCommonPackage.FindFile("Map3");
    g_rallyXMaps[3] = g_rallyXCommonPackage.FindFile("Map4");
    g_rallyXMaps[4] = g_rallyXCommonPackage.FindFile("Map5");
    g_rallyXMaps[5] = g_rallyXCommonPackage.FindFile("Map6");
    RallyXBegin(arg);
    g_rallyXRandomSeed = FrameMicroseconds(g_mainLoopJob);
}

/* @implements 0x0e7858 us RallyXFrame
   WHAT IT DOES: Sets up the screen. The flag word's bits are mapped to nine state bits (1 to
   0x200) which RallyXStep takes; the display is set up, the first display list commands are
   written through the list cursor, and the result is 1 when both sound flags are set. */
int RallyXFrame(void)
{
    int v = g_padReader;
    int a = 0;

    if (v & 0x10)
        a = 1;
    if (v & 0x40)
        a |= 2;
    if (v & 0x80)
        a |= 4;
    if (v & 0x20)
        a |= 8;
    if (v & 0x2000)
        a |= 0x10;
    if (v & 0x8)
        a |= 0x20;
    if (v & 0x200)
        a |= 0x40;
    if (v & 0x100)
        a |= 0x80;
    if (v & 0x4000)
        a |= 0x100;
    if (v & 0x1000)
        a |= 0x200;
    RallyXStep(a);
    BeginCallList();
    SelectTexture(0x5000000);
    GuTexFilter(0, 0);
    GuEnable(4);
    EndCallList();
    unsigned int *p = NextCallListStart();
    SetSpriteListCursor(p);
    RallyXDraw();
    p = GetSpriteListCursor();
    *p++ = 0xd4000000;
    *p++ = 0xd5043ddf;
    CloseCallList(p);
    {
        int r = 0;

        if (g_rallyXDemo && g_rallyXGameEnded)
            r = 1;
        return r;
    }
}

/* @implements 0x0e798c us RallyXStop
   WHAT IT DOES: Shuts the screen set up down: RallyXEnd and the release of the texture set
   with ReleaseTexture. */
void RallyXStop(void)
{
    RallyXEnd();
    ReleaseTexture(0x5000000);
}
