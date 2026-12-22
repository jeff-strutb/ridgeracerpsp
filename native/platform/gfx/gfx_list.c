/* gfx_list.c: recording. Each gfx_ call appends one typed command to its list; matrices go into the
 * list's own store of floats. Lists grow as needed and keep their memory when they are emptied.
 *
 * Two frames' worth of temporary lists and arenas alternate, so that what the frame just submitted
 * points at stays readable while the next one is recorded.
 */
#include "gfx_int.h"

#include <stdio.h>
#include <stdlib.h>

/* ---- memory ---- */

void *gfx_grow(void *p, size_t size)
{
    void *q = realloc(p, size);
    if (!q) {
        fprintf(stderr, "gfx: out of memory (%zu bytes)\n", size);
        abort();
    }
    return q;
}

/* An arena hands out memory from blocks that never move; emptied, it keeps the blocks. */
typedef struct Block {
    struct Block *next;
    size_t size;
    RR_ALIGN(16) uint8_t mem[];
} Block;

typedef struct Arena {
    Block *first, *cur;
    size_t used, block_size;
} Arena;

static void *Arena_Alloc(Arena *a, size_t size)
{
    void *p;

    size = (size + 15) & ~(size_t)15;
    while (!a->cur || a->used + size > a->cur->size) {
        Block *next = a->cur ? a->cur->next : a->first;

        if (!next) {
            size_t n = size > a->block_size ? size : a->block_size;

            next = gfx_grow(NULL, sizeof *next + n);
            next->next = NULL;
            next->size = n;
            if (a->cur)
                a->cur->next = next;
            else
                a->first = next;
        }
        a->cur = next;
        a->used = 0;
    }
    p = a->cur->mem + a->used;
    a->used += size;
    return p;
}

static void Arena_Reset(Arena *a)
{
    a->cur = NULL;
    a->used = 0;
}

static void Arena_Free(Arena *a)
{
    Block *b = a->first, *next;

    for (; b; b = next) {
        next = b->next;
        free(b);
    }
    a->first = a->cur = NULL;
    a->used = 0;
}

/* ---- the two frames ---- */

typedef struct Frame {
    GfxList list;
    GfxList **temp;
    uint32_t ntemp, temp_cap;       /* in use, made */
    Arena vtx, bytes;
    int cut;                        /* gfx_cut */
    const void **owner;             /* gfx_object_cut */
    uint32_t nowner, owner_cap;
} Frame;

static Frame s_frame[2] = {
    { .vtx.block_size = 1u << 20, .bytes.block_size = 1u << 18 },
    { .vtx.block_size = 1u << 20, .bytes.block_size = 1u << 18 },
};
static int s_cur;

GfxTarget g_gfxLastFrame = { .w = 480, .h = 272, .screen = 1 };

GfxList *gfx_frame(void)
{
    return &s_frame[s_cur].list;
}

void gfx_frame_next(void)
{
    Frame *f = &s_frame[s_cur ^= 1];

    gfx_list_reset(&f->list);
    f->ntemp = 0;
    f->cut = 0;
    f->nowner = 0;
    Arena_Reset(&f->vtx);
    Arena_Reset(&f->bytes);
}

static void List_FreeStore(GfxList *l)
{
    free(l->cmd);
    free(l->data);
    memset(l, 0, sizeof *l);
}

void gfx_frame_free(void)
{
    int i;
    uint32_t k;

    for (i = 0; i < 2; i++) {
        Frame *f = &s_frame[i];

        List_FreeStore(&f->list);
        for (k = 0; k < f->temp_cap; k++)
            gfx_list_free(f->temp[k]);
        free(f->temp);
        f->temp = NULL;
        f->ntemp = f->temp_cap = 0;
        free((void *)f->owner);
        f->owner = NULL;
        f->nowner = f->owner_cap = 0;
        Arena_Free(&f->vtx);
        Arena_Free(&f->bytes);
    }
}

/* ---- motion ---- */

void gfx_cut(void)
{
    s_frame[s_cur].cut = 1;
}

