/* gfx_exec.c: runs a tick's lists once and makes them into resolved draws (gfx_tick.h).
 *
 * It keeps the whole drawing state as the game set it, reduces it to a pipeline key and one block of
 * uniforms when something is drawn, turns the game's 480 x 272 into the window's own shape, turns primitives
 * into triangles, uploads each mesh once and keeps the textures, expanded to RGBA, in a cache.
 * gfx_tick.c joins the draws, finds what each was a tick ago and shows them. PIPELINE.md defines what the
 * renderers make of the result.
 */
#include "gfx.h"
#include "gfx_tick.h"
#include "host/host.h"

#include <math.h>
#include <stdlib.h>

enum { SCREEN_W = 480, SCREEN_H = 272 };

typedef struct Light {
    uint8_t type, comp;
    float pos[3], dir[3], exponent, cutoff, att[3];
    GfxColor ambient, diffuse, specular;
} Light;

/* The state, in the game's own terms. */
static struct {
    uint8_t cap[GFX_CAP_COUNT];
    uint8_t alpha_func, alpha_ref, alpha_mask;
    uint8_t stencil_func, stencil_ref, stencil_mask, sfail, zfail, zpass;
    uint8_t color_func, depth_func, depth_write;
    uint8_t blend_op, blend_src, blend_dst;
    uint8_t front_cw, smooth, separate, color_material;
    uint8_t tex_func, tex_alpha, tex_double, clamp_u, clamp_v, min_filter, mag_filter, level_mode;
    uint8_t tex_gen, tex_source, env_u, env_v;
    uint8_t tex_is_target;
    uint8_t anchor;                                     /* GFX_ANCHOR_* */
    int32_t part;                                       /* gfx_object */
    const void *owner;
    int32_t bias;
    GfxColor color_ref, color_mask, protect, srcfix, dstfix, fog_color, tex_env;
    GfxColor scene_ambient, flat, emissive, diffuse, specular;
    int32_t near_z, far_z;
    int32_t scissor[4];                                 /* x0, y0, x1, y1, the last two inclusive */
    float view[4];                                      /* centre, size */
    float fog_near, fog_far, power, level_bias, scale[2], offset[2];
    float m[GFX_MATRIX_COUNT][4][4];
    Light light[4];
    const GfxTexture *tex;
    const GfxPalette *pal;
    const GfxTarget *tex_target;                        /* with tex_is_target: NULL is the screen */
    const GfxTarget *target;
} S;

static float s_bones[RDR_MAX_BONES][16];
static int s_bonesFresh;                                /* changed since a draw used them */

static TickDraw s_d;                                    /* the draw at hand; kept while the state stays */
static int s_dirty = 1, s_args = -1, s_visible;         /* the state changed; what s_d was made for */
static uint32_t s_nv, s_ni;                             /* vertices and indices it has so far */
static GfxVtx *s_v;                                     /* where they go */
static uint32_t *s_idx;
static int s_target;                                    /* S.target's number in the tick */
static float s_viewW = SCREEN_W, s_viewH = SCREEN_H;    /* the window in game pixels (rr_view) */
static float s_viewX, s_viewY;                          /* where the original's 0, 0 is in it */
static float s_safe[4];                                 /* what of its edges is hidden: left, top, right, bottom */
static float s_footX, s_footK = 1.0f;                   /* RrView.foot_x, foot_k */

static int s_open;                                      /* 1 the renderer runs, -1 it cannot */
static int s_live;                                      /* this tick is drawn */
static uint32_t s_frameNo;

/* ---- small mathematics ---- */

static void Unpack(float out[4], GfxColor c)
{
    out[0] = (float)(c & 255) / 255.0f;
    out[1] = (float)(c >> 8 & 255) / 255.0f;
    out[2] = (float)(c >> 16 & 255) / 255.0f;
    out[3] = (float)(c >> 24) / 255.0f;
}

static void UnpackRgb(float out[4], GfxColor c)
{
    float w = out[3];

    Unpack(out, c);
    out[3] = w;
}

static void Normalize(float out[3], const float v[3])
{
    float d = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);

    if (d > 0.0f) {
        out[0] = v[0] / d;
        out[1] = v[1] / d;
        out[2] = v[2] / d;
    } else {
        out[0] = out[1] = out[2] = 0.0f;
    }
}

/* The hardware keeps three columns of every matrix but the projection. */
static void AffineColumn(float m[4][4])
{
    m[0][3] = m[1][3] = m[2][3] = 0.0f;
    m[3][3] = 1.0f;
}

static int IsScreen(const GfxTarget *t) { return !t || t->screen; }
static float TargetW(const GfxTarget *t) { return IsScreen(t) ? s_viewW : t->w; }
static float TargetH(const GfxTarget *t) { return IsScreen(t) ? s_viewH : t->h; }

/* From the game's 480 x 272 to the whole window: x * sx + ox, y * sy + oy. */
typedef struct Place {
    float sx, ox, sy, oy;
} Place;

static Place PlaceOf(int anchor)
{
    Place p = { 1.0f, s_viewX, 1.0f, s_viewY };

    if (anchor & GFX_ANCHOR_FILL) {
        p.sx = s_viewW / SCREEN_W;
        p.sy = s_viewH / SCREEN_H;
        p.ox = p.oy = 0.0f;
    } else if (anchor & GFX_ANCHOR_COVER) {
        p.sx = p.sy = fmaxf(s_viewW / SCREEN_W, s_viewH / SCREEN_H);
        p.ox = (s_viewW - SCREEN_W * p.sx) * 0.5f;
        p.oy = (s_viewH - SCREEN_H * p.sy) * 0.5f;
    } else {
        if (anchor & GFX_ANCHOR_LEFT)
            p.ox = s_safe[0];
        else if (anchor & GFX_ANCHOR_RIGHT)
            p.ox = s_viewW - SCREEN_W - s_safe[2];
        if (anchor & GFX_ANCHOR_TOP)
            p.oy = s_safe[1];
        else if (anchor & GFX_ANCHOR_BOTTOM)
            p.oy = s_viewH - SCREEN_H - s_safe[3];
        if (s_footX > 0.0f && anchor == (GFX_ANCHOR_LEFT | GFX_ANCHOR_BOTTOM)) {    /* beside the pedals */
            p.sx = p.sy = s_footK;
            p.ox = s_footX;
            p.oy = s_viewH - SCREEN_H * s_footK - s_safe[3];
        }
    }
    return p;
}

/* Where 2D goes in the target being drawn to. */
static Place Placing(void)
{
    static const Place own = { 1.0f, 0.0f, 1.0f, 0.0f };

    return IsScreen(S.target) ? PlaceOf(S.anchor) : own;
}

/* The scissor in the target's pixels as x, y, w, h; 0 when nothing is left of it. Whole pixels that
   hold it, since an anchor may put it between two. On the screen an edge at the edge of the
   480 x 272, or past it, is the window's. */
