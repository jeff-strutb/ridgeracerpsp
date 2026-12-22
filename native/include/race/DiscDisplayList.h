/* DiscDisplayList.h: the round mask of the race's map disc: only what lies inside it is drawn between
 * WriteDiscMask and EndDiscMask (a sprite group's quads with SwgQuad.mask). */
#ifndef RACE_DISCDISPLAYLIST_H
#define RACE_DISCDISPLAYLIST_H

#include "rr/rr_gfx.h"

extern float g_discScale;               /* 0.01 and below: no mask */

void SetDiscScale(float s);
/* A disc of 50 game pixels at the scale 1, in the middle of the map's place at (60.5, 212.5): it goes where the
   gfx_anchor and the gfx_object in effect put it. Afterwards texture and blending are on, depth test, lighting
   and culling off. */
void WriteDiscMask(GfxList *l);
void EndDiscMask(GfxList *l);

#endif
