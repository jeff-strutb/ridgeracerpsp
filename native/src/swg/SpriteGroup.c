/* SpriteGroup.c: the player as a set of sprites that the screen moves by itself.
 *
 * The movie is stepped once and its sprites are collected as quads; each keeps the corners it
 * was found with, and every movement starts from those. Sprites are named by their number.
 *
 * As in the original a number may be equal to the count: the list has one spare quad for it. */
#include "swg_int.h"

static SwgQuad *quad_at(SwgPlayer *self, int index)
{
    if (!self->quads || index < 0 || self->quadCount < index)
        return NULL;
    return &self->quads[index];
}

/* Notes the 64 pixel columns the quad covers now. */
static void note_columns(SwgQuad *q)
{
    const SwgQuadVtx *v = q->vertex;
    float left = v[0].x, right = v[0].x;
    for (int i = 1; i < 4; i++) {
        if (v[i].x < left)
            left = v[i].x;
        if (right < v[i].x)
            right = v[i].x;
    }
    q->firstColumn = rr_f2i(left / 64.0f);
    q->lastColumn = rr_f2i((right + 63.0f) / 64.0f);
}

/* ---- the player as a group ---- */
/* @from 0x04b8cc 0x04b914 */
void MovieConstruct(SwgPlayer *self)
{
    SwgMovieConstruct(self);
    MovieInit(self);
}

/* @from 0x04b95c 0x04b978 */
void MovieDestruct(SwgPlayer *self) { SwgMovieDestruct(self); }

/* @from 0x04b994 */
void MovieInit(SwgPlayer *self)
{
    SwgMovieInit(self);
    self->quads = NULL;
    self->rects = NULL;
    self->unk_30 = 0;
    self->loaded = NULL;
}

/* @from 0x04bef8
   Steps the movie, counts its sprites with a first drawing and collects them with a second. */
void MovieMakeEntries(SwgPlayer *self)
{
    MovieFreeBlock(self);
    CSwgRenderer2 *r = (CSwgRenderer2 *)self->movie->renderer;
    r->quads = NULL;
    SwgMovieStep(self);
    r->count = 0;
    SwgMovieDraw(self);
    self->quadCount = r->count;
    self->quads = SwgHeapAlloc((size_t)(self->quadCount + 1) * sizeof(SwgQuad));
    r->quads = self->quads;
    r->count = 0;
    SwgMovieDraw(self);
}

/* @from 0x04d648 */
void MovieFreeBlock(SwgPlayer *self)
{
    self->unk_30 = 0;
    SwgHeapFree(self->quads);
    self->quads = NULL;
}

/* ---- drawing ---- */
/* The groups here are drawn whole: each quad is named by its number and what it shows, so that one that got
   another picture (a figure of a counter) does not slide. */
static void name_quad(GfxList *l, const SwgPlayer *self, int i)
{
    const SwgQuad *q = &self->quads[i];
    uint32_t look = swg_look(0x811c9dc5u, (uint32_t)i);
    look = swg_look(look, (uint32_t)(uintptr_t)q->texture);
    for (int k = 0; k < 4; k += 3)
        look = swg_look(look, (uint32_t)q->vertex[k].u << 16 | q->vertex[k].v);
    gfx_object(l, self->quads, (int)look);
}

/* @from 0x04d548 */
void MovieDrawEntries(SwgPlayer *self)
{
    SwgDrawState state;
    GfxList *l = gfx_frame();
    SwgBeginQuadState(&state);
    for (int i = 0; self->quads && i < self->quadCount; i++) {
        const SwgQuad *q = &self->quads[i];
        name_quad(l, self, i);
        if (q->visible)
            SwgWriteQuad(l, &state, q, self->textures);
        else if (q->mask == 1)
            WriteDiscMask(l);
        else if (q->mask == 2)
            EndDiscMask(l);
    }
    gfx_object(l, NULL, 0);
    SwgEndQuadState();
}

/* @from 0x04d2c0 */
void MovieDrawEntriesDirect(SwgPlayer *self)
{
    SwgDrawState state;
    GfxList *l = gfx_frame();
    SwgBeginQuadState(&state);
    for (int i = 0; self->quads && i < self->quadCount; i++)
        if (self->quads[i].visible) {
            name_quad(l, self, i);
            SwgDrawQuad(l, &state, &self->quads[i]);
        }
    gfx_object(l, NULL, 0);
    SwgEndQuadState();
}

/* @from 0x04d350
   The state for the bars and lines drawn between the groups. */
void MovieDrawBegin(void)
{
    GfxList *l = gfx_frame();
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_TEXTURE);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_DEPTH_TEST);
    SwgSetBlendMode(-1);
}

/* @from 0x04d3b4 */
void MovieDrawState(void) { gfx_enable(gfx_frame(), GFX_DEPTH_TEST); }

