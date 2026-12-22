/* conv_ge.c: reads the graphics engine command lists that lie ready made in the disc's models.
 *
 * A command is a word: its number in the top byte, 24 bits of operand below. Floats are given by
 * their upper 24 bits. The lists hold a few state commands, one vertex type and strips: a word kept
 * free for the base address, the vertex address (an offset from the record that holds the list,
 * which the game added at load time) and the primitive command. The reader knows every command a
 * model can use, not only those of these files; one it does not know is an error, never skipped.
 */
#include "conv.h"

#include <float.h>
#include <stdlib.h>

/* ---- parts of files ---- */

const uint8_t *conv_at(RrConv *c, const RrcFile *in, uint64_t offset, uint64_t n)
{
    if (offset > in->size || n > in->size - offset)
        rrc_fail(c, "%llu bytes at 0x%llx lie outside the file (0x%x bytes)", (unsigned long long)n,
                 (unsigned long long)offset, in->size);
    return in->data + offset;
}

RrcFile conv_sub(RrConv *c, const RrcFile *in, uint64_t offset, uint64_t size)
{
    RrcFile f = *in;
    f.data = conv_at(c, in, offset, size);
    f.size = (uint32_t)size;
    return f;
}

int conv_pack_count(RrConv *c, const RrcFile *in)
{
    uint32_t n = rrc_u32(conv_at(c, in, 0, 16));
    conv_at(c, in, 16, (uint64_t)n * 8);
    return (int)n;
}

RrcFile conv_pack_entry(RrConv *c, const RrcFile *in, int i)
{
    const uint8_t *e = conv_at(c, in, 16 + (uint64_t)i * 8, 8);
    return conv_sub(c, in, rrc_u32(e), rrc_u32(e + 4));
}

const char *conv_pack_name(RrConv *c, const RrcFile *in, int i)
{
    uint32_t at = rrc_u32(conv_at(c, in, 8, 4));
    const char *s = "";
    if (at == 0)
        return s;
    for (int k = 0; k <= i; k++) {
        const char *end;
        conv_at(c, in, at, 1);
        s = (const char *)in->data + at;
        end = memchr(s, 0, in->size - at);
        if (!end)
            rrc_fail(c, "the names of a pack do not end");
        at += (uint32_t)(end - s) + 1;
    }
    return s;
}

/* ---- vertices ---- */

/* The vertex type of command 0x12, taken apart: sizes and offsets of one vertex's parts. */
typedef struct VertexType {
    int uv, color, normal, pos, weight, index;      /* formats; 0: none */
    int nweights;
    int uv_at, color_at, normal_at, pos_at, weight_at;
    int size, stride;           /* the bytes of a vertex, and with the filling up to the next */
} VertexType;

static int align_up(int n, int a)
{
    return (n + a - 1) & ~(a - 1);
}

static VertexType vertex_type(RrConv *c, uint32_t t)
{
    static const int unit[4] = { 0, 1, 2, 4 };      /* bytes of a component */
    static const int color_size[8] = { 0, 0, 0, 0, 2, 2, 2, 4 };
    VertexType v = {0};
    int at = 0, widest = 1;

    v.uv = t & 3;
    v.color = (t >> 2) & 7;
    v.normal = (t >> 5) & 3;
    v.pos = (t >> 7) & 3;
    v.weight = (t >> 9) & 3;
    v.index = (t >> 11) & 3;
    v.nweights = v.weight ? (int)((t >> 14) & 7) + 1 : 0;
    if (t & 0x800000)
        rrc_fail(c, "vertex type 0x%x: screen coordinates in a model", t);
    if ((t >> 18) & 7)
        rrc_fail(c, "vertex type 0x%x: morphing is not used by the game", t);
    if (v.pos == 0 || (v.color && color_size[v.color] == 0) || v.index == 3)
        rrc_fail(c, "vertex type 0x%x is not valid", t);
#define PART(field, n, size)                            \
    do {                                                \
        at = align_up(at, (size));                      \
        v.field = at;                                   \
        at += (n) * (size);                             \
        if (widest < (size))                            \
            widest = (size);                            \
    } while (0)
    if (v.weight)
        PART(weight_at, v.nweights, unit[v.weight]);
    if (v.uv)
        PART(uv_at, 2, unit[v.uv]);
    if (v.color)
        PART(color_at, 1, color_size[v.color]);
    if (v.normal)
        PART(normal_at, 3, unit[v.normal]);
    PART(pos_at, 3, unit[v.pos]);
#undef PART
    v.size = at;
    v.stride = align_up(at, widest);
    return v;
}

