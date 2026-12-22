/* SwgRender.c: how the player draws: its quads, and the two renderers, the sound controller and the
 * callback object a movie is given. */
#include "swg_int.h"
#include "system/DialogFont.h"

/* ---- drawing state ---- */
/* No texture sent yet: also different from a quad that has none. */
static const char s_none;
#define TEX_NONE ((const void *)&s_none)

static void begin_state(GfxList *l)
{
    SwgSetBlendMode(-1);
    gfx_enable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_TEXTURE);
    gfx_tex_filter(l, GFX_LINEAR_MIP_LINEAR, GFX_LINEAR);
    gfx_tex_wrap(l, 1, 1);
    gfx_tex_level(l, GFX_LEVEL_AUTO, 0.0f);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_CULL);
    gfx_enable(l, GFX_TEXTURE);
    gfx_disable(l, GFX_DEPTH_TEST);
}

/* @from 0x045400 */
void SwgBeginQuadState(SwgDrawState *s)
{
    GfxList *l = gfx_frame();
    s->texture = TEX_NONE;
    s->blend = -1;
    begin_state(l);
    gfx_disable(l, GFX_DITHER);
}

/* @from 0x0454d4 */
void SwgBeginDrawState(SwgDrawState *s)
{
    s->texture = TEX_NONE;
    begin_state(gfx_frame());
}

/* @from 0x04559c */
void SwgEndQuadState(void)
{
    GfxList *l = gfx_frame();
    gfx_tex_filter(l, GFX_LINEAR_MIP_LINEAR, GFX_LINEAR);
    gfx_enable(l, GFX_DEPTH_TEST);
    gfx_enable(l, GFX_DITHER);
}

/* @from 0x0455cc */
void SwgClearDepth(void) { ClearScreen(GFX_CLEAR_DEPTH); }

/* The fixed factor of the adding modes is 255 in the red channel only: the original's own value. */
static void blend_mode(GfxList *l, int mode)
{
    if (mode == 1)
        gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_FIX, 0, 0x0000ff);
    else if (mode == 2)
        gfx_blend(l, GFX_OP_REVSUB, GFX_F_SRC_ALPHA, GFX_F_FIX, 0, 0x0000ff);
    else
        gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
}

/* @from 0x046620 */
void SwgSetBlendMode(int mode)
{
    GfxList *l = gfx_frame();
    blend_mode(l, mode);
    gfx_enable(l, GFX_BLEND);
}

/* @from 0x04637c */
void SwgSendTexture(void *file)
{
    if (swg_has_file(file))
        SendTextureToGe(file, 0);
}

/* ---- plain quads ---- */
static uint32_t texture_look(const void *texture)
{
    uint64_t p = (uint64_t)(uintptr_t)texture;
    return swg_look(swg_look(0x811c9dc5u, (uint32_t)p), (uint32_t)(p >> 32));
}

/* @from 0x0455e8 */
int SwgDrawTexturedQuad(const int x[4], const int y[4], const int u[4], const int v[4], void *texture,
                        float r, float g, float b, float a)
{
    static const uint8_t strip[4] = { 0, 1, 3, 2 };
    if (!swg_has_file(texture))
        return 0;
    GfxList *l = gfx_frame();
    SendTextureToGe(texture, 0);
    GfxVtx *q = gfx_vtx(4);
    for (int i = 0; i < 4; i++) {
        int k = strip[i];
        q[i] = (GfxVtx){ .x = (int16_t)x[k] + g_swgNaming.fx, .y = (int16_t)y[k] + g_swgNaming.fy, .z = 65535.0f,
                         .u = (uint16_t)u[k], .v = (uint16_t)v[k] };
        swg_covers(q[i].x, q[i].y, q[i].x, q[i].y);
    }
    gfx_color(l, swg_color(r, g, b, a));
    swg_name(l, texture_look(texture));
    gfx_draw_2d(l, GFX_TRIANGLE_STRIP, GFX_V_UV, q, 4);
    swg_name_end(l);
    return 0;
}

