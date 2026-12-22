/* rdr_d3d12.c: the Direct3D 12 renderer, the first choice on Windows (rdr_d3d.c chooses).
 *
 * Three frames in flight. Each has its command allocators and an arena of upload memory, mapped
 * for good, from which the frame's vertices, indices, constants and texture data are taken; an
 * arena grows by blocks when a frame needs more and is reused once the GPU has finished with the
 * frame. What is freed waits in the frame's list until then too.
 *
 * Uploads that no earlier draw of the frame can see go into a command list of their own that runs
 * before the frame's; a texture changed after it has been drawn with in the same frame is changed
 * in the frame's list, in its place. Small textures share heaps cut into equal slots, meshes share
 * buffers of 4 MB. Every texture has its descriptor in one heap the shaders see, every sampler in
 * another, so a draw names both with two numbers. Pipelines are made when first needed and, for
 * the keys of earlier runs, on a thread of their own at the start. */
#define COBJMACROS
#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <d3d12.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rdr_d3d_api.h"
#include "d3d_swap.h"

#define NF          3                                   /* frames in flight */
#define FMT         DXGI_FORMAT_R8G8B8A8_UNORM
#define DFMT        DXGI_FORMAT_D32_FLOAT_S8X24_UINT
#define SAMPLES     4
#define BLOCK       ((UINT64)4 << 20)                   /* an arena grows by this */
#define PAGE        ((UINT64)4 << 20)                   /* a buffer that meshes share */
#define POOL_HEAP   (4u << 20)                          /* a heap that small textures share */
#define NCLS        5
#define SRVS        32768
#define SURFACES    256                                 /* targets, and the window's buffers */
#define QUERIES     128                                 /* rdr_visibility calls of one frame */
#define BUCKETS     1024

#define REL(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = NULL; } } while (0)

typedef struct Block { ID3D12Resource *res; uint8_t *map; D3D12_GPU_VIRTUAL_ADDRESS gpu; UINT64 size; } Block;

typedef struct Mem {                                    /* a piece of the frame's arena */
    uint8_t *p;
    D3D12_GPU_VIRTUAL_ADDRESS gpu;
    ID3D12Resource *res;
    UINT64 off;
} Mem;

enum { DEAD_OBJECT, DEAD_SRV, DEAD_POOL, DEAD_RANGE };
typedef struct Dead {
    int what, a;                                        /* a: descriptor, pool class or page */
    IUnknown *obj;
    UINT64 off, size;
} Dead;

typedef struct Query { float *result; float total; } Query;

typedef struct Frame {
    ID3D12CommandAllocator *alloc, *up_alloc;
    Block *blocks;
    int nblocks, cur;
    UINT64 used;                                        /* of blocks[cur] */
    UINT64 fence;                                       /* signalled when the GPU is done with it */
    Dead *dead;
    int ndead, capdead;
    Query q[QUERIES];
    int nq;
} Frame;

typedef struct Pool { ID3D12Heap **heaps; int nheaps; uint32_t *free; int nfree, capfree; } Pool;
static const UINT64 k_cls[NCLS] = { 4096, 8192, 16384, 32768, 65536 };

typedef struct Range { UINT64 off, size; } Range;
typedef struct Page {
    ID3D12Resource *res;
    D3D12_GPU_VIRTUAL_ADDRESS gpu;
    UINT64 size;
    Range *free;                                        /* by offset, never touching one another */
    int nfree, capfree;
    int touched;                                        /* written to in the pending uploads */
} Page;

typedef struct Tex12 {
    ID3D12Resource *res;
    int cls;                                            /* its pool, or -1: memory of its own */
    uint32_t slot;
    int srv;
    UINT64 seen;                                        /* the last frame that drew with it */
} Tex12;

typedef struct Mesh12 {
    int page;
    UINT64 off, size;
    D3D12_VERTEX_BUFFER_VIEW vb[2];
    D3D12_INDEX_BUFFER_VIEW ib;
} Mesh12;

typedef struct Target12 {
    ID3D12Resource *ms, *ds;                            /* the drawing surface; its depth, or NULL */
    int surf;                                           /* its place in the RTV and DSV heaps */
    int samples;
    int fresh;                                          /* made, not cleared yet */
} Target12;

typedef struct Pipe { struct Pipe *next; D3dPipeKey k; ID3D12PipelineState *pso; } Pipe;

static PFN_D3D12_CREATE_DEVICE            p_create;
static PFN_D3D12_SERIALIZE_ROOT_SIGNATURE p_serialize;

static IDXGIFactory1             *s_factory;
static ID3D12Device              *s_dev;
static ID3D12CommandQueue        *s_queue;
static ID3D12Fence               *s_fence;
static HANDLE                     s_event;
static UINT64                     s_fval;
static Frame                      s_frame[NF];
static int                        s_cur, s_open;        /* the frame being made; ready to be filled */
static UINT64                     s_number = 1;         /* counts frames, for Tex12.seen */
static ID3D12GraphicsCommandList *s_list, *s_up, *s_once;
static ID3D12CommandAllocator    *s_once_alloc;
static int                        s_rec, s_up_rec;      /* the lists are being recorded */
static int                        s_lost;

static ID3D12RootSignature       *s_rs;
static Pipe                      *s_pipe[BUCKETS];
static SRWLOCK                    s_pipe_lock = SRWLOCK_INIT;
static HANDLE                     s_warm;
static volatile LONG              s_warm_stop;

static ID3D12DescriptorHeap      *s_srvh, *s_samph, *s_rtvh, *s_dsvh;
static D3D12_CPU_DESCRIPTOR_HANDLE s_srv_cpu, s_rtv_cpu, s_dsv_cpu;
static D3D12_GPU_DESCRIPTOR_HANDLE s_srv_gpu, s_samp_gpu;
static UINT                       s_srv_inc, s_samp_inc, s_rtv_inc, s_dsv_inc;
static int                       *s_srv_free, s_nsrv_free;
static uint8_t                    s_surf_used[SURFACES];

static Pool                       s_pool[NCLS];
static Page                      *s_page;
static int                        s_npage;

static ID3D12QueryHeap           *s_qheap;
static ID3D12Resource            *s_qread;
static const UINT64              *s_qmap;

static D3dSwap                    s_swap;
static ID3D12Resource            *s_back[D3D_BACKS];

static ID3D12Resource            *s_read;
static UINT64                     s_read_size;

/* what the frame's list has bound */
static struct {
    D3dTarget *target;
    D3dPipeKey pk;
    ID3D12PipelineState *pso;
    int pk_ok, u_ok, bones_ok;
    int srv, sampler, topo;
    float vp[4];
    int sc[4];
    int vp_ok, sc_ok;
    float blend[4];
    int blend_ok, sref;
    const D3dMesh *mesh;
    float bones[RDR_MAX_BONES][16];
} s_b;

static int ok12(HRESULT hr, const char *what)
{
    if (SUCCEEDED(hr))
        return 1;
    if (d3d_removed(hr))
        s_lost = 1;
    fprintf(stderr, "rdr_d3d12: %s: 0x%08lx\n", what, (unsigned long)hr);
    return 0;
}
#define OK(x) ok12((x), #x)

static D3D12_CPU_DESCRIPTOR_HANDLE cpu_at(D3D12_CPU_DESCRIPTOR_HANDLE h, int i, UINT inc)
{
    h.ptr += (SIZE_T)i * inc;
    return h;
}

static D3D12_GPU_DESCRIPTOR_HANDLE gpu_at(D3D12_GPU_DESCRIPTOR_HANDLE h, int i, UINT inc)
{
    h.ptr += (UINT64)i * inc;
    return h;
}

static void barrier(ID3D12GraphicsCommandList *l, ID3D12Resource *r, D3D12_RESOURCE_STATES from,
                    D3D12_RESOURCE_STATES to)
{
    D3D12_RESOURCE_BARRIER b;
    memset(&b, 0, sizeof b);
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = from;
    b.Transition.StateAfter = to;
    ID3D12GraphicsCommandList_ResourceBarrier(l, 1, &b);
}

static ID3D12Resource *buffer_new(D3D12_HEAP_TYPE type, UINT64 size, D3D12_RESOURCE_STATES state)
{
    D3D12_HEAP_PROPERTIES hp;
    D3D12_RESOURCE_DESC d;
    ID3D12Resource *r = NULL;
    memset(&hp, 0, sizeof hp);
    hp.Type = type;
    memset(&d, 0, sizeof d);
    d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    d.Width = size;
    d.Height = d.DepthOrArraySize = d.MipLevels = 1;
    d.SampleDesc.Count = 1;
    d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (!OK(ID3D12Device_CreateCommittedResource(s_dev, &hp, D3D12_HEAP_FLAG_NONE, &d, state, NULL,
                                                 &IID_ID3D12Resource, (void **)&r)))
        return NULL;
    return r;
}

