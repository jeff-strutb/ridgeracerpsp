/* view.c: what the window shows of the game's 480 x 272 and how wide its lens is (rr/rr_view.h).
 *
 * The platform reports the window and the player's field-of-view setting whenever it likes. They count from
 * the next tick on: within a tick everything is laid out, culled and drawn for one and the same view.
 */
#include "gfx_int.h"
#include "rr/rr_view.h"

#include <math.h>

enum { GAME_W = 480, GAME_H = 272 };
enum { MIRROR_H = 52, COLUMN_H = 155 };         /* a race's mirror and the columns at the sides, from the top */
/* The race's display on a large screen. One of its pixels is at most two points, which it is in a window of 960 x 544,
   until 480 of them, not 272, fill the window's height; from there on it keeps that share of the window. */
#define RACE_POINTS 2.0f
#define RACE_LEAST  (272.0f / 480.0f)

static RrView s_view = { 0, 0, GAME_W, GAME_H, GAME_W, GAME_H, 1, 1, 1, GAME_W, GAME_H, 0, 0, 0, GAME_W, GAME_H, 0, 1, 0, 1, 0, 1 };
static int s_nextW = GAME_W, s_nextH = GAME_H;
static float s_nextLens = 1.0f, s_nextPoint = 1.0f;
static float s_nextSafe[4];             /* left, top, right, bottom, in pixels */
static float s_nextFootX, s_nextFootK = 1.0f, s_nextFootY;
static int s_begun;                     /* a tick has been submitted: changes wait for the next */

void gfx_view_next(void)
{
    RrView *v = &s_view;

    v->win_w = s_nextW;
    v->win_h = s_nextH;
    v->lens = s_nextLens;
    v->tall = (int64_t)v->win_h * 5 >= (int64_t)v->win_w * 6;
    v->w = GAME_W;
    v->h = GAME_H;
    if ((int64_t)v->win_w * GAME_H > (int64_t)v->win_h * GAME_W)
        v->w = (float)((double)GAME_H * v->win_w / v->win_h);
    else if ((int64_t)v->win_w * GAME_H < (int64_t)v->win_h * GAME_W)
        v->h = (float)((double)GAME_W * v->win_h / v->win_w);
    v->kx = v->w / GAME_W;
    v->ky = v->h / GAME_H;
    v->x0 = (GAME_W - v->w) * 0.5f;
    v->y0 = (GAME_H - v->h) * 0.5f;
    v->x1 = v->x0 + v->w;
    v->y1 = v->y0 + v->h;
    v->safe_x0 = v->x0 + s_nextSafe[0] * v->w / (float)v->win_w;
    v->safe_y0 = v->y0 + s_nextSafe[1] * v->h / (float)v->win_h;
    v->safe_x1 = v->x1 - s_nextSafe[2] * v->w / (float)v->win_w;
    v->safe_y1 = v->y1 - s_nextSafe[3] * v->h / (float)v->win_h;
    v->foot_x = s_nextFootX;
    v->foot_k = s_nextFootK;
    v->foot_y = s_nextFootY;
    v->edge_k = 1.0f;
    v->race_top = 0.0f;
    if (v->tall) {
        /* 1.7 is a race's two columns beside each other; in a less upright window, so much that the mirror and they
           end above the middle, where the road is */
        float k = (v->h * 0.42f - (v->safe_y0 - v->y0)) / (MIRROR_H + COLUMN_H);

        v->edge_k = k < 1.0f ? 1.0f : k > 1.7f ? 1.7f : k;
    }
    v->race_k = RACE_POINTS * s_nextPoint * v->h / ((float)v->win_h * v->edge_k);
    v->race_k = v->race_k < RACE_LEAST ? RACE_LEAST : v->race_k > 1.0f ? 1.0f : v->race_k;
    if (v->tall)
        v->race_top = MIRROR_H * v->edge_k * v->race_k;
    s_begun = 1;
}

const RrView *rr_view(void)
{
    return &s_view;
}

void rr_view_update(int win_w, int win_h, float lens)
{
    if (win_w > 0 && win_h > 0) {       /* 0 x 0 while it is minimised: as it was */
        s_nextW = win_w;
        s_nextH = win_h;
    }
    /* any setting the player likes, as long as there is a picture: from a hair's breadth to all but
       a half turn */
    if (lens > 0.0f)
        s_nextLens = lens < 0.01f ? 0.01f : lens > 100.0f ? 100.0f : lens;
    if (!s_begun) {
        gfx_view_next();
        s_begun = 0;
    }
}

void rr_view_point(float pixels)
{
    s_nextPoint = pixels > 0.1f ? pixels : 1.0f;
}

void rr_view_safe(float left, float top, float right, float bottom)
{
    s_nextSafe[0] = left;
    s_nextSafe[1] = top;
    s_nextSafe[2] = right;
    s_nextSafe[3] = bottom;
}