static void draw_colored(GfxPrim prim, int n, const float *x, const float *y, const float *z, const float *r,
                         const float *g, const float *b, const float *a)
{
    GfxList *l = gfx_frame();
    GfxVtx *q = gfx_vtx(n);
    for (int i = 0; i < n; i++) {
        q[i] = (GfxVtx){ .x = x[i], .y = y[i], .z = z[i], .color = swg_color(r[i], g[i], b[i], a[i]) };
        swg_covers(x[i], y[i], x[i], y[i]);
    }
    swg_name(l, (uint32_t)n);
    gfx_draw_2d(l, prim, GFX_V_COLOR, q, n);
    swg_name_end(l);
}

/* @from 0x0459d0 */
int DrawColorStrip(const float x[4], const float y[4], const float z[4], const float r[4], const float g[4],
                   const float b[4], const float a[4], int ret)
{
    draw_colored(GFX_TRIANGLE_STRIP, 4, x, y, z, r, g, b, a);
    return ret;
}

/* @from 0x045c14 */
int DrawColorLines(const float x[2], const float y[2], const float z[2], const float r[2], const float g[2],
                   const float b[2], const float a[2], int ret)
{
    draw_colored(GFX_LINES, 2, x, y, z, r, g, b, a);
    return ret;
}

/* ---- a sprite group's quads ---- */
static GfxVtx *quad_vertices(const SwgQuad *quad)
{
    GfxVtx *q = gfx_vtx(4);
    for (int i = 0; i < 4; i++) {
        const SwgQuadVtx *s = &quad->vertex[i];
        q[i] = (GfxVtx){ .x = s->x, .y = s->y, .z = s->z, .u = s->u, .v = s->v, .color = s->color };
    }
    return q;
}

/* The original cuts a quad into the 64 pixel columns it touches, noted when it is moved, and draws them
   one by one. Here it is drawn whole: the columns belong to one tick and would shave a moving quad's edge in
   the pictures between two. A quad that touches no column is not on the screen. */
static void draw_columns(GfxList *l, const SwgQuad *quad, const GfxVtx *q)
{
    int first = quad->firstColumn < 0 ? 0 : quad->firstColumn;
    int last = quad->lastColumn > 8 ? 8 : quad->lastColumn;
    if (first >= last)
        return;
    gfx_scissor(l, 0, 0, 479, 271);
    gfx_draw_2d(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR | GFX_V_UV, q, 4);
}

/* @from 0x045e58 */
int SwgDrawQuad(GfxList *l, SwgDrawState *s, const SwgQuad *quad)
{
    if (s->texture != quad->texture) {
        if (quad->texture)
            gfx_texture(l, quad->texture);
        s->texture = quad->texture;
    }
    draw_columns(l, quad, quad_vertices(quad));
    gfx_scissor(l, 0, 0, 479, 271);
    return 0;
}

/* @from 0x045f8c
   Draws one quad of a sprite group. The texture, with its palette, is only sent when it is another
   one than that of the quad before. */
void SwgWriteQuad(GfxList *l, SwgDrawState *s, const SwgQuad *quad, const int32_t *textures)
{
    if (quad->mask == 1)
        WriteDiscMask(l);
    else if (quad->mask == 2)
        EndDiscMask(l);
    if (s->blend != quad->blend) {
        blend_mode(l, quad->blend);
        s->blend = quad->blend;
    }
    if (s->texture != quad->texture) {
        if (quad->texture) {
            uint32_t id = quad->cell ? (uint32_t)textures[quad->cell] : quad->texture->id;
            CInfo *from = FindTextureInfo(id);
            const GfxPalette *pal = NULL;
            if (from && quad->bar)
                pal = WriteClutRamp((const RampPoint *)quad->bar, quad->barLevel, from);
            else if (from && from->tex)
                pal = from->pal ? from->pal : from->tex->pal;
            if (pal)
                gfx_texture_pal(l, quad->texture, pal);
            else
                gfx_texture(l, quad->texture);
        }
        s->texture = quad->texture;
    }
    const GfxVtx *q = quad_vertices(quad);
    if (quad->clipped) {
        gfx_scissor(l, quad->clip[0], quad->clip[1], quad->clip[2], quad->clip[3]);
        gfx_draw_2d(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR | GFX_V_UV, q, 4);
    } else {
        /* A column left of the screen has no scissor: the original draws the whole quad for it. */
        gfx_scissor(l, 0, 0, 479, 271);
        for (int c = quad->firstColumn; c < 0 && c < quad->lastColumn; c++)
            gfx_draw_2d(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR | GFX_V_UV, q, 4);
        draw_columns(l, quad, q);
    }
    gfx_scissor(l, 0, 0, 479, 271);
}

