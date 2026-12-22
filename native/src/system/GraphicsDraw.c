/* GraphicsDraw.c: clearing the screen, and lines, strips and rectangles in screen coordinates or through the
 * matrices in use. */
#include "system/Graphics.h"
#include "system/GraphicsDraw.h"

GfxColor g_clearColor;
int32_t g_clearStencil;
uint16_t g_clearDepth;

/* @from 0x021fd8 */
void WaitDrawDone(void)
{
}

/* @from 0x021ff8 */
void SetClearColor(GfxColor color)
{
    g_clearColor = color & 0xffffff;
}

/* @from 0x022010 */
void SetClearStencil(int stencil)
{
    g_clearStencil = stencil & 0xff;
}

/* @from 0x022020 */
void SetClearDepth(uint16_t depth)
{
    g_clearDepth = depth;
}

/* The stencil lies in the alpha bits of the screen's format: 1, 4, 8 or none of them hold it, and they are read
   back widened to eight. */
static int stored_stencil(int stencil)
{
    switch (g_pixelFormat) {
    case 1:
        return stencil & 1 ? 255 : 0;
    case 2:
        return (stencil & 15) * 17;
    case 3:
        return stencil;
    default:
        return 0;
    }
}

/* @from 0x02202c */
void WriteClearCommands(int flags, GfxList *l)
{
    gfx_clear(l, flags, g_clearColor, stored_stencil(g_clearStencil), g_clearDepth);
}

/* @from 0x0221e8 */
void ClearScreen(int flags)
{
    WriteClearCommands(flags, gfx_frame());
}

/* The state of a plain shape. Lines have no back face, so they leave the culling as it is. */
static GfxList *begin_draw(int lines, int textured, GfxColor color)
{
    GfxList *l = gfx_frame();

    if (!lines)
        gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_set(l, GFX_TEXTURE, textured);
    gfx_disable(l, GFX_LIGHTING);
    gfx_color(l, color);
    return l;
}

/* The coordinates are signed: what lies left of the 480 x 272 or above it is part of a larger window. */
static GfxVtx *vertices_2d(const Pos16 *v, const UV16 *uv, uint32_t n)
{
    GfxVtx *d = gfx_vtx((int)n);

    for (uint32_t i = 0; i < n; i++) {
        d[i] = (GfxVtx){ .x = (int16_t)v[i].x, .y = (int16_t)v[i].y, .z = v[i].z };
        if (uv) {
            d[i].u = uv[i].u;
            d[i].v = uv[i].v;
        }
    }
    return d;
}

static GfxVtx *vertices_3d(const Vec4 *v, const Vec2 *uv, uint32_t n)
{
    GfxVtx *d = gfx_vtx((int)n);

    for (uint32_t i = 0; i < n; i++) {
        d[i] = (GfxVtx){ .x = v[i].x, .y = v[i].y, .z = v[i].z };
        if (uv) {
            d[i].u = uv[i].x;
            d[i].v = uv[i].y;
        }
    }
    return d;
}

/* @from 0x022238 */
void DrawLineStrip2D(const Pos16 *v, uint32_t n, GfxColor color)
{
    gfx_draw_2d(begin_draw(1, 0, color), GFX_LINE_STRIP, 0, vertices_2d(v, NULL, n), (int)n);
}

/* @from 0x02231c
   A rectangle over the whole screen covers the whole window. */
void DrawRect2D(const Pos16 *v, GfxColor color)
{
    GfxList *l = begin_draw(0, 0, color);
    GfxVtx *d = vertices_2d(v, NULL, 2);
    int full = d[0].x <= 0.0f && d[0].y <= 0.0f && d[1].x >= 480.0f && d[1].y >= 272.0f;

    if (full)
        gfx_anchor(l, GFX_ANCHOR_FILL);
    gfx_draw_2d(l, GFX_SPRITES, 0, d, 2);
    if (full)
        gfx_anchor(l, GFX_ANCHOR_CENTRE);
}

/* @from 0x022400 */
void DrawTexturedRect2D(const Pos16 *v, const UV16 *uv, GfxColor color)
{
    gfx_draw_2d(begin_draw(0, 1, color), GFX_SPRITES, GFX_V_UV, vertices_2d(v, uv, 2), 2);
}

/* @from 0x022530 */
void DrawTriStrip2D(const Pos16 *v, uint32_t n, GfxColor color)
{
    gfx_draw_2d(begin_draw(0, 0, color), GFX_TRIANGLE_STRIP, 0, vertices_2d(v, NULL, n), (int)n);
}

/* @from 0x02261c */
void DrawTexturedTriStrip2D(const Pos16 *v, const UV16 *uv, uint32_t n, GfxColor color)
{
    gfx_draw_2d(begin_draw(0, 1, color), GFX_TRIANGLE_STRIP, GFX_V_UV, vertices_2d(v, uv, n), (int)n);
}

/* @from 0x022738 */
void DrawLineStrip3D(const Vec4 *v, uint32_t n, GfxColor color)
{
    gfx_draw(begin_draw(1, 0, color), GFX_LINE_STRIP, 0, vertices_3d(v, NULL, n), (int)n);
}

/* @from 0x022848 */
void DrawTriStrip3D(const Vec4 *v, uint32_t n, GfxColor color)
{
    gfx_draw(begin_draw(0, 0, color), GFX_TRIANGLE_STRIP, 0, vertices_3d(v, NULL, n), (int)n);
}

/* @from 0x022960 */
void DrawTexturedTriStrip3D(const Vec4 *v, const Vec2 *uv, uint32_t n, GfxColor color)
{
    gfx_draw(begin_draw(0, 1, color), GFX_TRIANGLE_STRIP, GFX_V_UV, vertices_3d(v, uv, n), (int)n);
}

/* @from 0x022ac8
   The original's copy goes past every test and blend, so the state for it is set here and the frame's first
   state put back afterwards. */
void CopyImageToDrawBuffer(const GfxTexture *src, int sx, int sy, int w, int h, int dx, int dy)
{
    GfxList *l = gfx_frame();
    GfxVtx *d = gfx_vtx(2);

    d[0] = (GfxVtx){ .x = (float)dx, .y = (float)dy, .u = (float)sx, .v = (float)sy };
    d[1] = (GfxVtx){ .x = (float)(dx + w), .y = (float)(dy + h), .u = (float)(sx + w), .v = (float)(sy + h) };
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_BLEND);
    gfx_disable(l, GFX_ALPHA_TEST);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_depth_write(l, 0);
    gfx_enable(l, GFX_TEXTURE);
    gfx_texture(l, src);
    gfx_tex_func(l, GFX_TF_REPLACE, 1);
    gfx_tex_filter(l, GFX_NEAREST, GFX_NEAREST);
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_UV, d, 2);
    gfx_enable(l, GFX_CULL);
    gfx_enable(l, GFX_BLEND);
    gfx_enable(l, GFX_ALPHA_TEST);
    gfx_enable(l, GFX_DEPTH_TEST);
    gfx_depth_write(l, 1);
    gfx_disable(l, GFX_TEXTURE);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_tex_filter(l, GFX_LINEAR_MIP_LINEAR, GFX_LINEAR);
}
