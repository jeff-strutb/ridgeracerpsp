/* FadeDisplayList.h: draws the glow over the picture. */
#ifndef SEQUENCE_FADEDISPLAYLIST_H
#define SEQUENCE_FADEDISPLAYLIST_H

#include "rr/rr_types.h"
#include "rr/rr_gfx.h"

/* The picture at half and quarter size, what is brighter than the threshold at an eighth, spread a
   pixel each way per step, and added over the whole window, whatever its shape: the smaller pictures
   are cut from the window's picture and have its shape. It leaves the
   list at GFX_ANCHOR_CENTRE with a full scissor. Nothing without steps or level. */
void WriteGlowList(GfxList *l);
/* The same at k times the glow's level. */
void WriteGlowAtLevel(GfxList *l, float k);

#endif