void gfx_object_cut(const void *owner)
{
    Frame *f = &s_frame[s_cur];

    if (!owner || gfx_frame_owner_is_cut(owner))
        return;
    if (f->nowner == f->owner_cap) {
        f->owner_cap = f->owner_cap ? f->owner_cap * 2 : 32;
        f->owner = gfx_grow((void *)f->owner, f->owner_cap * sizeof *f->owner);
    }
    f->owner[f->nowner++] = owner;
}

int gfx_frame_is_cut(void)
{
    return s_frame[s_cur].cut;
}

int gfx_frame_owner_is_cut(const void *owner)
{
    const Frame *f = &s_frame[s_cur];
    uint32_t i;

    for (i = 0; i < f->nowner; i++)
        if (f->owner[i] == owner)
            return 1;
    return 0;
}

GfxVtx *gfx_vtx(int n)
{
    return Arena_Alloc(&s_frame[s_cur].vtx, (size_t)(n > 0 ? n : 0) * sizeof(GfxVtx));
}

void *gfx_frame_alloc(size_t size)
{
    return Arena_Alloc(&s_frame[s_cur].bytes, size);
}

/* ---- lists ---- */

GfxList *gfx_list_new(void)
{
    GfxList *l = gfx_grow(NULL, sizeof *l);

    memset(l, 0, sizeof *l);
    return l;
}

void gfx_list_free(GfxList *l)
{
    if (!l)
        return;
    List_FreeStore(l);
    free(l);
}

void gfx_list_reset(GfxList *l)
{
    l->ncmd = 0;
    l->ndata = 0;
}

int gfx_list_empty(const GfxList *l)
{
    return l->ncmd == 0;
}

GfxList *gfx_list_temp(void)
{
    Frame *f = &s_frame[s_cur];
    GfxList *l;

    if (f->ntemp == f->temp_cap) {
        uint32_t cap = f->temp_cap ? f->temp_cap * 2 : 32, i;

        f->temp = gfx_grow(f->temp, cap * sizeof *f->temp);
        for (i = f->temp_cap; i < cap; i++)
            f->temp[i] = gfx_list_new();
        f->temp_cap = cap;
    }
    l = f->temp[f->ntemp++];
    gfx_list_reset(l);
    return l;
}

/* The next command of l, its kind filled in. */
static GfxCmd *Add(GfxList *l, GfxOp op)
{
    GfxCmd *c;

    if (l->ncmd == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 64;
        l->cmd = gfx_grow(l->cmd, l->cap * sizeof *l->cmd);
    }
    c = &l->cmd[l->ncmd++];
    c->op = op;
    return c;
}

/* n floats copied into l's store; where they are. */
static uint32_t AddData(GfxList *l, const float *f, uint32_t n)
{
    uint32_t at = l->ndata;

    if (at + n > l->data_cap) {
        l->data_cap = l->data_cap ? l->data_cap * 2 : 256;
        if (l->data_cap < at + n)
            l->data_cap = at + n;
        l->data = gfx_grow(l->data, l->data_cap * sizeof *l->data);
    }
    memcpy(l->data + at, f, n * sizeof *f);
    l->ndata = at + n;
    return at;
}

void gfx_call(GfxList *l, const GfxList *sub)
{
    if (sub)
        Add(l, OP_CALL)->u.call = sub;
}

void gfx_reset_state(GfxList *l)
{
    Add(l, OP_RESET);
}

/* ---- state ---- */

void gfx_set(GfxList *l, GfxCap cap, int on)
{
    GfxCmd *c = Add(l, OP_CAP);

    c->u.cap.cap = (uint8_t)cap;
    c->u.cap.on = on != 0;
}

void gfx_enable(GfxList *l, GfxCap cap) { gfx_set(l, cap, 1); }
void gfx_disable(GfxList *l, GfxCap cap) { gfx_set(l, cap, 0); }

static void AddTest(GfxList *l, GfxOp op, int func, int ref, int mask)
{
    GfxCmd *c = Add(l, op);

    c->u.test.func = (uint8_t)(func & 7);
    c->u.test.ref = (uint8_t)ref;
    c->u.test.mask = (uint8_t)mask;
}