/* ---- the renderer of the menus ---- */
/* The corners of a sprite of w x h under a matrix, clockwise from its origin. */
static void sprite_corners(const SwgMatrix *m, int w, int h, float x[4], float y[4])
{
    float fw = (float)w, fh = (float)h;
    x[0] = m->tx;
    y[0] = m->ty;
    x[1] = fw * m->a + m->tx;
    y[1] = fw * m->b + m->ty;
    x[2] = fw * m->a + fh * m->c + m->tx;
    y[2] = fw * m->b + fh * m->d + m->ty;
    x[3] = fh * m->c + m->tx;
    y[3] = fh * m->d + m->ty;
}

/* @from 0x04d788 */
static void renderer_attach(SwgRenderer *self, Movie *movie) { self->movie = movie; }

/* @from 0x04db8c 0x04db9c 0x04dbec 0x04dbfc */
static void renderer_destroy(SwgRenderer *self)
{
    SwgLayout_Delete(self->layout);
    SwgHeapFree(self);
}

/* @from 0x04dbc4 0x04dbcc 0x04dbd4 0x04dbdc 0x04dc2c 0x04dc34 0x04dc3c 0x04dc44 0x04dc5c
   The blend modes of a movie are left to its sprites: entering one does nothing. */
static void renderer_nothing(SwgRenderer *self) { (void)self; }

/* @from 0x04dbe4 0x04dc4c */
static void renderer_draw_plain(SwgRenderer *self, const SwgShape *shape, const SwgPlacement *at) { (void)self; }

/* @from 0x049b38 */
static void renderer_begin(SwgRenderer *r)
{
    CSwgRenderer *self = (CSwgRenderer *)r;
    self->blend = -1;
    SwgResetTextRing(self->drawer);
    SwgBeginDrawState(&self->state);
}

/* @from 0x049b74 */
static void renderer_end(SwgRenderer *r)
{
    gfx_object(gfx_frame(), NULL, 0);
    gfx_enable(gfx_frame(), GFX_DEPTH_TEST);
}

/* A stretch of a sprite across or down: from one place to another, with the texels there. */
typedef struct Span { float at[2], t[2]; } Span;

/* A side of a sprite, of size texels, and before and behind it, where its edges go on to the window's, a
   stretch each with the colours of the edge. Returns how many there are. */
static int sprite_spans(Span out[3], float from, float to, float size, int low, int high, float window0, float window1)
{
    Span s = { { from, to }, { 0.0f, size } };
    if (from > to)
        s = (Span){ { to, from }, { size, 0.0f } };
    float inset = rr_minf(0.5f, size * 0.5f);           /* the middle of the last texel */
    float first = s.t[0] > 0.0f ? size - inset : inset, last = s.t[1] > 0.0f ? size - inset : inset;
    int n = 0;
    if (low && window0 < s.at[0])
        out[n++] = (Span){ { window0, s.at[0] }, { first, first } };
    out[n++] = s;
    if (high && window1 > s.at[1])
        out[n++] = (Span){ { s.at[1], window1 }, { last, last } };
    return n;
}