static int ResolveScissor(int sc[4])
{
    int x0 = 0, y0 = 0, x1 = (int)ceilf(TargetW(S.target)), y1 = (int)ceilf(TargetH(S.target));

    if (S.cap[GFX_SCISSOR]) {
        Place p = Placing();
        int screen = IsScreen(S.target);

        if (S.scissor[0] > 0)
            x0 = (int)floorf((float)S.scissor[0] * p.sx + p.ox + 0.001f);
        if (S.scissor[1] > 0)
            y0 = (int)floorf((float)S.scissor[1] * p.sy + p.oy + 0.001f);
        if (!screen || S.scissor[2] + 1 < SCREEN_W) {
            int x = (int)ceilf((float)(S.scissor[2] + 1) * p.sx + p.ox - 0.001f);

            x1 = x < x1 ? x : x1;
        }
        if (!screen || S.scissor[3] + 1 < SCREEN_H) {
            int y = (int)ceilf((float)(S.scissor[3] + 1) * p.sy + p.oy - 0.001f);

            y1 = y < y1 ? y : y1;
        }
        x0 = x0 > 0 ? x0 : 0;
        y0 = y0 > 0 ? y0 : 0;
    }
    sc[0] = x0;
    sc[1] = y0;
    sc[2] = x1 - x0;
    sc[3] = y1 - y0;
    return x0 < x1 && y0 < y1;
}

/* The projection with the game's viewport folded in, so that the API's viewport is the whole target:
   the original draws outside its viewport and only the scissor cuts. The original's whole screen is the
   whole window; its centre may be a few pixels off, as the car's light trails have it. */
static void FoldViewport(float out[4][4])
{
    float w = TargetW(S.target), h = TargetH(S.target);
    float vw = S.view[2], vh = S.view[3], cx = S.view[0], cy = S.view[1], sx, sy, ox, oy;
    int i;

    if (IsScreen(S.target)) {
        if (fabsf(vw) == SCREEN_W && fabsf(vh) == SCREEN_H) {
            vw *= w / SCREEN_W;
            vh *= h / SCREEN_H;
            cx += s_viewX;
            cy += s_viewY;
        } else {
            Place p = Placing();

            vw *= p.sx;
            vh *= p.sy;
            cx = cx * p.sx + p.ox;
            cy = cy * p.sy + p.oy;
        }
    }
    sx = vw / w;
    ox = 2.0f * cx / w - 1.0f;
    sy = vh / h;
    oy = 1.0f - 2.0f * cy / h;

    for (i = 0; i < 4; i++) {
        const float *r = S.m[GFX_PROJ][i];

        out[i][0] = r[0] * sx + r[3] * ox;
        out[i][1] = r[1] * sy + r[3] * oy;
        out[i][2] = r[2];
        out[i][3] = r[3];
    }
}

/* ---- the state a frame starts with (InitGraphics) ---- */

static void ResetState(void)
{
    static const GfxCap on[] = { GFX_ALPHA_TEST, GFX_DEPTH_TEST, GFX_SCISSOR, GFX_BLEND, GFX_CULL, GFX_DITHER,
                                 GFX_CLIP_PLANES };
    const GfxTarget *target = S.target;
    const void *owner = S.owner;
    int32_t part = S.part;
    int i, k;

    memset(&S, 0, sizeof S);
    S.target = target;
    S.owner = owner;                                    /* a name is not a state of the hardware */
    S.part = part;
    for (i = 0; i < RR_COUNT(on); i++)
        S.cap[on[i]] = 1;
    S.alpha_func = GFX_GREATER;
    S.alpha_mask = 255;
    S.stencil_func = GFX_ALWAYS;
    S.stencil_mask = 255;
    S.color_func = GFX_ALWAYS;
    S.depth_func = GFX_GEQUAL;
    S.depth_write = 1;
    S.near_z = 65535;
    S.scissor[2] = SCREEN_W - 1;
    S.scissor[3] = SCREEN_H - 1;
    S.view[0] = SCREEN_W / 2;
    S.view[1] = SCREEN_H / 2;
    S.view[2] = SCREEN_W;
    S.view[3] = SCREEN_H;
    S.blend_src = GFX_F_SRC_ALPHA;
    S.blend_dst = GFX_F_ONE_MINUS_SRC_ALPHA;
    S.front_cw = 1;
    S.smooth = 1;
    S.tex_alpha = 1;
    S.clamp_u = S.clamp_v = 1;
    S.min_filter = GFX_LINEAR_MIP_LINEAR;
    S.mag_filter = GFX_LINEAR;
    S.scale[0] = S.scale[1] = 1.0f;
    S.scene_ambient = 0xff000000u;
    S.flat = S.diffuse = S.specular = 0xffffffffu;
    for (i = 0; i < GFX_MATRIX_COUNT; i++)
        for (k = 0; k < 4; k++)
            S.m[i][k][k] = 1.0f;
    for (i = 0; i < 4; i++) {
        S.light[i].pos[2] = 1.0f;
        S.light[i].att[0] = 1.0f;
        S.light[i].cutoff = -1.0f;
    }
}

/* ---- textures ---- */

typedef struct TexEntry {
    const GfxTexture *t;                                /* NULL: a free entry */
    const GfxPalette *pal;
    const void *pixels;
    uint64_t pal_sum;
    uint32_t id, version, frame;                        /* frame: last used */
    uint16_t w, h;
    uint8_t levels, format;
    RdrTex tex;
    int32_t next;                                       /* the next of its hash chain, or free entry */
} TexEntry;

enum { TEX_BUCKETS = 1024, TEX_KEEP_FRAMES = 1800 };
static TexEntry *s_tex;
static int32_t s_ntex, s_texCap, s_texFree = -1;
static int32_t s_bucket[TEX_BUCKETS];                   /* entry + 1; 0: empty */
static uint32_t *s_texels[GFX_MAX_LEVELS];
static size_t s_texelCap[GFX_MAX_LEVELS];

static uint32_t TexBucket(const GfxTexture *t, const GfxPalette *p)
{
    uint64_t k = (uint64_t)(uintptr_t)t * 0x9e3779b97f4a7c15u ^ (uint64_t)(uintptr_t)p * 0xc2b2ae3d27d4eb4fu;

    return (uint32_t)(k >> 40) & (TEX_BUCKETS - 1);
}

/* A palette's colours summed up, so that one built anew in the same memory is noticed. */
static uint64_t PaletteSum(const GfxPalette *p)
{
    uint64_t h = 0xcbf29ce484222325u ^ p->version, two;
    int i;

    for (i = 0; i < 256; i += 2) {
        memcpy(&two, &p->color[i], 8);
        h = (h ^ two) * 0x100000001b3u;
        h ^= h >> 29;
    }
    return h;
}

static int LevelSize(int size, int level)
{
    return size >> level > 1 ? size >> level : 1;
}

/* The texture's levels as RGBA: its own pixels, or looked up in the palette. */
static void ExpandLevels(const GfxTexture *t, const GfxPalette *pal, int levels, const uint32_t *out[])
{
    int l;

    for (l = 0; l < levels; l++) {
        if (t->format == GFX_TEX_RGBA8) {
            out[l] = t->pixels[l];
        } else {
            size_t n = (size_t)LevelSize(t->w << t->scale, l) * (size_t)LevelSize(t->h << t->scale, l), i;
            const uint8_t *src = t->pixels[l];

            if (n > s_texelCap[l]) {
                s_texels[l] = gfx_grow(s_texels[l], n * sizeof(uint32_t));
                s_texelCap[l] = n;
            }
            for (i = 0; i < n; i++)
                s_texels[l][i] = pal->color[src[i]];
            out[l] = s_texels[l];
        }
    }
}