void gfx_alpha_func(GfxList *l, int func, int ref, int mask) { AddTest(l, OP_ALPHA_FUNC, func, ref, mask); }
void gfx_stencil_func(GfxList *l, int func, int ref, int mask) { AddTest(l, OP_STENCIL_FUNC, func, ref, mask); }

void gfx_color_func(GfxList *l, int func, GfxColor ref, GfxColor mask)
{
    GfxCmd *c = Add(l, OP_COLOR_FUNC);

    c->u.color_test.func = (uint32_t)func & 3;
    c->u.color_test.ref = ref;
    c->u.color_test.mask = mask;
}

static void AddValue(GfxList *l, GfxOp op, int v) { Add(l, op)->u.value = v; }
static void AddNumber(GfxList *l, GfxOp op, float f) { Add(l, op)->u.number = f; }
static void AddColor(GfxList *l, GfxOp op, GfxColor c) { Add(l, op)->u.color = c; }

static void AddBytes(GfxList *l, GfxOp op, int a, int b, int c, int d)
{
    GfxCmd *k = Add(l, op);

    k->u.bytes.a = (uint8_t)a;
    k->u.bytes.b = (uint8_t)b;
    k->u.bytes.c = (uint8_t)c;
    k->u.bytes.d = (uint8_t)d;
}

static void AddPair(GfxList *l, GfxOp op, float u, float v)
{
    GfxCmd *c = Add(l, op);

    c->u.pair.u = u;
    c->u.pair.v = v;
}

void gfx_depth_func(GfxList *l, int func) { AddValue(l, OP_DEPTH_FUNC, func & 7); }
void gfx_depth_write(GfxList *l, int on) { AddValue(l, OP_DEPTH_WRITE, on != 0); }

void gfx_depth_range(GfxList *l, int near_z, int far_z)
{
    GfxCmd *c = Add(l, OP_DEPTH_RANGE);

    c->u.range.near_z = near_z;
    c->u.range.far_z = far_z;
}

void gfx_depth_bias(GfxList *l, int steps) { AddValue(l, OP_DEPTH_BIAS, steps); }

void gfx_stencil_op(GfxList *l, int sfail, int zfail, int zpass)
{
    GfxCmd *c = Add(l, OP_STENCIL_OP);

    c->u.stencil.sfail = (uint8_t)sfail;
    c->u.stencil.zfail = (uint8_t)zfail;
    c->u.stencil.zpass = (uint8_t)zpass;
}

void gfx_write_mask(GfxList *l, GfxColor protect) { AddColor(l, OP_WRITE_MASK, protect); }

void gfx_blend(GfxList *l, int op, int src, int dst, GfxColor srcfix, GfxColor dstfix)
{
    GfxCmd *c = Add(l, OP_BLEND);

    c->u.blend.op = (uint8_t)op;
    c->u.blend.src = (uint8_t)src;
    c->u.blend.dst = (uint8_t)dst;
    c->u.blend.srcfix = srcfix;
    c->u.blend.dstfix = dstfix;
}

void gfx_front_face(GfxList *l, int cw) { AddValue(l, OP_FRONT_FACE, cw != 0); }
void gfx_shade_smooth(GfxList *l, int on) { AddValue(l, OP_SHADE, on != 0); }

void gfx_scissor(GfxList *l, int x0, int y0, int x1, int y1)
{
    GfxCmd *c = Add(l, OP_SCISSOR);

    c->u.scissor.x0 = x0;
    c->u.scissor.y0 = y0;
    c->u.scissor.x1 = x1;
    c->u.scissor.y1 = y1;
}

void gfx_viewport(GfxList *l, float cx, float cy, float w, float h)
{
    GfxCmd *c = Add(l, OP_VIEWPORT);

    c->u.view.cx = cx;
    c->u.view.cy = cy;
    c->u.view.w = w;
    c->u.view.h = h;
}

void gfx_fog(GfxList *l, float near_d, float far_d, GfxColor color)
{
    GfxCmd *c = Add(l, OP_FOG);

    c->u.fog.near_d = near_d;
    c->u.fog.far_d = far_d;
    c->u.fog.color = color;
}