/* A straight sprite with some of its edges at the window's. */
static void draw_extended(GfxList *l, const float x[4], const float y[4], float w, float h, const SwgFit *f)
{
    static const uint8_t corner[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 0, 1 }, { 1, 0 }, { 1, 1 } };
    const RrView *view = rr_view();
    float x0 = view->x0, x1 = view->x1, y0 = view->y0, y1 = view->y1;
    int edges = f->edges;
    if (f->placed) {
        x0 = (x0 - f->at.ox) / f->at.sx;
        x1 = (x1 - f->at.ox) / f->at.sx;
        y0 = (y0 - f->at.oy) / f->at.sy;
        y1 = (y1 - f->at.oy) / f->at.sy;
    }
    Span across[3], down[3];
    int nx = sprite_spans(across, x[0], x[2], w, edges & SWG_EDGE_LEFT, edges & SWG_EDGE_RIGHT, x0, x1);
    int ny = sprite_spans(down, y[0], y[2], h, edges & SWG_EDGE_TOP, edges & SWG_EDGE_BOTTOM, y0, y1);
    GfxVtx *q = gfx_vtx(nx * ny * 6), *o = q;
    for (int j = 0; j < ny; j++)
        for (int i = 0; i < nx; i++)
            for (int k = 0; k < 6; k++) {
                int a = corner[k][0], b = corner[k][1];
                *o++ = (GfxVtx){ .x = across[i].at[a], .y = down[j].at[b], .z = 65535.0f,
                                 .u = across[i].t[a], .v = down[j].t[b] };
            }
    gfx_draw_2d(l, GFX_TRIANGLES, GFX_V_UV, q, nx * ny * 6);
}

/* A sprite of the movie where its fit puts it. At rest its corners are on whole pixels before that, as in
   the original. */
static void draw_fitted(const SwgRenderer *r, void *texture, float x[4], float y[4], int w, int h, const SwgCxform *c)
{
    static const uint8_t strip[4] = { 0, 1, 3, 2 };
    int moves;
    SwgFit f = SwgLayout_Fit(r->layout, &moves);
    if (!swg_has_file(texture))
        return;
    GfxList *l = gfx_frame();
    for (int i = 0; i < 4; i++) {
        if (!moves) {
            x[i] = (int16_t)rr_f2i(x[i]);
            y[i] = (int16_t)rr_f2i(y[i]);
        }
        x[i] = (x[i] - 240.0f) * f.scale + 240.0f + f.dx;
        y[i] = (y[i] - 136.0f) * f.scale + 136.0f + f.dy;
    }
    swg_name(l, texture_look(texture));
    if (DrawStartWords(l, texture, x[0], y[0], (x[2] - x[0]) / (float)w, (y[2] - y[0]) / (float)h,
                       swg_color(c->rm, c->gm, c->bm, c->am))
        || DrawNetworkWords(l, texture, x[0], y[0], (x[2] - x[0]) / (float)w, (y[2] - y[0]) / (float)h,
                            swg_color(c->rm, c->gm, c->bm, c->am))) {
        swg_name_end(l);
        return;
    }
    SendTextureToGe(texture, 0);
    gfx_color(l, swg_color(c->rm, c->gm, c->bm, c->am));
    if (f.edges)
        draw_extended(l, x, y, (float)w, (float)h, &f);
    else {
        const float u[4] = { 0.0f, (float)w, (float)w, 0.0f }, v[4] = { 0.0f, 0.0f, (float)h, (float)h };
        GfxVtx *q = gfx_vtx(4);
        for (int i = 0; i < 4; i++) {
            int k = strip[i];
            q[i] = (GfxVtx){ .x = x[k], .y = y[k], .z = 65535.0f, .u = u[k], .v = v[k] };
        }
        gfx_draw_2d(l, GFX_TRIANGLE_STRIP, GFX_V_UV, q, 4);
    }
    swg_name_end(l);
}

/* @from 0x049b90
   Draws a sprite. In mode 2 nothing is drawn; in mode 1 a colour transform that adds 1 to red marks
   the place of a model, whose number it adds to green: the game draws it. */
static void renderer_draw_sprite(SwgRenderer *r, const SwgShape *shape, const SwgPlacement *at)
{
    CSwgRenderer *self = (CSwgRenderer *)r;
    const SwgSprite *sprite = &r->movie->data->sprites[shape->sprite];
    int w = sprite->width, h = sprite->height;
    float x[4], y[4];

    sprite_corners(&at->matrix, w, h, x, y);
    if (self->blend != sprite->blend) {
        self->blend = sprite->blend;
        SwgSetBlendMode(sprite->blend);
    }
    if (at->mode == 2)
        return;
    if (at->mode == 1 && rr_f2i(at->cxform.ra) == 1) {
        if (self->hook) {
            GfxList *l = gfx_frame();
            SwgClearDepth();
            gfx_enable(l, GFX_LIGHTING);
            gfx_enable(l, GFX_DEPTH_TEST);
            gfx_front_face(l, 1);
            self->hook->vt->drawModel(self->hook, rr_f2i(at->cxform.ga));
            gfx_disable(l, GFX_LIGHTING);
            gfx_disable(l, GFX_DEPTH_TEST);
            SwgBeginDrawState(&self->state);
        }
        return;
    }
    draw_fitted(r, r->movie->textures ? r->movie->textures[shape->sprite] : NULL, x, y, w, h, &at->cxform);
}