/* ---- fences and frames ------------------------------------------------------------- */
static void fence_wait(UINT64 v)
{
    if (!v || ID3D12Fence_GetCompletedValue(s_fence) >= v)
        return;
    if (!OK(ID3D12Fence_SetEventOnCompletion(s_fence, v, s_event)))
        return;
    /* a device that is taken away completes its fences; the timeout is for one that does not */
    while (WaitForSingleObject(s_event, 2000) == WAIT_TIMEOUT)
        if (FAILED(ID3D12Device_GetDeviceRemovedReason(s_dev))) {
            s_lost = 1;
            return;
        }
}

static void gpu_idle(void)
{
    if (!s_queue || !s_fence)
        return;
    ID3D12CommandQueue_Signal(s_queue, s_fence, ++s_fval);
    fence_wait(s_fval);
}

static void page_give(Page *p, UINT64 off, UINT64 size);

static void dead_bury(Dead *d)
{
    switch (d->what) {
    case DEAD_OBJECT:
        REL(d->obj);
        break;
    case DEAD_SRV:
        s_srv_free[s_nsrv_free++] = d->a;
        break;
    case DEAD_POOL:
        s_pool[d->a].free[s_pool[d->a].nfree++] = (uint32_t)d->off;
        break;
    case DEAD_RANGE:
        page_give(&s_page[d->a], d->off, d->size);
        break;
    }
}

/* The answers of a frame the GPU has finished. */
static void queries_read(Frame *f)
{
    const UINT64 *v = s_qmap + (f - s_frame) * QUERIES;
    int i;
    for (i = 0; i < f->nq; i++) {
        float share = (float)v[i] / f->q[i].total;
        *f->q[i].result = share > 1 ? 1 : share;
    }
    f->nq = 0;
}

/* The frame about to be filled, once the GPU has finished with its last use. */
static void frame_open(void)
{
    Frame *f = &s_frame[s_cur];
    int i;
    if (s_open)
        return;
    fence_wait(f->fence);
    queries_read(f);
    for (i = 0; i < f->ndead; i++)
        dead_bury(&f->dead[i]);
    f->ndead = 0;
    f->cur = 0;
    f->used = 0;
    ID3D12CommandAllocator_Reset(f->alloc);
    ID3D12CommandAllocator_Reset(f->up_alloc);
    s_open = 1;
}

/* Something the frames in flight may still use, let go after this one. */
static void dead_add(int what, int a, void *obj, UINT64 off, UINT64 size)
{
    Frame *f;
    Dead *d;
    frame_open();
    f = &s_frame[s_cur];
    if (f->ndead == f->capdead) {
        f->capdead = f->capdead ? f->capdead * 2 : 256;
        f->dead = (Dead *)realloc(f->dead, sizeof *f->dead * (size_t)f->capdead);
    }
    d = &f->dead[f->ndead++];
    d->what = what;
    d->a = a;
    d->obj = (IUnknown *)obj;
    d->off = off;
    d->size = size;
}

/* The frame's commands, its uploads first, to the GPU; the next frame comes next. */
static void submit(void)
{
    ID3D12CommandList *l[2];
    UINT n = 0;
    int i;
    if (s_up_rec) {
        for (i = 0; i < s_npage; i++)
            if (s_page[i].touched) {
                barrier(s_up, s_page[i].res, D3D12_RESOURCE_STATE_COPY_DEST,
                        D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER | D3D12_RESOURCE_STATE_INDEX_BUFFER);
                s_page[i].touched = 0;
            }
        if (OK(ID3D12GraphicsCommandList_Close(s_up)))
            l[n++] = (ID3D12CommandList *)s_up;
        s_up_rec = 0;
    }
    if (s_rec) {
        if (OK(ID3D12GraphicsCommandList_Close(s_list)))
            l[n++] = (ID3D12CommandList *)s_list;
        s_rec = 0;
    }
    if (n)
        ID3D12CommandQueue_ExecuteCommandLists(s_queue, n, l);
    ID3D12CommandQueue_Signal(s_queue, s_fence, ++s_fval);
    s_frame[s_cur].fence = s_fval;
    s_cur = (s_cur + 1) % NF;
    s_open = 0;
    s_number++;
}

/* Memory the CPU writes and this frame reads. */
static int mem_take(UINT64 size, UINT64 align, Mem *m)
{
    Frame *f;
    Block *b;
    UINT64 off;
    frame_open();
    f = &s_frame[s_cur];
    for (;;) {
        if (f->cur < f->nblocks) {
            b = &f->blocks[f->cur];
            off = (f->used + align - 1) & ~(align - 1);
            if (off + size <= b->size)
                break;
            if (f->cur + 1 < f->nblocks && f->blocks[f->cur + 1].size >= size) {
                f->cur++;
                f->used = 0;
                continue;
            }
        }
        /* a new block after the current one */
        {
            Block n;
            void *map = NULL;
            int at = f->nblocks ? f->cur + 1 : 0;
            n.size = size > BLOCK ? (size + 0xFFFF) & ~(UINT64)0xFFFF : BLOCK;
            if (!(n.res = buffer_new(D3D12_HEAP_TYPE_UPLOAD, n.size, D3D12_RESOURCE_STATE_GENERIC_READ)))
                return 0;
            if (!OK(ID3D12Resource_Map(n.res, 0, NULL, &map))) {
                REL(n.res);
                return 0;
            }
            n.map = (uint8_t *)map;
            n.gpu = ID3D12Resource_GetGPUVirtualAddress(n.res);
            f->blocks = (Block *)realloc(f->blocks, sizeof *f->blocks * (size_t)(f->nblocks + 1));
            memmove(f->blocks + at + 1, f->blocks + at, sizeof *f->blocks * (size_t)(f->nblocks - at));
            f->blocks[at] = n;
            f->nblocks++;
            f->cur = at;
            f->used = 0;
        }
    }
    m->p = b->map + off;
    m->gpu = b->gpu + off;
    m->res = b->res;
    m->off = off;
    f->used = off + size;
    return 1;
}

static void up_begin(void)
{
    if (s_up_rec)
        return;
    frame_open();
    ID3D12GraphicsCommandList_Reset(s_up, s_frame[s_cur].up_alloc, NULL);
    s_up_rec = 1;
}

/* ---- textures ---------------------------------------------------------------------- */
static int pool_take(int c, ID3D12Heap **heap, UINT64 *off, uint32_t *slot)
{
    Pool *p = &s_pool[c];
    uint32_t s;
    if (!p->nfree) {
        D3D12_HEAP_DESC hd;
        ID3D12Heap *h;
        int n = (int)(POOL_HEAP / k_cls[c]), i;
        memset(&hd, 0, sizeof hd);
        hd.SizeInBytes = POOL_HEAP;
        hd.Properties.Type = D3D12_HEAP_TYPE_DEFAULT;
        hd.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
        hd.Flags = D3D12_HEAP_FLAG_ALLOW_ONLY_NON_RT_DS_TEXTURES;
        if (!OK(ID3D12Device_CreateHeap(s_dev, &hd, &IID_ID3D12Heap, (void **)&h)))
            return 0;
        p->heaps = (ID3D12Heap **)realloc(p->heaps, sizeof *p->heaps * (size_t)(p->nheaps + 1));
        p->capfree += n;                                /* room for every slot there is */
        p->free = (uint32_t *)realloc(p->free, sizeof *p->free * (size_t)p->capfree);
        for (i = n - 1; i >= 0; i--)
            p->free[p->nfree++] = (uint32_t)p->nheaps << 16 | (uint32_t)i;
        p->heaps[p->nheaps++] = h;
    }
    s = p->free[--p->nfree];
    *heap = p->heaps[s >> 16];
    *off = (UINT64)(s & 0xFFFF) * k_cls[c];
    *slot = s;
    return 1;
}

static void tex_drop(Tex12 *t)
{
    if (t->res)
        dead_add(DEAD_OBJECT, 0, t->res, 0, 0);
    if (t->cls >= 0)                                    /* (after the object that lies in it) */
        dead_add(DEAD_POOL, t->cls, NULL, t->slot, 0);
    if (t->srv >= 0)
        dead_add(DEAD_SRV, t->srv, NULL, 0, 0);
    memset(t, 0, sizeof *t);
    t->cls = t->srv = -1;
}

static int srv_make(Tex12 *t, int levels)
{
    D3D12_SHADER_RESOURCE_VIEW_DESC sd;
    if (!s_nsrv_free) {
        fprintf(stderr, "rdr_d3d12: more than %d textures\n", SRVS);
        return 0;
    }
    t->srv = s_srv_free[--s_nsrv_free];
    memset(&sd, 0, sizeof sd);
    sd.Format = FMT;
    sd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sd.Texture2D.MipLevels = (UINT)levels;
    ID3D12Device_CreateShaderResourceView(s_dev, t->res, &sd, cpu_at(s_srv_cpu, t->srv, s_srv_inc));
    return 1;
}

