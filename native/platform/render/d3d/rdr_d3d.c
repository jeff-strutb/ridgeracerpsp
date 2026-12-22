/* rdr_d3d.c: rdr.h on Windows (see rdr_d3d_api.h for who does what).
 *
 * Direct3D 12 where the machine has it, else Direct3D 11. When a device is lost (a driver update,
 * a card that was reset or unplugged) everything is made again on a new one at the next frame;
 * the game notices nothing but targets that are black until it draws them again. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rdr_d3d_api.h"

static const D3dApi *s_api;
static void         *s_window;
static char          s_gpu[128];
static int           s_running;                 /* between rdr_init and rdr_shutdown */
static uint32_t      s_target_losses;           /* times what targets held was lost */
static int           s_losses;                  /* devices lost on Direct3D 12 */
static ULONGLONG     s_retry;                   /* when to look for a device again */

/* handle -> object; [0] of each is not handed out: the white texel, nothing, the screen */
static D3dTex    **s_tex;
static D3dMesh   **s_mesh;
static D3dTarget **s_target;
static int         s_ntex, s_nmesh, s_ntarget;

static int                s_open;               /* a frame is being drawn */
static D3dTarget         *s_cur;
static const RdrUniforms *s_last_u;             /* what the renderer has as the uniforms */
static float              s_view_w = 1, s_view_h = 1;   /* the screen in game pixels */
static float              s_sx = 1, s_sy = 1;   /* real pixels in one, for the screen and scaled targets */
static D3dPicture         s_pic;
static int                s_vsync = 1;

/* ---- handles ------------------------------------------------------------------------- */
/* A new zeroed object in a table of pointers: its handle, 0 when there is no memory. */
static uint32_t slot_new(void ***table, int *count, size_t size)
{
    void *o = calloc(1, size);
    int i;
    if (!o)
        return 0;
    for (i = 1; i < *count; i++)
        if (!(*table)[i])
            break;
    if (i >= *count) {
        const int n = *count ? *count * 2 : 256;
        void **t = (void **)realloc(*table, sizeof *t * (size_t)n);
        if (!t) {
            free(o);
            return 0;
        }
        memset(t + *count, 0, sizeof *t * (size_t)(n - *count));
        i = *count ? *count : 1;
        *table = t;
        *count = n;
    }
    (*table)[i] = o;
    return (uint32_t)i;
}

static D3dTex *tex_at(RdrTex t) { return t < (uint32_t)s_ntex ? s_tex[t] : NULL; }
static D3dMesh *mesh_at(RdrBuf b) { return b && b < (uint32_t)s_nmesh ? s_mesh[b] : NULL; }
static D3dTarget *target_at(RdrTarget t) { return t < (uint32_t)s_ntarget ? s_target[t] : NULL; }

