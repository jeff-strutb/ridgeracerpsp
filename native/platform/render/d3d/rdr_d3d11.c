/* rdr_d3d11.c: the Direct3D 11 renderer, for a machine whose Direct3D 12 does not start (rdr_d3d.c
 * chooses). It takes any device from feature level 10.0 up, and the system's software device when
 * there is no other.
 *
 * Everything goes through the immediate context. Streamed vertices and indices are appended to
 * dynamic buffers that are discarded when they are full; constants go into a ring bound by offset
 * (Direct3D 11.1) or, where the driver has none, into one buffer rewritten when they change. The
 * driver keeps apart what earlier frames still read. Pipelines are a key's shaders and states
 * together, made when first needed and, for the keys of earlier runs, on a thread at the start. */
#define COBJMACROS
#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <d3d11_1.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rdr_d3d_api.h"
#include "d3d_swap.h"

#define FMT       DXGI_FORMAT_R8G8B8A8_UNORM
#define DFMT      DXGI_FORMAT_D32_FLOAT_S8X24_UINT
#define VTX_RING  (8u << 20)
#define IDX_RING  (2u << 20)
#define CB_RING   (4u << 20)
#define QUERIES   384                                   /* rdr_visibility calls awaiting an answer */
#define BUCKETS   1024

#define REL(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = NULL; } } while (0)

typedef struct Tex11 { ID3D11Texture2D *t; ID3D11ShaderResourceView *v; } Tex11;
typedef struct Mesh11 { ID3D11Buffer *v, *skin, *idx; } Mesh11;
typedef struct Target11 {
    ID3D11Texture2D *ms, *ds;                           /* the drawing surface; its depth, or NULL */
    ID3D11RenderTargetView *rtv;
    ID3D11DepthStencilView *dsv;
    int samples;
} Target11;

typedef struct Pipe {
    struct Pipe *next;
    D3dPipeKey k;
    int ok;
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps;
    ID3D11InputLayout *il;
    ID3D11BlendState *bs;
    ID3D11DepthStencilState *ds;
    ID3D11RasterizerState *rs;
} Pipe;

typedef struct Ring {                                   /* a dynamic buffer, filled from the start again when full */
    ID3D11Buffer *b;
    UINT size, pos, bind;
} Ring;

typedef struct Query { ID3D11Query *q; float *result; float total; } Query;

static IDXGIFactory1          *s_factory;
static ID3D11Device           *s_dev;
static ID3D11DeviceContext    *s_ctx;
static ID3D11DeviceContext1   *s_ctx1;                  /* for constant buffer offsets, or NULL */
static int                     s_sm4, s_nsamples = 1, s_lost;

static Pipe                   *s_pipe[BUCKETS];
static SRWLOCK                 s_pipe_lock = SRWLOCK_INIT;
static HANDLE                  s_warm;
static volatile LONG           s_warm_stop;

static ID3D11SamplerState     *s_samp[D3D_SAMPLERS];
static Ring                    s_vtx, s_idx, s_cbr;
static ID3D11Buffer           *s_ucb, *s_bcb, *s_pcb;   /* uniforms (without the ring), bones, D3dRectParams */
static Query                   s_q[QUERIES];
static int                     s_q0, s_nq;              /* the oldest unanswered, how many */

static D3dSwap                 s_swap;
static ID3D11Texture2D        *s_back_t;                /* the window's buffer */
static ID3D11RenderTargetView *s_back;
static ID3D11Texture2D        *s_stage;
static int                     s_stage_w, s_stage_h;
static int                     s_rec;

/* what the context has bound */
static struct {
    D3dTarget *target;
    D3dPipeKey pk;
    const Pipe *pipe;
    int pk_ok, u_ok, bones_ok, vp_ok, sc_ok;
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps;
    ID3D11InputLayout *il;
    ID3D11BlendState *bs;
    ID3D11DepthStencilState *ds;
    ID3D11RasterizerState *rs;
    int ps_ok, il_ok;
    ID3D11ShaderResourceView *srv;
    int sampler, topo;
    float vp[4];
    int sc[4];
    float blend[4];
    int sref;
    const D3dMesh *mesh;
    float bones[RDR_MAX_BONES][16];
} s_b;

static int ok11(HRESULT hr, const char *what)
{
    if (SUCCEEDED(hr))
        return 1;
    if (d3d_removed(hr))
        s_lost = 1;
    fprintf(stderr, "rdr_d3d11: %s: 0x%08lx\n", what, (unsigned long)hr);
    return 0;
}
#define OK(x) ok11((x), #x)

static void bound_forget(void)
{
    memset(&s_b, 0, offsetof(__typeof__(s_b), bones));
    s_b.sampler = s_b.topo = s_b.sref = -1;
}

/* ---- buffers -------------------------------------------------------------------------- */
static ID3D11Buffer *buffer_new(UINT size, D3D11_USAGE usage, UINT bind, const void *data)
{
    D3D11_BUFFER_DESC d;
    D3D11_SUBRESOURCE_DATA sd;
    ID3D11Buffer *b = NULL;
    memset(&d, 0, sizeof d);
    d.ByteWidth = size;
    d.Usage = usage;
    d.BindFlags = bind;
    d.CPUAccessFlags = usage == D3D11_USAGE_DYNAMIC ? D3D11_CPU_ACCESS_WRITE : 0;
    memset(&sd, 0, sizeof sd);
    sd.pSysMem = data;
    if (!OK(ID3D11Device_CreateBuffer(s_dev, &d, data ? &sd : NULL, &b)))
        return NULL;
    return b;
}