static int TexLevels(const GfxTexture *t)
{
    int n = 0;

    while (n < t->levels && n < GFX_MAX_LEVELS && t->pixels[n])
        n++;
    return n;
}

/* The renderer's texture for t through palette pal, made or brought up to date. 0: it has no pixels. */
static RdrTex FindTexture(const GfxTexture *t, const GfxPalette *pal)
{
    const uint32_t *level[GFX_MAX_LEVELS];
    uint32_t b;
    int32_t i;
    TexEntry *e;
    int levels = TexLevels(t), l;
    uint64_t sum;

    if (t->format == GFX_TEX_RGBA8)
        pal = NULL;
    else if (!pal)
        return 0;
    if (!levels || !t->w || !t->h)
        return 0;
    b = TexBucket(t, pal);
    for (i = s_bucket[b] - 1; i >= 0; i = s_tex[i].next)
        if (s_tex[i].t == t && s_tex[i].pal == pal)
            break;
    if (i < 0) {
        if (s_texFree >= 0) {
            i = s_texFree;
            s_texFree = s_tex[i].next;
        } else {
            if (s_ntex == s_texCap) {
                s_texCap = s_texCap ? s_texCap * 2 : 256;
                s_tex = gfx_grow(s_tex, (size_t)s_texCap * sizeof *s_tex);
            }
            i = s_ntex++;
        }
        e = &s_tex[i];
        memset(e, 0, sizeof *e);
        e->t = t;
        e->pal = pal;
        e->next = s_bucket[b] - 1;
        s_bucket[b] = i + 1;
    }
    e = &s_tex[i];
    if (e->tex && e->frame == s_frameNo)                /* nothing changes within a frame */
        return e->tex;
    e->frame = s_frameNo;
    sum = pal ? PaletteSum(pal) : 0;
    if (e->tex && e->pixels == t->pixels[0] && e->id == t->id && e->version == t->version && e->pal_sum == sum &&
        e->w == t->w << t->scale && e->h == t->h << t->scale && e->levels == levels && e->format == t->format)
        return e->tex;
    ExpandLevels(t, pal, levels, level);
    if (e->tex && e->w == t->w << t->scale && e->h == t->h << t->scale && e->levels == levels) {
        for (l = 0; l < levels; l++)
            rdr_tex_update(e->tex, l, level[l]);
    } else {
        if (e->tex)
            rdr_tex_free(e->tex);
        e->tex = rdr_tex_new(t->w << t->scale, t->h << t->scale, levels, level);
    }
    e->pixels = t->pixels[0];
    e->pal_sum = sum;
    e->id = t->id;
    e->version = t->version;
    e->w = (uint16_t)(t->w << t->scale);
    e->h = (uint16_t)(t->h << t->scale);
    e->levels = (uint8_t)levels;
    e->format = t->format;
    return e->tex;
}

/* Lets go of textures that have not been drawn for half a minute. */
static void DropOldTextures(void)
{
    int b;

    for (b = 0; b < TEX_BUCKETS; b++) {
        int32_t i = s_bucket[b] - 1, prev = -1, next;

        for (; i >= 0; i = next) {
            next = s_tex[i].next;
            if (s_frameNo - s_tex[i].frame < TEX_KEEP_FRAMES) {
                prev = i;
                continue;
            }
            if (s_tex[i].tex)
                rdr_tex_free(s_tex[i].tex);
            if (prev >= 0)
                s_tex[prev].next = next;
            else
                s_bucket[b] = next + 1;
            s_tex[i].t = NULL;
            s_tex[i].tex = 0;
            s_tex[i].next = s_texFree;
            s_texFree = i;
        }
    }
}

/* ---- from the state to a draw ---- */

static int Factor(int f, int is_src, GfxColor fix)
{
    switch (f) {
    case GFX_F_OTHER_COLOR:           return is_src ? RDR_BF_DST_COLOR : RDR_BF_SRC_COLOR;
    case GFX_F_ONE_MINUS_OTHER_COLOR: return is_src ? RDR_BF_INV_DST_COLOR : RDR_BF_INV_SRC_COLOR;
    case GFX_F_SRC_ALPHA:             return RDR_BF_SRC_ALPHA;
    case GFX_F_ONE_MINUS_SRC_ALPHA:   return RDR_BF_INV_SRC_ALPHA;
    /* the colour buffer's alpha is always 1, and so is its double */
    case GFX_F_DST_ALPHA: case GFX_F_2DST_ALPHA: return RDR_BF_DST_ALPHA;
    case GFX_F_ONE_MINUS_DST_ALPHA: case GFX_F_ONE_MINUS_2DST_ALPHA: return RDR_BF_INV_DST_ALPHA;
    case GFX_F_2SRC_ALPHA:            return RDR_BF_SRC1_ALPHA;
    case GFX_F_ONE_MINUS_2SRC_ALPHA:  return RDR_BF_INV_SRC1_ALPHA;
    default:
        fix &= 0xffffff;
        return fix == 0 ? RDR_BF_ZERO : fix == 0xffffff ? RDR_BF_ONE : RDR_BF_CONST;
    }
}

static void ResolveBlend(RdrDraw *d, RdrUniforms *u)
{
    RdrKey *k = &d->key;
    int src, dst;

    u->misc[1] = u->misc[2] = u->misc[3] = 1.0f;
    if (!S.cap[GFX_BLEND])
        return;
    if (S.blend_op == GFX_OP_MIN || S.blend_op == GFX_OP_MAX) {
        k->blend = 1;
        k->blend_op = S.blend_op;
        k->blend_src = k->blend_dst = RDR_BF_ONE;
        return;
    }
    src = Factor(S.blend_src, 1, S.srcfix);
    dst = Factor(S.blend_dst, 0, S.dstfix);
    if (dst == RDR_BF_CONST)
        UnpackRgb(d->blend_const, S.dstfix);
    if (src == RDR_BF_CONST) {
        if (dst == RDR_BF_SRC_COLOR || dst == RDR_BF_INV_SRC_COLOR) {
            UnpackRgb(d->blend_const, S.srcfix);        /* the shader's colour must stay as it is */
        } else {
            float c[4];

            Unpack(c, S.srcfix);                        /* two constants: the shader takes this one */
            memcpy(&u->misc[1], c, 3 * sizeof(float));
            src = RDR_BF_ONE;
        }
    }
    if (S.blend_op == GFX_OP_ADD && src == RDR_BF_ONE && dst == RDR_BF_ZERO)
        return;
    k->blend = 1;
    /* The game never takes the absolute difference, which no API blends with; it is drawn as SUB. */
    k->blend_op = S.blend_op == GFX_OP_ABSDIFF ? GFX_OP_SUB : S.blend_op;
    k->blend_src = (uint8_t)src;
    k->blend_dst = (uint8_t)dst;
}

