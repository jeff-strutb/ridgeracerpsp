/* ScreenSample.c: how much of a small square of the screen no scenery hides. */
#include "rr/rr_view.h"
#include "system/ScreenSample.h"

/* @from 0x020cd4
   The square is measured against the scene's depth. Outside the window there is nothing to see: the
   original samples no pixel there and gets 0. */
void WriteScreenSampleSum(const ViewPos *pos, int mode, float *result, GfxList *l)
{
    static const uint8_t size[3] = { 4, 8, 16 };
    const RrView *w = rr_view();
    float x = pos->x, y = pos->y;
    int n, half;

    if (mode < 0 || mode > 2) {
        *result = 0.0f;
        return;
    }
    n = size[mode];
    half = n / 2;
    if (x + (float)half <= w->x0 || x - (float)half >= w->x1 || y + (float)half <= w->y0 || y - (float)half >= w->y1) {
        *result = 0.0f;
        return;
    }
    gfx_visibility(l, x, y, pos->z, n, result);
}

/* @from 0x02048c
   Its high bit chose how the sum was read back. */
void SampleScreenAreaToTarget(const ViewPos *pos, int mode, float *result, GfxList *l)
{
    WriteScreenSampleSum(pos, mode & 0x7f, result, l);
}
