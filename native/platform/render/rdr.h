/* rdr.h: what a renderer implements (platform/render/<api>/).
 *
 * platform/gfx/ runs the game's lists and reduces them to draws: a pipeline key (everything that
 * selects shader variants and fixed state), one uniform block, up to one texture and a range of
 * vertices. The GPU transforms, lights, fogs and textures. A renderer knows nothing of the game.
 *
 * Clip space: x right, y up, depth 0..1 with 1 NEAR (the game's depth is reversed), already in
 * the matrices and in RdrUniforms.depth. The renderer flips what its API needs.
 */
#ifndef RR_RDR_H
#define RR_RDR_H

#include "rr/rr_gfx.h"

/* Shared with the shaders: 16-byte rows only, matrices as four rows (v' = v * M). */
typedef struct RdrLight {
    float pos[4];               /* xyz; w: GFX_LIGHT_* */
    float dir[4];               /* xyz; w: spot exponent */
    float att[4];               /* a0 a1 a2; w: cos of the spot cutoff */
    float ambient[4];           /* w: GFX_LC_* */
    float diffuse[4];           /* w: 1 when enabled */
    float specular[4];
} RdrLight;

typedef struct RdrUniforms {
    float world[4][4];
    float view[4][4];
    float proj[4][4];
    float tex[4][4];
    RdrLight light[4];
    float scene_ambient[4];
    float mat_emissive[4];
    float mat_ambient[4];       /* also the flat colour, with its alpha */
    float mat_diffuse[4];
    float mat_specular[4];      /* w: the specular power */
    float fog_color[4];
    float fog[4];               /* far, 1 / (far - near), 0, 0: on view-space distance */
    float tex_env[4];
    float uv_xform[4];          /* scale u, v, offset u, v */
    float tex_size[4];          /* w, h, 1 / w, 1 / h (2D coordinates count texels) */
    float viewport[4];          /* 2D: scale x, y, offset x, y from game pixels to clip space */
    float depth[4];             /* depth range as scale, offset; z, w: 2D depth scale, offset */
    int32_t alpha_ref[4];       /* ref, mask, lod mode, 0 */
    int32_t color_ref[4];       /* rgb of the colour test; w unused */
    int32_t color_mask[4];
    float misc[4];              /* lod bias, 0, 0, 0 */
} RdrUniforms;

/* Everything that selects a pipeline or shader variant. Compared as bytes: zero it first. */
typedef struct RdrKey {
    uint8_t prim;               /* 0 points, 1 lines, 2 triangles: strips, fans and sprites are
                                   expanded before they get here */
    uint8_t is2d;               /* vertices are screen coordinates */
    uint8_t skinned;
    uint8_t vflags;             /* GFX_V_* */
    uint8_t lighting, separate_specular, color_material, smooth;
    uint8_t fog, textured, tex_func, tex_alpha, tex_double, tex_gen, tex_source, env_u, env_v;
    uint8_t alpha_test, alpha_func;
    uint8_t color_test, color_func;
    uint8_t blend, blend_op, blend_src, blend_dst;  /* RDR_BF_* */
    uint8_t depth_test, depth_func, depth_write;
    uint8_t stencil_test, stencil_func, stencil_mask, sfail, zfail, zpass;
    uint8_t cull;               /* 0 none, 1 cull clockwise, 2 cull counter-clockwise */
    uint8_t write_rgb, write_stencil;               /* write_rgb: bit 0 red .. bit 2 blue */
    uint8_t dither;
    uint8_t target_fixed;
} RdrKey;

/* Blend factors after the executor has reduced the game's to what every API has. A doubled alpha
   factor uses the shader's second colour output (dual source); FIX uses the constant, or
   ZERO and ONE where it is black or white. */