/* One level's texels, into a texture in the copy destination state. */
static int level_copy(ID3D12GraphicsCommandList *l, ID3D12Resource *res, int level, int w, int h,
                      const uint32_t *rgba)
{
    D3D12_TEXTURE_COPY_LOCATION src, dst;
    UINT pitch = ((UINT)w * 4 + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1) & ~(UINT)(D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1);
    Mem m;
    int y;
    if (!mem_take((UINT64)pitch * (UINT64)h, D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT, &m))
        return 0;
    for (y = 0; y < h; y++)
        memcpy(m.p + (size_t)y * pitch, rgba + (size_t)y * (size_t)w, (size_t)w * 4);
    memset(&src, 0, sizeof src);
    src.pResource = m.res;
    src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    src.PlacedFootprint.Offset = m.off;
    src.PlacedFootprint.Footprint.Format = FMT;
    src.PlacedFootprint.Footprint.Width = (UINT)w;
    src.PlacedFootprint.Footprint.Height = (UINT)h;
    src.PlacedFootprint.Footprint.Depth = 1;
    src.PlacedFootprint.Footprint.RowPitch = pitch;
    memset(&dst, 0, sizeof dst);
    dst.pResource = res;
    dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dst.SubresourceIndex = (UINT)level;
    ID3D12GraphicsCommandList_CopyTextureRegion(l, &dst, 0, 0, 0, &src, NULL);
    return 1;
}

static int level_size(int n, int level)
{
    n >>= level;
    return n > 0 ? n : 1;
}

static void d12_tex_free(D3dTex *tx)
{
    Tex12 *t = (Tex12 *)tx->gpu;
    if (!t)
        return;
    tex_drop(t);
    free(t);
    tx->gpu = NULL;
}

