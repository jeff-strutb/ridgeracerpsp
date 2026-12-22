/* The round mask of the race's map: draws the disc into the stencil and lets only what lies on it through,
 * until EndDiscMask. */
#include "race/DiscDisplayList.h"

#include "race/DiscVertexTable.h"

float g_discScale;

/* The disc's points on the screen, y up in the table and down here. */
static GfxVtx *PlaceDisc(const GfxVtx *v, int n)
{
    GfxVtx *out = gfx_vtx(n);
    float h = g_discScale * 37.0f / 100.0f * 2.0f;      /* of half the screen's height, which is 136 */
    float r = h * 0.5f * 136.0f / 128.0f;

    for (int i = 0; i < n; i++) {
        out[i] = v[i];
        out[i].x = 60.5f + v[i].x * r;
        out[i].y = 212.5f - v[i].y * r;
    }
    return out;
}

/* @from 0x0e7114
   Clears the stencil in the square around the disc, sets it on the disc, and lets what follows be drawn
   only where it is set. Nothing when the disc is too small. */
void WriteDiscMask(GfxList *l)
{
    if (g_discScale <= 0.01f)
        return;
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_BLEND);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_TEXTURE);
    gfx_color(l, 0xffffffff);
    gfx_disable(l, GFX_CULL);
    gfx_enable(l, GFX_STENCIL_TEST);
    gfx_write_mask(l, 0x00ffffff);
    gfx_stencil_op(l, GFX_REPLACE, GFX_REPLACE, GFX_REPLACE);
    gfx_stencil_func(l, GFX_ALWAYS, 0, 0xff);
    gfx_draw_2d(l, GFX_SPRITES, 0, PlaceDisc(g_discQuad, 2), 2);
    gfx_stencil_func(l, GFX_ALWAYS, 0xff, 0xff);
    gfx_draw_2d(l, GFX_TRIANGLE_FAN, 0, PlaceDisc(g_discVertices, 1 + DISC_RIM), 1 + DISC_RIM);
    gfx_write_mask(l, 0);
    gfx_stencil_op(l, GFX_KEEP, GFX_KEEP, GFX_KEEP);
    gfx_stencil_func(l, GFX_NOTEQUAL, 0, 0xff);
    gfx_enable(l, GFX_TEXTURE);
    gfx_enable(l, GFX_BLEND);
}

/* @from 0x0e71d4 */
void EndDiscMask(GfxList *l)
{
    gfx_disable(l, GFX_STENCIL_TEST);
}

/* @from 0x0e71e4 */
void SetDiscScale(float s)
{
    g_discScale = s;
}
