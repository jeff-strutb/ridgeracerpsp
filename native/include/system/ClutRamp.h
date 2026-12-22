/* ClutRamp.h: painting a row of coloured segments into a texture's palette: the menus' gauges. */
#ifndef SYSTEM_CLUTRAMP_H
#define SYSTEM_CLUTRAMP_H

#include "rr/rr_gfx.h"
#include "system/TextureManager.h"      /* CInfo */

/* Where a segment ends, its colour up to the limit and past it. The list ends with x = -1. */
typedef struct RampPoint {
    int32_t x;
    GfxColor c0, c1;
} RampPoint;
RR_SIZE32(RampPoint, 0xc);

/* Paints the ramp into t's own palette (info->own, a copy of the texture's made the first time, which
   info->pal then points at), where it stays for whatever is drawn with t later. Returns a copy of
   the result that lasts for this frame: select a picture with it (gfx_texture_pal), so that two
   gauges of one frame can differ. */
const GfxPalette *WriteClutRamp(const RampPoint *pts, int limit, CInfo *t);

#endif