/* ---- the fixed state of a key ----------------------------------------------------------- */
void d3d_state(const D3dPipeKey *pk, D3dState *s)
{
    /* the numbers of D3D11_x and D3D12_x, which are the same */
    static const uint8_t factor[14] = { 1, 2, 3, 4, 9, 10, 5, 6, 7, 8, 14, 15, 18, 19 };   /* RDR_BF_* */
    static const uint8_t op[5] = { 1, 2, 3, 4, 5 };                 /* add, sub, revsub, min, max */
    static const uint8_t func[8] = { 1, 8, 3, 6, 2, 4, 5, 7 };      /* GFX_NEVER .. GFX_GEQUAL */
    static const uint8_t sop[6] = { 1, 2, 3, 6, 4, 5 };             /* keep zero replace invert incr decr */
    static const uint8_t cull[3] = { 1, 2, 3 };     /* clockwise is the front: none, front, back */
    const RdrKey *k = &pk->k;

    memset(s, 0, sizeof *s);
    s->src = s->src_a = 2;
    s->dst = s->dst_a = 1;
    s->op = s->op_a = 1;
    s->mask = k->write_rgb & 7;                     /* (the alpha is always 1 and never written) */
    if (k->blend) {
        s->blend = 1;
        s->src = factor[k->blend_src < 14 ? k->blend_src : 1];
        s->dst = factor[k->blend_dst < 14 ? k->blend_dst : 0];
        s->op = op[k->blend_op < 5 ? k->blend_op : 0];
    }
    s->zfunc = s->sfunc = 8;
    s->sfail = s->zfail = s->zpass = 1;
    if (pk->depth) {
        if (k->depth_test || k->depth_write) {      /* writing needs the test on: with ALWAYS */
            s->ztest = 1;
            s->zwrite = k->depth_write != 0;
            if (k->depth_test)
                s->zfunc = func[k->depth_func & 7];
        }
        if (k->stencil_test) {
            s->stest = 1;
            s->sread = k->stencil_mask;
            s->swrite = k->write_stencil;
            s->sfunc = func[k->stencil_func & 7];
            s->sfail = sop[k->sfail < 6 ? k->sfail : 0];
            s->zfail = sop[k->zfail < 6 ? k->zfail : 0];
            s->zpass = sop[k->zpass < 6 ? k->zpass : 0];
        }
    }
    s->cull = cull[k->cull < 3 ? k->cull : 0];
    s->clip = 0;                                    /* clamped: the shader cuts at the near plane */
}

void d3d_rect_key(D3dPipeKey *k, int kind, int samples, int depth, int flags)
{
    memset(k, 0, sizeof *k);
    k->kind = (uint8_t)kind;
    k->samples = (uint8_t)samples;
    k->depth = depth != 0;
    k->k.prim = 2;
    if (kind == D3D_PIPE_COPY || (flags & GFX_CLEAR_COLOR))
        k->k.write_rgb = 7;
    if (kind == D3D_PIPE_COUNT) {
        k->k.depth_test = 1;
        k->k.depth_func = GFX_GEQUAL;
    }
    if (flags & GFX_CLEAR_DEPTH)
        k->k.depth_write = 1;
    if (flags & GFX_CLEAR_STENCIL) {
        k->k.stencil_test = 1;
        k->k.stencil_func = GFX_ALWAYS;
        k->k.stencil_mask = k->k.write_stencil = 0xFF;
        k->k.sfail = k->k.zfail = k->k.zpass = GFX_REPLACE;
    }
}

/* ---- devices --------------------------------------------------------------------------- */
static int try_api(const D3dApi *a)
{
    s_gpu[0] = 0;
    if (!a->init(s_window, s_gpu, sizeof s_gpu))
        return 0;
    s_api = a;
    return 1;
}

static int api_start(void)
{
    const char *e = getenv("RR_D3D");
    const int want = e ? atoi(e) : 0;
    d3d_shaders_open();
    /* a card that keeps failing on Direct3D 12 is given a chance on 11 */
    if (want != 11 && (want == 12 || s_losses < 3) && try_api(&rdr_d3d12_api))
        ;
    else if (want != 12 && try_api(&rdr_d3d11_api))
        ;
    else
        return 0;
    fprintf(stderr, "rdr: %s on %s\n", s_api->name, s_gpu[0] ? s_gpu : "?");
    return 1;
}

static void gpu_drop(void)
{
    int i;
    for (i = 0; i < s_ntarget; i++)
        if (s_target[i])
            s_api->target_free(s_target[i]);
    for (i = 0; i < s_ntex; i++)
        if (s_tex[i])
            s_api->tex_free(s_tex[i]);
    for (i = 0; i < s_nmesh; i++)
        if (s_mesh[i])
            s_api->mesh_free(s_mesh[i]);
    s_api->shutdown();
    s_api = NULL;
    s_open = 0;
    s_cur = NULL;
    s_last_u = NULL;
}

