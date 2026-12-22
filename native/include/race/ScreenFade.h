/* ScreenFade.h: the picture before drawn back over the screen, one shade in the middle and another at
 * the edges. */
#ifndef RACE_SCREENFADE_H
#define RACE_SCREENFADE_H

#include "rr/rr_gfx.h"
#include "rr/rr_types.h"

extern int32_t g_fadeInset RR_DATA(0x1d5e20);   /* texels cut off at the edges */
extern int32_t g_fadeLevel;                     /* the alpha at the edges; 0: nothing is drawn */
extern int32_t g_fadeCentreAlpha;
extern int32_t g_fadeGrey;                      /* 0..255 */

void ResetFade(void);
void StopFade(void);                    /* nothing */
void WriteFadeFan(GfxList *l);          /* to the window's edges (GFX_ANCHOR_FILL) */
void UpdateFade(void);                  /* nothing */

#endif
