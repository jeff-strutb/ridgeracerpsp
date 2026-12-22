/* FadeColourState.h: the settings of the glow over the picture, which covers the whole window. */
#ifndef SEQUENCE_FADECOLOURSTATE_H
#define SEQUENCE_FADECOLOURSTATE_H

#include "rr/rr_types.h"

extern int32_t g_glowSteps;             /* starts as 1: how often the glow is spread; 0 no glow */
extern int32_t g_glowPixelFormat;       /* starts as 1: the display's, as PictureFadeStart was given */
extern uint32_t g_glowPackedLevel;      /* the level in all four bytes; 0 no glow */
extern int32_t g_glowThreshold;         /* the grey taken off the picture first, 0 to 255 */
extern int32_t g_glowLevel;             /* 0 to 255 */

/* Takes the glow of the course's light: its steps, level and threshold. */
void PictureFadeStart(int pixelFormat);
void PictureFadeStop(void);             /* nothing */
/* Both: one step, no level, no threshold. */
void ResetGlow(void);
void ResetGlowDup(void);
void GlowEmptyHook(void);
void GlowEmptyHook2(void);

/* The start value of the Rally-X game's random seed (sequence/RallyX.h): 0. */
void RallyXSeedStaticInit(int a, int b);
void RallyXSeedGlobalCtor(void);

#endif