/* A device, with all there is loaded into it. Targets are made when they are next used. */
static int gpu_start(void)
{
    int i;
    if (!api_start())
        return 0;
    for (i = 0; i < s_ntex; i++)
        if (s_tex[i] && !s_tex[i]->target)
            s_api->tex_new(s_tex[i]);
    for (i = 0; i < s_nmesh; i++)
        if (s_mesh[i])
            s_api->mesh_new(s_mesh[i]);
    return 1;
}

static int gpu_ready(void)
{
    if (!s_running)
        return 0;
    if (s_api && s_api->lost()) {
        if (s_api == &rdr_d3d12_api)
            s_losses++;
        s_target_losses++;                              /* textures and meshes come back, not these */
        gpu_drop();
        s_retry = 0;
    }
    if (!s_api) {
        const ULONGLONG now = GetTickCount64();
        if (now < s_retry)
            return 0;
        if (!gpu_start()) {                             /* (a driver being installed: in a while) */
            s_retry = now + 1000;
            return 0;
        }
    }
    return 1;
}

/* ---- textures ------------------------------------------------------------------------------ */
static int level_dim(int n, int level)
{
    n >>= level;
    return n > 0 ? n : 1;
}

static void tex_forget(uint32_t t)
{
    D3dTex *x = s_tex[t];
    int i;
    for (i = 0; i < GFX_MAX_LEVELS; i++)
        free(x->level[i]);
    free(x);
    s_tex[t] = NULL;
}

static int tex_fill(D3dTex *x, int w, int h, int levels, const uint32_t *const *level)
{
    int i;
    x->live = 1;
    x->w = w;
    x->h = h;
    if (levels > GFX_MAX_LEVELS)
        levels = GFX_MAX_LEVELS;
    for (i = 0; i < levels; i++) {
        const size_t n = (size_t)level_dim(w, i) * (size_t)level_dim(h, i) * 4;
        if (i && level_dim(w, i - 1) == 1 && level_dim(h, i - 1) == 1)
            break;                                      /* past the last there can be */
        if (!(x->level[i] = (uint32_t *)malloc(n)))
            return 0;
        memcpy(x->level[i], level[i], n);
    }
    x->levels = i;
    return 1;
}

RdrTex rdr_tex_new(int w, int h, int levels, const uint32_t *const *level)
{
    uint32_t t;
    if (!s_running || w <= 0 || h <= 0 || levels <= 0)
        return 0;
    if (!(t = slot_new((void ***)&s_tex, &s_ntex, sizeof(D3dTex))))
        return 0;
    if (!tex_fill(s_tex[t], w, h, levels, level)) {
        tex_forget(t);
        return 0;
    }
    if (s_api && !s_api->tex_new(s_tex[t]) && !s_api->lost()) {
        tex_forget(t);
        return 0;
    }
    return t;
}

void rdr_tex_update(RdrTex t, int level, const uint32_t *rgba)
{
    D3dTex *x = tex_at(t);
    if (!t || !x || x->target || level < 0 || level >= x->levels)
        return;
    memcpy(x->level[level], rgba, (size_t)level_dim(x->w, level) * (size_t)level_dim(x->h, level) * 4);
    if (s_api)
        s_api->tex_update(x, level);
}

void rdr_tex_free(RdrTex t)
{
    D3dTex *x = tex_at(t);
    if (!t || !x || x->target)
        return;
    if (s_api)
        s_api->tex_free(x);
    tex_forget(t);
}

/* ---- meshes ---------------------------------------------------------------------------------- */
static void mesh_forget(uint32_t b)
{
    D3dMesh *m = s_mesh[b];
    free(m->v);
    free(m->skin);
    free(m->idx);
    free(m);
    s_mesh[b] = NULL;
}

static void *copy_of(const void *p, size_t n)
{
    void *c = malloc(n ? n : 1);
    if (c && n)
        memcpy(c, p, n);
    return c;
}