/* The texture in use: its handle or the target it is, its size and sampler. 0: none. */
static int ResolveTexture(RdrDraw *d, RdrUniforms *u, int *target)
{
    float w, h;
    int levels = 1;

    if (S.tex_is_target) {
        *target = tick_target(S.tex_target);
        w = TargetW(S.tex_target);
        h = TargetH(S.tex_target);
    } else {
        if (!S.tex)
            return 0;
        d->tex = FindTexture(S.tex, S.pal);
        w = S.tex->w;
        h = S.tex->h;
        levels = TexLevels(S.tex);
    }
    if (!d->tex && *target < 0)
        return 0;
    d->samp.clamp_u = S.clamp_u;
    d->samp.clamp_v = S.clamp_v;
    d->samp.min_linear = S.min_filter & 1;
    d->samp.mag_linear = S.mag_filter & 1;
    d->samp.mip = S.min_filter < 4 || levels < 2 ? 0 : S.min_filter < 6 ? 1 : 2;
    if (!S.tex_is_target && S.tex->scale) {     /* smooth at every size, whatever the game asks for */
        d->samp.min_linear = d->samp.mag_linear = 1;
        d->samp.mip = 2;
    }
    u->tex_size[0] = w;
    u->tex_size[1] = h;
    u->tex_size[2] = 1.0f / w;
    u->tex_size[3] = 1.0f / h;
    return 1;
}

static void ResolveLights(RdrUniforms *u, int lighting)
{
    int i;

    for (i = 0; i < 4; i++) {
        const Light *l = &S.light[i];
        RdrLight *o = &u->light[i];

        if (lighting && !S.cap[GFX_LIGHT0 + i])
            continue;
        if (l->type == GFX_LIGHT_DIRECTIONAL)
            Normalize(o->pos, l->pos);
        else
            memcpy(o->pos, l->pos, sizeof l->pos);
        o->pos[3] = l->type;
        if (!lighting)
            continue;
        Normalize(o->dir, l->dir);
        o->dir[3] = l->exponent;
        memcpy(o->att, l->att, sizeof l->att);
        o->att[3] = l->cutoff;
        Unpack(o->ambient, l->ambient);
        o->ambient[3] = l->comp;
        Unpack(o->diffuse, l->diffuse);
        o->diffuse[3] = 1.0f;
        Unpack(o->specular, l->specular);
        o->specular[3] = 0.0f;
    }
}

/* The lights that only give texture coordinates are needed whether they shine or not. */
static void ResolveEnvLight(RdrUniforms *u, int i)
{
    if (S.light[i].type == GFX_LIGHT_DIRECTIONAL)
        Normalize(u->light[i].pos, S.light[i].pos);
    else
        memcpy(u->light[i].pos, S.light[i].pos, sizeof S.light[i].pos);
    u->light[i].pos[3] = S.light[i].type;
}

/* Fills o from the state for vertices of the given kind. 0: nothing of it could be seen. */
static int Resolve(TickDraw *o, int is2d, int vflags, int skinned, int cull)
{
    RdrDraw *d = &o->it.d;
    RdrUniforms *u = &o->u;
    RdrKey *k = &d->key;
    float tw = TargetW(S.target), th = TargetH(S.target), bias = (float)S.bias / 65535.0f;
    int mid, has_depth = S.target ? S.target->depth : 1, used = 0;

    memset(o, 0, sizeof *o);
    o->view = -1;
    o->it.target = s_target;
    o->it.tex_target = -1;
    if (!ResolveScissor(d->scissor))
        return 0;
    d->viewport[2] = tw;
    d->viewport[3] = th;

    k->prim = 2;
    k->is2d = (uint8_t)is2d;
    k->skinned = (uint8_t)skinned;
    k->target_fixed = S.target ? S.target->fixed : 0;

    /* what is written */
    k->write_rgb = (uint8_t)(((S.protect & 0xff) != 0xff) | ((S.protect >> 8 & 0xff) != 0xff) << 1 |
                             ((S.protect >> 16 & 0xff) != 0xff) << 2);
    if (S.cap[GFX_DEPTH_TEST] && has_depth) {           /* without the test depth is not written either */
        k->depth_test = 1;
        k->depth_func = S.depth_func;
        k->depth_write = S.depth_write;
    }
    if (S.cap[GFX_STENCIL_TEST] && has_depth) {
        k->stencil_test = 1;
        k->stencil_func = S.stencil_func;
        k->stencil_mask = S.stencil_mask;
        k->sfail = S.sfail;
        k->zfail = S.zfail;
        k->zpass = S.zpass;
        if (S.sfail | S.zfail | S.zpass)
            k->write_stencil = (uint8_t)~(S.protect >> 24);
        d->stencil_ref = S.stencil_ref;
    }
    if (!(k->write_rgb | k->depth_write | k->write_stencil))
        return 0;
    ResolveBlend(d, u);

    /* pixel tests */
    if (S.cap[GFX_ALPHA_TEST] && S.alpha_func != GFX_ALWAYS) {
        k->alpha_test = 1;
        k->alpha_func = S.alpha_func;
        u->alpha_ref[0] = S.alpha_ref;
        u->alpha_ref[1] = S.alpha_mask;
    }
    if (S.cap[GFX_COLOR_TEST] && S.color_func != GFX_ALWAYS) {
        int i;

        k->color_test = 1;
        k->color_func = S.color_func;
        for (i = 0; i < 3; i++) {
            u->color_ref[i] = (int32_t)(S.color_ref >> i * 8 & 255);
            u->color_mask[i] = (int32_t)(S.color_mask >> i * 8 & 255);
        }
    }

    /* texture */
    if (S.cap[GFX_TEXTURE] && ResolveTexture(d, u, &o->it.tex_target)) {
        k->textured = 1;
        k->tex_func = S.tex_func;
        k->tex_alpha = S.tex_alpha;
        k->tex_double = S.tex_double;
        if (S.tex_is_target || !S.tex->scale) {
            u->alpha_ref[2] = S.level_mode;
            u->misc[0] = S.level_bias;
        }
        if (S.tex_func == GFX_TF_BLEND)
            UnpackRgb(u->tex_env, S.tex_env);
        if (is2d) {
            used |= GFX_V_UV;
        } else if (S.tex_gen == GFX_TG_MATRIX) {
            k->tex_gen = GFX_TG_MATRIX;
            k->tex_source = S.tex_source;
            memcpy(u->tex, S.m[GFX_TEXMTX], sizeof u->tex);
            used |= S.tex_source == GFX_TS_UV ? GFX_V_UV : S.tex_source == GFX_TS_POSITION ? 0 : GFX_V_NORMAL;
        } else if (S.tex_gen == GFX_TG_ENV) {
            k->tex_gen = GFX_TG_ENV;
            k->env_u = S.env_u;
            k->env_v = S.env_v;
            ResolveEnvLight(u, S.env_u);
            ResolveEnvLight(u, S.env_v);
            used |= GFX_V_NORMAL;
        } else {
            if (vflags & GFX_V_UV) {
                memcpy(&u->uv_xform[0], S.scale, sizeof S.scale);
                used |= GFX_V_UV;
            }
            memcpy(&u->uv_xform[2], S.offset, sizeof S.offset);
        }
    }

    /* colour */
    if (S.cap[GFX_LIGHTING] && !is2d) {
        k->lighting = 1;
        k->separate_specular = S.separate;
        k->color_material = vflags & GFX_V_COLOR ? S.color_material : 0;
        ResolveLights(u, 1);
        Unpack(u->scene_ambient, S.scene_ambient);
        UnpackRgb(u->mat_emissive, S.emissive);
        Unpack(u->mat_ambient, S.flat);
        UnpackRgb(u->mat_diffuse, S.diffuse);
        UnpackRgb(u->mat_specular, S.specular);
        u->mat_specular[3] = S.power;
        used |= GFX_V_NORMAL | (k->color_material ? GFX_V_COLOR : 0);
        k->smooth = S.smooth;
    } else if (vflags & GFX_V_COLOR) {
        used |= GFX_V_COLOR;
        k->smooth = S.smooth;
    } else {
        Unpack(u->mat_ambient, S.flat);
        k->smooth = 1;                                  /* one colour: nothing to interpolate */
    }
    k->vflags = (uint8_t)(vflags & used);

    /* position, depth, fog */
    if (is2d) {
        Place p = Placing();

        u->viewport[0] = 2.0f * p.sx / tw;
        u->viewport[1] = -2.0f * p.sy / th;
        u->viewport[2] = 2.0f * p.ox / tw - 1.0f;
        u->viewport[3] = 1.0f - 2.0f * p.oy / th;
        u->depth[2] = 1.0f / 65535.0f;
        u->depth[3] = bias;
    } else {
        memcpy(u->world, S.m[GFX_WORLD], sizeof u->world);
        memcpy(u->view, S.m[GFX_VIEW], sizeof u->view);
        FoldViewport(u->proj);
        mid = (S.near_z + S.far_z) / 2;                 /* in whole steps, as GuDepthRange sets it */
        u->depth[0] = (float)(mid - S.near_z) / 65535.0f;
        u->depth[1] = (float)mid / 65535.0f + bias;
        o->view = tick_view(s_target, &S.view[2], (const float (*)[4])u->view, (const float (*)[4])u->proj);
        if (S.cap[GFX_FOG]) {
            float range = S.fog_far - S.fog_near;

            k->fog = 1;
            u->fog[0] = S.fog_far;
            u->fog[1] = range != 0.0f ? 1.0f / range : 0.0f;
            UnpackRgb(u->fog_color, S.fog_color);
        }
    }
    if (cull && S.cap[GFX_CULL])
        k->cull = S.front_cw ? 2 : 1;
    return 1;
}

