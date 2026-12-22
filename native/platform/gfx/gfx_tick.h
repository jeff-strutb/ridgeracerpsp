/* gfx_tick.h: a tick's picture, resolved: what gfx_exec.c makes of the game's lists once, and gfx_tick.c
 * draws as often as the display refreshes, between this tick and the one before it.
 *
 * A tick owns everything it needs: vertices, matrices and colours are copies, textures are the
 * renderer's. The game may record its lists again, repaint palettes and reuse its memory at once.
 */
#ifndef RR_GFX_TICK_H
#define RR_GFX_TICK_H

#include "gfx_int.h"
#include "render/rdr.h"
#include "rr/rr_view.h"

typedef enum TickKind {
    TICK_DRAW,                  /* triangles from the tick's own vertices */
    TICK_MESH,
    TICK_PLACED,                /* lines, points or rectangles in space, sized on the screen: they become
                                   triangles when the matrices of the moment are known */
    TICK_CLEAR, TICK_VISIBILITY
} TickKind;

typedef struct TickItem {
    uint8_t kind;               /* TickKind */
    uint8_t prim;               /* PLACED: GFX_POINTS, GFX_LINES (pairs) or GFX_SPRITES (pairs) */
    uint8_t moves;              /* vertices differ from the last tick's */
    int32_t target;             /* into the tick's targets; 0 is the screen */
    int32_t tex_target;         /* the target it is textured with, or -1 */
    int32_t copy;               /* the kept copy to read instead, or -1 */
    int32_t u;                  /* its uniform block */
    int32_t bones, bones_from;  /* bone sets of this tick and the last, or -1 */
    uint32_t v, nv, idx, nidx;  /* indices count from v */
    RdrDraw d;                  /* its pointers, target texture and vertex range are filled in when drawn */
    union {
        struct { int32_t flags, stencil; float rgb[4], depth; } clear;      /* d.scissor */
        struct { float x, y, from_x, from_y, size, depth; float *result; } vis;
    } u2;
} TickItem;

/* What gfx_exec.c hands over for one draw of the game's. */
typedef struct TickDraw {
    TickItem it;
    RdrUniforms u;
    int fresh;                  /* it or u changed since the last tick_add */
    int view;                   /* from tick_view; -1: 2D */
    const void *owner;          /* gfx_object */
    int part;
    uintptr_t like;             /* the mesh, or what kind of streamed vertices */
    int quads;                  /* the vertices are rectangles of four */
    const float (*bones)[16];   /* skinned: RDR_MAX_BONES */
    int bones_fresh;
} TickDraw;

/* Room at the end of the new tick for nv vertices and ni indices; where they go. Use what is needed and
   say so in tick_add. */
GfxVtx *tick_vertices(uint32_t nv);
uint32_t *tick_indices(uint32_t ni);

void tick_open(void);                           /* the renderer has started */
void tick_begin(void);                          /* the newest tick becomes the last one */
int  tick_target(const GfxTarget *t);           /* its number in the tick; NULL: 0 */
/* The camera and lens (viewport folded in) a 3D draw to a target has. frame: its viewport's size. */
int  tick_view(int target, const float frame[2], const float view[4][4], const float proj[4][4]);
/* A draw with the nv vertices and ni indices last put into tick_vertices and tick_indices. */
void tick_add(TickDraw *d, uint32_t nv, uint32_t ni);
void tick_clear(int target, const int scissor[4], int flags, const float rgb[4], int stencil, float depth);
void tick_visibility(int target, float x, float y, float size, float depth, float *result);
void tick_end(void);
void tick_close(void);

#endif