int swg_draws_itself(const SwgRenderer *r) { return r->vt->drawSprite == renderer_draw_sprite; }

/* @from 0x049e0c
   Draws a text: one that is not aligned left is moved by its length on one line. */
static void renderer_draw_text(SwgRenderer *r, const SwgTextItem *item, const SwgPlacement *at)
{
    CSwgRenderer *self = (CSwgRenderer *)r;
    int x = rr_f2i(at->matrix.tx), y = rr_f2i(at->matrix.ty);
    float red = at->cxform.rm * (item->color.r / 255.0f), green = at->cxform.gm * (item->color.g / 255.0f);
    float blue = at->cxform.bm * (item->color.b / 255.0f), alpha = at->cxform.am * (item->color.a / 255.0f);

    if (item->align == SWG_ALIGN_RIGHT)
        x -= SwgMeasureText(self->drawer, item->key, 480);
    else if (item->align == SWG_ALIGN_CENTRE)
        x -= SwgMeasureText(self->drawer, item->key, 480) / 2;
    else if (item->align != SWG_ALIGN_LEFT) {
        SwgDrawTextCentred(self->drawer, x, y, red, green, blue, alpha, item->key, 480, self->textures);
        return;
    }
    SwgDrawText(self->drawer, x, y, red, green, blue, alpha, item->key, 480, self->textures);
}

static const SwgRendererVtbl s_rendererVtbl = {
    .destroy = renderer_destroy, .attach = renderer_attach, .beginDraw = renderer_begin,
    .enterMode1 = renderer_nothing, .leaveMode1 = renderer_nothing, .enterMode2 = renderer_nothing,
    .enterMode0 = renderer_nothing, .drawSprite = renderer_draw_sprite,
    .drawPlainShape = renderer_draw_plain, .drawText = renderer_draw_text, .endDraw = renderer_end,
};

CSwgRenderer *CSwgRenderer_New(CSwgSub *hook)
{
    CSwgRenderer *r = SWG_NEW(CSwgRenderer);
    r->base.vt = &s_rendererVtbl;
    r->base.layout = SwgLayout_New();
    r->drawer = &g_swgTextDrawer;
    r->hook = hook;
    return r;
}

/* ---- the renderer of the sprite groups ---- */
/* @from 0x04dc24 */
static void renderer2_begin(SwgRenderer *r) { ((CSwgRenderer2 *)r)->count = 0; }

/* @from 0x04dc54 */
static void renderer2_draw_text(SwgRenderer *r, const SwgTextItem *item, const SwgPlacement *at) { (void)r; }

/* @from 0x049fcc
   Adds a sprite to the list of quads; without a list it only counts. */
static void renderer2_draw_sprite(SwgRenderer *r, const SwgShape *shape, const SwgPlacement *at)
{
    static const uint8_t strip[4] = { 0, 1, 3, 2 };
    CSwgRenderer2 *self = (CSwgRenderer2 *)r;
    if (!self->quads) {
        self->count++;
        return;
    }
    const SwgSprite *sprite = &r->movie->data->sprites[shape->sprite];
    int w = sprite->width, h = sprite->height;
    const int u[4] = { 0, w, w, 0 }, v[4] = { 0, 0, h, h };
    float x[4], y[4];
    sprite_corners(&at->matrix, w, h, x, y);

    SwgQuad *q = &self->quads[self->count++];
    memset(q, 0, sizeof *q);
    q->texture = r->movie->textures[shape->sprite];
    q->color = swg_color(at->cxform.rm, at->cxform.gm, at->cxform.bm, at->cxform.am);
    for (int i = 0; i < 4; i++) {
        int k = strip[i];
        q->x[i] = x[k];
        q->y[i] = y[k];
        q->vertex[i] = (SwgQuadVtx){ (uint16_t)u[k], (uint16_t)v[k], q->color, x[k], y[k], -1.0f };
    }
    float left = rr_minf(rr_minf(x[0], x[1]), rr_minf(x[2], x[3]));
    float right = rr_maxf(rr_maxf(x[0], x[1]), rr_maxf(x[2], x[3]));
    q->firstColumn = rr_f2i(left * (1.0f / 64.0f));
    q->lastColumn = rr_f2i((right + 63.0f) * (1.0f / 64.0f));
    q->visible = 1;
    q->id = rr_f2i(at->matrix.depth);
}