/* A signed component: bytes and halfwords stand for -1..1. */
static float component(const uint8_t *p, int format, int i)
{
    switch (format) {
    case 1:  return (float)(int8_t)p[i] / 128.0f;
    case 2:  return (float)rrc_s16(p + 2 * i) / 32768.0f;
    default: return rrc_f32(p + 4 * i);
    }
}

/* A texture coordinate or a weight: bytes and halfwords stand for 0..2. */
static float unsigned_component(const uint8_t *p, int format, int i)
{
    switch (format) {
    case 1:  return (float)p[i] / 128.0f;
    case 2:  return (float)rrc_u16(p + 2 * i) / 32768.0f;
    default: return rrc_f32(p + 4 * i);
    }
}

/* Up to eight weights of a vertex as the four strongest, summing to 255. */
static GfxSkin make_skin(RrConv *c, const uint8_t *p, const VertexType *t)
{
    GfxSkin s = {{0}, {0}};
    float w[8], sum = 0.0f;
    int left = 255, used = 0;
    for (int i = 0; i < t->nweights; i++) {
        w[i] = unsigned_component(p + t->weight_at, t->weight, i);
        if (w[i] > 0.0f)
            used++;
    }
    if (used > 4)
        rrc_fail(c, "a vertex hangs from %d bones", used);
    for (int k = 0; k < 4; k++) {
        int best = -1;
        for (int i = 0; i < t->nweights; i++)
            if (w[i] > 0.0f && (best < 0 || w[i] > w[best]))
                best = i;
        if (best < 0)
            break;
        s.bone[k] = (uint8_t)best;
        s.weight[k] = (uint8_t)(w[best] * 255.0f + 0.5f > 255.0f ? 255.0f : w[best] * 255.0f + 0.5f);
        sum += w[best];
        left -= s.weight[k];
        w[best] = 0.0f;
    }
    if (sum < 0.99f || sum > 1.01f)
        rrc_fail(c, "a vertex's weights add up to %g", (double)sum);
    s.weight[0] = (uint8_t)(s.weight[0] + left);    /* the rounding goes to the strongest */
    return s;
}

static void grow(RrConv *c, void **p, uint32_t *cap, uint32_t need, size_t record)
{
    if (need <= *cap)
        return;
    *cap = need > *cap * 2 ? need : *cap * 2;
    *p = realloc(*p, *cap * record);
    if (!*p)
        rrc_fail(c, "out of memory");
}

/* Adds n vertices at offset to the list. */
static void add_vertices(RrConv *c, const RrcFile *in, uint32_t offset, uint32_t n, const VertexType *t,
                         GeList *g)
{
    /* a file may end with the last vertex, without the filling after it */
    const uint8_t *p = conv_at(c, in, offset, n ? (uint64_t)(n - 1) * (uint32_t)t->stride + (uint32_t)t->size : 0);
    uint32_t cap = g->vtx_cap;
    grow(c, (void **)&g->vtx, &g->vtx_cap, g->nvtx + n, sizeof *g->vtx);
    if (t->weight)
        grow(c, (void **)&g->skin, &cap, g->nvtx + n, sizeof *g->skin);
    for (uint32_t i = 0; i < n; i++, p += t->stride) {
        GfxVtx *v = &g->vtx[g->nvtx + i];
        memset(v, 0, sizeof *v);
        v->color = 0xffffffffu;
        if (t->uv) {
            v->u = unsigned_component(p + t->uv_at, t->uv, 0);
            v->v = unsigned_component(p + t->uv_at, t->uv, 1);
        }
        if (t->color)
            v->color = conv_color(t->color - 4, p + t->color_at, 0);
        if (t->normal) {
            v->nx = component(p + t->normal_at, t->normal, 0);
            v->ny = component(p + t->normal_at, t->normal, 1);
            v->nz = component(p + t->normal_at, t->normal, 2);
        }
        v->x = component(p + t->pos_at, t->pos, 0);
        v->y = component(p + t->pos_at, t->pos, 1);
        v->z = component(p + t->pos_at, t->pos, 2);
        if (t->weight)
            g->skin[g->nvtx + i] = make_skin(c, p, t);
    }
    g->nvtx += n;
}