RdrBuf rdr_mesh_new(const GfxVtx *v, const GfxSkin *skin, uint32_t nv, const uint32_t *idx, uint32_t nidx)
{
    uint32_t b;
    D3dMesh *m;
    if (!s_running || !v || !nv)
        return 0;
    if (!(b = slot_new((void ***)&s_mesh, &s_nmesh, sizeof(D3dMesh))))
        return 0;
    m = s_mesh[b];
    m->live = 1;
    m->nv = nv;
    m->nidx = idx ? nidx : 0;
    m->v = (GfxVtx *)copy_of(v, sizeof *v * nv);
    if (skin)
        m->skin = (GfxSkin *)copy_of(skin, sizeof *skin * nv);
    if (m->nidx)
        m->idx = (uint32_t *)copy_of(idx, sizeof *idx * nidx);
    if (!m->v || (skin && !m->skin) || (m->nidx && !m->idx) ||
        (s_api && !s_api->mesh_new(m) && !s_api->lost())) {
        mesh_forget(b);
        return 0;
    }
    return b;
}

void rdr_mesh_free(RdrBuf b)
{
    D3dMesh *m = mesh_at(b);
    if (!m)
        return;
    if (s_api)
        s_api->mesh_free(m);
    mesh_forget(b);
}

/* ---- targets --------------------------------------------------------------------------------- */
static int real_dim(float n, float scale)
{
    const int r = (int)floorf(n * scale + 0.5f);
    return r < 1 ? 1 : r;
}

/* The target's size now. 1 when it has to be made again for it. */
static int target_size(D3dTarget *t)
{
    const int most = s_api->max_size();
    int w, h, samples;
    if (!t->w || !t->h) {                               /* the screen, and what follows it */
        t->gw = s_view_w;
        t->gh = s_view_h;
        w = s_pic.w;
        h = s_pic.h;
    } else {
        t->gw = (float)t->w;
        t->gh = (float)t->h;
        w = t->fixed ? t->w : real_dim(t->gw, s_sx);
        h = t->fixed ? t->h : real_dim(t->gh, s_sy);
    }
    w = w > most ? most : w;
    h = h > most ? most : h;
    if (w != t->pw || h != t->ph)
        t->plain = 0;
    samples = t->fixed || t->plain ? 1 : s_api->samples();
    if (w == t->pw && h == t->ph && samples == t->samples)
        return 0;
    t->pw = w;
    t->ph = h;
    t->samples = samples;
    return 1;
}

/* The renderer's part of a target at the size target_size gave it. */
static int target_make(D3dTarget *t)
{
    if (s_api->target_new(t))
        return 1;
    if (t->samples > 1 && !s_api->lost()) {             /* a very large window: rather that than nothing */
        t->plain = 1;
        t->samples = 1;
        if (s_api->target_new(t))
            return 1;
    }
    return 0;
}

/* The target ready to be used in this frame. */
static int target_ensure(D3dTarget *t)
{
    if (t->gpu)
        return 1;
    target_size(t);
    return target_make(t);
}

static RdrTarget target_add(int w, int h, int fixed, int depth)
{
    uint32_t t, x;
    if (!s_ntarget) {                                   /* (the screen takes the number 0) */
        if (!(s_target = (D3dTarget **)calloc(64, sizeof *s_target)))
            return 0;
        s_ntarget = 64;
    }
    if (!s_target[0]) {
        if (!(s_target[0] = (D3dTarget *)calloc(1, sizeof **s_target)))
            return 0;
        t = 0;
    } else if (!(t = slot_new((void ***)&s_target, &s_ntarget, sizeof(D3dTarget)))) {
        return 0;
    }
    if (!(x = slot_new((void ***)&s_tex, &s_ntex, sizeof(D3dTex)))) {
        free(s_target[t]);
        s_target[t] = NULL;
        return 0;
    }
    s_target[t]->live = 1;
    s_target[t]->w = w;
    s_target[t]->h = h;
    s_target[t]->fixed = fixed != 0;
    s_target[t]->depth = depth != 0;
    s_target[t]->tex = s_tex[x];
    s_target[t]->tex_id = x;
    s_tex[x]->live = 1;
    s_tex[x]->w = w;
    s_tex[x]->h = h;
    s_tex[x]->levels = 1;
    s_tex[x]->target = s_target[t];
    return t;
}