enum { RDR_BF_ZERO, RDR_BF_ONE, RDR_BF_SRC_COLOR, RDR_BF_INV_SRC_COLOR, RDR_BF_DST_COLOR,
       RDR_BF_INV_DST_COLOR, RDR_BF_SRC_ALPHA, RDR_BF_INV_SRC_ALPHA, RDR_BF_DST_ALPHA,
       RDR_BF_INV_DST_ALPHA, RDR_BF_CONST, RDR_BF_INV_CONST, RDR_BF_SRC1_ALPHA, RDR_BF_INV_SRC1_ALPHA };

typedef struct RdrSampler {
    uint8_t clamp_u, clamp_v;
    uint8_t min_linear, mag_linear, mip;            /* mip: 0 none, 1 nearest, 2 linear */
} RdrSampler;

typedef uint32_t RdrTex;        /* 0: none */
typedef uint32_t RdrBuf;
typedef uint32_t RdrTarget;     /* 0: the screen */

typedef struct RdrDraw {
    RdrKey key;
    const RdrUniforms *u;       /* same pointer as the last draw: unchanged */
    const float (*bones)[16];   /* RDR_MAX_BONES of them, or NULL */
    RdrTex tex;                 /* a texture, or a target's colour through rdr_target_tex */
    RdrSampler samp;
    float blend_const[4];
    uint8_t stencil_ref;
    int scissor[4];             /* x, y, w, h in the game's pixels of the target */
    float viewport[4];          /* x, y, w, h in the game's pixels, top left origin */
    RdrBuf vbuf;                /* 0: v, streamed */
    const GfxVtx *v;
    const GfxSkin *skin;
    uint32_t nv;
    const uint32_t *idx;        /* streamed indices, or NULL with vbuf: its own */
    uint32_t nidx;
} RdrDraw;
enum { RDR_MAX_BONES = 32 };

int  rdr_init(void *window);                /* host_window_handle(); NULL: headless. 1 on success */
void rdr_shutdown(void);
const char *rdr_name(void);

/* Textures are RGBA8; level[i] is mip level i, rows packed. */
RdrTex rdr_tex_new(int w, int h, int levels, const uint32_t *const *level);
void rdr_tex_update(RdrTex t, int level, const uint32_t *rgba);
void rdr_tex_free(RdrTex t);
RdrBuf rdr_mesh_new(const GfxVtx *v, const GfxSkin *skin, uint32_t nv, const uint32_t *idx, uint32_t nidx);
void rdr_mesh_free(RdrBuf b);
RdrTarget rdr_target_new(int w, int h, int fixed, int depth);   /* w, h 0, 0: the screen's size and shape */
void rdr_target_free(RdrTarget t);
RdrTex rdr_target_tex(RdrTarget t);         /* 0: a copy of the screen as drawn so far */
/* Goes up each time what targets held was lost (a lost device): they are black until drawn again. */
uint32_t rdr_target_losses(void);

/* A frame. win_w x win_h is the window's drawing area in real pixels, any size and shape. The picture
   fills all of it. view_w x view_h is the same area in the game's pixels (rr_view.h): every
   coordinate of the screen that crosses this interface runs from 0, 0 at the window's top left to
   view_w, view_h. No renderer knows of 480 x 272. A window that cannot be seen is given as 0 x 0: the
   frame is drawn all the same, at the last size, and not presented. */
int  rdr_frame_begin(int win_w, int win_h, float view_w, float view_h); /* 0: nothing can be drawn now */
void rdr_set_target(RdrTarget t);
void rdr_clear(int flags, const float rgb[3], int stencil, float depth, const int scissor[4]);
void rdr_draw(const RdrDraw *d);
/* Counts samples of a rectangle at one depth that pass GREATER-EQUAL; the share is read back
   when the GPU has it. */
void rdr_visibility(float x, float y, float size, float depth, float *result);
void rdr_frame_end(void);                   /* presents */
void rdr_set_vsync(int on);
/* The last finished frame as RGBA8, top row first, malloc'd; NULL when it cannot be read. */
uint32_t *rdr_read_frame(int *w, int *h);

#endif
