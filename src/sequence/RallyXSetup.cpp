/* The Rally-X mini game's set up, shut down and screen set up (retail 0x0e7768 to 0x0e79b0).
   The game's package (D_1d8bb8) holds the texture "RallyXTex" and the six maps Map1 to Map6;
   the maps are kept in D_27ebd8 for the game. The screen set up turns the screen's flag word
   into the state bits passed to f_02ea2c, then writes the first display list commands for the
   sprites (through the list cursor of 0x0e79b0) and reports whether the two sound flags are set. */

void BeginCallList();
void EndCallList();

class CPackage {
public:
    void *FindFile(const char *name);
};
extern CPackage D_1d8bb8;

extern "C" {
void f_02e264(void *arg);
void *f_022d00(void *file, int id);
int FrameMicroseconds(int id);
int f_02ea2c(int bits);
void f_023158(int id);
void f_118738(int a, int b);
void f_1166d4(int n);
int f_0216d8(void);
void f_0216e8(void *p);
void f_02ebc8(void);
void f_02e9e8(void);
void f_023250(int id);
int f_0e79bc(void);
void f_0e79b0(int p);
}

extern int g_mainLoopJob;        /* the game's texture-set id */
extern int D_27ebd4;        /* the result of FrameMicroseconds */
extern void *D_27ebd8[6];   /* the six maps */
extern int g_padReader;       /* the screen flag word */
extern signed char D_2400c3;
extern signed char D_2400c4;

/* @implements 0x0e7768 us f_0e7768
   WHAT IT DOES: Loads the game's texture "RallyXTex" from the package and uses it for the
   texture set, then loads the six maps into D_27ebd8, sets up the screen with the argument
   and stores the texture-set result in D_27ebd4. */
void f_0e7768(void *arg)
{
    void *tex = D_1d8bb8.FindFile("RallyXTex");

    f_022d00(tex, 0x5000000);
    D_27ebd8[0] = D_1d8bb8.FindFile("Map1");
    D_27ebd8[1] = D_1d8bb8.FindFile("Map2");
    D_27ebd8[2] = D_1d8bb8.FindFile("Map3");
    D_27ebd8[3] = D_1d8bb8.FindFile("Map4");
    D_27ebd8[4] = D_1d8bb8.FindFile("Map5");
    D_27ebd8[5] = D_1d8bb8.FindFile("Map6");
    f_02e264(arg);
    D_27ebd4 = FrameMicroseconds(g_mainLoopJob);
}

/* @draft 0x0e7858 us f_0e7858
   WHAT IT DOES: Sets up the screen. The flag word's bits are mapped to nine state bits (1 to
   0x200) which f_02ea2c takes; the display is set up, the first display list commands are
   written through the list cursor, and the result is 1 when both sound flags are set.
   DRAFT: 8 words differ (was 14), part (1) below only. (1) Retail copies the f_0e79bc result into a0 first
   and does both stores and both 4-byte steps on a0 (the last in the f_0216e8 delay slot);
   here the cursor stays in v0 and is moved to a0 at the call. Cycle 2026-11-16 tried the
   in-place step 'p++; f_0216e8(p);' instead of p + 1: identical output (no effect).
   (2) The result: retail keeps it in a0 (move a0,zero in the first branch's delay slot, li a0,1
   as a bnezl likely slot, move v0,a0 at the end), i.e. one result variable set 0 then 1;
   here two returns give v0 constants. Second pass 2026-11-16 applied 'int r = 0; if (D_2400c3
   && D_2400c4) r = 1; return r;': (2) now matches exactly (14 -> 8 words). Part (1) remains.
   2026-11-16 third cycle, diagnosed (no change made): local-alloc. The cursor p (pseudo 197) is
   copied from v0 at the call (copy suggestion v0) and dies in `p + 4` (pseudo 200, tied to p,
   copy suggestion a0). block_alloc's first pass gives suggested qtys their first free suggested
   reg in register order, and v0 is free over p's life, so p gets v0. Retail's p in a0 needs v0
   busy over p's life or no v0 suggestion on p (e.g. p not a plain copy of the call result, or
   p left to global-alloc); no source shape for that found. The RTL itself (store, p += 4,
   store, a0 = p + 4) already has retail's shape. */
int f_0e7858(void)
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
    f_02ea2c(a);
    BeginCallList();
    f_023158(0x5000000);
    f_118738(0, 0);
    f_1166d4(4);
    EndCallList();
    f_0e79b0(f_0216d8());
    f_02ebc8();
    {
        int *p = (int *)f_0e79bc();

        *p = 0xd4000000;
        p++;
        *p = 0xd5043ddf;
        f_0216e8(p + 1);
    }
    {
        int r = 0;

        if (D_2400c3 && D_2400c4)
            r = 1;
        return r;
    }
}

/* @implements 0x0e798c us f_0e798c
   WHAT IT DOES: Shuts the screen set up down: f_02e9e8 and the release of the texture set
   with f_023250. */
void f_0e798c(void)
{
    f_02e9e8();
    f_023250(0x5000000);
}