/* @from 0x04d3d8 */
void SpriteGroupDrawBar(float x0, float y0, float r0, float g0, float b0, float a0,
                        float x1, float y1, float r1, float g1, float b1, float a1,
                        float x2, float y2, float r2, float g2, float b2, float a2,
                        float x3, float y3, float r3, float g3, float b3, float a3)
{
    DrawColorStrip((float[4]){ x0, x1, x2, x3 }, (float[4]){ y0, y1, y2, y3 }, (float[4]){ 0 },
                   (float[4]){ r0, r1, r2, r3 }, (float[4]){ g0, g1, g2, g3 }, (float[4]){ b0, b1, b2, b3 },
                   (float[4]){ a0, a1, a2, a3 }, 0);
}

/* @from 0x04d4c4 */
void SpriteGroupDrawLine(float x0, float y0, float r0, float g0, float b0, float a0,
                         float x1, float y1, float r1, float g1, float b1, float a1)
{
    DrawColorLines((float[2]){ x0, x1 }, (float[2]){ y0, y1 }, (float[2]){ 0 }, (float[2]){ r0, r1 },
                   (float[2]){ g0, g1 }, (float[2]){ b0, b1 }, (float[2]){ a0, a1 }, 0);
}

/* ---- finding sprites and asking about them ---- */
/* @from 0x04d224 */
int SpriteGroupAlloc(SwgPlayer *self, const char *clip, int *count)
{
    int found = -1, n = 0;
    int id = Movie_FindName(self->movie, SWG_NAMES_CLIP, clip);
    for (int i = 0; self->quads && i < self->quadCount; i++) {
        if (self->quads[i].id != id)
            continue;
        if (found == -1)
            found = i;
        n++;
    }
    if (count)
        *count = n;
    return found;
}

/* @from 0x04c388 */
void SpriteGroupGetPosition(SwgPlayer *self, int index, float *x, float *y)
{
    const SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    if (x)
        *x = q->vertex[0].x;
    if (y)
        *y = q->vertex[0].y;
}

/* @from 0x04d1cc */
void SpriteGroupGetSize(SwgPlayer *self, int index, float *width, float *height)
{
    const SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    if (width)
        *width = q->x[1] - q->x[0];
    if (height)
        *height = q->y[2] - q->y[0];
}

/* @from 0x04d13c */
const GfxTexture *SpriteGroupGetTexture(SwgPlayer *self, int index)
{
    const SwgQuad *q = quad_at(self, index);
    return q ? q->texture : NULL;
}

/* ---- how a sprite looks ---- */
/* @from 0x04d110 */
void SpriteGroupSetTexture(SwgPlayer *self, int index, const GfxTexture *texture)
{
    SwgQuad *q = quad_at(self, index);
    if (q)
        q->texture = texture;
}

/* @from 0x04c07c */
void SpriteGroupSetBlend(SwgPlayer *self, int index, int blend)
{
    SwgQuad *q = quad_at(self, index);
    if (q)
        q->blend = blend;
}

/* @from 0x04c0a8
   Only what lies in the window is drawn; one without a right or lower edge takes it away. */
void SpriteGroupSetWindow(SwgPlayer *self, int index, int x0, int y0, int x1, int y1)
{
    SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    q->clipped = x1 > 0 && y1 > 0;
    if (q->clipped) {
        q->clip[0] = x0;
        q->clip[1] = y0;
        q->clip[2] = x1;
        q->clip[3] = y1;
    }
}

/* @from 0x04c104 */
void SpriteGroupSetCell(SwgPlayer *self, int index, int cell)
{
    SwgQuad *q = quad_at(self, index);
    if (q)
        q->cell = cell;
}

/* @from 0x04c130 */
void SpriteGroupSetBarCells(SwgPlayer *self, int index, const SwgRampPoint *points, int level)
{
    SwgQuad *q = quad_at(self, index);
    if (q) {
        q->bar = points;
        q->barLevel = level;
    }
}

/* @from 0x04c1c8 */
void SpriteGroupSetRect(SwgPlayer *self, int index, SwgRect r)
{
    SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    for (int i = 0; i < 4; i++) {
        q->vertex[i].u = (uint16_t)(i & 1 ? r.u1 : r.u0);
        q->vertex[i].v = (uint16_t)(i & 2 ? r.v1 : r.v0);
    }
}

/* @from 0x04c160 */
void SpriteGroupSetRectIndex(SwgPlayer *self, int index, int rect)
{
    if (quad_at(self, index))
        SpriteGroupSetRect(self, index, self->rects[rect]);
}

/* @from 0x04c248 */
void SpriteGroupShow(SwgPlayer *self, int index, int visible)
{
    SwgQuad *q = quad_at(self, index);
    if (q)
        q->visible = (uint8_t)visible;
}

/* @from 0x04d16c */
void SpriteGroupSetMode1(SwgPlayer *self, int index)
{
    SwgQuad *q = quad_at(self, index);
    if (q)
        q->mask = 1;
}

/* @from 0x04d19c */
void SpriteGroupSetMode2(SwgPlayer *self, int index)
{
    SwgQuad *q = quad_at(self, index);
    if (q)
        q->mask = 2;
}

/* @from 0x04c668 */
void SpriteGroupSetColor(SwgPlayer *self, int index, float r, float g, float b, float a)
{
    SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    q->color = swg_color(r, g, b, a);
    for (int i = 0; i < 4; i++)
        q->vertex[i].color = q->color;
}