/* Makes s_d right for vertices of this kind. 0: there is nothing to draw. */
static int Prepare(int is2d, int vflags, int skinned, int cull)
{
    int args = is2d | skinned << 1 | cull << 2 | vflags << 3;

    s_nv = s_ni = 0;
    if (!s_dirty && args == s_args)
        return s_visible;
    s_dirty = 0;
    s_args = args;
    s_visible = Resolve(&s_d, is2d, vflags, skinned, cull);
    s_d.fresh = 1;
    s_d.owner = S.owner;
    s_d.part = S.part;
    return s_visible;
}

/* What Prepare made ready is drawn with the vertices put into s_v and s_idx since. */
static void Emit(TickKind kind, GfxPrim prim, int vflags, int quads)
{
    if (kind == TICK_DRAW ? !s_ni : !s_nv)
        return;
    s_d.it.kind = (uint8_t)kind;
    s_d.it.prim = (uint8_t)prim;
    s_d.like = (uintptr_t)(kind | (int)prim << 4 | vflags << 8 | s_d.it.d.key.is2d << 12) << 1 | 1;
    s_d.quads = quads;
    s_d.bones = NULL;
    tick_add(&s_d, s_nv, s_ni);
}

/* ---- primitives to triangles ---- */

/* Room for the nv vertices and ni indices of a draw. */
static void Reserve(uint32_t nv, uint32_t ni)
{
    s_v = tick_vertices(nv);
    s_idx = tick_indices(ni);
}

static uint32_t TriangleIndices(GfxPrim prim, uint32_t n)
{
    return prim == GFX_TRIANGLES ? n / 3 * 3 : n > 2 ? (n - 2) * 3 : 0;
}

/* Writes the triangle list of a list, strip or fan of n vertices, each number plus base. The vertex
   that decides a flat triangle's colour, its last, comes first. A number past the vertices (0xffff)
   ends a strip or fan and starts the next. */
static uint32_t TrianglesOf(uint32_t *out, GfxPrim prim, const uint16_t *idx, uint32_t n, uint32_t nv, uint32_t base)
{
    uint32_t *o = out, i, a, b, c, start = 0;

#define AT(i) (idx ? idx[i] : (i))
    if (prim == GFX_TRIANGLES) {
        for (i = 0; i + 2 < n; i += 3) {
            a = AT(i);
            b = AT(i + 1);
            c = AT(i + 2);
            if (a >= nv || b >= nv || c >= nv)
                continue;
            *o++ = base + c;
            *o++ = base + a;
            *o++ = base + b;
        }
        return (uint32_t)(o - out);
    }
    for (i = 0; i < n; i++) {
        c = AT(i);
        if (c >= nv) {
            start = i + 1;
            continue;
        }
        if (i < start + 2)
            continue;
        b = AT(i - 1);
        a = prim == GFX_TRIANGLE_FAN ? AT(start) : AT(i - 2);
        if (a == b || b == c || a == c)
            continue;                                   /* the joints between strips */
        if (prim == GFX_TRIANGLE_STRIP && ((i - start) & 1)) {
            uint32_t t = a;

            a = b;
            b = t;
        }
        *o++ = base + c;
        *o++ = base + a;
        *o++ = base + b;
    }
#undef AT
    return (uint32_t)(o - out);
}

/* Four vertices already in place at s_v[s_nv]: two triangles, 0 1 2 and 2 1 3. */
static void AddQuad(void)
{
    static const uint8_t order[6] = { 0, 1, 2, 2, 1, 3 };
    int i;

    for (i = 0; i < 6; i++)
        s_idx[s_ni++] = s_nv + order[i];
    s_nv += 4;
}

/* A 2D vertex's normal carries the texels its rectangle may read (PIPELINE.md): the whole texels its
   corners span, so that a picture drawn larger does not blend with its neighbours on the sheet. */
static void SetLimits(GfxVtx *v, int n)
{
    float u0 = v[0].u, u1 = u0, v0 = v[0].v, v1 = v0, du, dv;
    int i;

    for (i = 1; i < n; i++) {
        u0 = fminf(u0, v[i].u);
        u1 = fmaxf(u1, v[i].u);
        v0 = fminf(v0, v[i].v);
        v1 = fmaxf(v1, v[i].v);
    }
    u0 = floorf(u0 + 1.0f / 64.0f) + 0.5f;
    v0 = floorf(v0 + 1.0f / 64.0f) + 0.5f;
    du = ceilf(u1 - 1.0f / 64.0f) - 0.5f - u0;
    dv = ceilf(v1 - 1.0f / 64.0f) - 0.5f - v0;
    du = du > 0.0f ? du : 0.0f;
    dv = dv > 0.0f ? dv : 0.0f;
    if (!(du < 1023.0f && dv < 1023.0f))
        return;
    for (i = 0; i < n; i++) {
        v[i].nx = u0;
        v[i].ny = v0;
        v[i].nz = du * 4.0f * 4096.0f + dv * 4.0f;
    }
}

