/* The glow: a small picture of what is bright on the screen, spread out and added over it.
 *
 * The original halves the 480 x 272 three times, to 60 x 34. Here the window's own pixels are halved until the
 * small picture is reached, which has a pixel for every 8 of the game's, so that the glow is as soft and as wide
 * at any resolution. All the pictures have the window's shape and begin cleared, so that the glow
 * moves with the picture at the display's rate. */
#include "sequence/FadeDisplayList.h"

#include <math.h>

#include "rr/rr_math.h"
#include "rr/rr_view.h"
#include "sequence/FadeColourState.h"

/* A cell is a pixel of the original's small picture: this many of the screen's. */
#define CELL 8.0f

enum { MAX_STEPS = 16 };

static GfxTarget *s_step[MAX_STEPS];    /* the halved pictures; the last one is the small one */
static int s_steps;
static GfxTarget *s_other;              /* the small picture's other half: the spreading goes to and fro */

/* A target of w x h in the place of *t. */
static void FitTarget(GfxTarget **t, int w, int h)
{
    if (*t && (*t)->w == w && (*t)->h == h)
        return;
    gfx_target_free(*t);
    *t = gfx_target_new(w, h, 0, 0);
}

static int AtLeast(float x, int least)
{
    int n = (int)ceilf(x);

    return n > least ? n : least;
}

/* The pictures for this window. Targets have the window's resolution, so the small one is made of
   fewer of the game's pixels the larger the window is. */
static void FitTargets(void)
{
    const RrView *v = rr_view();
    float scale = v->win_w > 0 ? (float)v->win_w / v->w : 1.0f;
    int w = AtLeast(v->w / (CELL * scale), 1), h = AtLeast(v->h / (CELL * scale), 1);
    int n = 0;

    for (float part = 0.5f; n < MAX_STEPS; part *= 0.5f) {
        int tw = AtLeast(v->w * part, w), th = AtLeast(v->h * part, h);

        if (n == MAX_STEPS - 1)
            tw = w, th = h;
        FitTarget(&s_step[n++], tw, th);
        if (tw == w && th == h)
            break;
    }
    while (s_steps > n) {
        gfx_target_free(s_step[--s_steps]);
        s_step[s_steps] = NULL;
    }
    s_steps = n;
    FitTarget(&s_other, w, h);
}

/* Draws into t from here on, beginning with black. */
static void Begin(GfxList *l, const GfxTarget *t)
{
    gfx_target(l, t);
    gfx_scissor(l, 0, 0, t->w - 1, t->h - 1);
    gfx_clear(l, GFX_CLEAR_COLOR, 0xff000000u, 0, 0);
}

static void Rect(GfxList *l, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1)
{
    GfxVtx *q = gfx_vtx(2);

    q[0] = (GfxVtx){ .x = x0, .y = y0, .u = u0, .v = v0 };
    q[1] = (GfxVtx){ .x = x1, .y = y1, .u = u1, .v = v1 };
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_UV, q, 2);
}

/* @from 0x0e9ebc */
void WriteGlowAtLevel(GfxList *l, float k)
{
    uint32_t c = (uint32_t)rr_f2i((float)g_glowLevel * k);

    g_glowPackedLevel = c << 24 | c << 16 | c << 8 | c;
    WriteGlowList(l);
}

/* @from 0x0e9f0c
   Ends with the state the original leaves: blending by alpha, and the tests, culling and dithering on. The
   original also leaves black pixels of the small picture out by a colour test, which adds the same. */
void WriteGlowList(GfxList *l)
{
    const RrView *view = rr_view();
    const GfxTarget *from, *to;
    float w, h, cx, cy;

    if (g_glowSteps == 0 || g_glowPackedLevel == 0)
        return;
    FitTargets();
    gfx_object(l, NULL, 0);
    gfx_disable(l, GFX_ALPHA_TEST);
    gfx_disable(l, GFX_STENCIL_TEST);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_BLEND);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_DITHER);
    gfx_disable(l, GFX_COLOR_TEST);
    gfx_enable(l, GFX_TEXTURE);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_tex_double(l, 0);
    gfx_tex_wrap(l, 1, 1);
    gfx_tex_filter(l, GFX_LINEAR, GFX_LINEAR);
    gfx_color(l, 0xffffffffu);

    /* the window's picture, half the size each time; the first is counted as 480 x 272 */
    for (int i = 0; i < s_steps; i++) {
        const GfxTarget *t = s_step[i], *of = i ? s_step[i - 1] : NULL;

        Begin(l, t);
        gfx_texture_target(l, of);
        Rect(l, 0, 0, t->w, t->h, 0, 0, of ? of->w : 480.0f, of ? of->h : 272.0f);
    }

    /* less the grey */
    from = s_step[s_steps - 1];
    to = s_other;
    w = from->w;
    h = from->h;
    gfx_disable(l, GFX_TEXTURE);
    gfx_enable(l, GFX_BLEND);
    gfx_blend(l, GFX_OP_REVSUB, GFX_F_FIX, GFX_F_FIX, 0xffffffu, 0xffffffu);
    gfx_color(l, 0xff000000u | (uint32_t)(g_glowThreshold << 16 | g_glowThreshold << 8 | g_glowThreshold));
    Rect(l, 0, 0, w, h, 0, 0, 0, 0);
    gfx_enable(l, GFX_TEXTURE);
    gfx_color(l, 0xffffffffu);

    /* spread: the picture and itself a cell to the right, below, to the left and above, each time both
       at the glow's level. The one below is also stretched a cell wider, as the original's is. */
    cx = w * CELL / view->w;
    cy = h * CELL / view->h;
    if (cx == 1.0f && cy == 1.0f)
        gfx_tex_filter(l, GFX_NEAREST, GFX_NEAREST);
    gfx_blend(l, GFX_OP_ADD, GFX_F_FIX, GFX_F_FIX, g_glowPackedLevel & 0xffffffu, g_glowPackedLevel & 0xffffffu);
    for (int i = 0; i < g_glowSteps; i++) {
        const float move[4][4] = {
            { cx, 0, w + cx, h }, { 0, cy, w + cx, h }, { -cx, 0, w - cx, h }, { 0, -cy, w, h - cy }
        };

        for (int k = 0; k < 4; k++) {
            const GfxTarget *t = to;

            Begin(l, to);
            gfx_texture_target(l, from);
            gfx_disable(l, GFX_BLEND);
            Rect(l, 0, 0, w, h, 0, 0, w, h);
            gfx_enable(l, GFX_BLEND);
            Rect(l, move[k][0], move[k][1], move[k][2], move[k][3], 0, 0, w, h);
            to = from;
            from = t;
        }
    }

    /* and added over the whole window, without its outermost cells */
    gfx_target(l, NULL);
    gfx_scissor(l, 0, 0, 479, 271);
    gfx_anchor(l, GFX_ANCHOR_FILL);
    gfx_enable(l, GFX_DITHER);
    gfx_texture_target(l, from);
    gfx_tex_filter(l, GFX_LINEAR, GFX_LINEAR);
    gfx_blend(l, GFX_OP_ADD, GFX_F_FIX, GFX_F_FIX, 0xffffffu, 0xffffffu);
    Rect(l, 0, 0, 480.0f, 272.0f, cx, cy, w - cx, h - cy);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_enable(l, GFX_DEPTH_TEST);
    gfx_enable(l, GFX_ALPHA_TEST);
    gfx_enable(l, GFX_CULL);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
}
