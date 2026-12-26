/* rr_view.h: how the game fills a window of any size and shape, and its field of view.
 *
 * The game was laid out for a 480 x 272 screen. The picture always fills the whole window, at the
 * window's own resolution, with no bars and no limit on its shape. What the window shows is measured
 * in game pixels: at least 480 x 272, more to the sides when the window is wider, more above and below
 * when it is taller. The original's 480 x 272 lies in the middle, so its coordinates keep their
 * meaning, and what the window shows beyond them has x below 0 or from 480 on, y below 0 or from 272 on.
 *
 * The camera's lens opens with the window: wider sees more to the sides, taller more above and
 * below, never stretched, never cropped. On top of that the player's field-of-view setting opens or
 * narrows it freely. At 480:272 and the default setting everything is exactly the original's.
 */
#ifndef RR_VIEW_H
#define RR_VIEW_H

#include "rr/rr_types.h"

typedef struct RrView {
    float x0, y0, x1, y1;       /* the window's edges in game pixels: 0, 0, 480, 272 at 480:272 */
    float w, h;                 /* x1 - x0, y1 - y0 */
    float kx, ky;               /* w / 480, h / 272: each 1 or more, one of them 1 */
    float lens;                 /* the field-of-view setting: tan of the half angle times this */
    int win_w, win_h;           /* the window's drawing area in real pixels */
    int tall;                   /* an upright window, at least a fifth higher than wide: menus and the race's display
                                   are arranged for it */
    /* within these edges a phone's camera, its round corners and its own bars hide nothing: x0, y0, x1, y1 where
       there are none. The picture goes to the window's edges all the same; what gfx_anchor puts by an edge keeps
       to these. */
    float safe_x0, safe_y0, safe_x1, safe_y1;
    /* the touch controls' pedals lie in the lower left corner: what is anchored there moves this far from the
       window's left edge and is drawn this much smaller; 0 and 1 without them */
    float foot_x, foot_k;
    float foot_y;               /* in an upright window it goes above them instead: this far up from the lower edge */
    float edge_k;               /* what is anchored to an edge is drawn this much larger: 1 but in an upright window */
    float race_top;             /* and there the race's display begins this far below the top: the mirror is above it */
    float race_k;               /* the race's display and mirror are drawn this much smaller, on top of edge_k: 1 in a
                                   window of up to 960 x 544 points, down to 272 / 480 on a large screen */
} RrView;

/* This frame's view. It changes only between frames. */
const RrView *rr_view(void);
/* The platform's: the window's size and the setting for the next frame. */
void rr_view_update(int win_w, int win_h, float lens);
/* The same for how many of the window's pixels are a point, the size things have on the desk or in the hand. */
void rr_view_point(float pixels);
/* The same for how much of each edge is hidden, in the window's pixels, and for the pedals' corner. */
void rr_view_safe(float left, float top, float right, float bottom);
void rr_view_foot(float x, float k, float y);

/* Where gfx_anchor(anchor) puts the 480 x 272: x * sx + ox and y * sy + oy, in game pixels like x0 to y1. */
void rr_view_place(int anchor, float *sx, float *ox, float *sy, float *oy);

/* A full-screen camera's lens. fov is the full vertical angle in radians and aspect is w / h, as the
   game gives them; both are changed to what this window and setting show. Any result short of a
   half turn is allowed. */
void rr_view_lens(float *fov, float *aspect);
/* The same for a lens or culling wedge given as half extents at distance 1. */
void rr_view_wedge(float *half_w, float *half_h);
/* The half extents a full-screen camera with the original's half extents 1, 1 now has: what every
   visibility test, clip plane and level-of-detail distance multiplies by. */
void rr_view_open(float *sx, float *sy);

#endif
