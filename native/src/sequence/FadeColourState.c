/* The settings of the glow over the picture. */
#include "sequence/FadeColourState.h"

#include "race/MapManager.h"
#include "sequence/RallyXMaze.h"

int32_t g_glowSteps = 1;
int32_t g_glowPixelFormat = 1;
uint32_t g_glowPackedLevel;
int32_t g_glowThreshold;
int32_t g_glowLevel;

/* @from 0x0e9dc0
   The two values are those of the original's static construction. */
void RallyXSeedStaticInit(int a, int b)
{
    if (a == 1 && b == 0xffff)
        g_rallyXRandomSeed = 0;
}

/* @from 0x0e9de8 */
void RallyXSeedGlobalCtor(void)
{
    RallyXSeedStaticInit(1, 0xffff);
}

/* @from 0x0e9e08 */
void ResetGlow(void)
{
    g_glowSteps = 1;
    g_glowPackedLevel = 0;
    g_glowThreshold = 0;
}

/* @from 0x0e9e28 */
void ResetGlowDup(void)
{
    ResetGlow();
}

/* @from 0x0e9e48 */
void GlowEmptyHook(void)
{
}

/* @from 0x0e9e50 */
void GlowEmptyHook2(void)
{
}

/* @from 0x0e9e58 */
void PictureFadeStart(int pixelFormat)
{
    const CMapEnv *env = &g_mapManager.env;
    uint32_t level = env->glareMul;

    g_glowSteps = env->glareLoop;
    g_glowPackedLevel = 0xff000000u | level << 16 | level << 8 | level;
    g_glowThreshold = env->glareThr;
    g_glowPixelFormat = pixelFormat;
    g_glowLevel = (int32_t)level;
}

/* @from 0x0e9eb4 */
void PictureFadeStop(void)
{
}
