/* ScreenSample.h: how much of a small square of the screen nothing hides: for the cars' lamps.
 *
 * The original draws a marker, adds its pixels up in video memory and reads the sum back a frame
 * later. gfx_visibility gives the same answer. */
#ifndef SYSTEM_SCREENSAMPLE_H
#define SYSTEM_SCREENSAMPLE_H

#include "system/GraphicsDraw.h"        /* ViewPos */

/* The low bits of mode choose the square around pos: 0 4 x 4, 1 8 x 8, 2 16 x 16. The share that is
   visible, 0..1, is in *result a tick or two later; result must stay where it is until then. pos is
   where CView_Project puts the point, so it may lie outside 480 x 272; the anchor must be
   GFX_ANCHOR_CENTRE. Skip what is outside rr_view()'s edges, not outside 480 x 272. */
void WriteScreenSampleSum(const ViewPos *pos, int mode, float *result, GfxList *l);
/* The same; the game never calls it. */
void SampleScreenAreaToTarget(const ViewPos *pos, int mode, float *result, GfxList *l);

#endif