void gfx_matrix(GfxList *l, GfxMatrix which, const float m[16])
{
    uint32_t at = AddData(l, m, 16);
    GfxCmd *c = Add(l, OP_MATRIX);

    c->u.matrix.at = at;
    c->u.matrix.which = which;
}

void gfx_bones(GfxList *l, int first, int n, const float (*m)[16])
{
    uint32_t at;
    GfxCmd *c;

    if (n <= 0)
        return;
    at = AddData(l, m[0], (uint32_t)n * 16);
    c = Add(l, OP_BONES);
    c->u.bones.at = at;
    c->u.bones.first = first;
    c->u.bones.n = n;
}

/* ---- lights and material ---- */

void gfx_light(GfxList *l, int i, int type, int comp, const float pos[3])
{
    GfxCmd *c = Add(l, OP_LIGHT);

    c->u.light.i = (uint8_t)(i & 3);
    c->u.light.type = (uint8_t)type;
    c->u.light.comp = (uint8_t)comp;
    memcpy(c->u.light.v, pos, sizeof c->u.light.v);
}

void gfx_light_dir(GfxList *l, int i, const float dir[3], float exponent, float cutoff)
{
    GfxCmd *c = Add(l, OP_LIGHT_DIR);

    c->u.light_dir.i = (uint32_t)i & 3;
    memcpy(c->u.light_dir.dir, dir, sizeof c->u.light_dir.dir);
    c->u.light_dir.exponent = exponent;
    c->u.light_dir.cutoff = cutoff;
}

void gfx_light_att(GfxList *l, int i, float a0, float a1, float a2)
{
    GfxCmd *c = Add(l, OP_LIGHT_ATT);

    c->u.light_att.i = (uint32_t)i & 3;
    c->u.light_att.a[0] = a0;
    c->u.light_att.a[1] = a1;
    c->u.light_att.a[2] = a2;
}

void gfx_light_color(GfxList *l, int i, GfxColor ambient, GfxColor diffuse, GfxColor specular)
{
    GfxCmd *c = Add(l, OP_LIGHT_COLOR);

    c->u.light_color.i = (uint32_t)i & 3;
    c->u.light_color.ambient = ambient;
    c->u.light_color.diffuse = diffuse;
    c->u.light_color.specular = specular;
}

void gfx_light_separate_specular(GfxList *l, int on) { AddValue(l, OP_LIGHT_SEPARATE, on != 0); }
void gfx_ambient(GfxList *l, GfxColor c) { AddColor(l, OP_AMBIENT, c); }
void gfx_color(GfxList *l, GfxColor c) { AddColor(l, OP_COLOR, c); }

void gfx_material(GfxList *l, GfxColor emissive, GfxColor ambient, GfxColor diffuse, GfxColor specular)
{
    GfxCmd *c = Add(l, OP_MATERIAL);

    c->u.material.emissive = emissive;
    c->u.material.ambient = ambient;
    c->u.material.diffuse = diffuse;
    c->u.material.specular = specular;
}

void gfx_specular_power(GfxList *l, float p) { AddNumber(l, OP_SPECULAR_POWER, p); }
void gfx_color_material(GfxList *l, int from_vertex) { AddValue(l, OP_COLOR_MATERIAL, from_vertex & 7); }

/* ---- textures ---- */

void gfx_texture_pal(GfxList *l, const GfxTexture *t, const GfxPalette *p)
{
    GfxCmd *c = Add(l, OP_TEXTURE);

    c->u.texture.tex = t;
    c->u.texture.pal = p;
}

void gfx_texture(GfxList *l, const GfxTexture *t)
{
    gfx_texture_pal(l, t, t ? t->pal : NULL);
}

const GfxTarget *gfx_last_frame(void)
{
    return &g_gfxLastFrame;
}