RdrTarget rdr_target_new(int w, int h, int fixed, int depth)
{
    if (!s_running || w < 0 || h < 0 || !w != !h)
        return 0;
    return target_add(w, h, w ? fixed : 0, depth);
}

void rdr_target_free(RdrTarget t)
{
    D3dTarget *g = target_at(t);
    if (!t || !g)
        return;
    if (s_open && s_cur == g)
        rdr_set_target(0);
    if (s_api)
        s_api->target_free(g);
    tex_forget(g->tex_id);
    free(g);
    s_target[t] = NULL;
}

RdrTex rdr_target_tex(RdrTarget t)
{
    D3dTarget *g = target_at(t);
    if (!g)
        return 0;
    if (s_open && target_ensure(g) && g->dirty)
        s_api->target_resolve(g);
    return g->tex_id;
}

/* ---- start and end ----------------------------------------------------------------------------- */
int rdr_init(void *window)
{
    static const uint32_t white = 0xFFFFFFFFu;
    static const uint32_t *const level[1] = { &white };
    if (s_running)
        return 1;
    s_window = window;
    s_losses = 0;
    if (!s_ntex) {
        if (!(s_tex = (D3dTex **)calloc(256, sizeof *s_tex)))
            return 0;
        s_ntex = 256;
    }
    if (!(s_tex[0] = (D3dTex *)calloc(1, sizeof **s_tex)) || !tex_fill(s_tex[0], 1, 1, 1, level))
        return 0;
    s_running = 1;
    target_add(0, 0, 0, 1);
    if (!s_ntarget || !s_target[0] || !gpu_start()) {
        fprintf(stderr, "rdr: no Direct3D 12 or 11 device\n");
        rdr_shutdown();
        return 0;
    }
    return 1;
}

void rdr_shutdown(void)
{
    int i;
    if (!s_running)
        return;
    if (s_api)
        gpu_drop();
    for (i = 0; i < s_ntex; i++)
        if (s_tex[i])
            tex_forget((uint32_t)i);
    for (i = 0; i < s_nmesh; i++)
        if (s_mesh[i])
            mesh_forget((uint32_t)i);
    for (i = 0; i < s_ntarget; i++)
        free(s_target[i]);
    free(s_tex);
    free(s_mesh);
    free(s_target);
    s_tex = NULL;
    s_mesh = NULL;
    s_target = NULL;
    s_ntex = s_nmesh = s_ntarget = 0;
    d3d_shaders_close();
    s_running = 0;
}

const char *rdr_name(void) { return s_api ? s_api->name : "Direct3D"; }
void rdr_set_vsync(int on) { s_vsync = on != 0; }

/* ---- a frame ------------------------------------------------------------------------------------- */
/* The screen's size: the window's own. While the window cannot be seen (0 x 0) the frames go on at
   the size they had, so that what the game draws once into a target of its own is there when the
   window comes back. Without a window it is the view's size, times RR_SCALE. */
static void picture(int win_w, int win_h, float view_w, float view_h)
{
    const int most = s_api->max_size();
    if (view_w > 0 && view_h > 0) {
        s_view_w = view_w;
        s_view_h = view_h;
    }
    s_pic.show = s_window && win_w > 0 && win_h > 0 && !IsIconic((HWND)s_window);
    if (s_pic.show) {
        s_pic.w = s_pic.win_w = win_w;
        s_pic.h = s_pic.win_h = win_h;
    } else if (!s_window || !s_pic.w) {
        const char *e = getenv("RR_SCALE");
        const float k = e ? (float)atof(e) : 1.0f;
        s_pic.w = real_dim(s_view_w, k > 0 ? k : 1);
        s_pic.h = real_dim(s_view_h, k > 0 ? k : 1);
    }
    s_pic.w = s_pic.w > most ? most : s_pic.w;
    s_pic.h = s_pic.h > most ? most : s_pic.h;
    s_sx = (float)s_pic.w / s_view_w;
    s_sy = (float)s_pic.h / s_view_h;
}