static void NoLimits(GfxVtx *v, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        v[i].nx = v[i].ny = 0.0f;
        v[i].nz = -1.0f;
    }
}

/* A picture sheet is limited to the rectangle's texels; the screen or a target is one picture. */
static int WantsLimits(void)
{
    return s_d.it.d.key.textured && !S.tex_is_target;
}

/* The screen's picture, counted in the original's texels as the vertices have them, to where that is
   in the window's: it is anchored as what is drawn from it is, and a target of the game's own gets
   the whole window in its 480 x 272. */
static void PlaceTexels(GfxVtx *v, uint32_t n)
{
    Place p;
    uint32_t i;

    if (!s_d.it.d.key.textured || !S.tex_is_target || !IsScreen(S.tex_target))
        return;
    p = PlaceOf(IsScreen(S.target) ? S.anchor : GFX_ANCHOR_FILL);
    for (i = 0; i < n; i++) {
        v[i].u = v[i].u * p.sx + p.ox;
        v[i].v = v[i].v * p.sy + p.oy;
    }
}

typedef struct Source {
    const GfxVtx *v;
    const uint16_t *idx;
    uint32_t n, nv;
} Source;

static const GfxVtx *At(const Source *s, uint32_t i)
{
    uint32_t k = s->idx ? s->idx[i] : i;

    return k < s->nv ? &s->v[k] : NULL;
}

static void DrawTriangles(GfxPrim prim, int vflags, const Source *s, int is2d)
{
    GfxVtx *v;
    uint32_t i;
    int quad = is2d && s->nv == 4 && s->n == 4;

    if (!Prepare(is2d, vflags, 0, 1))
        return;
    Reserve(s->nv, TriangleIndices(prim, s->n));
    v = s_v + s_nv;
    memcpy(v, s->v, s->nv * sizeof *v);
    if (is2d) {
        NoLimits(v, (int)s->nv);
        if (!(vflags & GFX_V_UV))
            for (i = 0; i < s->nv; i++)
                v[i].u = v[i].v = 0.0f;
        else if (quad && WantsLimits())
            SetLimits(v, 4);
        PlaceTexels(v, s->nv);
    }
    s_ni += TrianglesOf(s_idx + s_ni, prim, s->idx, s->n, s->nv, s_nv);
    s_nv += s->nv;
    Emit(TICK_DRAW, prim, vflags, quad);
}

/* The two corners a and b of a rectangle as four vertices: a, right of a, below a, b. Its depth and
   colour are b's. When it runs down to the left or up to the right the hardware turns the picture. */
static void SpriteCorners(GfxVtx q[4], const GfxVtx *a, const GfxVtx *b, int turned)
{
    q[0] = q[1] = q[2] = q[3] = *b;
    q[0].x = q[2].x = a->x;
    q[0].y = q[1].y = a->y;
    q[0].u = a->u;
    q[0].v = a->v;
    q[turned ? 2 : 1].v = a->v;
    q[turned ? 1 : 2].u = a->u;
}

static int Turned(float x0, float y0, float x1, float y1)
{
    return (x0 < x1 && y0 > y1) || (x0 > x1 && y0 < y1);
}

static void DrawSprites2D(int vflags, const Source *s)
{
    uint32_t i;

    if (!Prepare(1, vflags, 0, 0))
        return;
    Reserve(s->n / 2 * 4, s->n / 2 * 6);
    for (i = 0; i + 1 < s->n; i += 2) {
        const GfxVtx *a = At(s, i), *b = At(s, i + 1);
        GfxVtx *q = s_v + s_nv;

        if (!a || !b)
            continue;
        SpriteCorners(q, a, b, Turned(a->x, a->y, b->x, b->y));
        NoLimits(q, 4);
        if (!(vflags & GFX_V_UV))
            q[0].u = q[0].v = q[1].u = q[1].v = q[2].u = q[2].v = q[3].u = q[3].v = 0.0f;
        else if (WantsLimits())
            SetLimits(q, 4);
        PlaceTexels(q, 4);
        AddQuad();
    }
    Emit(TICK_DRAW, GFX_SPRITES, vflags, 1);
}

/* A line on the screen from a to b covers one pixel across its longer direction. */
static void AddLine2D(const GfxVtx *a, const GfxVtx *b, int vflags)
{
    GfxVtx *q = s_v + s_nv;
    int flat_run = fabsf(b->x - a->x) >= fabsf(b->y - a->y);

    q[0] = q[1] = *a;
    q[2] = q[3] = *b;
    if (flat_run) {
        q[1].y += 1.0f;
        q[3].y += 1.0f;
    } else {
        q[1].x += 1.0f;
        q[3].x += 1.0f;
    }
    if (!S.smooth)
        q[0].color = q[1].color = b->color;
    if (!(vflags & GFX_V_UV))
        q[0].u = q[0].v = q[1].u = q[1].v = q[2].u = q[2].v = q[3].u = q[3].v = 0.0f;
    NoLimits(q, 4);
    PlaceTexels(q, 4);
    AddQuad();
}

static void DrawLines2D(int vflags, const Source *s, int strip)
{
    uint32_t i, step = strip ? 1 : 2;

    if (s->n < 2 || !Prepare(1, vflags, 0, 0))
        return;
    Reserve(s->n * 4, s->n * 6);
    for (i = 0; i + 1 < s->n; i += step) {
        const GfxVtx *a = At(s, i), *b = At(s, i + 1);

        if (a && b)
            AddLine2D(a, b, vflags);
    }
    Emit(TICK_DRAW, GFX_LINES, vflags, 1);
}

static void DrawPoints2D(int vflags, const Source *s)
{
    uint32_t i;
    int k;

    if (!Prepare(1, vflags, 0, 0))
        return;
    Reserve(s->n * 4, s->n * 6);
    for (i = 0; i < s->n; i++) {
        const GfxVtx *a = At(s, i);
        GfxVtx *q = s_v + s_nv;

        if (!a)
            continue;
        for (k = 0; k < 4; k++) {
            q[k] = *a;
            q[k].x += (float)(k & 1);
            q[k].y += (float)(k >> 1);
            if (!(vflags & GFX_V_UV))
                q[k].u = q[k].v = 0.0f;
        }
        NoLimits(q, 4);
        PlaceTexels(q, 4);
        AddQuad();
    }
    Emit(TICK_DRAW, GFX_POINTS, vflags, 1);
}

/* Lines, points and rectangles in space have a size on the screen, not in the model: they stay points and
   pairs of points until the matrices of the moment are known (gfx_tick.c). */
static void DrawPlaced(GfxPrim prim, int vflags, const Source *s)
{
    uint32_t i, k, each = prim == GFX_POINTS ? 1 : 2, step = prim == GFX_LINE_STRIP ? 1 : each;

    if (s->n < each || !Prepare(0, vflags, 0, 0))
        return;
    Reserve(s->n * each, 0);
    for (i = 0; i + each <= s->n; i += step) {
        const GfxVtx *a = At(s, i), *b = At(s, i + each - 1);

        if (!a || !b)
            continue;
        k = s_nv;
        s_v[s_nv++] = *a;
        if (each == 2)
            s_v[s_nv++] = *b;
        if (!S.smooth && prim != GFX_SPRITES)
            s_v[k].color = b->color;
    }
    Emit(TICK_PLACED, prim == GFX_LINE_STRIP ? GFX_LINES : prim, vflags, 0);
}

