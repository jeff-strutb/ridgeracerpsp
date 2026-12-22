/* The screen fade's colour state (retail 0x0e9dc0 to 0x0e9ebc): a reset of the fade flag, the
   start-of-fade setup that marks the fade on, and the copy of the map light's fade colour into
   the fade's packed colour words. The fade step in FadeSequence.cpp and the GE list builder in
   FadeDisplayList.cpp read these words. */

extern int g_rallyXRandomSeed;            /* the fade flag cleared by the reset */
extern int g_glowSteps;            /* fade on (1) and the first fade channel */
extern int g_glowPixelFormat;            /* the fade's second channel, from the caller */
extern int g_glowPackedLevel;            /* the packed fade colour */
extern int g_glowThreshold;            /* the fade colour's third channel */
extern int g_glowLevel;            /* the fade colour's fourth channel */
extern unsigned char g_mapManager[]; /* the map (MapMgr); its light starts at 12512 */

static inline int Is(int x, int k)
{
    return x == k;
}

/* @implements 0x0e9dc0 us RallyXSeedStaticInit
   WHAT IT DOES: Clears the fade flag when called with a == 1 and b == 0xffff. Its caller
   passes those two values for the reset. */
void RallyXSeedStaticInit(int a, int b)
{
    if (Is(b, 0xffff) & Is(a, 1))
        g_rallyXRandomSeed = 0;
}

/* @implements 0x0e9de8 us RallyXSeedGlobalCtor
   WHAT IT DOES: The reset of the fade flag, with the two values the reset checks. */
void RallyXSeedGlobalCtor(void)
{
    RallyXSeedStaticInit(1, 0xffff);
}

/* @implements 0x0e9e08 us ResetGlow
   WHAT IT DOES: Marks the fade on (g_glowSteps = 1) and clears the two packed colour words that
   follow the fade colour. */
void ResetGlow(void)
{
    g_glowSteps = 1;
    g_glowPackedLevel = 0;
    g_glowThreshold = 0;
}

/* @implements 0x0e9e28 us ResetGlowDup
   WHAT IT DOES: The same start-of-fade setup as ResetGlow: fade on, and the two colour words
   cleared. It is a second copy of that routine in retail. */
void ResetGlowDup(void)
{
    g_glowSteps = 1;
    g_glowPackedLevel = 0;
    g_glowThreshold = 0;
}

/* @implements 0x0e9e48 us GlowEmptyHook
   WHAT IT DOES: An empty hook that does nothing. */
void GlowEmptyHook(void)
{
}

/* @implements 0x0e9e50 us GlowEmptyHook2
   WHAT IT DOES: An empty hook that does nothing. */
void GlowEmptyHook2(void)
{
}

/* @implements 0x0e9e58 us PictureFadeStart
   WHAT IT DOES: Copies the map light's three fade bytes into the fade state. The first byte
   (offset 432) goes to g_glowSteps; the second (433) is spread into a packed opaque colour
   (0xff000000 plus the byte in each of the three colour channels) that goes to g_glowPackedLevel, and
   also to g_glowLevel; the third (434) goes to g_glowThreshold. The argument is stored in g_glowPixelFormat. */
void PictureFadeStart(int a)
{
    unsigned char *l0 = g_mapManager;
    unsigned char *lt = l0 + 12512;
    unsigned char g = lt[433];
    unsigned char r = lt[432];
    unsigned char b = lt[434];
    unsigned int col = 0xff000000 | ((unsigned int)g << 16) | ((unsigned int)g << 8) | g;
    g_glowSteps = r;
    g_glowPackedLevel = col;
    g_glowThreshold = b;
    g_glowPixelFormat = a;
    g_glowLevel = g;
}

/* @implements 0x0e9eb4 us PictureFadeStop
   WHAT IT DOES: An empty hook that does nothing. */
void PictureFadeStop(void)
{
}