/* n bytes of a ring, to be written; its place in *off. NULL when there is no memory. */
static void *ring_map(Ring *r, UINT n, UINT align, UINT *off)
{
    D3D11_MAPPED_SUBRESOURCE m;
    D3D11_MAP how = D3D11_MAP_WRITE_NO_OVERWRITE;
    UINT at = (r->pos + align - 1) / align * align;
    if (n > r->size) {                                  /* one draw larger than all of it */
        ID3D11Buffer *b = buffer_new((n + 0xFFFFu) & ~0xFFFFu, D3D11_USAGE_DYNAMIC, r->bind, NULL);
        if (!b)
            return NULL;
        REL(r->b);
        r->b = b;
        r->size = (n + 0xFFFFu) & ~0xFFFFu;
        at = r->size;
    }
    if (at + n > r->size || !r->pos) {
        at = 0;
        how = D3D11_MAP_WRITE_DISCARD;
    }
    if (!OK(ID3D11DeviceContext_Map(s_ctx, (ID3D11Resource *)r->b, 0, how, 0, &m)))
        return NULL;
    r->pos = at + n;
    *off = at;
    return (uint8_t *)m.pData + at;
}

static void ring_done(Ring *r) { ID3D11DeviceContext_Unmap(s_ctx, (ID3D11Resource *)r->b, 0); }