static void DrawPrims(GfxPrim prim, int vflags, const Source *s, int is2d)
{
    switch (prim) {
    case GFX_POINTS:
        if (is2d)
            DrawPoints2D(vflags, s);
        else
            DrawPlaced(prim, vflags, s);
        break;
    case GFX_LINES:
    case GFX_LINE_STRIP:
        if (is2d)
            DrawLines2D(vflags, s, prim == GFX_LINE_STRIP);
        else
            DrawPlaced(prim, vflags, s);
        break;
    case GFX_SPRITES:
        if (is2d)
            DrawSprites2D(vflags, s);
        else
            DrawPlaced(prim, vflags, s);
        break;
    default:
        DrawTriangles(prim, vflags, s, is2d);
        break;
    }
}

/* ---- meshes ---- */

static void DrawMesh(const GfxMesh *m)
{
    int skinned = m->skin != NULL;

    if (m->prim != GFX_TRIANGLES && m->prim != GFX_TRIANGLE_STRIP && m->prim != GFX_TRIANGLE_FAN) {
        Source s = { m->vtx, m->idx, m->idx ? m->nidx : m->nvtx, m->nvtx };

        DrawPrims((GfxPrim)m->prim, m->vflags, &s, 0);
        return;
    }
    if (!m->gpu) {
        uint32_t n = m->idx ? m->nidx : m->nvtx, *idx = gfx_grow(NULL, (size_t)(n + 1) * 3 * sizeof *idx);
        uint32_t ni = TrianglesOf(idx, (GfxPrim)m->prim, m->idx, n, m->nvtx, 0);

        if (ni)
            ((GfxMesh *)m)->gpu = rdr_mesh_new(m->vtx, m->skin, m->nvtx, idx, ni);
        free(idx);
        if (!m->gpu)
            return;
    }
    if (!Prepare(0, m->vflags, skinned, 1))
        return;
    s_d.it.kind = TICK_MESH;
    s_d.it.prim = GFX_TRIANGLES;
    s_d.it.d.vbuf = m->gpu;
    s_d.it.d.nv = m->nvtx;
    s_d.like = (uintptr_t)m;
    s_d.quads = 0;
    s_d.bones = skinned ? (const float (*)[16])s_bones : NULL;
    s_d.bones_fresh = s_bonesFresh;
    tick_add(&s_d, 0, 0);
    if (skinned)
        s_bonesFresh = 0;
    s_d.it.d.vbuf = 0;
    s_d.it.d.nv = 0;
}

/* ---- running a list ---- */

static void SetTarget(const GfxTarget *t)
{
    S.target = t;
    if (s_live)
        s_target = tick_target(t);
}

static void Clear(const GfxCmd *c)
{
    int sc[4], flags = c->u.clear.flags;
    float rgb[4];

    if (!s_live || !ResolveScissor(sc))
        return;
    if (S.target && !S.target->depth)
        flags &= GFX_CLEAR_COLOR;
    if (!flags)
        return;
    Unpack(rgb, c->u.clear.color);
    tick_clear(s_target, sc, flags, rgb, c->u.clear.stencil & 255, (float)c->u.clear.depth / 65535.0f);
}

static void RunList(const GfxList *l, int depth);

static void RunDraw(const GfxCmd *c)
{
    Source s = { c->u.draw.v, c->u.draw.idx, (uint32_t)c->u.draw.n, (uint32_t)c->u.draw.nv };

    DrawPrims((GfxPrim)c->u.draw.prim, c->u.draw.vflags, &s, c->u.draw.is2d);
}

static void RunBones(const GfxList *l, const GfxCmd *c)
{
    int i, first = c->u.bones.first, n = c->u.bones.n;

    s_bonesFresh = 1;
    for (i = 0; i < n; i++) {
        float m[4][4];

        if (first + i < 0 || first + i >= RDR_MAX_BONES)
            continue;
        memcpy(m, l->data + c->u.bones.at + (uint32_t)i * 16, sizeof m);
        AffineColumn(m);
        memcpy(s_bones[first + i], m, sizeof m);
    }
}

