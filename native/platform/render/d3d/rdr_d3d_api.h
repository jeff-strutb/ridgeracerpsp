/* rdr_d3d_api.h: the two Direct3D renderers behind rdr.h on Windows.
 *
 *   rdr_d3d.c     every function of rdr.h; picks Direct3D 12 or 11 at the start and again if the
 *                 device is lost; owns the textures, meshes and targets (with a copy in memory of
 *                 what was loaded into them, so that a new device can be given all of it again)
 *                 and works out what both renderers need: sizes in pixels, scissors, pipeline keys
 *   d3d_shader.c  the HLSL (rdr_hlsl.h) compiled per variant, kept in memory and on disk
 *   d3d_swap.c    the window's swap chain, the same for both
 *   rdr_d3d12.c   Direct3D 12
 *   rdr_d3d11.c   Direct3D 11
 *
 * RR_D3D=11 or 12 in the environment asks for one; RR_D3D_DEBUG=1 turns the debug layer on.
 * Direct3D 11, 12, DXGI and the shader compiler are loaded at run time. */
#ifndef RR_RDR_D3D_API_H
#define RR_RDR_D3D_API_H

#include "../rdr.h"

/* ---- what rdr_d3d.c owns; gpu is the renderer's own part ---- */
typedef struct D3dTarget D3dTarget;

typedef struct D3dTex {
    int live;
    int w, h, levels;
    uint32_t *level[GFX_MAX_LEVELS];    /* NULL for a target's texture */
    D3dTarget *target;                  /* the target whose picture this is, or NULL */
    void *gpu;
} D3dTex;

typedef struct D3dMesh {
    int live;
    GfxVtx *v;
    GfxSkin *skin;                      /* or NULL */
    uint32_t *idx;                      /* or NULL */
    uint32_t nv, nidx;
    void *gpu;
} D3dMesh;

/* What is drawn goes to a drawing surface (multisampled unless fixed, with depth and stencil if
   asked for); resolve copies it to tex, which can be sampled. */
struct D3dTarget {
    int live;
    int w, h, fixed, depth;             /* in the game's pixels; 0, 0: the screen's size and shape */
    float gw, gh;                       /* the size its coordinates run to: w, h or the view's */
    int pw, ph;                         /* in real pixels */
    int samples;
    int plain;                          /* there was no memory to multisample it at this size */
    int dirty;                          /* drawn to since the last resolve */
    D3dTex *tex;
    RdrTex tex_id;
    void *gpu;
};

/* ---- pipelines ---- */
enum {                                  /* D3dPipeKey.kind */
    D3D_PIPE_DRAW,                      /* the game's: k is meaningful */
    D3D_PIPE_FILL,                      /* a cleared rectangle (Direct3D 11 clears only whole
                                           surfaces): k's masks say what is cleared */
    D3D_PIPE_COPY,                      /* a texture over the viewport */
    D3D_PIPE_COUNT                      /* the rectangle of rdr_visibility: depth test only */
};

/* Compared as bytes. Every kind has its fixed state in k. */
typedef struct D3dPipeKey {
    RdrKey k;
    uint8_t kind;
    uint8_t samples;                    /* of the drawing surface */
    uint8_t depth;                      /* the surface has a depth and stencil buffer */
    uint8_t dual;                       /* the shader's second colour output is used */
} D3dPipeKey;

/* Compiled shaders for a key: they belong to the cache and stay valid. */
typedef struct D3dCode { const void *p; size_t n; } D3dCode;
/* sm4: for a device without shader model 5. 1 on success; ps->n is 0 when the key needs none. */
int  d3d_shaders(const D3dPipeKey *k, int sm4, D3dCode *vs, D3dCode *ps);
/* The caches, read from the save folder and let go. d3d_known gives the pipelines of earlier runs,
   which a renderer makes ahead on a thread of its own; d3d_know adds one for the next run. */
void d3d_shaders_open(void);
void d3d_shaders_close(void);
int  d3d_known(int i, D3dPipeKey *k);   /* 0: no more */
void d3d_know(const D3dPipeKey *k);

/* The fixed state of a key, in the numbers Direct3D 11 and 12 share (D3D11_BLEND_x equals
   D3D12_BLEND_x, and so on for comparisons, stencil operations, culling and write masks). */