/* @from 0x04c7b8 */
void SpriteGroupSetCornerColors(SwgPlayer *self, int index, const float r[4], const float g[4], const float b[4],
                                const float a[4])
{
    SwgQuad *q = quad_at(self, index);
    for (int i = 0; q && i < 4; i++)
        q->vertex[i].color = swg_color(r[i], g[i], b[i], a[i]);
}

/* ---- movement ---- */
/* @from 0x04bf6c */
void SpriteGroupSetCorners(SwgPlayer *self, int index, const SwgCorner corner[4])
{
    SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    for (int i = 0; i < 4; i++) {
        q->vertex[i].u = (uint16_t)rr_f2i(corner[i].u);
        q->vertex[i].v = (uint16_t)rr_f2i(corner[i].v);
        q->vertex[i].x = corner[i].x;
        q->vertex[i].y = corner[i].y;
    }
    note_columns(q);
}

/* @from 0x04c3c8
   Moves the sprite by (x, y) from where it was found. */
void SpriteGroupMove(SwgPlayer *self, int index, float x, float y)
{
    SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    for (int i = 0; i < 4; i++) {
        q->vertex[i].x = q->x[i] + x;
        q->vertex[i].y = q->y[i] + y;
    }
    note_columns(q);
}

/* @from 0x04c278
   Puts the sprite's first corner at (x, y). */
void SpriteGroupMoveTo(SwgPlayer *self, int index, float x, float y)
{
    SwgQuad *q = quad_at(self, index);
    if (q)
        SpriteGroupMove(self, index, x - q->x[0], y - q->y[0]);
}

#define QUARTER_TURNS 0.636619747f      /* radians to the vector unit's quarter turns */

/* @from 0x04c4c8
   Turns the sprite about a point given from its first corner. */
void SpriteGroupRotate(SwgPlayer *self, int index, float cx, float cy, float angle)
{
    SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    cx = cx + q->x[0];
    cy = cy + q->y[0];
    float c = rr_vcos(angle * QUARTER_TURNS), s = rr_vsin(angle * QUARTER_TURNS);
    for (int i = 0; i < 4; i++) {
        float x = q->x[i] - cx, y = q->y[i] - cy;
        q->vertex[i].x = x * c - y * s + cx;
        q->vertex[i].y = x * s + y * c + cy;
    }
    note_columns(q);
}

/* @from 0x04c910
   Shows the sprite at a part of its size, as a bar fills up. The corners that do not change are left
   as they are. */
void SpriteGroupScale(SwgPlayer *self, int index, float fx, float fy)
{
    SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    q->vertex[1].x = q->vertex[3].x = q->x[0] + (q->x[1] - q->x[0]) * fx;
    q->vertex[2].y = q->vertex[3].y = q->y[0] + (q->y[2] - q->y[0]) * fy;
    note_columns(q);
}

/* @from 0x04ca04 */
void SpriteGroupScaleMove(SwgPlayer *self, int index, float sx, float sy, float dx, float dy)
{
    SwgQuad *q = quad_at(self, index);
    if (!q)
        return;
    float right = q->x[0] + (q->x[1] - q->x[0]) * sx;
    float bottom = q->y[0] + (q->y[2] - q->y[0]) * sy;
    q->vertex[0].x = q->x[0] + dx;
    q->vertex[1].x = right + dx;
    q->vertex[2].x = q->x[2] + dx;
    q->vertex[3].x = right + dx;
    q->vertex[0].y = q->y[0] + dy;
    q->vertex[1].y = q->y[1] + dy;
    q->vertex[2].y = bottom + dy;
    q->vertex[3].y = bottom + dy;
    note_columns(q);
}

/* Scales and turns the sprite about the point (cx, cy) of it, which comes to lie at (x, y). */
static void scale_and_turn(SwgQuad *q, float cx, float cy, float angle, float sx, float sy, float x, float y)
{
    float left = -(cx * sx), top = -(cy * sy);
    float right = (q->x[1] - q->x[0]) * sx + left;
    float bottom = (q->y[2] - q->y[0]) * sy + top;
    float c = rr_vcos(angle * QUARTER_TURNS), s = rr_vsin(angle * QUARTER_TURNS);
    for (int i = 0; i < 4; i++) {
        float px = i & 1 ? right : left, py = i & 2 ? bottom : top;
        q->vertex[i].x = px * c - py * s + x;
        q->vertex[i].y = px * s + py * c + y;
    }
    note_columns(q);
}

/* @from 0x04cb48 */
void SpriteGroupScaleRotate(SwgPlayer *self, int index, float cx, float cy, float angle, float sx, float sy)
{
    SwgQuad *q = quad_at(self, index);
    if (q)
        scale_and_turn(q, cx, cy, angle, sx, sy, cx + q->x[0], cy + q->y[0]);
}

/* @from 0x04ce2c */
void SpriteGroupScaleRotateMove(SwgPlayer *self, int index, float cx, float cy, float angle, float sx, float sy,
                                float x, float y)
{
    SwgQuad *q = quad_at(self, index);
    if (q)
        scale_and_turn(q, cx, cy, angle, sx, sy, x + cx, y + cy);
}