static const SwgRendererVtbl s_renderer2Vtbl = {
    .destroy = renderer_destroy, .attach = renderer_attach, .beginDraw = renderer2_begin,
    .enterMode1 = renderer_nothing, .leaveMode1 = renderer_nothing, .enterMode2 = renderer_nothing,
    .enterMode0 = renderer_nothing, .drawSprite = renderer2_draw_sprite,
    .drawPlainShape = renderer_draw_plain, .drawText = renderer2_draw_text, .endDraw = renderer_nothing,
};

CSwgRenderer2 *CSwgRenderer2_New(void)
{
    CSwgRenderer2 *r = SWG_NEW(CSwgRenderer2);
    r->base.vt = &s_renderer2Vtbl;
    r->drawer = &g_swgTextDrawer;
    return r;
}

/* ---- the sound controller ---- */
/* @from 0x04dc64 0x04dc8c */
static void sound_destroy(SwgSound *self) { SwgHeapFree(self); }
/* @from 0x04d790 */
static void sound_attach(SwgSound *self, Movie *movie) { self->movie = movie; }
/* @from 0x04a500 */
static int sound_play(SwgSound *s, const char *name, int loops, float at)
{
    CSwgSoundController *self = (CSwgSoundController *)s;
    return self->play ? self->play(name) : 0;
}
/* @from 0x04a530 */
static int sound_stop(SwgSound *s, const char *name)
{
    CSwgSoundController *self = (CSwgSoundController *)s;
    return self->stop ? self->stop(name) : 0;
}
/* @from 0x04dc9c 0x04dcac */
static int sound_zero(SwgSound *self) { return 0; }
/* @from 0x04dca4 0x04dcb4 */
static void sound_ignore(SwgSound *self, int v) { (void)self; }

static const SwgSoundVtbl s_soundVtbl = {
    .destroy = sound_destroy, .attach = sound_attach, .play = sound_play, .stop = sound_stop,
    .getPan = sound_zero, .setPan = sound_ignore, .getVolume = sound_zero, .setVolume = sound_ignore,
};

CSwgSoundController *CSwgSoundController_New(void)
{
    CSwgSoundController *s = SWG_NEW(CSwgSoundController);
    s->base.vt = &s_soundVtbl;
    return s;
}

/* ---- the callback object ---- */
/* @from 0x04dcbc 0x04dccc */
static void callback_destroy(SwgCallback *self) { SwgHeapFree(self); }
/* @from 0x04d780 */
static void callback_attach(SwgCallback *self, Movie *movie) { self->movie = movie; }
/* @from 0x04dcf4 0x04dcfc 0x04dd04 0x04dd0c */
static void callback_nothing(SwgCallback *self) { (void)self; }
/* @from 0x04de00 */
static void callback_action_data(SwgCallback *self, const uint8_t *data, MovieController *clip, void *provider)
{
    (void)self;
}
/* @from 0x04de08 */
static void callback_draw_button(SwgCallback *self, SwgRenderer *r, ButtonController *b, const SwgPlacement *at)
{
    (void)self;
}
/* @from 0x04df90 */
static Movie *callback_load_movie(SwgCallback *self, const char *name) { return NULL; }
/* @from 0x04df98 */
static void callback_unload_movie(SwgCallback *self, Movie *movie) { (void)self; }

/* @from 0x04dd14
   Runs a command of the movie: three are the player's own, the others go to the game. */