typedef struct D3dState {
    uint8_t blend, src, dst, op, src_a, dst_a, op_a, mask;
    uint8_t ztest, zwrite, zfunc;
    uint8_t stest, sread, swrite, sfunc, sfail, zfail, zpass;
    uint8_t cull, clip;
} D3dState;
void d3d_state(const D3dPipeKey *k, D3dState *s);
/* the key of one of the renderer's own rectangles on a surface; flags: GFX_CLEAR_* for a fill */
void d3d_rect_key(D3dPipeKey *k, int kind, int samples, int depth, int flags);

static inline uint64_t d3d_hash(const void *p, size_t n, uint64_t h)    /* FNV-1a; h: 0 to start */
{
    const uint8_t *b = (const uint8_t *)p;
    h = h ? h : 0xcbf29ce484222325ull;
    while (n--)
        h = (h ^ *b++) * 0x100000001b3ull;
    return h;
}

/* The constants of the renderer's own rectangles: cbuffer P of rdr_hlsl.h. */
typedef struct D3dRectParams {
    float color[4];
    float depth, pad[3];
} D3dRectParams;

/* ---- samplers: every combination, numbered ---- */
enum { D3D_SAMPLERS = 48, D3D_SAMPLER_COPY = 1 | 2 | 4 | 8 };   /* clamped, linear, no mips */
static inline int d3d_sampler(const RdrSampler *s)
{
    int mip = s->mip > 2 ? 2 : s->mip;
    return (s->clamp_u != 0) | (s->clamp_v != 0) << 1 | (s->min_linear != 0) << 2 |
           (s->mag_linear != 0) << 3 | mip << 4;
}

/* ---- one draw, resolved ---- */
typedef struct D3dCall {
    D3dPipeKey pk;
    const RdrDraw *d;
    const D3dMesh *mesh;                /* or NULL: d->v */
    const D3dTex *tex;                  /* never NULL: a white texel when there is none */
    int sampler;
    float vp[4];                        /* the viewport and scissor in pixels: x, y, w, h */
    int sc[4];
    int same_u;                         /* the uniforms are those of the last draw */
} D3dCall;

typedef struct D3dPicture {             /* the frame in the window: it fills all of it */
    int win_w, win_h;
    int w, h;                           /* the screen's size: the window's, unless the device cannot */
    int show;                           /* 0: nothing to present to (minimised, no window) */
    int vsync;
} D3dPicture;

typedef struct D3dApi {
    const char *name;
    int  (*init)(void *hwnd, char *gpu, int ngpu);  /* gpu: the adapter's name, out */
    void (*shutdown)(void);
    int  (*lost)(void);                 /* the device is gone: shut down and start again */
    int  (*samples)(void);              /* per pixel of a multisampled surface: 4 (1: it cannot) */
    int  (*max_size)(void);             /* the largest side of a texture or target */
    int  (*tex_new)(D3dTex *t);         /* from t->level */
    void (*tex_update)(D3dTex *t, int level);
    void (*tex_free)(D3dTex *t);
    int  (*mesh_new)(D3dMesh *m);
    void (*mesh_free)(D3dMesh *m);
    /* the target at pw x ph pixels; one that exists already is replaced, its picture scaled into
       the new one (only inside a frame) */
    int  (*target_new)(D3dTarget *t);
    void (*target_free)(D3dTarget *t);
    void (*target_resolve)(D3dTarget *t);
    int  (*frame_begin)(void);
    void (*set_target)(D3dTarget *t);
    /* flags: GFX_CLEAR_*; sc in pixels, whole when that is all of the target */
    void (*clear)(D3dTarget *t, int flags, const float rgba[4], int stencil, float depth,
                  const int sc[4], int whole);
    void (*draw)(const D3dCall *c);
    /* a rectangle in pixels counted against the depth buffer; total samples make a share of 1 */
    void (*visibility)(D3dTarget *t, const int r[4], float depth, float total, float *result);
    void (*frame_end)(D3dTarget *screen, const D3dPicture *pic);
    int  (*read)(D3dTarget *t, uint32_t *rgba);     /* what t holds; waits for the GPU */
} D3dApi;

extern const D3dApi rdr_d3d12_api, rdr_d3d11_api;

#endif
