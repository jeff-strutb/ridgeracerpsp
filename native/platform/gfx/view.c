/* view.c: what the window shows of the game's 480 x 272 and how wide its lens is (rr/rr_view.h).
 *
 * The platform reports the window and the player's field-of-view setting whenever it likes. They count from
 * the next tick on: within a tick everything is laid out, culled and drawn for one and the same view.
 */
#include "gfx_int.h"
#include "rr/rr_view.h"

#include <math.h>

enum { GAME_W = 480, GAME_H = 272 };

static RrView s_view = { 0, 0, GAME_W, GAME_H, GAME_W, GAME_H, 1, 1, 1, GAME_W, GAME_H, 0, 0, GAME_W, GAME_H, 0, 1 };
static int s_nextW = GAME_W, s_nextH = GAME_H;
static float s_nextLens = 1.0f;
static float s_nextSafe[4];             /* left, top, right, bottom, in pixels */
static float s_nextFootX, s_nextFootK = 1.0f;
static int s_begun;                     /* a tick has been submitted: changes wait for the next */

void gfx_view_next(void)
{
    RrView *v = &s_view;

    v->win_w = s_nextW;
    v->win_h = s_nextH;
    v->lens = s_nextLens;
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

void rr_view_safe(float left, float top, float right, float bottom)
{
    s_nextSafe[0] = left;
    s_nextSafe[1] = top;
    s_nextSafe[2] = right;
    s_nextSafe[3] = bottom;
}

void rr_view_foot(float x, float k)
{
    s_nextFootX = x;
    s_nextFootK = k;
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
