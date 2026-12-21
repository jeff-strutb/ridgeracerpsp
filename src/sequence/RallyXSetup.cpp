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

/* @draft 0x0e7858 us RallyXFrame
   WHAT IT DOES: Sets up the screen. The flag word's bits are mapped to nine state bits (1 to
   0x200) which RallyXStep takes; the display is set up, the first display list commands are
   written through the list cursor, and the result is 1 when both sound flags are set.
   DRAFT: 8 words differ (was 14), part (1) below only. (1) Retail copies the GetSpriteListCursor result into a0 first
   and does both stores and both 4-byte steps on a0 (the last in the CloseCallList delay slot);
   here the cursor stays in v0 and is moved to a0 at the call. Cycle 2026-11-16 tried the
   in-place step 'p++; CloseCallList(p);' instead of p + 1: identical output (no effect).
   (2) The result: retail keeps it in a0 (move a0,zero in the first branch's delay slot, li a0,1
   as a bnezl likely slot, move v0,a0 at the end), i.e. one result variable set 0 then 1;
   here two returns give v0 constants. Second pass 2026-11-16 applied 'int r = 0; if (g_rallyXDemo
   && g_rallyXGameEnded) r = 1; return r;': (2) now matches exactly (14 -> 8 words). Part (1) remains.
   2026-11-16 third cycle, diagnosed (no change made): local-alloc. The cursor p (pseudo 197) is
   copied from v0 at the call (copy suggestion v0) and dies in `p + 4` (pseudo 200, tied to p,
   copy suggestion a0). block_alloc's first pass gives suggested qtys their first free suggested
   reg in register order, and v0 is free over p's life, so p gets v0. Retail's p in a0 needs v0
   busy over p's life or no v0 suggestion on p (e.g. p not a plain copy of the call result, or
   p left to global-alloc); no source shape for that found. The RTL itself (store, p += 4,
   store, a0 = p + 4) already has retail's shape.
   REMAINING DIFFERENCE: 8 words: retail moves the list cursor to a second register before the
   two command words; here the same register is stepped. */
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
    SetSpriteListCursor(NextCallListStart());
    RallyXDraw();
    {
        unsigned int *p = GetSpriteListCursor();

        *p = 0xd4000000;
        p++;
        *p = 0xd5043ddf;
        CloseCallList(p + 1);
    }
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