uint32_t rdr_target_losses(void) { return s_target_losses; }

int rdr_frame_begin(int win_w, int win_h, float view_w, float view_h)
{
    static const float black[4] = { 0, 0, 0, 1 };
    int i, sc[4] = { 0, 0, 0, 0 };
    if (!gpu_ready())
        return 0;
    picture(win_w, win_h, view_w, view_h);
    s_last_u = NULL;
    if (!s_api->frame_begin())
        return 0;
    s_open = 1;
    for (i = 0; i < s_ntarget; i++) {                   /* the window changed: so do the targets */
        D3dTarget *t = s_target[i];
        if (!t || !t->gpu || !target_size(t))
            continue;
        if (!i) {
            s_api->target_free(t);                      /* the screen starts black in any case */
        } else if (!target_make(t)) {                   /* tried again when it is used */
            s_api->target_free(t);
            s_target_losses++;
        }
    }
    s_cur = s_target[0];
    if (!target_ensure(s_cur)) {
        s_open = 0;
        return 0;
    }
    sc[2] = s_cur->pw;
    sc[3] = s_cur->ph;
    s_api->set_target(s_cur);
    s_api->clear(s_cur, GFX_CLEAR_COLOR | GFX_CLEAR_STENCIL | GFX_CLEAR_DEPTH, black, 0, 0.0f, sc, 1);
    s_cur->dirty = 1;
    return 1;
}

void rdr_set_target(RdrTarget t)
{
    D3dTarget *g = target_at(t);
    if (!s_open || !g || g == s_cur || !target_ensure(g))
        return;
    s_cur = g;
    s_api->set_target(g);
}

/* A rectangle of the target's game pixels in real ones, by its edges. 0 when nothing is left. The
   view need not be a whole number of game pixels: an edge in its last, partial one is the target's. */
static int scissor(const D3dTarget *t, const int in[4], int out[4])
{
    const float sx = (float)t->pw / t->gw, sy = (float)t->ph / t->gh;
    int x0 = (int)floorf((float)in[0] * sx + 0.5f), x1 = (int)floorf((float)(in[0] + in[2]) * sx + 0.5f);
    int y0 = (int)floorf((float)in[1] * sy + 0.5f), y1 = (int)floorf((float)(in[1] + in[3]) * sy + 0.5f);
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > t->pw || (float)(in[0] + in[2]) > t->gw - 1 ? t->pw : x1;
    y1 = y1 > t->ph || (float)(in[1] + in[3]) > t->gh - 1 ? t->ph : y1;
    out[0] = x0;
    out[1] = y0;
    out[2] = x1 - x0;
    out[3] = y1 - y0;
    return x1 > x0 && y1 > y0;
}

void rdr_clear(int flags, const float rgb[3], int stencil, float depth, const int sci[4])
{
    float c[4] = { 0, 0, 0, 1 };
    int sc[4];
    if (!s_open || !flags || !scissor(s_cur, sci, sc))
        return;
    if (rgb)
        memcpy(c, rgb, 3 * sizeof *c);
    s_api->clear(s_cur, flags, c, stencil & 0xFF, depth, sc,
                 sc[0] == 0 && sc[1] == 0 && sc[2] == s_cur->pw && sc[3] == s_cur->ph);
    s_cur->dirty = 1;
}