/* ---- commands ---- */

static float float24(uint32_t operand)
{
    uint32_t bits = operand << 8;
    float f;
    memcpy(&f, &bits, 4);
    return f;
}

/* Takes a state command; 0 when it is not one. */
static int state_command(RrConv *c, GeState *s, uint32_t op, uint32_t v)
{
    switch (op) {
    case 0x17: s->set |= GE_SET_LIGHTING; s->lighting = v & 1; return 1;
    case 0x18: case 0x19: case 0x1a: case 0x1b:
        s->set |= GE_SET_LIGHTS;
        s->lights_set |= (uint8_t)(1 << (op - 0x18));
        s->lights = (uint8_t)((s->lights & ~(1 << (op - 0x18))) | (v & 1) << (op - 0x18));
        return 1;
    case 0x1c: s->set |= GE_SET_CLIP_PLANES; s->clip_planes = v & 1; return 1;
    case 0x1d: s->set |= GE_SET_CULL; s->cull = v & 1; return 1;
    case 0x1e: s->set |= GE_SET_TEXTURE; s->texture = v & 1; return 1;
    case 0x1f: s->set |= GE_SET_FOG; s->fog = v & 1; return 1;
    case 0x21: s->set |= GE_SET_BLEND; s->blend = v & 1; return 1;
    case 0x22: s->set |= GE_SET_ALPHA_TEST; s->alpha_test = v & 1; return 1;
    case 0x23: s->set |= GE_SET_DEPTH_TEST; s->depth_test = v & 1; return 1;
    case 0x47: s->set |= GE_SET_DEPTH_CENTER; s->depth_center = float24(v); return 1;
    case 0x50: s->set |= GE_SET_SHADE; s->smooth = v & 1; return 1;
    case 0x53: s->set |= GE_SET_COLOR_MATERIAL; s->color_material = v & 7; return 1;
    case 0x54: s->set |= GE_SET_EMISSIVE; s->emissive = v; return 1;
    case 0x55: s->set |= GE_SET_AMBIENT; s->ambient = v; return 1;
    case 0x56: s->set |= GE_SET_DIFFUSE; s->diffuse = v; return 1;
    case 0x57: s->set |= GE_SET_SPECULAR; s->specular = v; return 1;
    case 0x58: s->set |= GE_SET_AMBIENT_ALPHA; s->ambient_alpha = v & 0xff; return 1;
    case 0x5b: s->set |= GE_SET_SPECULAR_POWER; s->specular_power = float24(v); return 1;
    case 0x5c: s->set |= GE_SET_SCENE_AMBIENT; s->scene_ambient = v; return 1;
    case 0x5d: s->set |= GE_SET_SCENE_ALPHA; s->scene_alpha = v & 0xff; return 1;
    case 0x5e: s->set |= GE_SET_SEPARATE_SPECULAR; s->separate_specular = v & 1; return 1;
    case 0x9b: s->set |= GE_SET_FRONT_FACE; s->front_cw = v & 1; return 1;
    case 0xc6:
        s->set |= GE_SET_FILTER;
        s->min_filter = v & 7;
        s->mag_filter = (v >> 8) & 1;
        return 1;
    case 0xc7:
        s->set |= GE_SET_WRAP;
        s->clamp_u = v & 1;
        s->clamp_v = (v >> 8) & 1;
        return 1;
    case 0xc8:
        s->set |= GE_SET_LEVEL;
        s->level_mode = v & 3;
        s->level_bias = (float)(int8_t)(v >> 16) / 16.0f;
        return 1;
    case 0xc9:
        s->set |= GE_SET_TEX_FUNC;
        s->tex_func = v & 7;
        s->tex_alpha = (v >> 8) & 1;
        s->tex_double = (v >> 16) & 1;
        return 1;
    case 0xdb:
        s->set |= GE_SET_ALPHA_FUNC;
        s->alpha_func = v & 7;
        s->alpha_ref = (v >> 8) & 0xff;
        s->alpha_mask = (v >> 16) & 0xff;
        return 1;
    case 0xde: s->set |= GE_SET_DEPTH_FUNC; s->depth_func = v & 7; return 1;
    case 0xdf:
        s->set |= GE_SET_BLEND_FUNC;
        s->blend_src = v & 15;
        s->blend_dst = (v >> 4) & 15;
        s->blend_op = (v >> 8) & 7;
        if (s->blend_src > GFX_F_FIX || s->blend_dst > GFX_F_FIX || s->blend_op > GFX_OP_ABSDIFF)
            rrc_fail(c, "blending 0x%x is not known", v);
        return 1;
    case 0xe7: s->set |= GE_SET_DEPTH_WRITE; s->depth_write = !(v & 1); return 1;
    }
    return 0;
}

