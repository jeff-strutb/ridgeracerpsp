/* gfx_int.h: the recorded commands, shared by gfx_list.c (writes them) and gfx_exec.c (runs them). */
#ifndef RR_GFX_INT_H
#define RR_GFX_INT_H

#include "rr/rr_gfx.h"

typedef enum GfxOp {
    OP_CALL, OP_RESET, OP_CAP,
    OP_ALPHA_FUNC, OP_COLOR_FUNC, OP_DEPTH_FUNC, OP_DEPTH_WRITE, OP_DEPTH_RANGE, OP_DEPTH_BIAS,
    OP_STENCIL_FUNC, OP_STENCIL_OP, OP_WRITE_MASK, OP_BLEND, OP_FRONT_FACE, OP_SHADE,
    OP_SCISSOR, OP_VIEWPORT, OP_ANCHOR, OP_PLACE, OP_OBJECT, OP_FOG, OP_MATRIX, OP_BONES,
    OP_LIGHT, OP_LIGHT_DIR, OP_LIGHT_ATT, OP_LIGHT_COLOR, OP_LIGHT_SEPARATE,
    OP_AMBIENT, OP_COLOR, OP_MATERIAL, OP_SPECULAR_POWER, OP_COLOR_MATERIAL,
    OP_TEXTURE, OP_TEXTURE_TARGET, OP_TEX_FUNC, OP_TEX_DOUBLE, OP_TEX_ENV, OP_TEX_WRAP,
    OP_TEX_FILTER, OP_TEX_LEVEL, OP_TEX_SCALE, OP_TEX_OFFSET, OP_TEX_GEN,
    OP_TARGET, OP_CLEAR, OP_DRAW, OP_MESH, OP_VISIBILITY
} GfxOp;

typedef struct GfxCmd {
    uint32_t op;                                                    /* GfxOp: which member is set */
    union {
        const GfxList *call;
        struct { uint8_t cap, on; } cap;
        struct { uint8_t func, ref, mask; } test;                   /* alpha, stencil */
        struct { uint32_t func; GfxColor ref, mask; } color_test;
        int32_t value;                                              /* one number or switch */
        float number;
        GfxColor color;
        struct { int32_t near_z, far_z; } range;
        struct { uint8_t sfail, zfail, zpass; } stencil;
        struct { uint8_t op, src, dst; GfxColor srcfix, dstfix; } blend;
        struct { int32_t x0, y0, x1, y1; } scissor;
        struct { float cx, cy, w, h; } view;
        struct { float sx, ox, sy, oy; } place;
        struct { float near_d, far_d; GfxColor color; } fog;
        struct { uint32_t at, which; } matrix;                      /* at: floats into the list's data */
        struct { uint32_t at; int32_t first, n; } bones;
        struct { uint8_t i, type, comp; float v[3]; } light;
        struct { uint32_t i; float dir[3], exponent, cutoff; } light_dir;
        struct { uint32_t i; float a[3]; } light_att;
        struct { uint32_t i; GfxColor ambient, diffuse, specular; } light_color;
        struct { GfxColor emissive, ambient, diffuse, specular; } material;
        struct { const GfxTexture *tex; const GfxPalette *pal; } texture;
        const GfxTarget *target;
        struct { uint8_t a, b, c, d; } bytes;                       /* texture function, wrap, filter, gen */
        struct { int32_t mode; float bias; } level;
        struct { float u, v; } pair;
        struct { int32_t flags; GfxColor color; int32_t stencil, depth; } clear;
        struct { const GfxVtx *v; const uint16_t *idx; int32_t nv, n; uint8_t prim, vflags, is2d; } draw;
        const GfxMesh *mesh;
        struct { const void *owner; int32_t part; } object;
        struct { float x, y; int32_t z, size; float *result; } vis;
    } u;
} GfxCmd;

struct GfxList {
    GfxCmd *cmd;
    uint32_t ncmd, cap;
    float *data;                                                    /* matrices */
    uint32_t ndata, data_cap;
};

/* The frame just recorded is done with: the other set of temporary lists and arenas is emptied and
   becomes the one being recorded. */
void gfx_frame_next(void);
/* Frees both frames' memory. */
void gfx_frame_free(void);
/* What gfx_cut and gfx_object_cut said of the frame being recorded. */
int gfx_frame_is_cut(void);
int gfx_frame_owner_is_cut(const void *owner);
/* view.c: the tick is over, the next one sees the window as it is now. */
void gfx_view_next(void);
/* Where that anchor puts the 480 x 272 in the window, from the window's corner: x * p[0] + p[1], y * p[2] + p[3]. */
struct RrView;
void gfx_view_place(const struct RrView *v, int anchor, float p[4]);

/* The last shown picture's stand-in: only its address and size mean something. */
extern GfxTarget g_gfxLastFrame;

/* realloc that ends the program with a message when there is no memory */
void *gfx_grow(void *p, size_t size);

#endif
