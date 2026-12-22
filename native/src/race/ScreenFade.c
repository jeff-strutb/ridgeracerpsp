/* The picture before drawn back over the window: the middle in one strength and the edges in another,
 * brightened by a grey. */
#include "race/ScreenFade.h"

#include "rr/rr_math.h"

int32_t g_fadeLevel;
int32_t g_fadeCentreAlpha;
int32_t g_fadeGrey;

/* @from 0x100ba4 */
void ResetFade(void)
{
    g_fadeInset = 1;
    g_fadeLevel = 0;
}

/* @from 0x100bbc */
void StopFade(void)
{
}

/* @from 0x100bc4
   A fan from the middle of the window to its corners, the picture pulled outwards by the inset. The original
   draws it in columns of 64 pixels, for its texture cache; once is the same. */
void WriteFadeFan(GfxList *l)
{
    static const uint8_t corner[5][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, { 0, 0 } };
    float in = (float)g_fadeInset;
    GfxVtx *v;

    if (g_fadeLevel <= 0)
        return;
    gfx_disable(l, GFX_ALPHA_TEST);
    gfx_disable(l, GFX_STENCIL_TEST);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_LIGHTING);
    gfx_enable(l, GFX_TEXTURE);
    gfx_tex_filter(l, GFX_LINEAR, GFX_LINEAR);
    gfx_enable(l, GFX_BLEND);
    gfx_tex_func(l, GFX_TF_ADD, 0);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
    gfx_texture_target(l, gfx_last_frame());
    v = gfx_vtx(6);
    v[0] = (GfxVtx){
        .x = 240.0f, .y = 136.0f, .u = 240.0f, .v = 136.0f,
        .color = GFX_RGBA(g_fadeGrey, g_fadeGrey, g_fadeGrey, rr_mini(g_fadeLevel, g_fadeCentreAlpha))
    };
    for (int i = 0; i < 5; i++) {
        int right = corner[i][0], low = corner[i][1];

        v[1 + i] = (GfxVtx){
            .x = right ? 480.0f : 0.0f,
            .y = low ? 272.0f : 0.0f,
            .u = right ? 480.0f - in : in,
            .v = low ? 272.0f - in : in,
            .color = GFX_RGBA(g_fadeGrey, g_fadeGrey, g_fadeGrey, g_fadeLevel)
        };
    }
    gfx_object(l, NULL, 0);
    gfx_anchor(l, GFX_ANCHOR_FILL);
    gfx_scissor(l, 0, 0, 479, 271);
    gfx_draw_2d(l, GFX_TRIANGLE_FAN, GFX_V_COLOR | GFX_V_UV, v, 6);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_enable(l, GFX_ALPHA_TEST);
}

/* @from 0x100ef0 */
void UpdateFade(void)
{
}