void ge_read(RrConv *c, const RrcFile *in, uint32_t offset, uint32_t base, GeList *g)
{
    static const uint8_t prims[7] = { GFX_POINTS, GFX_LINES, GFX_LINE_STRIP, GFX_TRIANGLES,
                                      GFX_TRIANGLE_STRIP, GFX_TRIANGLE_FAN, GFX_SPRITES };
    VertexType type = {0};
    uint32_t vertices = 0, indices = 0;
    int have_vertices = 0;

    memset(g, 0, sizeof *g);
    for (;;) {
        uint32_t w = rrc_u32(conv_at(c, in, offset, 4)), op = w >> 24, v = w & 0xffffff;
        offset += 4;
        switch (op) {
        case 0x00:              /* nothing */
            continue;
        case 0x0b:              /* return: the end */
            return;
        case 0x01:              /* the free word before a vertex address, and the offset after it */
        case 0x02: {            /* the same for an index address */
            uint32_t at = rrc_u32(conv_at(c, in, offset, 4));
            offset += 4;
            if (op == 1) {
                vertices = base + at;
                have_vertices = 1;
            } else {
                indices = base + at;
            }
            continue;
        }
        case 0x12:
            if (g->nprims && v != g->vtype)
                rrc_fail(c, "a list changes its vertex type");
            g->vtype = v;
            type = vertex_type(c, v);
            g->vflags = (type.color ? GFX_V_COLOR : 0) | (type.normal ? GFX_V_NORMAL : 0)
                      | (type.uv ? GFX_V_UV : 0);
            continue;
        case 0x04: {
            uint32_t kind = v >> 16, n = v & 0xffff;
            GePrim *p;
            if (!type.stride || !have_vertices || kind > 6)
                rrc_fail(c, "a primitive without its vertices");
            grow(c, (void **)&g->prims, &g->prim_cap, g->nprims + 1, sizeof *g->prims);
            p = &g->prims[g->nprims++];
            p->prim = prims[kind];
            p->count = n;
            if (type.index) {
                uint32_t size = type.index == 1 ? 1 : 2, top = 0, first = g->nvtx;
                const uint8_t *i8 = conv_at(c, in, indices, (uint64_t)n * size);
                p->first = g->nidx;
                grow(c, (void **)&g->idx, &g->idx_cap, g->nidx + n, sizeof *g->idx);
                for (uint32_t i = 0; i < n; i++) {
                    uint32_t k = size == 1 ? i8[i] : rrc_u16(i8 + 2 * i);
                    if (top < k + 1)
                        top = k + 1;
                    g->idx[g->nidx++] = first + k;
                }
                add_vertices(c, in, vertices, top, &type, g);
                indices += n * size;
            } else {
                if (g->nidx)
                    rrc_fail(c, "a list mixes primitives with and without indices");
                p->first = g->nvtx;
                add_vertices(c, in, vertices, n, &type, g);
                vertices += n * (uint32_t)type.stride;      /* the next one goes on from here */
            }
            continue;
        }
        }
        if (!state_command(c, &g->state, op, v))
            rrc_fail(c, "command 0x%08x in a model's list is not known", w);
    }
}

