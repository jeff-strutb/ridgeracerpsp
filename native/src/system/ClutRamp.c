/* ClutRamp.c: a gauge's colours, drawn into the palette of its picture. */
#include <stdlib.h>
#include "system/ClutRamp.h"

/* The entries from x0 up to x1. The original draws them as a line into the palette with the stencil test
   off, which leaves the alpha that is there. */
static void draw_segment(GfxPalette *pal, int x0, int x1, GfxColor color)
{
    if (x0 < 0)
        x0 = 0;
    if (x1 > 256)
        x1 = 256;
    for (int x = x0; x < x1; x++)
        pal->color[x] = (pal->color[x] & 0xff000000u) | (color & 0xffffffu);
}

/* @from 0x0cb3f4
   Every segment in its first colour up to the limit, and from the limit on in its second. */
const GfxPalette *WriteClutRamp(const RampPoint *pts, int limit, CInfo *t)
{
    GfxPalette *copy;
    int done = 0, x = 0;

    if (!t->own) {
        const GfxPalette *from = t->pal ? t->pal : t->tex ? t->tex->pal : NULL;

        t->own = calloc(1, sizeof *t->own);
        if (!t->own)
            abort();
        if (from)
            *t->own = *from;
        t->pal = t->own;
    }
    for (int i = 0; pts[i].x != -1; i++) {
        if (!done) {
            int end = pts[i].x;

            if (end > limit) {
                end = limit;
                done = 1;
            }
            draw_segment(t->own, x, end, pts[i].c0);
            x = end;
        }
        if (done) {
            draw_segment(t->own, x, pts[i].x, pts[i].c1);
            x = pts[i].x;
        }
    }
    t->own->version++;
    copy = gfx_frame_alloc(sizeof *copy);
    *copy = *t->own;
    return copy;
}