static void RunCommand(const GfxList *l, const GfxCmd *c, int depth)
{
    switch ((GfxOp)c->op) {
    case OP_CALL:
        RunList(c->u.call, depth + 1);
        return;
    case OP_DRAW:
        if (s_live)
            RunDraw(c);
        return;
    case OP_MESH:
        if (s_live)
            DrawMesh(c->u.mesh);
        return;
    case OP_CLEAR:
        Clear(c);
        return;
    case OP_VISIBILITY:
        if (s_live && c->u.vis.result && c->u.vis.size > 0) {
            Place p = Placing();

            tick_visibility(s_target, c->u.vis.x * p.sx + p.ox, c->u.vis.y * p.sy + p.oy, (float)c->u.vis.size,
                            (float)c->u.vis.z / 65535.0f, c->u.vis.result);
        }
        return;
    case OP_BONES:
        RunBones(l, c);
        return;
    case OP_TARGET:
        SetTarget(c->u.target);
        break;
    case OP_RESET:
        ResetState();
        break;
    case OP_CAP:
        if (S.cap[c->u.cap.cap] == c->u.cap.on)
            return;
        S.cap[c->u.cap.cap] = c->u.cap.on;
        break;
    case OP_ALPHA_FUNC:
        S.alpha_func = c->u.test.func;
        S.alpha_ref = c->u.test.ref;
        S.alpha_mask = c->u.test.mask;
        break;
    case OP_STENCIL_FUNC:
        S.stencil_func = c->u.test.func;
        S.stencil_ref = c->u.test.ref;
        S.stencil_mask = c->u.test.mask;
        break;
    case OP_COLOR_FUNC:
        S.color_func = (uint8_t)c->u.color_test.func;
        S.color_ref = c->u.color_test.ref;
        S.color_mask = c->u.color_test.mask;
        break;
    case OP_DEPTH_FUNC:
        S.depth_func = (uint8_t)c->u.value;
        break;
    case OP_DEPTH_WRITE:
        S.depth_write = (uint8_t)c->u.value;
        break;
    case OP_DEPTH_RANGE:
        S.near_z = c->u.range.near_z;
        S.far_z = c->u.range.far_z;
        break;
    case OP_DEPTH_BIAS:
        S.bias = c->u.value;
        break;
    case OP_STENCIL_OP:
        S.sfail = c->u.stencil.sfail;
        S.zfail = c->u.stencil.zfail;
        S.zpass = c->u.stencil.zpass;
        break;
    case OP_WRITE_MASK:
        S.protect = c->u.color;
        break;
    case OP_BLEND:
        S.blend_op = c->u.blend.op;
        S.blend_src = c->u.blend.src;
        S.blend_dst = c->u.blend.dst;
        S.srcfix = c->u.blend.srcfix;
        S.dstfix = c->u.blend.dstfix;
        break;
    case OP_FRONT_FACE:
        S.front_cw = (uint8_t)c->u.value;
        break;
    case OP_SHADE:
        S.smooth = (uint8_t)c->u.value;
        break;
    case OP_SCISSOR:
        S.scissor[0] = c->u.scissor.x0;
        S.scissor[1] = c->u.scissor.y0;
        S.scissor[2] = c->u.scissor.x1;
        S.scissor[3] = c->u.scissor.y1;
        break;
    case OP_VIEWPORT:
        S.view[0] = c->u.view.cx;
        S.view[1] = c->u.view.cy;
        S.view[2] = c->u.view.w;
        S.view[3] = c->u.view.h;
        break;
    case OP_ANCHOR:
        S.anchor = (uint8_t)c->u.value;
        break;
    case OP_OBJECT:
        S.owner = s_d.owner = c->u.object.owner;        /* only a name: what is resolved stays so */
        S.part = s_d.part = c->u.object.part;
        return;
    case OP_FOG:
        S.fog_near = c->u.fog.near_d;
        S.fog_far = c->u.fog.far_d;
        S.fog_color = c->u.fog.color;
        break;
    case OP_MATRIX:
        memcpy(S.m[c->u.matrix.which], l->data + c->u.matrix.at, sizeof S.m[0]);
        if (c->u.matrix.which != GFX_PROJ)
            AffineColumn(S.m[c->u.matrix.which]);
        break;
    case OP_LIGHT: {
        Light *o = &S.light[c->u.light.i];

        o->type = c->u.light.type;
        o->comp = c->u.light.comp;
        memcpy(o->pos, c->u.light.v, sizeof o->pos);
        break;
    }
    case OP_LIGHT_DIR: {
        Light *o = &S.light[c->u.light_dir.i];

        memcpy(o->dir, c->u.light_dir.dir, sizeof o->dir);
        o->exponent = c->u.light_dir.exponent;
        o->cutoff = c->u.light_dir.cutoff;
        break;
    }
    case OP_LIGHT_ATT:
        memcpy(S.light[c->u.light_att.i].att, c->u.light_att.a, sizeof c->u.light_att.a);
        break;
    case OP_LIGHT_COLOR: {
        Light *o = &S.light[c->u.light_color.i];

        o->ambient = c->u.light_color.ambient;
        o->diffuse = c->u.light_color.diffuse;
        o->specular = c->u.light_color.specular;
        break;
    }
    case OP_LIGHT_SEPARATE:
        S.separate = (uint8_t)c->u.value;
        break;
    case OP_AMBIENT:
        S.scene_ambient = c->u.color;
        break;
    case OP_COLOR:
        S.flat = c->u.color;
        break;
    case OP_MATERIAL:
        S.emissive = c->u.material.emissive;
        S.flat = (S.flat & 0xff000000u) | (c->u.material.ambient & 0xffffff);
        S.diffuse = c->u.material.diffuse;
        S.specular = c->u.material.specular;
        break;
    case OP_SPECULAR_POWER:
        S.power = c->u.number;
        break;
    case OP_COLOR_MATERIAL:
        S.color_material = (uint8_t)c->u.value;
        break;
    case OP_TEXTURE:
        S.tex = c->u.texture.tex;
        S.pal = c->u.texture.pal;
        S.tex_is_target = 0;
        break;
    case OP_TEXTURE_TARGET:
        S.tex_target = c->u.target;
        S.tex_is_target = 1;
        break;
    case OP_TEX_FUNC:
        S.tex_func = c->u.bytes.a;
        S.tex_alpha = c->u.bytes.b;
        break;
    case OP_TEX_DOUBLE:
        S.tex_double = (uint8_t)c->u.value;
        break;
    case OP_TEX_ENV:
        S.tex_env = c->u.color;
        break;
    case OP_TEX_WRAP:
        S.clamp_u = c->u.bytes.a;
        S.clamp_v = c->u.bytes.b;
        break;
    case OP_TEX_FILTER:
        S.min_filter = c->u.bytes.a;
        S.mag_filter = c->u.bytes.b;
        break;
    case OP_TEX_LEVEL:
        S.level_mode = (uint8_t)c->u.level.mode;
        S.level_bias = c->u.level.bias;
        break;
    case OP_TEX_SCALE:
        S.scale[0] = c->u.pair.u;
        S.scale[1] = c->u.pair.v;
        break;
    case OP_TEX_OFFSET:
        S.offset[0] = c->u.pair.u;
        S.offset[1] = c->u.pair.v;
        break;
    case OP_TEX_GEN:
        S.tex_gen = c->u.bytes.a;
        S.tex_source = c->u.bytes.b;
        S.env_u = c->u.bytes.c;
        S.env_v = c->u.bytes.d;
        break;
    }
    s_dirty = 1;
}

static void RunList(const GfxList *l, int depth)
{
    uint32_t i;

    if (depth > 32)                                     /* a list that calls itself */
        return;
    for (i = 0; i < l->ncmd; i++)
        RunCommand(l, &l->cmd[i], depth);
}

/* ---- the frame ---- */

int gfx_open(void)
{
    if (!s_open) {
        ResetState();
        s_open = rdr_init(host_window_handle()) ? 1 : -1;
        if (s_open > 0)
            tick_open();
    }
    return s_open > 0;
}

void gfx_submit(void)
{
    const RrView *view = rr_view();

    s_frameNo++;
    s_viewW = view->w;
    s_viewH = view->h;
    s_viewX = -view->x0;
    s_viewY = -view->y0;
    s_safe[0] = view->safe_x0 - view->x0;
    s_safe[1] = view->safe_y0 - view->y0;
    s_safe[2] = view->x1 - view->safe_x1;
    s_safe[3] = view->y1 - view->safe_y1;
    s_footX = view->foot_x;
    s_footK = view->foot_k;
    /* the state goes on from the last tick, but for what it pointed at */
    S.target = NULL;
    S.tex = NULL;
    S.pal = NULL;
    S.tex_target = NULL;
    S.tex_is_target = 0;
    S.anchor = GFX_ANCHOR_CENTRE;
    S.owner = NULL;
    S.part = 0;
    s_target = 0;
    s_dirty = 1;
    s_bonesFresh = 1;                                   /* each tick has its own copy */

    s_live = gfx_open();
    if (s_live)
        tick_begin();
    RunList(gfx_frame(), 0);
    if (s_live) {
        tick_end();
        s_live = 0;
        if (s_frameNo % 256 == 0)
            DropOldTextures();
    }
    gfx_frame_next();
    gfx_view_next();
}

void gfx_close(void)
{
    int32_t i;

    if (s_open > 0) {
        for (i = 0; i < s_ntex; i++)
            if (s_tex[i].t && s_tex[i].tex)
                rdr_tex_free(s_tex[i].tex);
        tick_close();
        rdr_shutdown();
    }
    s_open = 0;
    free(s_tex);
    s_tex = NULL;
    s_ntex = s_texCap = 0;
    s_texFree = -1;
    memset(s_bucket, 0, sizeof s_bucket);
    for (i = 0; i < GFX_MAX_LEVELS; i++) {
        free(s_texels[i]);
        s_texels[i] = NULL;
        s_texelCap[i] = 0;
    }
    gfx_frame_free();
}