void ge_free(GeList *g)
{
    free(g->vtx);
    free(g->skin);
    free(g->idx);
    free(g->prims);
    memset(g, 0, sizeof *g);
}

/* ---- meshes ---- */

void ge_mesh(RrConv *c, const GeList *g, GfxMesh *out)
{
    uint32_t n = 0, at = 0;
    uint16_t *idx;
    int lines = 0, triangles = 0;

    memset(out, 0, sizeof *out);
    out->vflags = (uint8_t)g->vflags;
    if (g->nvtx > 0x10000)
        rrc_fail(c, "a mesh of %u vertices", g->nvtx);
    for (uint32_t i = 0; i < g->nprims; i++) {
        uint32_t k = g->prims[i].count;
        switch (g->prims[i].prim) {
        case GFX_LINES:         n += k / 2 * 2; lines = 1; break;
        case GFX_LINE_STRIP:    n += k > 1 ? (k - 1) * 2 : 0; lines = 1; break;
        case GFX_TRIANGLES:     n += k / 3 * 3; triangles = 1; break;
        case GFX_TRIANGLE_STRIP:
        case GFX_TRIANGLE_FAN:  n += k > 2 ? (k - 2) * 3 : 0; triangles = 1; break;
        default:                rrc_fail(c, "a model of points or sprites");
        }
    }
    if (lines && triangles)
        rrc_fail(c, "a mesh of lines and triangles");
    out->prim = lines ? GFX_LINES : GFX_TRIANGLES;
    out->nvtx = g->nvtx;
    out->nidx = n;
    if (n == 0)
        return;
    idx = RRC_ARRAY(c, uint16_t, n);
#define V(k) ((uint16_t)(g->nidx ? g->idx[first + (k)] : first + (k)))
    for (uint32_t i = 0; i < g->nprims; i++) {
        uint32_t first = g->prims[i].first, k = g->prims[i].count;
        switch (g->prims[i].prim) {
        case GFX_LINES:
            for (uint32_t j = 0; j < k / 2 * 2; j++)
                idx[at++] = V(j);
            break;
        case GFX_LINE_STRIP:
            for (uint32_t j = 0; j + 1 < k; j++) {
                idx[at++] = V(j);
                idx[at++] = V(j + 1);
            }
            break;
        case GFX_TRIANGLES:
            for (uint32_t j = 0; j < k / 3 * 3; j++)
                idx[at++] = V(j);
            break;
        case GFX_TRIANGLE_STRIP:        /* every other triangle turns the other way round; its last
                                           vertex stays last, which a flat colour is taken from */
            for (uint32_t j = 0; j + 2 < k; j++) {
                idx[at++] = V(j + (j & 1));
                idx[at++] = V(j + 1 - (j & 1));
                idx[at++] = V(j + 2);
            }
            break;
        case GFX_TRIANGLE_FAN:
            for (uint32_t j = 0; j + 2 < k; j++) {
                idx[at++] = V(0);
                idx[at++] = V(j + 1);
                idx[at++] = V(j + 2);
            }
            break;
        }
    }
#undef V
    for (int k = 0; k < 3; k++) {
        out->bbmin[k] = FLT_MAX;
        out->bbmax[k] = -FLT_MAX;
    }
    for (uint32_t i = 0; i < g->nvtx; i++) {
        const float *p = &g->vtx[i].x;
        for (int k = 0; k < 3; k++) {
            if (p[k] < out->bbmin[k])
                out->bbmin[k] = p[k];
            if (p[k] > out->bbmax[k])
                out->bbmax[k] = p[k];
        }
    }
    RRC_SET(c, out->vtx, rrc_memdup(c, g->vtx, g->nvtx * sizeof *g->vtx, _Alignof(GfxVtx)));
    if (g->skin)
        RRC_SET(c, out->skin, rrc_memdup(c, g->skin, g->nvtx * sizeof *g->skin, _Alignof(GfxSkin)));
    RRC_SET(c, out->idx, idx);
}