void gfx_texture_target(GfxList *l, const GfxTarget *t) { Add(l, OP_TEXTURE_TARGET)->u.target = t; }
void gfx_tex_func(GfxList *l, int func, int use_alpha) { AddBytes(l, OP_TEX_FUNC, func, use_alpha != 0, 0, 0); }
void gfx_tex_double(GfxList *l, int on) { AddValue(l, OP_TEX_DOUBLE, on != 0); }
void gfx_tex_env_color(GfxList *l, GfxColor c) { AddColor(l, OP_TEX_ENV, c); }
void gfx_tex_wrap(GfxList *l, int clamp_u, int clamp_v) { AddBytes(l, OP_TEX_WRAP, clamp_u != 0, clamp_v != 0, 0, 0); }
void gfx_tex_filter(GfxList *l, int min, int mag) { AddBytes(l, OP_TEX_FILTER, min & 7, mag & 1, 0, 0); }

void gfx_tex_level(GfxList *l, int mode, float bias)
{
    GfxCmd *c = Add(l, OP_TEX_LEVEL);

    c->u.level.mode = mode;
    c->u.level.bias = bias;
}

void gfx_tex_scale(GfxList *l, float su, float sv) { AddPair(l, OP_TEX_SCALE, su, sv); }
void gfx_tex_offset(GfxList *l, float ou, float ov) { AddPair(l, OP_TEX_OFFSET, ou, ov); }

void gfx_tex_gen(GfxList *l, int mode, int matrix_source, int env_light_u, int env_light_v)
{
    AddBytes(l, OP_TEX_GEN, mode, matrix_source & 3, env_light_u & 3, env_light_v & 3);
}

/* ---- targets ---- */

void gfx_target(GfxList *l, const GfxTarget *t) { Add(l, OP_TARGET)->u.target = t; }

void gfx_clear(GfxList *l, int flags, GfxColor color, int stencil, int depth)
{
    GfxCmd *c = Add(l, OP_CLEAR);

    c->u.clear.flags = flags;
    c->u.clear.color = color;
    c->u.clear.stencil = stencil;
    c->u.clear.depth = depth;
}

void gfx_anchor(GfxList *l, int anchor) { AddValue(l, OP_ANCHOR, anchor); }

void gfx_place(GfxList *l, float sx, float ox, float sy, float oy)
{
    GfxCmd *c = Add(l, OP_PLACE);

    c->u.place.sx = sx;
    c->u.place.ox = ox;
    c->u.place.sy = sy;
    c->u.place.oy = oy;
}

/* ---- drawing ---- */

void gfx_object(GfxList *l, const void *owner, int part)
{
    GfxCmd *c = Add(l, OP_OBJECT);

    c->u.object.owner = owner;
    c->u.object.part = part;
}

static void AddDraw(GfxList *l, GfxPrim prim, int vflags, const GfxVtx *v, int nv, const uint16_t *idx, int n,
                    int is2d)
{
    GfxCmd *c;

    if (n <= 0 || nv <= 0)
        return;
    c = Add(l, OP_DRAW);
    c->u.draw.v = v;
    c->u.draw.idx = idx;
    c->u.draw.nv = nv;
    c->u.draw.n = n;
    c->u.draw.prim = (uint8_t)prim;
    c->u.draw.vflags = (uint8_t)vflags;
    c->u.draw.is2d = (uint8_t)is2d;
}

void gfx_draw(GfxList *l, GfxPrim prim, int vflags, const GfxVtx *v, int n)
{
    AddDraw(l, prim, vflags, v, n, NULL, n, 0);
}

void gfx_draw_indexed(GfxList *l, GfxPrim prim, int vflags, const GfxVtx *v, int nv, const uint16_t *idx, int n)
{
    AddDraw(l, prim, vflags, v, nv, idx, n, 0);
}

void gfx_draw_2d(GfxList *l, GfxPrim prim, int vflags, const GfxVtx *v, int n)
{
    AddDraw(l, prim, vflags, v, n, NULL, n, 1);
}

void gfx_mesh(GfxList *l, const GfxMesh *m)
{
    if (m && m->nvtx)
        Add(l, OP_MESH)->u.mesh = m;
}

void gfx_visibility(GfxList *l, float x, float y, int z, int size, float *result)
{
    GfxCmd *c = Add(l, OP_VISIBILITY);

    c->u.vis.x = x;
    c->u.vis.y = y;
    c->u.vis.z = z;
    c->u.vis.size = size;
    c->u.vis.result = result;
}