static void callback_run_command(SwgCallback *c, int name, MovieController *clip, void *provider)
{
    CSwgCallBack *self = (CSwgCallBack *)c;
    const char *text = self->commands->names[name];
    if (strcmp(text, "_SWGKEYREPEATON") == 0 && self->repeats)
        *self->repeats = 1;
    else if (strcmp(text, "_SWGKEYREPEATOFF") == 0 && self->repeats)
        *self->repeats = 0;
    else if (strcmp(text, "_SWGEND") == 0 && self->state)
        *self->state = 1;
    else if (self->hook)
        self->hook->vt->handleCommand(self->hook, text);
}

/* @from 0x04de10
   Offers a picture to the game; one it declines is a text whose number follows the first four
   letters of the picture's name. */
static void callback_draw_picture(SwgCallback *c, SwgRenderer *r, MovieController *clip,
                                  const SwgPictureItem *item, const SwgPlacement *at)
{
    CSwgCallBack *self = (CSwgCallBack *)c;
    const char *name = self->pictures->names[item->index];
    CSwgSub *hook = self->hook;
    if (hook) {
        hook->blend = item->blend;
        hook->depth = rr_f2i(at->matrix.depth);
        if (hook->vt->drawItem(hook, name, at->matrix.tx, at->matrix.ty, item->color.r / 255.0f * at->cxform.rm,
                               item->color.g / 255.0f * at->cxform.gm, item->color.b / 255.0f * at->cxform.bm,
                               item->color.a / 255.0f * at->cxform.am))
            return;
    }
    SwgTextItem text = { .key = strlen(name) > 4 ? atoi(name + 4) : 0, .align = item->blend, .color = item->color };
    r->vt->drawText(r, &text, at);
}

static const SwgCallbackVtbl s_callbackVtbl = {
    .destroy = callback_destroy, .attach = callback_attach, .onLoad = callback_nothing,
    .onRestart = callback_nothing, .beginUpdate = callback_nothing, .endUpdate = callback_nothing,
    .runCommand = callback_run_command, .passActionData = callback_action_data,
    .drawButton = callback_draw_button, .drawPicture = callback_draw_picture,
    .loadMovie = callback_load_movie, .unloadMovie = callback_unload_movie,
};

CSwgCallBack *CSwgCallBack_New(CSwgSub *hook)
{
    CSwgCallBack *c = SWG_NEW(CSwgCallBack);
    c->base.vt = &s_callbackVtbl;
    c->hook = hook;
    return c;
}

/* ---- the game's object behind a movie: the base answers nothing ---- */
/* @from 0x04a580 0x04a590 0x04a5a0
   The object belongs to its screen, which frees it. */
static void sub_destroy(CSwgSub *self) { (void)self; }
/* @from 0x04d7f0 */
static int sub_query(CSwgSub *self, int id) { return 0; }
/* @from 0x04d7f8 */
static int sub_indexed_query(CSwgSub *self, int id, int index) { return 0; }
/* @from 0x04d800 */
static float sub_float_query(CSwgSub *self, int id) { return 0.0f; }
/* @from 0x04a5c8 */
static void sub_event(CSwgSub *self, int id, int value) { (void)self; }
/* @from 0x04a5d0 */
static void sub_float_event(CSwgSub *self, int id, float value) { (void)self; }
/* @from 0x04d80c */
static void sub_draw_model(CSwgSub *self, int number) { (void)self; }
/* @from 0x04d814 */
static void sub_slot8(CSwgSub *self) { (void)self; }
/* @from 0x04d81c */
static int sub_draw_item(CSwgSub *self, const char *picture, float x, float y, float r, float g, float b, float a)
{
    return 1;
}
/* @from 0x04d824 */
static void sub_command(CSwgSub *self, const char *name) { (void)self; }

const CSwgSubVtbl g_CSwgSubVtbl = {
    sub_destroy, sub_query, sub_indexed_query, sub_float_query, sub_event, sub_float_event,
    sub_draw_model, sub_slot8, sub_draw_item, sub_command,
};

/* @from 0x04a560 0x04a570 */
void CSwgSub_Init(CSwgSub *self) { self->vt = &g_CSwgSubVtbl; }