void rr_view_foot(float x, float k, float y)
{
    s_nextFootX = x;
    s_nextFootK = k;
    s_nextFootY = y;
}

/* An upright window: everything by an edge is larger. The race's display has the mirror above it, and what it shows
   at the lower edge is a little smaller, for the car's sake, and clear of the pedals. */
static void place_tall(const RrView *v, int anchor, float p[4])
{
    int race = anchor & GFX_ANCHOR_RACE;
    float k = v->edge_k, bottom = v->safe_y1 - v->y0;

    if (race && (anchor & GFX_ANCHOR_BOTTOM)) {
        k = k > 1.45f ? 1.45f : k;
        if ((anchor & GFX_ANCHOR_LEFT) && v->foot_y > 0.0f)
            bottom = v->h - v->foot_y;
    }
    if (anchor & (GFX_ANCHOR_RACE | GFX_ANCHOR_MIRROR))
        k *= v->race_k;
    p[0] = p[2] = k;
    p[1] = anchor & GFX_ANCHOR_LEFT ? v->safe_x0 - v->x0
         : anchor & GFX_ANCHOR_RIGHT ? v->safe_x1 - v->x0 - GAME_W * k : (v->w - GAME_W * k) * 0.5f;
    p[3] = anchor & GFX_ANCHOR_TOP ? v->safe_y0 - v->y0 + (race ? v->race_top : 0.0f)
         : anchor & GFX_ANCHOR_BOTTOM ? bottom - GAME_H * k : (v->h - GAME_H * k) * 0.5f;
}

void gfx_view_place(const RrView *v, int anchor, float p[4])
{
    p[0] = p[2] = 1.0f;
    p[1] = -v->x0;
    p[3] = -v->y0;
    if (anchor & GFX_ANCHOR_FILL) {
        p[0] = v->w / GAME_W;
        p[2] = v->h / GAME_H;
        p[1] = p[3] = 0.0f;
    } else if (anchor & GFX_ANCHOR_COVER) {
        p[0] = p[2] = fmaxf(v->w / GAME_W, v->h / GAME_H);
        p[1] = (v->w - GAME_W * p[0]) * 0.5f;
        p[3] = (v->h - GAME_H * p[2]) * 0.5f;
    } else if (v->tall && anchor != GFX_ANCHOR_CENTRE) {
        place_tall(v, anchor, p);
    } else {
        float k = anchor & (GFX_ANCHOR_RACE | GFX_ANCHOR_MIRROR) ? v->race_k : 1.0f;

        p[0] = p[2] = k;
        p[1] = anchor & GFX_ANCHOR_LEFT ? v->safe_x0 - v->x0
             : anchor & GFX_ANCHOR_RIGHT ? v->w - GAME_W * k - (v->x1 - v->safe_x1) : (v->w - GAME_W * k) * 0.5f;
        p[3] = anchor & GFX_ANCHOR_TOP ? v->safe_y0 - v->y0
             : anchor & GFX_ANCHOR_BOTTOM ? v->h - GAME_H * k - (v->y1 - v->safe_y1) : (v->h - GAME_H * k) * 0.5f;
        if (v->foot_x > 0.0f && (anchor & ~GFX_ANCHOR_RACE) == (GFX_ANCHOR_LEFT | GFX_ANCHOR_BOTTOM)) {
            p[0] = p[2] = fminf(v->foot_k, k);  /* beside the pedals */
            p[1] = v->foot_x;
            p[3] = v->h - GAME_H * p[2] - (v->y1 - v->safe_y1);
        }
    }
}

void rr_view_place(int anchor, float *sx, float *ox, float *sy, float *oy)
{
    float p[4];

    gfx_view_place(&s_view, anchor, p);
    *sx = p[0];
    *ox = p[1] + s_view.x0;
    *sy = p[2];
    *oy = p[3] + s_view.y0;
}

void rr_view_open(float *sx, float *sy)
{
    *sx = s_view.lens * s_view.kx;
    *sy = s_view.lens * s_view.ky;
}

void rr_view_wedge(float *half_w, float *half_h)
{
    float sx, sy;

    rr_view_open(&sx, &sy);
    *half_w *= sx;
    *half_h *= sy;
}

void rr_view_lens(float *fov, float *aspect)
{
    float sx, sy, half;

    rr_view_open(&sx, &sy);
    if (sx == 1.0f && sy == 1.0f)       /* the original's, to the last bit */
        return;
    half = tanf(*fov * 0.5f) * sy;
    if (!(half < 10000.0f))             /* 2 * atan of it is still short of a half turn */
        half = 10000.0f;
    *fov = 2.0f * atanf(half);
    *aspect *= sx / sy;
}