static int buffer_write(ID3D11Buffer *b, const void *p, size_t n)
{
    D3D11_MAPPED_SUBRESOURCE m;
    if (!OK(ID3D11DeviceContext_Map(s_ctx, (ID3D11Resource *)b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return 0;
    memcpy(m.pData, p, n);
    ID3D11DeviceContext_Unmap(s_ctx, (ID3D11Resource *)b, 0);
    return 1;
}

/* ---- textures --------------------------------------------------------------------------- */
static int level_size(int n, int level)
{
    n >>= level;
    return n > 0 ? n : 1;
}

static void d11_tex_free(D3dTex *tx)
{
    Tex11 *t = (Tex11 *)tx->gpu;
    if (!t)
        return;
    if (s_b.srv == t->v)
        s_b.srv = NULL;
    REL(t->v);                                          /* (the driver keeps it while the GPU reads it) */
    REL(t->t);
    free(t);
    tx->gpu = NULL;
}

static int d11_tex_new(D3dTex *tx)
{
    Tex11 *t = (Tex11 *)calloc(1, sizeof *t);
    D3D11_SUBRESOURCE_DATA sd[GFX_MAX_LEVELS];
    D3D11_TEXTURE2D_DESC d;
    int i;
    if (!t)
        return 0;
    tx->gpu = t;
    memset(&d, 0, sizeof d);
    d.Width = (UINT)tx->w;
    d.Height = (UINT)tx->h;
    d.MipLevels = (UINT)tx->levels;
    d.ArraySize = 1;
    d.Format = FMT;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    memset(sd, 0, sizeof sd);
    for (i = 0; i < tx->levels; i++) {
        sd[i].pSysMem = tx->level[i];
        sd[i].SysMemPitch = (UINT)level_size(tx->w, i) * 4;
    }
    if (!OK(ID3D11Device_CreateTexture2D(s_dev, &d, sd, &t->t)) ||
        !OK(ID3D11Device_CreateShaderResourceView(s_dev, (ID3D11Resource *)t->t, NULL, &t->v))) {
        d11_tex_free(tx);
        return 0;
    }
    return 1;
}

static void d11_tex_update(D3dTex *tx, int level)
{
    Tex11 *t = (Tex11 *)tx->gpu;
    if (t)                                              /* (in its place among the draws) */
        ID3D11DeviceContext_UpdateSubresource(s_ctx, (ID3D11Resource *)t->t, (UINT)level, NULL, tx->level[level],
                                              (UINT)level_size(tx->w, level) * 4, 0);
}

/* ---- meshes ------------------------------------------------------------------------------- */
static void d11_mesh_free(D3dMesh *me)
{
    Mesh11 *m = (Mesh11 *)me->gpu;
    if (!m)
        return;
    if (s_b.mesh == me)
        s_b.mesh = NULL;
    REL(m->v);
    REL(m->skin);
    REL(m->idx);
    free(m);
    me->gpu = NULL;
}

static int d11_mesh_new(D3dMesh *me)
{
    Mesh11 *m = (Mesh11 *)calloc(1, sizeof *m);
    if (!m)
        return 0;
    me->gpu = m;
    m->v = buffer_new(me->nv * (UINT)sizeof(GfxVtx), D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER, me->v);
    if (me->skin)
        m->skin = buffer_new(me->nv * (UINT)sizeof(GfxSkin), D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER, me->skin);
    if (me->nidx)
        m->idx = buffer_new(me->nidx * 4, D3D11_USAGE_IMMUTABLE, D3D11_BIND_INDEX_BUFFER, me->idx);
    if (!m->v || (me->skin && !m->skin) || (me->nidx && !m->idx)) {
        d11_mesh_free(me);
        return 0;
    }
    return 1;
}

/* ---- pipelines ------------------------------------------------------------------------------ */
static void pipe_release(Pipe *p)
{
    REL(p->vs);
    REL(p->ps);
    REL(p->il);
    REL(p->bs);
    REL(p->ds);
    REL(p->rs);
    free(p);
}

static int pipe_make(Pipe *p)
{
    static const D3D11_INPUT_ELEMENT_DESC ie[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(GfxVtx, x), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(GfxVtx, nx), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(GfxVtx, u), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(GfxVtx, color), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT, 1, offsetof(GfxSkin, bone), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDWEIGHT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 1, offsetof(GfxSkin, weight), D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    const D3dPipeKey *k = &p->k;
    D3D11_BLEND_DESC bd;
    D3D11_RENDER_TARGET_BLEND_DESC *rt = &bd.RenderTarget[0];
    D3D11_DEPTH_STENCIL_DESC dd;
    D3D11_DEPTH_STENCILOP_DESC so;
    D3D11_RASTERIZER_DESC rd;
    D3dCode vs, ps;
    D3dState st;

    if (!d3d_shaders(k, s_sm4, &vs, &ps))
        return 0;
    d3d_state(k, &st);
    if (!OK(ID3D11Device_CreateVertexShader(s_dev, vs.p, vs.n, NULL, &p->vs)))
        return 0;
    if (ps.n && !OK(ID3D11Device_CreatePixelShader(s_dev, ps.p, ps.n, NULL, &p->ps)))
        return 0;
    if (k->kind == D3D_PIPE_DRAW &&
        !OK(ID3D11Device_CreateInputLayout(s_dev, ie, k->k.skinned ? 6 : 4, vs.p, vs.n, &p->il)))
        return 0;
    memset(&bd, 0, sizeof bd);
    rt->BlendEnable = st.blend;
    rt->SrcBlend = (D3D11_BLEND)st.src;
    rt->DestBlend = (D3D11_BLEND)st.dst;
    rt->BlendOp = (D3D11_BLEND_OP)st.op;
    rt->SrcBlendAlpha = (D3D11_BLEND)st.src_a;
    rt->DestBlendAlpha = (D3D11_BLEND)st.dst_a;
    rt->BlendOpAlpha = (D3D11_BLEND_OP)st.op_a;
    rt->RenderTargetWriteMask = st.mask;
    if (!OK(ID3D11Device_CreateBlendState(s_dev, &bd, &p->bs)))
        return 0;
    memset(&dd, 0, sizeof dd);
    dd.DepthEnable = st.ztest;
    dd.DepthWriteMask = st.zwrite ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc = (D3D11_COMPARISON_FUNC)st.zfunc;
    dd.StencilEnable = st.stest;
    dd.StencilReadMask = st.sread;
    dd.StencilWriteMask = st.swrite;
    so.StencilFailOp = (D3D11_STENCIL_OP)st.sfail;
    so.StencilDepthFailOp = (D3D11_STENCIL_OP)st.zfail;
    so.StencilPassOp = (D3D11_STENCIL_OP)st.zpass;
    so.StencilFunc = (D3D11_COMPARISON_FUNC)st.sfunc;
    dd.FrontFace = dd.BackFace = so;
    if (!OK(ID3D11Device_CreateDepthStencilState(s_dev, &dd, &p->ds)))
        return 0;
    memset(&rd, 0, sizeof rd);
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = (D3D11_CULL_MODE)st.cull;
    rd.FrontCounterClockwise = FALSE;
    rd.DepthClipEnable = st.clip;
    rd.ScissorEnable = TRUE;
    rd.MultisampleEnable = k->samples > 1;
    return OK(ID3D11Device_CreateRasterizerState(s_dev, &rd, &p->rs));
}

static Pipe *pipe_find(const D3dPipeKey *k, uint32_t b)
{
    Pipe *p;
    for (p = s_pipe[b]; p; p = p->next)
        if (!memcmp(&p->k, k, sizeof *k))
            return p;
    return NULL;
}

/* A key's shaders and states, made now if they have not been yet. NULL when they cannot be. */
static const Pipe *pipe_get(const D3dPipeKey *k)
{
    const uint32_t b = (uint32_t)(d3d_hash(k, sizeof *k, 0) % BUCKETS);
    Pipe *p, *had;
    AcquireSRWLockShared(&s_pipe_lock);
    p = pipe_find(k, b);
    ReleaseSRWLockShared(&s_pipe_lock);
    if (p)
        return p->ok ? p : NULL;
    if (!(p = (Pipe *)calloc(1, sizeof *p)))
        return NULL;
    p->k = *k;
    p->ok = pipe_make(p);                               /* (outside the lock: it takes a while) */
    AcquireSRWLockExclusive(&s_pipe_lock);
    had = pipe_find(k, b);
    if (!had) {
        p->next = s_pipe[b];
        s_pipe[b] = p;
    }
    ReleaseSRWLockExclusive(&s_pipe_lock);
    if (had) {                                          /* the other thread was first */
        pipe_release(p);
        p = had;
    }
    if (p->ok)
        d3d_know(k);
    return p->ok ? p : NULL;
}

static DWORD WINAPI pipes_warm(void *arg)
{
    D3dPipeKey k;
    int i;
    (void)arg;
    for (i = 0; !s_warm_stop && d3d_known(i, &k); i++)
        pipe_get(&k);
    return 0;
}

/* ---- targets --------------------------------------------------------------------------------- */
static void target_drop(Target11 *g)
{
    REL(g->rtv);
    REL(g->dsv);
    REL(g->ms);
    REL(g->ds);
}

static void d11_target_free(D3dTarget *t)
{
    Target11 *g = (Target11 *)t->gpu;
    if (s_b.target == t) {
        ID3D11DeviceContext_OMSetRenderTargets(s_ctx, 0, NULL, NULL);
        s_b.target = NULL;
    }
    if (g) {
        target_drop(g);
        free(g);
        t->gpu = NULL;
    }
    if (t->tex)
        d11_tex_free(t->tex);
}

/* A drawing surface, one sample a pixel, into a texture or buffer of its size. */
static void resolve(const Target11 *g, ID3D11Texture2D *to)
{
    if (g->samples > 1)
        ID3D11DeviceContext_ResolveSubresource(s_ctx, (ID3D11Resource *)to, 0, (ID3D11Resource *)g->ms, 0, FMT);
    else
        ID3D11DeviceContext_CopyResource(s_ctx, (ID3D11Resource *)to, (ID3D11Resource *)g->ms);
}

static void d11_target_resolve(D3dTarget *t)
{
    Target11 *g = (Target11 *)t->gpu;
    Tex11 *x = (Tex11 *)t->tex->gpu;
    if (!g || !x)
        return;
    resolve(g, x->t);
    t->dirty = 0;
}

static void quad(const D3dPipeKey *pk, const D3dRectParams *p, ID3D11ShaderResourceView *srv, const float vp[4],
                 const int sc[4], int sref);

static int d11_target_new(D3dTarget *t)
{
    static const float none[4] = { 0, 0, 0, 1 };
    D3D11_TEXTURE2D_DESC d;
    Target11 g, *old = (Target11 *)t->gpu;
    Tex11 x, *oldx = (Tex11 *)t->tex->gpu;

    if (old && oldx && t->dirty)
        d11_target_resolve(t);
    memset(&g, 0, sizeof g);
    g.samples = t->samples;
    memset(&x, 0, sizeof x);
    memset(&d, 0, sizeof d);
    d.Width = (UINT)t->pw;
    d.Height = (UINT)t->ph;
    d.MipLevels = d.ArraySize = 1;
    d.Format = FMT;
    d.SampleDesc.Count = (UINT)t->samples;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_RENDER_TARGET;
    if (!OK(ID3D11Device_CreateTexture2D(s_dev, &d, NULL, &g.ms)) ||
        !OK(ID3D11Device_CreateRenderTargetView(s_dev, (ID3D11Resource *)g.ms, NULL, &g.rtv)))
        goto fail;
    if (t->depth) {
        d.Format = DFMT;
        d.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        if (!OK(ID3D11Device_CreateTexture2D(s_dev, &d, NULL, &g.ds)) ||
            !OK(ID3D11Device_CreateDepthStencilView(s_dev, (ID3D11Resource *)g.ds, NULL, &g.dsv)))
            goto fail;
        ID3D11DeviceContext_ClearDepthStencilView(s_ctx, g.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 0.0f, 0);
    }
    d.Format = FMT;
    d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (!OK(ID3D11Device_CreateTexture2D(s_dev, &d, NULL, &x.t)) ||
        !OK(ID3D11Device_CreateShaderResourceView(s_dev, (ID3D11Resource *)x.t, NULL, &x.v)))
        goto fail;
    ID3D11DeviceContext_ClearRenderTargetView(s_ctx, g.rtv, none);
    if (!old) {
        old = (Target11 *)malloc(sizeof *old);
        oldx = (Tex11 *)malloc(sizeof *oldx);
        *old = g;
        *oldx = x;
        t->gpu = old;
        t->tex->gpu = oldx;
    } else {
        Target11 was = *old;
        Tex11 wasx = *oldx;
        *old = g;
        *oldx = x;
        if (s_rec) {                                    /* what was drawn, scaled into the new one */
            const float vp[4] = { 0, 0, (float)t->pw, (float)t->ph };
            const int sc[4] = { 0, 0, t->pw, t->ph };
            D3dPipeKey pk;
            d3d_rect_key(&pk, D3D_PIPE_COPY, t->samples, 0, 0);
            ID3D11DeviceContext_OMSetRenderTargets(s_ctx, 1, &g.rtv, NULL);
            quad(&pk, NULL, wasx.v, vp, sc, 0);
        }
        s_b.target = NULL;
        s_b.srv = NULL;
        target_drop(&was);
        REL(wasx.v);
        REL(wasx.t);
    }
    t->dirty = 1;
    return 1;
fail:
    target_drop(&g);
    REL(x.v);
    REL(x.t);
    return 0;
}

static void d11_set_target(D3dTarget *t)
{
    Target11 *g = (Target11 *)t->gpu;
    if (s_b.target == t || !g)
        return;
    ID3D11DeviceContext_OMSetRenderTargets(s_ctx, 1, &g->rtv, g->dsv);
    s_b.target = t;
}

/* ---- the window -------------------------------------------------------------------------------- */
static int back_get(void)
{
    return OK(IDXGISwapChain1_GetBuffer(s_swap.chain, 0, &IID_ID3D11Texture2D, (void **)&s_back_t)) &&
           OK(ID3D11Device_CreateRenderTargetView(s_dev, (ID3D11Resource *)s_back_t, NULL, &s_back));
}

static void back_release(void)
{
    ID3D11DeviceContext_OMSetRenderTargets(s_ctx, 0, NULL, NULL);
    s_b.target = NULL;
    REL(s_back);
    REL(s_back_t);
}

static void swap_drop(void)
{
    if (!s_swap.chain)
        return;
    back_release();
    d3d_swap_free(&s_swap);
    ID3D11DeviceContext_Flush(s_ctx);                   /* (a window has one flip model chain at a time) */
}

/* A swap chain of the window's size: 1 when there is one to present to. */
static int swap_ready(int w, int h)
{
    if (!s_swap.chain) {
        if (!d3d_swap_make(&s_swap, s_factory, (IUnknown *)s_dev, w, h))
            return 0;
        if (!s_swap.waitable) {
            IDXGIDevice1 *xd = NULL;
            if (SUCCEEDED(ID3D11Device_QueryInterface(s_dev, &IID_IDXGIDevice1, (void **)&xd))) {
                IDXGIDevice1_SetMaximumFrameLatency(xd, 2);
                REL(xd);
            }
        }
        if (!back_get()) {
            swap_drop();
            return 0;
        }
    } else if (w != s_swap.w || h != s_swap.h) {
        back_release();
        if (!d3d_swap_resize(&s_swap, w, h) || !back_get()) {
            swap_drop();
            return 0;
        }
    }
    return 1;
}

/* ---- start-up ---------------------------------------------------------------------------------- */
static void d11_shutdown(void)
{
    int i;
    if (s_warm) {
        InterlockedExchange(&s_warm_stop, 1);
        WaitForSingleObject(s_warm, INFINITE);
        CloseHandle(s_warm);
        s_warm = NULL;
    }
    if (s_ctx) {
        swap_drop();
        ID3D11DeviceContext_ClearState(s_ctx);
    }
    for (i = 0; i < BUCKETS; i++)
        while (s_pipe[i]) {
            Pipe *p = s_pipe[i];
            s_pipe[i] = p->next;
            pipe_release(p);
        }
    for (i = 0; i < D3D_SAMPLERS; i++)
        REL(s_samp[i]);
    for (i = 0; i < QUERIES; i++)
        REL(s_q[i].q);
    s_q0 = s_nq = 0;
    REL(s_vtx.b);
    REL(s_idx.b);
    REL(s_cbr.b);
    memset(&s_vtx, 0, sizeof s_vtx);
    memset(&s_idx, 0, sizeof s_idx);
    memset(&s_cbr, 0, sizeof s_cbr);
    REL(s_ucb);
    REL(s_bcb);
    REL(s_pcb);
    REL(s_stage);
    s_stage_w = s_stage_h = 0;
    if (s_ctx)
        ID3D11DeviceContext_Flush(s_ctx);
    REL(s_ctx1);
    REL(s_ctx);
    REL(s_dev);
    REL(s_factory);
    bound_forget();
    s_rec = s_lost = 0;
}

static HRESULT device_try(PFN_D3D11_CREATE_DEVICE create, IDXGIAdapter *ad, D3D_DRIVER_TYPE type, UINT flags)
{
    static const D3D_FEATURE_LEVEL lv[4] = {
        D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
    };
    HRESULT hr = create(ad, type, NULL, flags, lv, 4, D3D11_SDK_VERSION, &s_dev, NULL, &s_ctx);
    if (hr == E_INVALIDARG)                             /* (a runtime without 11.1) */
        hr = create(ad, type, NULL, flags, lv + 1, 3, D3D11_SDK_VERSION, &s_dev, NULL, &s_ctx);
    if (FAILED(hr) && (flags & D3D11_CREATE_DEVICE_DEBUG))      /* (no debug layer installed) */
        return device_try(create, ad, type, flags & ~(UINT)D3D11_CREATE_DEVICE_DEBUG);
    return hr;
}

static int device_make(char *gpu, int ngpu)
{
    const UINT flags = getenv("RR_D3D_DEBUG") ? D3D11_CREATE_DEVICE_DEBUG : 0;
    HMODULE m = LoadLibraryA("d3d11.dll");
    PFN_D3D11_CREATE_DEVICE create;
    D3D11_FEATURE_DATA_D3D11_OPTIONS op;
    IDXGIAdapter1 *ad;
    IDXGIFactory1 *f;
    UINT i, q;
    if (!m || !(create = (PFN_D3D11_CREATE_DEVICE)(void *)GetProcAddress(m, "D3D11CreateDevice")))
        return 0;
    if (!(f = d3d_factory()))
        return 0;
    for (i = 0; !s_dev && (ad = d3d_adapter(f, i, gpu, ngpu)) != NULL; i++) {
        if (gpu[0] && FAILED(device_try(create, (IDXGIAdapter *)ad, D3D_DRIVER_TYPE_UNKNOWN, flags)))
            s_dev = NULL;
        REL(ad);
    }
    if (!s_dev) {
        if (!OK(device_try(create, NULL, D3D_DRIVER_TYPE_WARP, flags))) {
            REL(f);
            return 0;
        }
        snprintf(gpu, (size_t)ngpu, "Windows' software device");
    }
    {   /* the factory the device itself came from: its swap chains are made there */
        IDXGIDevice *xd = NULL;
        IDXGIAdapter *xa = NULL;
        if (SUCCEEDED(ID3D11Device_QueryInterface(s_dev, &IID_IDXGIDevice, (void **)&xd))) {
            if (SUCCEEDED(IDXGIDevice_GetAdapter(xd, &xa))) {
                IDXGIAdapter_GetParent(xa, &IID_IDXGIFactory1, (void **)&s_factory);
                REL(xa);
            }
            REL(xd);
        }
    }
    if (s_factory)
        REL(f);
    else
        s_factory = f;
    s_sm4 = ID3D11Device_GetFeatureLevel(s_dev) < D3D_FEATURE_LEVEL_11_0;
    s_nsamples = 4;
    q = 0;
    if (FAILED(ID3D11Device_CheckMultisampleQualityLevels(s_dev, FMT, 4, &q)) || !q)
        s_nsamples = 1;
    q = 0;
    if (FAILED(ID3D11Device_CheckMultisampleQualityLevels(s_dev, DFMT, 4, &q)) || !q)
        s_nsamples = 1;
    memset(&op, 0, sizeof op);
    if (FAILED(ID3D11Device_CheckFeatureSupport(s_dev, D3D11_FEATURE_D3D11_OPTIONS, &op, sizeof op)) ||
        !op.ConstantBufferOffsetting || !op.MapNoOverwriteOnDynamicConstantBuffer ||
        FAILED(ID3D11DeviceContext_QueryInterface(s_ctx, &IID_ID3D11DeviceContext1, (void **)&s_ctx1)))
        s_ctx1 = NULL;
    return 1;
}

static int objects_make(void)
{
    int i;
    s_vtx.size = VTX_RING;
    s_vtx.bind = D3D11_BIND_VERTEX_BUFFER;
    s_idx.size = IDX_RING;
    s_idx.bind = D3D11_BIND_INDEX_BUFFER;
    if (!(s_vtx.b = buffer_new(s_vtx.size, D3D11_USAGE_DYNAMIC, s_vtx.bind, NULL)) ||
        !(s_idx.b = buffer_new(s_idx.size, D3D11_USAGE_DYNAMIC, s_idx.bind, NULL)))
        return 0;
    if (s_ctx1) {
        s_cbr.size = CB_RING;
        s_cbr.bind = D3D11_BIND_CONSTANT_BUFFER;
        if (!(s_cbr.b = buffer_new(s_cbr.size, D3D11_USAGE_DYNAMIC, s_cbr.bind, NULL)))
            REL(s_ctx1);                                /* (then without the ring) */
    }
    if (!(s_ucb = buffer_new(sizeof(RdrUniforms), D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, NULL)) ||
        !(s_bcb = buffer_new(sizeof s_b.bones, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, NULL)) ||
        !(s_pcb = buffer_new(sizeof(D3dRectParams), D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, NULL)))
        return 0;
    for (i = 0; i < D3D_SAMPLERS; i++) {                /* as d3d_sampler numbers them */
        D3D11_SAMPLER_DESC d;
        memset(&d, 0, sizeof d);
        d.Filter = D3D11_ENCODE_BASIC_FILTER(i >> 2 & 1, i >> 3 & 1, i >> 4 == 2, FALSE);
        d.AddressU = i & 1 ? D3D11_TEXTURE_ADDRESS_CLAMP : D3D11_TEXTURE_ADDRESS_WRAP;
        d.AddressV = i & 2 ? D3D11_TEXTURE_ADDRESS_CLAMP : D3D11_TEXTURE_ADDRESS_WRAP;
        d.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        d.MaxAnisotropy = 1;
        d.ComparisonFunc = D3D11_COMPARISON_NEVER;
        d.MaxLOD = i >> 4 ? D3D11_FLOAT32_MAX : 0.25f;  /* (0 would make every use a magnification) */
        if (!OK(ID3D11Device_CreateSamplerState(s_dev, &d, &s_samp[i])))
            return 0;
    }
    return 1;
}

static int d11_init(void *hwnd, char *gpu, int ngpu)
{
    s_lost = 0;
    memset(&s_swap, 0, sizeof s_swap);
    s_swap.hwnd = (HWND)hwnd;
    bound_forget();
    if (!device_make(gpu, ngpu) || !objects_make()) {
        d11_shutdown();
        return 0;
    }
    s_warm_stop = 0;
    if ((s_warm = CreateThread(NULL, 0, pipes_warm, NULL, 0, NULL)) != NULL)
        SetThreadPriority(s_warm, THREAD_PRIORITY_BELOW_NORMAL);
    return 1;
}

static int d11_lost(void) { return s_lost; }
static int d11_samples(void) { return s_nsamples; }
static int d11_max_size(void) { return s_sm4 ? 8192 : 16384; }

/* ---- a frame --------------------------------------------------------------------------------------- */
/* The answers the GPU has ready, oldest first; the rest wait for a later frame. */
static void queries_read(void)
{
    while (s_nq) {
        Query *q = &s_q[s_q0];
        UINT64 n = 0;
        const HRESULT hr = ID3D11DeviceContext_GetData(s_ctx, (ID3D11Asynchronous *)q->q, &n, sizeof n,
                                                       D3D11_ASYNC_GETDATA_DONOTFLUSH);
        if (hr == S_FALSE)
            return;
        if (hr == S_OK) {
            const float share = (float)n / q->total;
            *q->result = share > 1 ? 1 : share;
        } else if (d3d_removed(hr)) {
            s_lost = 1;
            return;
        }
        s_q0 = (s_q0 + 1) % QUERIES;
        s_nq--;
    }
}

static int d11_frame_begin(void)
{
    d3d_swap_wait(&s_swap);
    queries_read();
    if (s_lost)
        return 0;
    ID3D11DeviceContext_ClearState(s_ctx);
    bound_forget();
    ID3D11DeviceContext_VSSetConstantBuffers(s_ctx, 1, 1, &s_bcb);
    ID3D11DeviceContext_VSSetConstantBuffers(s_ctx, 2, 1, &s_pcb);
    ID3D11DeviceContext_PSSetConstantBuffers(s_ctx, 2, 1, &s_pcb);
    if (!s_ctx1) {
        ID3D11DeviceContext_VSSetConstantBuffers(s_ctx, 0, 1, &s_ucb);
        ID3D11DeviceContext_PSSetConstantBuffers(s_ctx, 0, 1, &s_ucb);
    }
    s_rec = 1;
    return 1;
}

static void set_topology(int topo)
{
    if (s_b.topo != topo) {
        ID3D11DeviceContext_IASetPrimitiveTopology(s_ctx, (D3D11_PRIMITIVE_TOPOLOGY)topo);
        s_b.topo = topo;
    }
}

/* A key's shaders and states with the draw's blend constant and stencil reference. */
static int set_pipe(const D3dPipeKey *pk, const float blend[4], int sref)
{
    const Pipe *p;
    if (!s_b.pk_ok || memcmp(&s_b.pk, pk, sizeof *pk)) {
        s_b.pipe = pipe_get(pk);
        s_b.pk = *pk;
        s_b.pk_ok = 1;
    }
    if (!(p = s_b.pipe))
        return 0;
    if (s_b.vs != p->vs) {
        ID3D11DeviceContext_VSSetShader(s_ctx, p->vs, NULL, 0);
        s_b.vs = p->vs;
    }
    if (!s_b.ps_ok || s_b.ps != p->ps) {
        ID3D11DeviceContext_PSSetShader(s_ctx, p->ps, NULL, 0);
        s_b.ps = p->ps;
        s_b.ps_ok = 1;
    }
    if (!s_b.il_ok || s_b.il != p->il) {
        ID3D11DeviceContext_IASetInputLayout(s_ctx, p->il);
        s_b.il = p->il;
        s_b.il_ok = 1;
    }
    if (s_b.bs != p->bs || (pk->k.blend && memcmp(s_b.blend, blend, sizeof s_b.blend))) {
        ID3D11DeviceContext_OMSetBlendState(s_ctx, p->bs, blend, 0xFFFFFFFFu);
        s_b.bs = p->bs;
        memcpy(s_b.blend, blend, sizeof s_b.blend);
    }
    if (s_b.ds != p->ds || (pk->k.stencil_test && s_b.sref != sref)) {
        ID3D11DeviceContext_OMSetDepthStencilState(s_ctx, p->ds, (UINT)sref);
        s_b.ds = p->ds;
        s_b.sref = sref;
    }
    if (s_b.rs != p->rs) {
        ID3D11DeviceContext_RSSetState(s_ctx, p->rs);
        s_b.rs = p->rs;
    }
    return 1;
}

static void set_texture(ID3D11ShaderResourceView *srv, int sampler)
{
    if (s_b.srv != srv) {
        ID3D11DeviceContext_PSSetShaderResources(s_ctx, 0, 1, &srv);
        s_b.srv = srv;
    }
    if (s_b.sampler != sampler) {
        ID3D11DeviceContext_PSSetSamplers(s_ctx, 0, 1, &s_samp[sampler]);
        s_b.sampler = sampler;
    }
}

static void set_area(const float vp[4], const int sc[4])
{
    if (!s_b.vp_ok || memcmp(s_b.vp, vp, sizeof s_b.vp)) {
        D3D11_VIEWPORT v;
        v.TopLeftX = vp[0];
        v.TopLeftY = vp[1];
        v.Width = vp[2];
        v.Height = vp[3];
        v.MinDepth = 0;
        v.MaxDepth = 1;
        ID3D11DeviceContext_RSSetViewports(s_ctx, 1, &v);
        memcpy(s_b.vp, vp, sizeof s_b.vp);
        s_b.vp_ok = 1;
    }
    if (!s_b.sc_ok || memcmp(s_b.sc, sc, sizeof s_b.sc)) {
        D3D11_RECT r;
        r.left = sc[0];
        r.top = sc[1];
        r.right = sc[0] + sc[2];
        r.bottom = sc[1] + sc[3];
        ID3D11DeviceContext_RSSetScissorRects(s_ctx, 1, &r);
        memcpy(s_b.sc, sc, sizeof s_b.sc);
        s_b.sc_ok = 1;
    }
}

/* One of the renderer's own rectangles over the viewport, on what is bound. */
static void quad(const D3dPipeKey *pk, const D3dRectParams *p, ID3D11ShaderResourceView *srv, const float vp[4],
                 const int sc[4], int sref)
{
    static const float none[4] = { 0, 0, 0, 0 };
    if (!set_pipe(pk, none, sref) || (p && !buffer_write(s_pcb, p, sizeof *p)))
        return;
    set_topology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    set_area(vp, sc);
    if (srv)
        set_texture(srv, D3D_SAMPLER_COPY);
    ID3D11DeviceContext_Draw(s_ctx, 4, 0);
}

static int set_uniforms(const RdrUniforms *u)
{
    if (s_ctx1) {
        /* bound in steps of 16 constants of 16 bytes */
        const UINT size = (sizeof *u + 255) & ~255u, num = size / 16;
        UINT off, first;
        void *p = ring_map(&s_cbr, size, 256, &off);
        if (!p)
            return 0;
        memcpy(p, u, sizeof *u);
        ring_done(&s_cbr);
        first = off / 16;
        ID3D11DeviceContext1_VSSetConstantBuffers1(s_ctx1, 0, 1, &s_cbr.b, &first, &num);
        ID3D11DeviceContext1_PSSetConstantBuffers1(s_ctx1, 0, 1, &s_cbr.b, &first, &num);
        return 1;
    }
    return buffer_write(s_ucb, u, sizeof *u);
}

static void d11_draw(const D3dCall *c)
{
    const RdrDraw *d = c->d;
    const Mesh11 *me = c->mesh ? (const Mesh11 *)c->mesh->gpu : NULL;
    const Tex11 *tex = (const Tex11 *)c->tex->gpu;
    UINT ni = 0, first = 0, off;
    uint8_t *p;
    if (!s_rec)
        return;
    if (!s_b.u_ok || !c->same_u)                        /* (first: the next draw may count on them) */
        s_b.u_ok = set_uniforms(d->u);
    if (!s_b.u_ok || !s_b.target || !tex || (c->mesh && !me) || !set_pipe(&c->pk, d->blend_const, d->stencil_ref))
        return;
    if (d->key.skinned && d->bones && (!s_b.bones_ok || memcmp(s_b.bones, d->bones, sizeof s_b.bones))) {
        if (!buffer_write(s_bcb, d->bones, sizeof s_b.bones))
            return;
        memcpy(s_b.bones, d->bones, sizeof s_b.bones);
        s_b.bones_ok = 1;
    }
    set_texture(tex->v, c->sampler);
    set_area(c->vp, c->sc);
    set_topology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    if (me) {
        if (s_b.mesh != c->mesh) {
            ID3D11Buffer *const b[2] = { me->v, me->skin };
            static const UINT stride[2] = { sizeof(GfxVtx), sizeof(GfxSkin) }, zero[2] = { 0, 0 };
            ID3D11DeviceContext_IASetVertexBuffers(s_ctx, 0, me->skin ? 2 : 1, b, stride, zero);
            if (me->idx)
                ID3D11DeviceContext_IASetIndexBuffer(s_ctx, me->idx, DXGI_FORMAT_R32_UINT, 0);
            s_b.mesh = c->mesh;
        }
        ni = d->idx ? 0 : c->mesh->nidx;
    } else {
        const UINT nskin = d->key.skinned && d->skin ? d->nv * (UINT)sizeof(GfxSkin) : 0;
        const UINT nvtx = d->nv * (UINT)sizeof(GfxVtx);
        static const UINT stride[2] = { sizeof(GfxVtx), sizeof(GfxSkin) };
        ID3D11Buffer *b[2];
        UINT at[2];
        if (!(p = (uint8_t *)ring_map(&s_vtx, nvtx + nskin, 4, &off)))
            return;
        memcpy(p, d->v, nvtx);
        if (nskin)
            memcpy(p + nvtx, d->skin, nskin);
        ring_done(&s_vtx);
        b[0] = b[1] = s_vtx.b;
        at[0] = off;
        at[1] = off + nvtx;
        ID3D11DeviceContext_IASetVertexBuffers(s_ctx, 0, nskin ? 2 : 1, b, stride, at);
        s_b.mesh = NULL;
    }
    if (d->idx) {
        if (!(p = (uint8_t *)ring_map(&s_idx, d->nidx * 4, 4, &off)))
            return;
        memcpy(p, d->idx, (size_t)d->nidx * 4);
        ring_done(&s_idx);
        ID3D11DeviceContext_IASetIndexBuffer(s_ctx, s_idx.b, DXGI_FORMAT_R32_UINT, 0);
        s_b.mesh = NULL;                                /* (its own indices are no longer bound) */
        first = off / 4;
        ni = d->nidx;
    }
    if (ni)
        ID3D11DeviceContext_DrawIndexed(s_ctx, ni, first, 0);
    else
        ID3D11DeviceContext_Draw(s_ctx, me ? c->mesh->nv : d->nv, 0);
}

static void d11_clear(D3dTarget *t, int flags, const float rgba[4], int stencil, float depth, const int sc[4], int whole)
{
    const float vp[4] = { 0, 0, (float)t->pw, (float)t->ph };
    Target11 *g = (Target11 *)t->gpu;
    D3dRectParams p;
    D3dPipeKey pk;
    if (!s_rec || !g)
        return;
    d11_set_target(t);
    if (!g->dsv)
        flags &= ~(GFX_CLEAR_DEPTH | GFX_CLEAR_STENCIL);
    if (!flags)
        return;
    if (whole) {
        const UINT ds = (flags & GFX_CLEAR_DEPTH ? D3D11_CLEAR_DEPTH : 0) |
                        (flags & GFX_CLEAR_STENCIL ? D3D11_CLEAR_STENCIL : 0);
        if (flags & GFX_CLEAR_COLOR)
            ID3D11DeviceContext_ClearRenderTargetView(s_ctx, g->rtv, rgba);
        if (ds)
            ID3D11DeviceContext_ClearDepthStencilView(s_ctx, g->dsv, ds, depth, (UINT8)stencil);
        return;
    }
    memset(&p, 0, sizeof p);
    memcpy(p.color, rgba, sizeof p.color);
    p.depth = depth;
    d3d_rect_key(&pk, D3D_PIPE_FILL, t->samples, t->depth, flags);
    quad(&pk, &p, NULL, vp, sc, stencil);
}

static void d11_visibility(D3dTarget *t, const int r[4], float depth, float total, float *result)
{
    const float vp[4] = { (float)r[0], (float)r[1], (float)r[2], (float)r[3] };
    const int sc[4] = { 0, 0, t->pw, t->ph };
    D3dRectParams p;
    D3dPipeKey pk;
    Query *q;
    if (!s_rec || !t->gpu || s_nq >= QUERIES)
        return;
    q = &s_q[(s_q0 + s_nq) % QUERIES];
    if (!q->q) {
        D3D11_QUERY_DESC d;
        memset(&d, 0, sizeof d);
        d.Query = D3D11_QUERY_OCCLUSION;
        if (!OK(ID3D11Device_CreateQuery(s_dev, &d, &q->q)))
            return;
    }
    d11_set_target(t);
    memset(&p, 0, sizeof p);
    p.depth = depth;
    d3d_rect_key(&pk, D3D_PIPE_COUNT, t->samples, t->depth, 0);
    ID3D11DeviceContext_Begin(s_ctx, (ID3D11Asynchronous *)q->q);
    quad(&pk, &p, NULL, vp, sc, 0);
    ID3D11DeviceContext_End(s_ctx, (ID3D11Asynchronous *)q->q);
    q->result = result;
    q->total = total;
    s_nq++;
}

static void d11_frame_end(D3dTarget *screen, const D3dPicture *pic)
{
    HRESULT hr;
    int show;
    if (!s_rec)
        return;
    show = pic->show && screen->tex->gpu && swap_ready(pic->win_w, pic->win_h) && d3d_swap_visible(&s_swap);
    if (show && screen->pw == pic->win_w && screen->ph == pic->win_h) {
        /* pixel for pixel: straight into the window's buffer, no pass over the screen between */
        resolve((Target11 *)screen->gpu, s_back_t);
    } else if (show) {                                  /* a window larger than the device can draw */
        const float vp[4] = { 0, 0, (float)pic->win_w, (float)pic->win_h };
        const int sc[4] = { 0, 0, pic->win_w, pic->win_h };
        D3dPipeKey pk;
        if (screen->dirty)
            d11_target_resolve(screen);
        d3d_rect_key(&pk, D3D_PIPE_COPY, 1, 0, 0);
        ID3D11DeviceContext_OMSetRenderTargets(s_ctx, 1, &s_back, NULL);
        s_b.target = NULL;
        quad(&pk, NULL, ((Tex11 *)screen->tex->gpu)->v, vp, sc, 0);
    }
    s_rec = 0;
    if (show) {
        if (!d3d_swap_present(&s_swap, pic->vsync))
            s_lost = 1;
    } else {
        ID3D11DeviceContext_Flush(s_ctx);               /* the frame goes to the GPU all the same */
    }
    if (FAILED(hr = ID3D11Device_GetDeviceRemovedReason(s_dev))) {
        s_lost = 1;
        fprintf(stderr, "rdr_d3d11: device lost: 0x%08lx\n", (unsigned long)hr);
    }
}

/* What a target holds, read back between frames: it waits for the GPU. */
static int d11_read(D3dTarget *t, uint32_t *rgba)
{
    Tex11 *x = (Tex11 *)t->tex->gpu;
    D3D11_MAPPED_SUBRESOURCE m;
    int y;
    if (!x || !t->gpu || s_rec || s_lost)
        return 0;
    if (t->dirty)
        d11_target_resolve(t);
    if (!s_stage || s_stage_w != t->pw || s_stage_h != t->ph) {
        D3D11_TEXTURE2D_DESC d;
        REL(s_stage);
        memset(&d, 0, sizeof d);
        d.Width = (UINT)t->pw;
        d.Height = (UINT)t->ph;
        d.MipLevels = d.ArraySize = 1;
        d.Format = FMT;
        d.SampleDesc.Count = 1;
        d.Usage = D3D11_USAGE_STAGING;
        d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        if (!OK(ID3D11Device_CreateTexture2D(s_dev, &d, NULL, &s_stage)))
            return 0;
        s_stage_w = t->pw;
        s_stage_h = t->ph;
    }
    ID3D11DeviceContext_CopyResource(s_ctx, (ID3D11Resource *)s_stage, (ID3D11Resource *)x->t);
    if (!OK(ID3D11DeviceContext_Map(s_ctx, (ID3D11Resource *)s_stage, 0, D3D11_MAP_READ, 0, &m)))
        return 0;
    for (y = 0; y < t->ph; y++)
        memcpy(rgba + (size_t)y * (size_t)t->pw, (const uint8_t *)m.pData + (size_t)y * m.RowPitch, (size_t)t->pw * 4);
    ID3D11DeviceContext_Unmap(s_ctx, (ID3D11Resource *)s_stage, 0);
    return 1;
}

const D3dApi rdr_d3d11_api = {
    "Direct3D 11", d11_init, d11_shutdown, d11_lost, d11_samples, d11_max_size, d11_tex_new, d11_tex_update,
    d11_tex_free, d11_mesh_new, d11_mesh_free, d11_target_new, d11_target_free, d11_target_resolve, d11_frame_begin,
    d11_set_target, d11_clear, d11_draw, d11_visibility, d11_frame_end, d11_read,
};