void rdr_draw(const RdrDraw *d)
{
    D3dCall c;
    D3dTex *x;
    RdrKey *k = &c.pk.k;
    float sx, sy;
    if (!s_open || !scissor(s_cur, d->scissor, c.sc))
        return;
    c.d = d;
    c.mesh = mesh_at(d->vbuf);
    if (d->vbuf ? !c.mesh : !d->v || !d->nv)
        return;
    if (d->idx && !d->nidx)
        return;
    if (d->key.skinned && !(c.mesh ? c.mesh->skin : d->skin))
        return;

    x = d->key.textured ? tex_at(d->tex) : NULL;
    if (x && x->target) {                               /* one that was drawn to since it was asked for */
        if (!target_ensure(x->target))
            return;
        if (x->target->dirty && x->target != s_cur)
            s_api->target_resolve(x->target);
    }
    c.tex = x && x->gpu ? x : s_tex[0];
    c.sampler = d3d_sampler(&d->samp);

    memset(&c.pk, 0, sizeof c.pk);
    *k = d->key;
    k->dither = k->target_fixed = 0;                    /* (nothing that a pipeline knows) */
    c.pk.kind = D3D_PIPE_DRAW;
    c.pk.samples = (uint8_t)s_cur->samples;
    c.pk.depth = (uint8_t)s_cur->depth;
    c.pk.dual = k->blend && (k->blend_src == RDR_BF_SRC1_ALPHA || k->blend_src == RDR_BF_INV_SRC1_ALPHA ||
                             k->blend_dst == RDR_BF_SRC1_ALPHA || k->blend_dst == RDR_BF_INV_SRC1_ALPHA);

    sx = (float)s_cur->pw / s_cur->gw;
    sy = (float)s_cur->ph / s_cur->gh;
    c.vp[0] = d->viewport[0] * sx;
    c.vp[1] = d->viewport[1] * sy;
    c.vp[2] = d->viewport[2] * sx;
    c.vp[3] = d->viewport[3] * sy;
    c.same_u = d->u == s_last_u;
    s_last_u = d->u;
    s_api->draw(&c);
    s_cur->dirty = 1;
}

void rdr_visibility(float x, float y, float size, float depth, float *result)
{
    float sx, sy;
    int r[4], x1, y1;
    if (!s_open || !result || !(size > 0))
        return;
    sx = (float)s_cur->pw / s_cur->gw;
    sy = (float)s_cur->ph / s_cur->gh;
    r[0] = (int)floorf((x - size / 2) * sx + 0.5f);
    r[1] = (int)floorf((y - size / 2) * sy + 0.5f);
    x1 = (int)floorf((x + size / 2) * sx + 0.5f);
    y1 = (int)floorf((y + size / 2) * sy + 0.5f);
    r[2] = x1 > r[0] ? x1 - r[0] : 1;                   /* whole pixels: their samples are known */
    r[3] = y1 > r[1] ? y1 - r[1] : 1;
    if (r[0] >= s_cur->pw || r[1] >= s_cur->ph || r[0] + r[2] <= 0 || r[1] + r[3] <= 0 || !s_cur->depth) {
        *result = s_cur->depth ? 0.0f : 1.0f;           /* off the screen; nothing to hide it */
        return;
    }
    s_api->visibility(s_cur, r, depth, (float)r[2] * (float)r[3] * (float)s_cur->samples, result);
}

void rdr_frame_end(void)
{
    if (!s_open)
        return;
    s_open = 0;
    s_pic.vsync = s_vsync;
    s_api->frame_end(s_target[0], &s_pic);
}

uint32_t *rdr_read_frame(int *w, int *h)
{
    D3dTarget *t = s_ntarget ? s_target[0] : NULL;
    uint32_t *p;
    *w = *h = 0;
    if (!s_api || s_open || !t || !t->gpu)
        return NULL;
    if (!(p = (uint32_t *)malloc((size_t)t->pw * (size_t)t->ph * 4)))
        return NULL;
    if (!s_api->read(t, p)) {
        free(p);
        return NULL;
    }
    *w = t->pw;
    *h = t->ph;
    return p;
}