static int d12_tex_new(D3dTex *tx)
{
    Tex12 *t = (Tex12 *)calloc(1, sizeof *t);
    D3D12_RESOURCE_DESC d;
    D3D12_RESOURCE_ALLOCATION_INFO ai;
    int c, i;
    if (!t)
        return 0;
    t->cls = t->srv = -1;
    tx->gpu = t;
    memset(&d, 0, sizeof d);
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    d.Alignment = D3D12_SMALL_RESOURCE_PLACEMENT_ALIGNMENT;
    d.Width = (UINT64)tx->w;
    d.Height = (UINT)tx->h;
    d.DepthOrArraySize = 1;
    d.MipLevels = (UINT16)tx->levels;
    d.Format = FMT;
    d.SampleDesc.Count = 1;
    d.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    c = NCLS;
    if ((UINT64)tx->w * (UINT64)tx->h * 4 <= 65536) {   /* small enough to share a heap */
        s_dev->lpVtbl->GetResourceAllocationInfo(s_dev, &ai, 0, 1, &d);
        if (ai.Alignment == D3D12_SMALL_RESOURCE_PLACEMENT_ALIGNMENT)
            for (c = 0; c < NCLS; c++)
                if (ai.SizeInBytes <= k_cls[c])
                    break;
    }
    if (c < NCLS) {
        ID3D12Heap *heap;
        UINT64 off;
        if (!pool_take(c, &heap, &off, &t->slot))
            goto fail;
        t->cls = c;
        if (!OK(ID3D12Device_CreatePlacedResource(s_dev, heap, off, &d, D3D12_RESOURCE_STATE_COPY_DEST, NULL,
                                                  &IID_ID3D12Resource, (void **)&t->res)))
            goto fail;
    } else {
        D3D12_HEAP_PROPERTIES hp;
        memset(&hp, 0, sizeof hp);
        hp.Type = D3D12_HEAP_TYPE_DEFAULT;
        d.Alignment = 0;
        if (!OK(ID3D12Device_CreateCommittedResource(s_dev, &hp, D3D12_HEAP_FLAG_NONE, &d,
                                                     D3D12_RESOURCE_STATE_COPY_DEST, NULL, &IID_ID3D12Resource,
                                                     (void **)&t->res)))
            goto fail;
    }
    if (!srv_make(t, tx->levels))
        goto fail;
    up_begin();
    for (i = 0; i < tx->levels; i++)
        if (!level_copy(s_up, t->res, i, level_size(tx->w, i), level_size(tx->h, i), tx->level[i]))
            goto fail;
    barrier(s_up, t->res, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    return 1;
fail:
    d12_tex_free(tx);
    return 0;
}

static void d12_tex_update(D3dTex *tx, int level)
{
    Tex12 *t = (Tex12 *)tx->gpu;
    ID3D12GraphicsCommandList *l;
    if (!t || !t->res)
        return;
    if (s_rec && t->seen == s_number) {                 /* earlier draws keep the old texels */
        l = s_list;
    } else {
        up_begin();
        l = s_up;
    }
    barrier(l, t->res, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
    level_copy(l, t->res, level, level_size(tx->w, level), level_size(tx->h, level), tx->level[level]);
    barrier(l, t->res, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

/* ---- meshes ------------------------------------------------------------------------- */
static void page_give(Page *p, UINT64 off, UINT64 size)
{
    int i = 0;
    while (i < p->nfree && p->free[i].off < off)
        i++;
    if (i > 0 && p->free[i - 1].off + p->free[i - 1].size == off) {     /* joins the one before */
        p->free[i - 1].size += size;
        if (i < p->nfree && off + size == p->free[i].off) {
            p->free[i - 1].size += p->free[i].size;
            memmove(p->free + i, p->free + i + 1, sizeof *p->free * (size_t)(p->nfree - i - 1));
            p->nfree--;
        }
        return;
    }
    if (i < p->nfree && off + size == p->free[i].off) {                 /* joins the one after */
        p->free[i].off = off;
        p->free[i].size += size;
        return;
    }
    if (p->nfree == p->capfree) {
        p->capfree = p->capfree ? p->capfree * 2 : 32;
        p->free = (Range *)realloc(p->free, sizeof *p->free * (size_t)p->capfree);
    }
    memmove(p->free + i + 1, p->free + i, sizeof *p->free * (size_t)(p->nfree - i));
    p->free[i].off = off;
    p->free[i].size = size;
    p->nfree++;
}

static int page_take(UINT64 size, int *page, UINT64 *off)
{
    Page *p;
    int i, k;
    for (i = 0; i < s_npage; i++)
        for (p = &s_page[i], k = 0; k < p->nfree; k++)
            if (p->free[k].size >= size) {
                *page = i;
                *off = p->free[k].off;
                p->free[k].off += size;
                p->free[k].size -= size;
                if (!p->free[k].size) {
                    memmove(p->free + k, p->free + k + 1, sizeof *p->free * (size_t)(p->nfree - k - 1));
                    p->nfree--;
                }
                return 1;
            }
    s_page = (Page *)realloc(s_page, sizeof *s_page * (size_t)(s_npage + 1));
    p = &s_page[s_npage];
    memset(p, 0, sizeof *p);
    p->size = size > PAGE ? size : PAGE;
    if (!(p->res = buffer_new(D3D12_HEAP_TYPE_DEFAULT, p->size, D3D12_RESOURCE_STATE_COMMON)))
        return 0;
    p->gpu = ID3D12Resource_GetGPUVirtualAddress(p->res);
    *page = s_npage++;
    *off = 0;
    if (p->size > size)
        page_give(p, size, p->size - size);
    return 1;
}

static int d12_mesh_new(D3dMesh *me)
{
    Mesh12 *m = (Mesh12 *)calloc(1, sizeof *m);
    const UINT64 nv = (UINT64)me->nv * sizeof(GfxVtx);
    const UINT64 ns = me->skin ? (UINT64)me->nv * sizeof(GfxSkin) : 0;
    const UINT64 ni = (UINT64)me->nidx * 4;
    D3D12_GPU_VIRTUAL_ADDRESS gpu;
    Mem s;
    if (!m)
        return 0;
    m->size = (nv + ns + ni + 15) & ~(UINT64)15;
    if (!page_take(m->size, &m->page, &m->off)) {
        free(m);
        return 0;
    }
    up_begin();
    if (!mem_take(m->size, 16, &s)) {
        page_give(&s_page[m->page], m->off, m->size);
        free(m);
        return 0;
    }
    memcpy(s.p, me->v, (size_t)nv);
    if (ns)
        memcpy(s.p + nv, me->skin, (size_t)ns);
    if (ni)
        memcpy(s.p + nv + ns, me->idx, (size_t)ni);
    /* (a buffer goes from its common state to the copy's by itself; submit brings it back) */
    ID3D12GraphicsCommandList_CopyBufferRegion(s_up, s_page[m->page].res, m->off, s.res, s.off, m->size);
    s_page[m->page].touched = 1;
    gpu = s_page[m->page].gpu + m->off;
    m->vb[0].BufferLocation = gpu;
    m->vb[0].SizeInBytes = (UINT)nv;
    m->vb[0].StrideInBytes = sizeof(GfxVtx);
    if (ns) {
        m->vb[1].BufferLocation = gpu + nv;
        m->vb[1].SizeInBytes = (UINT)ns;
        m->vb[1].StrideInBytes = sizeof(GfxSkin);
    }
    m->ib.BufferLocation = gpu + nv + ns;
    m->ib.SizeInBytes = (UINT)ni;
    m->ib.Format = DXGI_FORMAT_R32_UINT;
    me->gpu = m;
    return 1;
}

static void d12_mesh_free(D3dMesh *me)
{
    Mesh12 *m = (Mesh12 *)me->gpu;
    if (!m)
        return;
    if (s_b.mesh == me)
        s_b.mesh = NULL;
    dead_add(DEAD_RANGE, m->page, NULL, m->off, m->size);
    free(m);
    me->gpu = NULL;
}

/* ---- pipelines ------------------------------------------------------------------------- */
static ID3D12PipelineState *pso_make(const D3dPipeKey *k)
{
    static const D3D12_INPUT_ELEMENT_DESC ie[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(GfxVtx, x), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(GfxVtx, nx), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(GfxVtx, u), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(GfxVtx, color), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT, 1, offsetof(GfxSkin, bone), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "BLENDWEIGHT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 1, offsetof(GfxSkin, weight), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
    };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d;
    D3D12_RENDER_TARGET_BLEND_DESC *rt;
    D3D12_DEPTH_STENCILOP_DESC so;
    ID3D12PipelineState *p = NULL;
    D3dCode vs, ps;
    D3dState st;

    if (!d3d_shaders(k, 0, &vs, &ps))
        return NULL;
    d3d_state(k, &st);
    memset(&d, 0, sizeof d);
    d.pRootSignature = s_rs;
    d.VS.pShaderBytecode = vs.p;
    d.VS.BytecodeLength = vs.n;
    d.PS.pShaderBytecode = ps.p;
    d.PS.BytecodeLength = ps.n;
    rt = &d.BlendState.RenderTarget[0];
    rt->BlendEnable = st.blend;
    rt->SrcBlend = (D3D12_BLEND)st.src;
    rt->DestBlend = (D3D12_BLEND)st.dst;
    rt->BlendOp = (D3D12_BLEND_OP)st.op;
    rt->SrcBlendAlpha = (D3D12_BLEND)st.src_a;
    rt->DestBlendAlpha = (D3D12_BLEND)st.dst_a;
    rt->BlendOpAlpha = (D3D12_BLEND_OP)st.op_a;
    rt->LogicOp = D3D12_LOGIC_OP_NOOP;
    rt->RenderTargetWriteMask = st.mask;
    d.SampleMask = UINT_MAX;
    d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    d.RasterizerState.CullMode = (D3D12_CULL_MODE)st.cull;
    d.RasterizerState.FrontCounterClockwise = FALSE;
    d.RasterizerState.DepthClipEnable = st.clip;
    d.RasterizerState.MultisampleEnable = k->samples > 1;
    d.DepthStencilState.DepthEnable = st.ztest;
    d.DepthStencilState.DepthWriteMask = st.zwrite ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
    d.DepthStencilState.DepthFunc = (D3D12_COMPARISON_FUNC)st.zfunc;
    d.DepthStencilState.StencilEnable = st.stest;
    d.DepthStencilState.StencilReadMask = st.sread;
    d.DepthStencilState.StencilWriteMask = st.swrite;
    so.StencilFailOp = (D3D12_STENCIL_OP)st.sfail;
    so.StencilDepthFailOp = (D3D12_STENCIL_OP)st.zfail;
    so.StencilPassOp = (D3D12_STENCIL_OP)st.zpass;
    so.StencilFunc = (D3D12_COMPARISON_FUNC)st.sfunc;
    d.DepthStencilState.FrontFace = d.DepthStencilState.BackFace = so;
    if (k->kind == D3D_PIPE_DRAW) {
        d.InputLayout.pInputElementDescs = ie;
        d.InputLayout.NumElements = k->k.skinned ? 6 : 4;
    }
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1;
    d.RTVFormats[0] = FMT;
    d.DSVFormat = k->depth ? DFMT : DXGI_FORMAT_UNKNOWN;
    d.SampleDesc.Count = k->samples;
    if (!OK(ID3D12Device_CreateGraphicsPipelineState(s_dev, &d, &IID_ID3D12PipelineState, (void **)&p)))
        return NULL;
    return p;
}

static Pipe *pipe_find(const D3dPipeKey *k, uint32_t b)
{
    Pipe *p;
    for (p = s_pipe[b]; p; p = p->next)
        if (!memcmp(&p->k, k, sizeof *k))
            return p;
    return NULL;
}

/* A key's pipeline, made now if it has not been yet. NULL when it cannot be (remembered). */
static ID3D12PipelineState *pipe_get(const D3dPipeKey *k)
{
    const uint32_t b = (uint32_t)(d3d_hash(k, sizeof *k, 0) % BUCKETS);
    ID3D12PipelineState *pso;
    Pipe *p;
    AcquireSRWLockShared(&s_pipe_lock);
    p = pipe_find(k, b);
    ReleaseSRWLockShared(&s_pipe_lock);
    if (p)
        return p->pso;
    pso = pso_make(k);                                  /* (outside the lock: it takes a while) */
    AcquireSRWLockExclusive(&s_pipe_lock);
    p = pipe_find(k, b);
    if (p) {                                            /* the other thread was first */
        REL(pso);
    } else if ((p = (Pipe *)calloc(1, sizeof *p)) != NULL) {
        p->k = *k;
        p->pso = pso;
        p->next = s_pipe[b];
        s_pipe[b] = p;
    }
    pso = p ? p->pso : pso;
    ReleaseSRWLockExclusive(&s_pipe_lock);
    if (pso)
        d3d_know(k);
    return pso;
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

static int root_make(void)
{
    D3D12_DESCRIPTOR_RANGE range[2];
    D3D12_ROOT_PARAMETER p[5];
    D3D12_ROOT_SIGNATURE_DESC rd;
    ID3DBlob *blob = NULL, *err = NULL;
    HRESULT hr;
    memset(range, 0, sizeof range);
    range[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    range[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
    range[0].NumDescriptors = range[1].NumDescriptors = 1;
    memset(p, 0, sizeof p);
    p[0].ParameterType = p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    p[0].Descriptor.ShaderRegister = 0;                 /* b0: RdrUniforms */
    p[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    p[1].Descriptor.ShaderRegister = 1;                 /* b1: the bones */
    p[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    p[2].ParameterType = p[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p[2].DescriptorTable.NumDescriptorRanges = p[3].DescriptorTable.NumDescriptorRanges = 1;
    p[2].DescriptorTable.pDescriptorRanges = &range[0]; /* t0 */
    p[3].DescriptorTable.pDescriptorRanges = &range[1]; /* s0 */
    p[2].ShaderVisibility = p[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    p[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p[4].Constants.ShaderRegister = 2;                  /* b2: D3dRectParams */
    p[4].Constants.Num32BitValues = sizeof(D3dRectParams) / 4;
    p[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    memset(&rd, 0, sizeof rd);
    rd.NumParameters = 5;
    rd.pParameters = p;
    rd.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    hr = p_serialize(&rd, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err);
    if (FAILED(hr)) {
        fprintf(stderr, "rdr_d3d12: root signature: %s\n", err ? (const char *)ID3D10Blob_GetBufferPointer(err) : "?");
        REL(err);
        return 0;
    }
    REL(err);
    hr = ID3D12Device_CreateRootSignature(s_dev, 0, ID3D10Blob_GetBufferPointer(blob), ID3D10Blob_GetBufferSize(blob),
                                          &IID_ID3D12RootSignature, (void **)&s_rs);
    REL(blob);
    return ok12(hr, "CreateRootSignature");
}

/* ---- targets ------------------------------------------------------------------------- */
static D3D12_CPU_DESCRIPTOR_HANDLE rtv_at(int surf) { return cpu_at(s_rtv_cpu, surf, s_rtv_inc); }
static D3D12_CPU_DESCRIPTOR_HANDLE dsv_at(int surf) { return cpu_at(s_dsv_cpu, surf, s_dsv_inc); }

static int surf_take(void)
{
    int i;
    for (i = 0; i < SURFACES; i++)
        if (!s_surf_used[i]) {
            s_surf_used[i] = 1;
            return i;
        }
    fprintf(stderr, "rdr_d3d12: more than %d targets\n", SURFACES);
    return -1;
}

/* A target's first use: black, the farthest depth. */
static void target_ready(D3dTarget *t)
{
    static const float none[4] = { 0, 0, 0, 1 };
    Target12 *g = (Target12 *)t->gpu;
    if (!g->fresh)
        return;
    g->fresh = 0;
    ID3D12GraphicsCommandList_ClearRenderTargetView(s_list, rtv_at(g->surf), none, 0, NULL);
    if (g->ds)
        ID3D12GraphicsCommandList_ClearDepthStencilView(s_list, dsv_at(g->surf),
                                                        D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0, 0, NULL);
}

/* A drawing surface, one sample a pixel, into a texture or buffer of its size that is in state is. */
static void resolve(ID3D12GraphicsCommandList *l, const Target12 *g, ID3D12Resource *to, D3D12_RESOURCE_STATES is)
{
    const int many = g->samples > 1;
    const D3D12_RESOURCE_STATES from = many ? D3D12_RESOURCE_STATE_RESOLVE_SOURCE : D3D12_RESOURCE_STATE_COPY_SOURCE;
    const D3D12_RESOURCE_STATES dest = many ? D3D12_RESOURCE_STATE_RESOLVE_DEST : D3D12_RESOURCE_STATE_COPY_DEST;
    barrier(l, g->ms, D3D12_RESOURCE_STATE_RENDER_TARGET, from);
    barrier(l, to, is, dest);
    if (many)
        ID3D12GraphicsCommandList_ResolveSubresource(l, to, 0, g->ms, 0, FMT);
    else
        ID3D12GraphicsCommandList_CopyResource(l, to, g->ms);
    barrier(l, g->ms, from, D3D12_RESOURCE_STATE_RENDER_TARGET);
    barrier(l, to, dest, is);
}

static void d12_target_resolve(D3dTarget *t)
{
    Target12 *g = (Target12 *)t->gpu;
    Tex12 *x = (Tex12 *)t->tex->gpu;
    if (!s_rec || !g || !x)
        return;
    target_ready(t);
    resolve(s_list, g, x->res, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    t->dirty = 0;
}

static void target_drop(Target12 *g)
{
    if (g->ms)
        dead_add(DEAD_OBJECT, 0, g->ms, 0, 0);
    if (g->ds)
        dead_add(DEAD_OBJECT, 0, g->ds, 0, 0);
    if (g->surf >= 0)                                   /* (read when recorded: free at once) */
        s_surf_used[g->surf] = 0;
    memset(g, 0, sizeof *g);
    g->surf = -1;
}

static void d12_target_free(D3dTarget *t)
{
    Target12 *g = (Target12 *)t->gpu;
    if (s_b.target == t)
        s_b.target = NULL;
    if (g) {
        target_drop(g);
        free(g);
        t->gpu = NULL;
    }
    if (t->tex)
        d12_tex_free(t->tex);
}

static void bound_forget(void)
{
    memset(&s_b, 0, offsetof(__typeof__(s_b), bones));
    s_b.srv = s_b.sampler = s_b.topo = s_b.sref = -1;
}

static void quad(const D3dPipeKey *pk, const D3dRectParams *p, int srv, const float vp[4], const int sc[4], int sref);

static int d12_target_new(D3dTarget *t)
{
    D3D12_HEAP_PROPERTIES hp;
    D3D12_RESOURCE_DESC d;
    D3D12_CLEAR_VALUE cv;
    Target12 g, *old = (Target12 *)t->gpu;
    Tex12 x, *oldx = (Tex12 *)t->tex->gpu;

    if (old && oldx && t->dirty)
        d12_target_resolve(t);
    memset(&g, 0, sizeof g);
    g.samples = t->samples;
    memset(&x, 0, sizeof x);
    x.cls = x.srv = -1;
    memset(&hp, 0, sizeof hp);
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    memset(&d, 0, sizeof d);
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    d.Width = (UINT64)t->pw;
    d.Height = (UINT)t->ph;
    d.DepthOrArraySize = d.MipLevels = 1;
    d.Format = FMT;
    d.SampleDesc.Count = (UINT)t->samples;
    d.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    memset(&cv, 0, sizeof cv);
    cv.Format = FMT;
    cv.Color[3] = 1.0f;
    if ((g.surf = surf_take()) < 0)
        return 0;
    if (!OK(ID3D12Device_CreateCommittedResource(s_dev, &hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_RENDER_TARGET,
                                                 &cv, &IID_ID3D12Resource, (void **)&g.ms)))
        goto fail;
    ID3D12Device_CreateRenderTargetView(s_dev, g.ms, NULL, rtv_at(g.surf));
    if (t->depth) {
        d.Format = DFMT;
        d.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL | D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE;
        memset(&cv, 0, sizeof cv);
        cv.Format = DFMT;                               /* (cleared to 0, the farthest) */
        if (!OK(ID3D12Device_CreateCommittedResource(s_dev, &hp, D3D12_HEAP_FLAG_NONE, &d,
                                                     D3D12_RESOURCE_STATE_DEPTH_WRITE, &cv, &IID_ID3D12Resource,
                                                     (void **)&g.ds)))
            goto fail;
        ID3D12Device_CreateDepthStencilView(s_dev, g.ds, NULL, dsv_at(g.surf));
    }
    d.Format = FMT;
    d.SampleDesc.Count = 1;
    d.Flags = D3D12_RESOURCE_FLAG_NONE;
    if (!OK(ID3D12Device_CreateCommittedResource(s_dev, &hp, D3D12_HEAP_FLAG_NONE, &d,
                                                 D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, NULL, &IID_ID3D12Resource,
                                                 (void **)&x.res)) ||
        !srv_make(&x, 1))
        goto fail;
    g.fresh = 1;
    if (!old) {
        old = (Target12 *)malloc(sizeof *old);
        oldx = (Tex12 *)malloc(sizeof *oldx);
        *old = g;
        *oldx = x;
        t->gpu = old;
        t->tex->gpu = oldx;
    } else {
        Target12 was = *old;
        Tex12 wasx = *oldx;
        *old = g;
        *oldx = x;
        if (s_rec) {                                    /* what was drawn, scaled into the new one */
            const float vp[4] = { 0, 0, (float)t->pw, (float)t->ph };
            const int sc[4] = { 0, 0, t->pw, t->ph };
            D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtv_at(g.surf);
            D3dPipeKey pk;
            target_ready(t);
            d3d_rect_key(&pk, D3D_PIPE_COPY, t->samples, 0, 0);
            bound_forget();
            ID3D12GraphicsCommandList_OMSetRenderTargets(s_list, 1, &rtv, FALSE, NULL);
            quad(&pk, NULL, wasx.srv, vp, sc, 0);
            bound_forget();
        }
        target_drop(&was);
        tex_drop(&wasx);
    }
    t->dirty = 1;
    return 1;
fail:
    target_drop(&g);
    tex_drop(&x);
    return 0;
}

static void target_bind(D3dTarget *t)
{
    Target12 *g = (Target12 *)t->gpu;
    D3D12_CPU_DESCRIPTOR_HANDLE rtv, dsv;
    if (s_b.target == t || !g)
        return;
    target_ready(t);
    rtv = rtv_at(g->surf);
    dsv = dsv_at(g->surf);
    ID3D12GraphicsCommandList_OMSetRenderTargets(s_list, 1, &rtv, FALSE, g->ds ? &dsv : NULL);
    s_b.target = t;
}

static void d12_set_target(D3dTarget *t)
{
    if (s_rec)
        target_bind(t);
}

/* ---- the window ---------------------------------------------------------------------- */
/* (the window's buffers have the last places in the RTV heap) */
static int back_surf(UINT i) { return SURFACES + (int)i; }

static void back_release(void)
{
    int i;
    for (i = 0; i < D3D_BACKS; i++)
        REL(s_back[i]);
}

static int back_get(void)
{
    int i;
    for (i = 0; i < D3D_BACKS; i++) {
        if (!OK(IDXGISwapChain3_GetBuffer(s_swap.chain3, (UINT)i, &IID_ID3D12Resource, (void **)&s_back[i])))
            return 0;
        ID3D12Device_CreateRenderTargetView(s_dev, s_back[i], NULL, rtv_at(back_surf((UINT)i)));
    }
    return 1;
}

static void swap_drop(void)
{
    if (!s_swap.chain)
        return;
    gpu_idle();
    back_release();
    d3d_swap_free(&s_swap);
}

/* A swap chain of the window's size: 1 when there is one to present to. */
static int swap_ready(int w, int h)
{
    if (!s_swap.chain) {
        if (!d3d_swap_make(&s_swap, s_factory, (IUnknown *)s_queue, w, h))
            return 0;
        if (!s_swap.chain3 || !s_swap.flip || !back_get()) {
            swap_drop();
            return 0;
        }
    } else if (w != s_swap.w || h != s_swap.h) {
        gpu_idle();                                     /* (this frame has not used the buffers yet) */
        back_release();
        if (!d3d_swap_resize(&s_swap, w, h) || !back_get()) {
            swap_drop();
            return 0;
        }
    }
    return 1;
}

/* ---- start-up ------------------------------------------------------------------------ */
static void d12_shutdown(void)
{
    int i, j;
    if (s_warm) {
        InterlockedExchange(&s_warm_stop, 1);
        WaitForSingleObject(s_warm, INFINITE);
        CloseHandle(s_warm);
        s_warm = NULL;
    }
    if (s_queue && !s_lost)
        gpu_idle();
    swap_drop();
    for (i = 0; i < NF; i++) {
        Frame *f = &s_frame[i];
        for (j = 0; j < f->ndead; j++)
            if (f->dead[j].what == DEAD_OBJECT)
                REL(f->dead[j].obj);
        free(f->dead);
        for (j = 0; j < f->nblocks; j++)
            REL(f->blocks[j].res);
        free(f->blocks);
        REL(f->alloc);
        REL(f->up_alloc);
        memset(f, 0, sizeof *f);
    }
    for (i = 0; i < NCLS; i++) {
        for (j = 0; j < s_pool[i].nheaps; j++)
            REL(s_pool[i].heaps[j]);
        free(s_pool[i].heaps);
        free(s_pool[i].free);
        memset(&s_pool[i], 0, sizeof s_pool[i]);
    }
    for (i = 0; i < s_npage; i++) {
        REL(s_page[i].res);
        free(s_page[i].free);
    }
    free(s_page);
    s_page = NULL;
    s_npage = 0;
    for (i = 0; i < BUCKETS; i++)
        while (s_pipe[i]) {
            Pipe *p = s_pipe[i];
            s_pipe[i] = p->next;
            REL(p->pso);
            free(p);
        }
    if (s_qread && s_qmap)
        ID3D12Resource_Unmap(s_qread, 0, NULL);
    s_qmap = NULL;
    REL(s_qread);
    REL(s_qheap);
    REL(s_read);
    s_read_size = 0;
    REL(s_rs);
    REL(s_list);
    REL(s_up);
    REL(s_once);
    REL(s_once_alloc);
    REL(s_srvh);
    REL(s_samph);
    REL(s_rtvh);
    REL(s_dsvh);
    free(s_srv_free);
    s_srv_free = NULL;
    s_nsrv_free = 0;
    memset(s_surf_used, 0, sizeof s_surf_used);
    REL(s_fence);
    REL(s_queue);
    REL(s_dev);
    REL(s_factory);
    if (s_event)
        CloseHandle(s_event);
    s_event = NULL;
    s_rec = s_up_rec = s_open = s_cur = 0;
    s_fval = 0;
    s_lost = 0;
}

static int device_make(char *gpu, int ngpu)
{
    IDXGIAdapter1 *ad;
    UINT i;
    if (!(s_factory = d3d_factory()))
        return 0;
    for (i = 0; !s_dev && (ad = d3d_adapter(s_factory, i, gpu, ngpu)) != NULL; i++) {
        if (gpu[0] && FAILED(p_create((IUnknown *)ad, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&s_dev)))
            s_dev = NULL;
        REL(ad);
    }
    return s_dev != NULL;
}

static ID3D12DescriptorHeap *heap_make(D3D12_DESCRIPTOR_HEAP_TYPE type, UINT n, int visible, UINT *inc)
{
    D3D12_DESCRIPTOR_HEAP_DESC hd;
    ID3D12DescriptorHeap *h = NULL;
    memset(&hd, 0, sizeof hd);
    hd.Type = type;
    hd.NumDescriptors = n;
    hd.Flags = visible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    if (!OK(ID3D12Device_CreateDescriptorHeap(s_dev, &hd, &IID_ID3D12DescriptorHeap, (void **)&h)))
        return NULL;
    *inc = ID3D12Device_GetDescriptorHandleIncrementSize(s_dev, type);
    return h;
}

static int heaps_make(void)
{
    D3D12_CPU_DESCRIPTOR_HANDLE c;
    int i;
    if (!(s_srvh = heap_make(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, SRVS, 1, &s_srv_inc)) ||
        !(s_samph = heap_make(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, D3D_SAMPLERS, 1, &s_samp_inc)) ||
        !(s_rtvh = heap_make(D3D12_DESCRIPTOR_HEAP_TYPE_RTV, SURFACES + D3D_BACKS, 0, &s_rtv_inc)) ||
        !(s_dsvh = heap_make(D3D12_DESCRIPTOR_HEAP_TYPE_DSV, SURFACES, 0, &s_dsv_inc)))
        return 0;
    s_srvh->lpVtbl->GetCPUDescriptorHandleForHeapStart(s_srvh, &s_srv_cpu);
    s_srvh->lpVtbl->GetGPUDescriptorHandleForHeapStart(s_srvh, &s_srv_gpu);
    s_samph->lpVtbl->GetGPUDescriptorHandleForHeapStart(s_samph, &s_samp_gpu);
    s_rtvh->lpVtbl->GetCPUDescriptorHandleForHeapStart(s_rtvh, &s_rtv_cpu);
    s_dsvh->lpVtbl->GetCPUDescriptorHandleForHeapStart(s_dsvh, &s_dsv_cpu);
    if (!(s_srv_free = (int *)malloc(sizeof *s_srv_free * SRVS)))
        return 0;
    for (i = SRVS - 1; i >= 0; i--)
        s_srv_free[s_nsrv_free++] = i;
    s_samph->lpVtbl->GetCPUDescriptorHandleForHeapStart(s_samph, &c);
    for (i = 0; i < D3D_SAMPLERS; i++) {                /* as d3d_sampler numbers them */
        D3D12_SAMPLER_DESC d;
        memset(&d, 0, sizeof d);
        d.Filter = D3D12_ENCODE_BASIC_FILTER(i >> 2 & 1, i >> 3 & 1, i >> 4 == 2, D3D12_FILTER_REDUCTION_TYPE_STANDARD);
        d.AddressU = i & 1 ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP;
        d.AddressV = i & 2 ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP;
        d.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        d.MaxAnisotropy = 1;
        d.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
        d.MaxLOD = i >> 4 ? D3D12_FLOAT32_MAX : 0.25f;  /* (0 would make every use a magnification) */
        ID3D12Device_CreateSampler(s_dev, &d, cpu_at(c, i, s_samp_inc));
    }
    return 1;
}

static int d12_init(void *hwnd, char *gpu, int ngpu)
{
    HMODULE m = LoadLibraryA("d3d12.dll");
    D3D12_COMMAND_QUEUE_DESC qd;
    D3D12_QUERY_HEAP_DESC hd;
    D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS ms;
    D3D12_RANGE rr;
    void *map = NULL;
    int i;
    if (!m)
        return 0;
    p_create = (PFN_D3D12_CREATE_DEVICE)(void *)GetProcAddress(m, "D3D12CreateDevice");
    p_serialize = (PFN_D3D12_SERIALIZE_ROOT_SIGNATURE)(void *)GetProcAddress(m, "D3D12SerializeRootSignature");
    if (!p_create || !p_serialize)
        return 0;
    if (getenv("RR_D3D_DEBUG")) {
        PFN_D3D12_GET_DEBUG_INTERFACE gd = (PFN_D3D12_GET_DEBUG_INTERFACE)(void *)GetProcAddress(m, "D3D12GetDebugInterface");
        ID3D12Debug *dbg = NULL;
        if (gd && SUCCEEDED(gd(&IID_ID3D12Debug, (void **)&dbg))) {
            ID3D12Debug_EnableDebugLayer(dbg);
            REL(dbg);
        }
    }
    s_lost = 0;
    memset(&s_swap, 0, sizeof s_swap);
    s_swap.hwnd = (HWND)hwnd;
    if (!device_make(gpu, ngpu))
        goto fail;
    for (i = 0; i < 2; i++) {
        memset(&ms, 0, sizeof ms);
        ms.Format = i ? DFMT : FMT;
        ms.SampleCount = SAMPLES;
        if (FAILED(ID3D12Device_CheckFeatureSupport(s_dev, D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &ms, sizeof ms)) ||
            !ms.NumQualityLevels) {
            fprintf(stderr, "rdr_d3d12: %s cannot multisample 4x\n", gpu);
            goto fail;
        }
    }
    memset(&qd, 0, sizeof qd);
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (!OK(ID3D12Device_CreateCommandQueue(s_dev, &qd, &IID_ID3D12CommandQueue, (void **)&s_queue)) ||
        !OK(ID3D12Device_CreateFence(s_dev, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void **)&s_fence)) ||
        !(s_event = CreateEventA(NULL, FALSE, FALSE, NULL)))
        goto fail;
    for (i = 0; i < NF; i++)
        if (!OK(ID3D12Device_CreateCommandAllocator(s_dev, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator,
                                                    (void **)&s_frame[i].alloc)) ||
            !OK(ID3D12Device_CreateCommandAllocator(s_dev, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator,
                                                    (void **)&s_frame[i].up_alloc)))
            goto fail;
    if (!OK(ID3D12Device_CreateCommandAllocator(s_dev, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator,
                                                (void **)&s_once_alloc)) ||
        !OK(ID3D12Device_CreateCommandList(s_dev, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, s_frame[0].alloc, NULL,
                                           &IID_ID3D12GraphicsCommandList, (void **)&s_list)) ||
        !OK(ID3D12Device_CreateCommandList(s_dev, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, s_frame[0].up_alloc, NULL,
                                           &IID_ID3D12GraphicsCommandList, (void **)&s_up)) ||
        !OK(ID3D12Device_CreateCommandList(s_dev, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, s_once_alloc, NULL,
                                           &IID_ID3D12GraphicsCommandList, (void **)&s_once)))
        goto fail;
    ID3D12GraphicsCommandList_Close(s_list);
    ID3D12GraphicsCommandList_Close(s_up);
    ID3D12GraphicsCommandList_Close(s_once);
    if (!heaps_make() || !root_make())
        goto fail;
    memset(&hd, 0, sizeof hd);
    hd.Type = D3D12_QUERY_HEAP_TYPE_OCCLUSION;
    hd.Count = NF * QUERIES;
    if (!OK(ID3D12Device_CreateQueryHeap(s_dev, &hd, &IID_ID3D12QueryHeap, (void **)&s_qheap)) ||
        !(s_qread = buffer_new(D3D12_HEAP_TYPE_READBACK, NF * QUERIES * 8, D3D12_RESOURCE_STATE_COPY_DEST)))
        goto fail;
    rr.Begin = 0;
    rr.End = NF * QUERIES * 8;
    if (!OK(ID3D12Resource_Map(s_qread, 0, &rr, &map)))
        goto fail;
    s_qmap = (const UINT64 *)map;
    s_warm_stop = 0;
    if ((s_warm = CreateThread(NULL, 0, pipes_warm, NULL, 0, NULL)) != NULL)
        SetThreadPriority(s_warm, THREAD_PRIORITY_BELOW_NORMAL);
    return 1;
fail:
    d12_shutdown();
    return 0;
}

static int d12_lost(void) { return s_lost; }
static int d12_samples(void) { return SAMPLES; }
static int d12_max_size(void) { return D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION; }

/* ---- a frame ----------------------------------------------------------------------------- */
static int d12_frame_begin(void)
{
    Frame *f;
    ID3D12DescriptorHeap *heaps[2];
    int i;
    if (s_rec)                                          /* (a frame never ended) */
        submit();
    d3d_swap_wait(&s_swap);
    frame_open();
    for (i = 0; i < NF; i++)                            /* answers the GPU has ready */
        if (s_frame[i].nq && ID3D12Fence_GetCompletedValue(s_fence) >= s_frame[i].fence)
            queries_read(&s_frame[i]);
    if (s_lost)
        return 0;
    f = &s_frame[s_cur];
    if (!OK(ID3D12GraphicsCommandList_Reset(s_list, f->alloc, NULL)))
        return 0;
    heaps[0] = s_srvh;
    heaps[1] = s_samph;
    ID3D12GraphicsCommandList_SetDescriptorHeaps(s_list, 2, heaps);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(s_list, s_rs);
    bound_forget();
    s_rec = 1;
    return 1;
}

static void set_topology(int topo)
{
    if (s_b.topo != topo) {
        ID3D12GraphicsCommandList_IASetPrimitiveTopology(s_list, (D3D12_PRIMITIVE_TOPOLOGY)topo);
        s_b.topo = topo;
    }
}

static int set_pipe(const D3dPipeKey *pk)
{
    ID3D12PipelineState *pso;
    if (s_b.pk_ok && !memcmp(&s_b.pk, pk, sizeof *pk))
        return s_b.pso != NULL;
    pso = pipe_get(pk);
    s_b.pk = *pk;
    s_b.pk_ok = 1;
    s_b.pso = pso;
    if (!pso)
        return 0;
    ID3D12GraphicsCommandList_SetPipelineState(s_list, pso);
    return 1;
}

static void set_texture(int srv, int sampler)
{
    if (s_b.srv != srv) {
        ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(s_list, 2, gpu_at(s_srv_gpu, srv, s_srv_inc));
        s_b.srv = srv;
    }
    if (s_b.sampler != sampler) {
        ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(s_list, 3, gpu_at(s_samp_gpu, sampler, s_samp_inc));
        s_b.sampler = sampler;
    }
}

static void set_area(const float vp[4], const int sc[4])
{
    if (!s_b.vp_ok || memcmp(s_b.vp, vp, sizeof s_b.vp)) {
        D3D12_VIEWPORT v;
        v.TopLeftX = vp[0];
        v.TopLeftY = vp[1];
        v.Width = vp[2];
        v.Height = vp[3];
        v.MinDepth = 0;
        v.MaxDepth = 1;
        ID3D12GraphicsCommandList_RSSetViewports(s_list, 1, &v);
        memcpy(s_b.vp, vp, sizeof s_b.vp);
        s_b.vp_ok = 1;
    }
    if (!s_b.sc_ok || memcmp(s_b.sc, sc, sizeof s_b.sc)) {
        D3D12_RECT r;
        r.left = sc[0];
        r.top = sc[1];
        r.right = sc[0] + sc[2];
        r.bottom = sc[1] + sc[3];
        ID3D12GraphicsCommandList_RSSetScissorRects(s_list, 1, &r);
        memcpy(s_b.sc, sc, sizeof s_b.sc);
        s_b.sc_ok = 1;
    }
}

static void set_sref(int sref)
{
    if (s_b.sref != sref) {
        ID3D12GraphicsCommandList_OMSetStencilRef(s_list, (UINT)sref);
        s_b.sref = sref;
    }
}

/* One of the renderer's own rectangles over the viewport, on what is bound. */
static void quad(const D3dPipeKey *pk, const D3dRectParams *p, int srv, const float vp[4], const int sc[4], int sref)
{
    if (!set_pipe(pk))
        return;
    set_topology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    set_area(vp, sc);
    set_sref(sref);
    if (srv >= 0)
        set_texture(srv, D3D_SAMPLER_COPY);
    if (p)
        ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants(s_list, 4, sizeof *p / 4, p, 0);
    ID3D12GraphicsCommandList_DrawInstanced(s_list, 4, 1, 0, 0);
}

static void d12_draw(const D3dCall *c)
{
    const RdrDraw *d = c->d;
    const Mesh12 *me = c->mesh ? (const Mesh12 *)c->mesh->gpu : NULL;
    Tex12 *tex = (Tex12 *)c->tex->gpu;
    UINT ni = 0;
    Mem m;
    if (!s_rec)
        return;
    if (!s_b.u_ok || !c->same_u) {                      /* (first: the next draw may count on them) */
        s_b.u_ok = 0;
        if (!mem_take(sizeof *d->u, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT, &m))
            return;
        memcpy(m.p, d->u, sizeof *d->u);
        ID3D12GraphicsCommandList_SetGraphicsRootConstantBufferView(s_list, 0, m.gpu);
        s_b.u_ok = 1;
    }
    if (!s_b.target || !tex || (c->mesh && !me) || !set_pipe(&c->pk))
        return;
    if (d->key.skinned && d->bones && (!s_b.bones_ok || memcmp(s_b.bones, d->bones, sizeof s_b.bones))) {
        if (!mem_take(sizeof s_b.bones, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT, &m))
            return;
        memcpy(s_b.bones, d->bones, sizeof s_b.bones);
        memcpy(m.p, d->bones, sizeof s_b.bones);
        ID3D12GraphicsCommandList_SetGraphicsRootConstantBufferView(s_list, 1, m.gpu);
        s_b.bones_ok = 1;
    }
    set_texture(tex->srv, c->sampler);
    tex->seen = s_number;
    set_area(c->vp, c->sc);
    set_topology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    if (c->pk.k.blend && (!s_b.blend_ok || memcmp(s_b.blend, d->blend_const, sizeof s_b.blend))) {
        ID3D12GraphicsCommandList_OMSetBlendFactor(s_list, d->blend_const);
        memcpy(s_b.blend, d->blend_const, sizeof s_b.blend);
        s_b.blend_ok = 1;
    }
    if (c->pk.k.stencil_test)
        set_sref(d->stencil_ref);

    if (me) {
        if (s_b.mesh != c->mesh) {
            ID3D12GraphicsCommandList_IASetVertexBuffers(s_list, 0, c->mesh->skin ? 2 : 1, me->vb);
            if (c->mesh->nidx)
                ID3D12GraphicsCommandList_IASetIndexBuffer(s_list, &me->ib);
            s_b.mesh = c->mesh;
        }
        ni = d->idx ? 0 : c->mesh->nidx;
    } else {
        D3D12_VERTEX_BUFFER_VIEW vb[2];
        const UINT nskin = d->key.skinned && d->skin ? d->nv * (UINT)sizeof(GfxSkin) : 0;
        const UINT nvtx = d->nv * (UINT)sizeof(GfxVtx);
        if (!mem_take((UINT64)nvtx + nskin, 16, &m))
            return;
        memcpy(m.p, d->v, nvtx);
        vb[0].BufferLocation = m.gpu;
        vb[0].SizeInBytes = nvtx;
        vb[0].StrideInBytes = sizeof(GfxVtx);
        if (nskin) {
            memcpy(m.p + nvtx, d->skin, nskin);
            vb[1].BufferLocation = m.gpu + nvtx;
            vb[1].SizeInBytes = nskin;
            vb[1].StrideInBytes = sizeof(GfxSkin);
        }
        ID3D12GraphicsCommandList_IASetVertexBuffers(s_list, 0, nskin ? 2 : 1, vb);
        s_b.mesh = NULL;
    }
    if (d->idx) {
        D3D12_INDEX_BUFFER_VIEW ib;
        if (!mem_take((UINT64)d->nidx * 4, 16, &m))
            return;
        memcpy(m.p, d->idx, (size_t)d->nidx * 4);
        ib.BufferLocation = m.gpu;
        ib.SizeInBytes = d->nidx * 4;
        ib.Format = DXGI_FORMAT_R32_UINT;
        ID3D12GraphicsCommandList_IASetIndexBuffer(s_list, &ib);
        s_b.mesh = NULL;                                /* (its own indices are no longer bound) */
        ni = d->nidx;
    }
    if (ni)
        ID3D12GraphicsCommandList_DrawIndexedInstanced(s_list, ni, 1, 0, 0, 0);
    else
        ID3D12GraphicsCommandList_DrawInstanced(s_list, me ? c->mesh->nv : d->nv, 1, 0, 0);
}

static void d12_clear(D3dTarget *t, int flags, const float rgba[4], int stencil, float depth, const int sc[4], int whole)
{
    Target12 *g = (Target12 *)t->gpu;
    D3D12_CLEAR_FLAGS ds = (flags & GFX_CLEAR_DEPTH ? D3D12_CLEAR_FLAG_DEPTH : 0) |
                           (flags & GFX_CLEAR_STENCIL ? D3D12_CLEAR_FLAG_STENCIL : 0);
    D3D12_RECT r;
    if (!s_rec || !g)
        return;
    target_bind(t);
    r.left = sc[0];
    r.top = sc[1];
    r.right = sc[0] + sc[2];
    r.bottom = sc[1] + sc[3];
    if (flags & GFX_CLEAR_COLOR)
        ID3D12GraphicsCommandList_ClearRenderTargetView(s_list, rtv_at(g->surf), rgba, whole ? 0 : 1, whole ? NULL : &r);
    if (ds && g->ds)
        ID3D12GraphicsCommandList_ClearDepthStencilView(s_list, dsv_at(g->surf), ds, depth, (UINT8)stencil,
                                                        whole ? 0 : 1, whole ? NULL : &r);
}

static void d12_visibility(D3dTarget *t, const int r[4], float depth, float total, float *result)
{
    const float vp[4] = { (float)r[0], (float)r[1], (float)r[2], (float)r[3] };
    const int sc[4] = { 0, 0, t->pw, t->ph };
    Frame *f = &s_frame[s_cur];
    const UINT q = (UINT)(s_cur * QUERIES + f->nq);
    D3dRectParams p;
    D3dPipeKey pk;
    if (!s_rec || !t->gpu || f->nq >= QUERIES)
        return;
    target_bind(t);
    d3d_rect_key(&pk, D3D_PIPE_COUNT, t->samples, t->depth, 0);
    memset(&p, 0, sizeof p);
    p.depth = depth;
    ID3D12GraphicsCommandList_BeginQuery(s_list, s_qheap, D3D12_QUERY_TYPE_OCCLUSION, q);
    quad(&pk, &p, -1, vp, sc, 0);
    ID3D12GraphicsCommandList_EndQuery(s_list, s_qheap, D3D12_QUERY_TYPE_OCCLUSION, q);
    f->q[f->nq].result = result;
    f->q[f->nq].total = total;
    f->nq++;
}

static void d12_frame_end(D3dTarget *screen, const D3dPicture *pic)
{
    Frame *f = &s_frame[s_cur];
    int show;
    if (!s_rec)
        return;
    if (f->nq)
        ID3D12GraphicsCommandList_ResolveQueryData(s_list, s_qheap, D3D12_QUERY_TYPE_OCCLUSION,
                                                   (UINT)(s_cur * QUERIES), (UINT)f->nq, s_qread,
                                                   (UINT64)s_cur * QUERIES * 8);
    show = pic->show && screen->tex->gpu && swap_ready(pic->win_w, pic->win_h) && d3d_swap_visible(&s_swap);
    if (show) {
        const UINT i = IDXGISwapChain3_GetCurrentBackBufferIndex(s_swap.chain3);
        if (screen->pw == pic->win_w && screen->ph == pic->win_h) {
            /* pixel for pixel: straight into the window's buffer, no pass over the screen between */
            target_ready(screen);
            resolve(s_list, (Target12 *)screen->gpu, s_back[i], D3D12_RESOURCE_STATE_PRESENT);
        } else {                                        /* a window larger than the device can draw */
            const D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtv_at(back_surf(i));
            const float vp[4] = { 0, 0, (float)pic->win_w, (float)pic->win_h };
            const int sc[4] = { 0, 0, pic->win_w, pic->win_h };
            D3dPipeKey pk;
            if (screen->dirty)
                d12_target_resolve(screen);
            d3d_rect_key(&pk, D3D_PIPE_COPY, 1, 0, 0);
            barrier(s_list, s_back[i], D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
            ID3D12GraphicsCommandList_OMSetRenderTargets(s_list, 1, &rtv, FALSE, NULL);
            quad(&pk, NULL, ((Tex12 *)screen->tex->gpu)->srv, vp, sc, 0);
            barrier(s_list, s_back[i], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
        }
    }
    bound_forget();
    submit();
    if (show && !d3d_swap_present(&s_swap, pic->vsync)) {
        s_lost = 1;
        fprintf(stderr, "rdr_d3d12: device lost: 0x%08lx\n", (unsigned long)ID3D12Device_GetDeviceRemovedReason(s_dev));
    } else if (!show && FAILED(ID3D12Device_GetDeviceRemovedReason(s_dev))) {
        s_lost = 1;                                     /* (nothing presented to say so) */
    }
}

/* What a target holds, read back between frames: it waits for the GPU. */
static int d12_read(D3dTarget *t, uint32_t *rgba)
{
    Tex12 *x = (Tex12 *)t->tex->gpu;
    D3D12_TEXTURE_COPY_LOCATION src, dst;
    D3D12_RANGE rr;
    const UINT pitch = ((UINT)t->pw * 4 + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1) & ~(UINT)(D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1);
    const UINT64 n = (UINT64)pitch * (UINT64)t->ph;
    void *map = NULL;
    int y;
    if (!x || !x->res || !t->gpu || s_rec || s_lost)
        return 0;
    gpu_idle();
    if (n > s_read_size) {
        REL(s_read);
        s_read_size = 0;
        if (!(s_read = buffer_new(D3D12_HEAP_TYPE_READBACK, n, D3D12_RESOURCE_STATE_COPY_DEST)))
            return 0;
        s_read_size = n;
    }
    ID3D12CommandAllocator_Reset(s_once_alloc);
    ID3D12GraphicsCommandList_Reset(s_once, s_once_alloc, NULL);
    if (t->dirty && !((Target12 *)t->gpu)->fresh) {
        resolve(s_once, (Target12 *)t->gpu, x->res, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        t->dirty = 0;
    }
    barrier(s_once, x->res, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    memset(&src, 0, sizeof src);
    src.pResource = x->res;
    src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    memset(&dst, 0, sizeof dst);
    dst.pResource = s_read;
    dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dst.PlacedFootprint.Footprint.Format = FMT;
    dst.PlacedFootprint.Footprint.Width = (UINT)t->pw;
    dst.PlacedFootprint.Footprint.Height = (UINT)t->ph;
    dst.PlacedFootprint.Footprint.Depth = 1;
    dst.PlacedFootprint.Footprint.RowPitch = pitch;
    ID3D12GraphicsCommandList_CopyTextureRegion(s_once, &dst, 0, 0, 0, &src, NULL);
    barrier(s_once, x->res, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    if (!OK(ID3D12GraphicsCommandList_Close(s_once)))
        return 0;
    ID3D12CommandQueue_ExecuteCommandLists(s_queue, 1, (ID3D12CommandList **)&s_once);
    gpu_idle();
    rr.Begin = 0;
    rr.End = (SIZE_T)n;
    if (!OK(ID3D12Resource_Map(s_read, 0, &rr, &map)))
        return 0;
    for (y = 0; y < t->ph; y++)
        memcpy(rgba + (size_t)y * (size_t)t->pw, (const uint8_t *)map + (size_t)y * pitch, (size_t)t->pw * 4);
    rr.End = 0;
    ID3D12Resource_Unmap(s_read, 0, &rr);
    return 1;
}

const D3dApi rdr_d3d12_api = {
    "Direct3D 12", d12_init, d12_shutdown, d12_lost, d12_samples, d12_max_size, d12_tex_new, d12_tex_update,
    d12_tex_free, d12_mesh_new, d12_mesh_free, d12_target_new, d12_target_free, d12_target_resolve, d12_frame_begin,
    d12_set_target, d12_clear, d12_draw, d12_visibility, d12_frame_end, d12_read,
};
