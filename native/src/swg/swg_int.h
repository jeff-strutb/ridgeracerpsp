/* swg_int.h: shared by the files of the menu movie player only. */
#ifndef SWG_INT_H
#define SWG_INT_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "rr/rr_math.h"
#include "rr/rr_view.h"
#include "swg/Swg.h"
#include "race/DiscDisplayList.h"
#include "system/ClutRamp.h"
#include "system/CustomController.h"
#include "system/GraphicsDraw.h"
#include "system/MessageText.h"
#include "system/Pad.h"
#include "system/TextureManager.h"

/* AsHandler.c: the object behind "SWG", through which scripts reach the game's object */
ASPropertyHandler *ASGameHandler_New(CSwgSub *hook);

/* ---- SwgLayout.c: a movie in the window, and its motion between ticks ---- */
/* Where a sprite goes: scaled about the middle of the screen, then moved; and which of its edges go on
   to the window's. */
enum { SWG_EDGE_LEFT = 1, SWG_EDGE_RIGHT = 2, SWG_EDGE_TOP = 4, SWG_EDGE_BOTTOM = 8 };
/* at: in an upright window all is done by a scale and shift instead, which the drawing itself does not see
   (gfx_place): x * sx + ox, y * sy + oy. */
typedef struct SwgSpot { float sx, ox, sy, oy; } SwgSpot;
typedef struct SwgFit { float scale, dx, dy; uint8_t edges, placed; SwgSpot at; } SwgFit;
enum { SWG_DRAWN_NOTHING, SWG_DRAWN_THING };    /* NOTHING: the game draws a model there, or nobody anything */

typedef struct SwgLayout SwgLayout;
SwgLayout *SwgLayout_New(void);
void SwgLayout_Delete(SwgLayout *self);
void SwgLayout_SetAnchored(SwgLayout *self, int anchored);
void SwgLayout_Measure(SwgLayout *self, Movie *movie, int own);
int SwgLayout_Measuring(const SwgLayout *self);
int SwgLayout_Item(SwgLayout *self, MovieController *clip, const SwgPlace *command, int i, int kind, int sprite,
                   SwgPlacement *p);
void SwgLayout_ItemEnd(SwgLayout *self, const SwgPlacement *p);
SwgFit SwgLayout_Fit(const SwgLayout *self, int *moves);
int SwgLayout_Count(const SwgLayout *self);
void SwgLayout_Get(const SwgLayout *self, const Movie *movie, int i, SwgDrawn *out);
void SwgLayout_Point(const SwgLayout *self, float *x, float *y);
void swg_cut(MovieController *clip);
int swg_draws_itself(const SwgRenderer *r);     /* its drawSprite is the player's own */

/* ---- SwgTall.c: the parts of a page in an upright window ---- */
typedef struct SwgThing {
    const MovieController *clip;
    int sprite, known;          /* sprite -1: a text; known: its box is */
    int cover, band;            /* it covers the screen, or lies all across it */
    int over;                   /* behind it is something that covers the page: it is of a question */
    float x0, y0, x1, y1;
} SwgThing;
void SwgTallPage(int list);     /* before a drawing; list: the page has one */
int SwgTallIsSide(const MovieController *clip);     /* the shade behind a list, which tells that there is one */
int SwgTallIsGround(const MovieController *clip);   /* a pattern that moves behind the page */
SwgSpot SwgTallSpot(const SwgThing *t, uint8_t *edges);
float SwgTallRowX(const SwgSpot *s, float x);

/* The name of the thing in hand; fx, fy: what its place has beyond whole pixels while it moves, which
   the drawing functions, taking whole ones, add; and the box around what they drew. */
typedef struct SwgNaming { const void *owner; int part, serial; float fx, fy, x0, y0, x1, y1; } SwgNaming;
extern SwgNaming g_swgNaming;
void swg_name(GfxList *l, uint32_t look);
void swg_name_end(GfxList *l);
void swg_covers(float x0, float y0, float x1, float y1);
static inline uint32_t swg_look(uint32_t h, uint32_t v) { return (h ^ v) * 0x01000193u; }

/* ---- small helpers ---- */
/* A menu keeps -1 where it has no texture file. */
static inline int swg_has_file(const void *file) { return file && file != (void *)(intptr_t)-1; }
char *swg_strndup(const char *s, size_t n);
static inline char *swg_strdup(const char *s) { return swg_strndup(s, strlen(s)); }
/* An array of the heap made larger to hold at least n items; what it held stays. */
void *swg_grow(void *items, int32_t count, int32_t *capacity, int32_t n, size_t size);
#define SWG_NEW(T) ((T *)SwgHeapAlloc(sizeof(T)))
#define SWG_GROW(a, count, cap, n) ((a) = swg_grow((a), (count), &(cap), (n), sizeof *(a)))

/* The two-dimensional product: a point goes through q, then through p. */
static inline SwgMatrix swg_mul(const SwgMatrix *p, const SwgMatrix *q)
{
    SwgMatrix r = { 0 };
    r.a = p->a * q->a + p->c * q->b;
    r.c = p->a * q->c + p->c * q->d;
    r.tx = p->a * q->tx + p->c * q->ty + p->tx;
    r.b = p->b * q->a + p->d * q->b;
    r.d = p->b * q->c + p->d * q->d;
    r.ty = p->b * q->tx + p->d * q->ty + p->ty;
    r.m10 = r.m15 = 1.0f;
    return r;
}

/* A matrix that cannot be inverted is its own inverse here. */
static inline SwgMatrix swg_invert(const SwgMatrix *p)
{
    float det = p->a * p->d - p->c * p->b;
    if (det == 0.0f)
        return *p;
    SwgMatrix r = { 0 };
    r.a = p->d / det;
    r.c = -p->c / det;
    r.tx = (p->c * p->ty - p->tx * p->d) / det;
    r.b = -p->b / det;
    r.d = p->a / det;
    r.ty = (p->tx * p->b - p->a * p->ty) / det;
    r.m10 = r.m15 = 1.0f;
    return r;
}

static inline void swg_apply(const SwgMatrix *m, float *x, float *y)
{
    float px = *x, py = *y;
    *x = m->a * px + m->c * py + m->tx;
    *y = m->b * px + m->d * py + m->ty;
}

/* First the parent's p, then c: what p adds is scaled by c, as in the original. */
static inline SwgCxform swg_compose(const SwgCxform *p, const SwgCxform *c)
{
    return (SwgCxform){
        p->rm * c->rm, p->gm * c->gm, p->bm * c->bm, p->am * c->am,
        p->ra * c->rm + c->ra, p->ga * c->gm + c->ga, p->ba * c->bm + c->ba, p->aa * c->am + c->aa,
    };
}

/* A channel 0..1 as a byte. */
static inline uint32_t swg_byte(float f) { return (uint32_t)rr_f2i(f * 255.0f) & 0xff; }
static inline GfxColor swg_color(float r, float g, float b, float a)
{
    return swg_byte(r) | swg_byte(g) << 8 | swg_byte(b) << 16 | swg_byte(a) << 24;
}

#endif
