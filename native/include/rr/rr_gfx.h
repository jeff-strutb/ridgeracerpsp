/* rr_gfx.h: what the game draws with.
 *
 * The game records typed commands into GfxLists; platform/gfx/ runs the frame's list and gives
 * resolved draws to the renderer (platform/render/rdr.h). A command holds native values and
 * pointers: there are no packed words, no video memory addresses and no fixed-size buffers.
 *
 * What a list points at (meshes, textures, sub-lists, vertices from gfx_vtx) must stay valid until
 * the frame has been submitted. gfx_vtx memory is the frame's own and is released by itself.
 */
#ifndef RR_GFX_H
#define RR_GFX_H

#include "rr/rr_types.h"

/* ---- colours: 0xAABBGGRR, as the game writes them (red in the low byte) ---- */
typedef uint32_t GfxColor;
#define GFX_RGBA(r, g, b, a) \
    ((GfxColor)(r) | (GfxColor)(g) << 8 | (GfxColor)(b) << 16 | (GfxColor)(a) << 24)

/* ---- vertices ---- */
/* One vertex layout for everything. 3D: model space, normal, texture coordinates 0..1 of the
   texture before scale and offset. 2D (gfx_draw_2d): x, y in the 480 x 272 screen, z 0..65535
   as the depth buffer holds it, u and v in texels. */
typedef struct GfxVtx {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
    GfxColor color;
} GfxVtx;

/* Which parts of the vertices mean something: without GFX_V_COLOR the material (gfx_material) or
   the current flat colour gives the colour; without GFX_V_NORMAL lighting uses (0, 0, 0). */
enum { GFX_V_COLOR = 1, GFX_V_NORMAL = 2, GFX_V_UV = 4 };

typedef enum GfxPrim {
    GFX_POINTS, GFX_LINES, GFX_LINE_STRIP, GFX_TRIANGLES, GFX_TRIANGLE_STRIP, GFX_TRIANGLE_FAN,
    GFX_SPRITES                 /* pairs of corners: an axis-aligned rectangle each */
} GfxPrim;

/* Up to four bone influences of a vertex, for a skinned mesh. */
typedef struct GfxSkin {
    uint8_t bone[4];
    uint8_t weight[4];          /* sums to 255 */
} GfxSkin;

/* A mesh that does not change, from rrdata.bin. */
typedef struct GfxMesh {
    const GfxVtx *vtx;
    const uint16_t *idx;        /* NULL: the vertices in order */
    const GfxSkin *skin;        /* NULL: not skinned */
    uint32_t nvtx, nidx;
    uint8_t prim;               /* GfxPrim */
    uint8_t vflags;             /* GFX_V_* */
    uint16_t pad;
    float bbmin[3], bbmax[3];
    uint32_t gpu;               /* the renderer's handle, 0 until first drawn */
} GfxMesh;

/* ---- textures ---- */
typedef enum GfxTexFormat {
    GFX_TEX_RGBA8,              /* GfxColor per texel */
    GFX_TEX_IDX8                /* a byte per texel through a GfxPalette (IDX4 is widened) */
} GfxTexFormat;

typedef struct GfxPalette {
    GfxColor color[256];
    uint32_t version;           /* add 1 after changing a colour */
} GfxPalette;

enum { GFX_MAX_LEVELS = 8 };

typedef struct GfxTexture {
    uint32_t id;                /* the game's texture number */
    uint16_t w, h;              /* powers of two, as the game's texture coordinates count */
    uint8_t format;             /* GfxTexFormat */
    uint8_t levels;             /* 1.. */
    uint8_t npalettes;          /* palettes that follow one another in pal */
    uint8_t opaque;             /* no texel is less than fully opaque */
    uint8_t scale;              /* there are 1 << scale pixels to one of w and h: lettering drawn anew */
    const void *pixels[GFX_MAX_LEVELS]; /* rows packed, top row first */
    GfxPalette *pal;            /* IDX8 */
    uint32_t version;           /* add 1 after changing pixels */
    uint32_t gpu;               /* the renderer cache's handle */
} GfxTexture;

/* ---- render targets ---- */
/* The game draws to the screen or to a target of its own and may use a target as a texture. Sizes are in
   the game's pixels; the renderer scales a target with the screen unless fixed is set. */
typedef struct GfxTarget {
    uint16_t w, h;
    uint8_t fixed;              /* exactly w x h pixels (a palette or measurement strip) */
    uint8_t depth;              /* has a depth and stencil buffer */
    uint8_t screen;             /* the window's shape (gfx_target_new_screen); w, h are 480, 272 */
    uint8_t pad;
    uint32_t gpu;
} GfxTarget;

/* ---- lists ---- */
typedef struct GfxList GfxList;

GfxList *gfx_list_new(void);            /* a list the game keeps and calls again */
void gfx_list_free(GfxList *l);
void gfx_list_reset(GfxList *l);        /* empties it, to be recorded again */
int  gfx_list_empty(const GfxList *l);
GfxList *gfx_list_temp(void);           /* a list that lives until the end of this frame */
void gfx_call(GfxList *l, const GfxList *sub);  /* runs sub here; state it sets stays set */

/* n vertices that live until the end of this frame. */
GfxVtx *gfx_vtx(int n);
/* any other memory with the frame's life, 16-byte aligned */
void *gfx_frame_alloc(size_t size);

/* ---- state: each call holds from here on in the frame ---- */
typedef enum GfxCap {
    GFX_ALPHA_TEST, GFX_DEPTH_TEST, GFX_SCISSOR, GFX_STENCIL_TEST, GFX_BLEND, GFX_CULL,
    GFX_DITHER, GFX_FOG, GFX_TEXTURE, GFX_LIGHTING, GFX_LIGHT0, GFX_LIGHT1, GFX_LIGHT2,
    GFX_LIGHT3, GFX_COLOR_TEST, GFX_CLIP_PLANES, GFX_CAP_COUNT
} GfxCap;
void gfx_enable(GfxList *l, GfxCap cap);
void gfx_disable(GfxList *l, GfxCap cap);
void gfx_set(GfxList *l, GfxCap cap, int on);

/* Comparison functions, with the game's numbers. */
enum { GFX_NEVER, GFX_ALWAYS, GFX_EQUAL, GFX_NOTEQUAL, GFX_LESS, GFX_LEQUAL, GFX_GREATER, GFX_GEQUAL };
void gfx_alpha_func(GfxList *l, int func, int ref, int mask);
void gfx_color_func(GfxList *l, int func, GfxColor ref, GfxColor mask);
void gfx_depth_func(GfxList *l, int func);          /* depth is reversed: nearer is greater */
void gfx_depth_write(GfxList *l, int on);
void gfx_depth_range(GfxList *l, int near_z, int far_z);    /* 0..65535 */
/* Moves what follows nearer (above 0) or further in depth, in the depth buffer's steps of 1/65535, as the
   original did by shifting the viewport's depth centre: road markings, shadows, stickers. 0: none. */
void gfx_depth_bias(GfxList *l, int steps);
void gfx_stencil_func(GfxList *l, int func, int ref, int mask);
enum { GFX_KEEP, GFX_ZERO, GFX_REPLACE, GFX_INVERT, GFX_INCR, GFX_DECR };
void gfx_stencil_op(GfxList *l, int sfail, int zfail, int zpass);
/* Which channels are written: a mask bit that is set PROTECTS that bit of the pixel. The alpha
   channel of the screen is the stencil. */
void gfx_write_mask(GfxList *l, GfxColor protect);

enum { GFX_OP_ADD, GFX_OP_SUB, GFX_OP_REVSUB, GFX_OP_MIN, GFX_OP_MAX, GFX_OP_ABSDIFF };
enum { /* factors, with the hardware's numbers: "other" is dst for the source factor, src for the
          destination factor */
    GFX_F_OTHER_COLOR, GFX_F_ONE_MINUS_OTHER_COLOR, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA,
    GFX_F_DST_ALPHA, GFX_F_ONE_MINUS_DST_ALPHA, GFX_F_2SRC_ALPHA, GFX_F_ONE_MINUS_2SRC_ALPHA,
    GFX_F_2DST_ALPHA, GFX_F_ONE_MINUS_2DST_ALPHA, GFX_F_FIX
};
void gfx_blend(GfxList *l, int op, int src, int dst, GfxColor srcfix, GfxColor dstfix);

void gfx_front_face(GfxList *l, int cw);            /* 1: clockwise is the front */
void gfx_shade_smooth(GfxList *l, int on);
void gfx_scissor(GfxList *l, int x0, int y0, int x1, int y1);   /* x1, y1 inclusive */
/* Centre and size on the screen. The size 480 x 272 is the whole window, whose lens rr_view_lens has
   opened to match; any other is a frame of its own, which keeps its size and follows the anchor. */
void gfx_viewport(GfxList *l, float cx, float cy, float w, float h);
void gfx_fog(GfxList *l, float near_d, float far_d, GfxColor color);

/* Matrices: 16 floats, rows of vectors as the game keeps them (v' = v * M, translation in
   [12..14]). They are copied. */
typedef enum GfxMatrix { GFX_PROJ, GFX_VIEW, GFX_WORLD, GFX_TEXMTX, GFX_MATRIX_COUNT } GfxMatrix;
void gfx_matrix(GfxList *l, GfxMatrix which, const float m[16]);
void gfx_bones(GfxList *l, int first, int n, const float (*m)[16]);     /* for skinned meshes */

/* Lights and material. */
enum { GFX_LIGHT_DIRECTIONAL, GFX_LIGHT_POINT, GFX_LIGHT_SPOT };
enum { GFX_LC_DIFFUSE, GFX_LC_DIFFUSE_SPECULAR, GFX_LC_POWERED_DIFFUSE };
void gfx_light(GfxList *l, int i, int type, int comp, const float pos[3]);
void gfx_light_dir(GfxList *l, int i, const float dir[3], float exponent, float cutoff);
void gfx_light_att(GfxList *l, int i, float a0, float a1, float a2);
void gfx_light_color(GfxList *l, int i, GfxColor ambient, GfxColor diffuse, GfxColor specular);
void gfx_light_separate_specular(GfxList *l, int on);
void gfx_ambient(GfxList *l, GfxColor c);           /* the scene's ambient light */
void gfx_color(GfxList *l, GfxColor c);             /* flat colour and material ambient + alpha */
/* rgb only: the material's alpha is gfx_color's */
void gfx_material(GfxList *l, GfxColor emissive, GfxColor ambient, GfxColor diffuse, GfxColor specular);
void gfx_specular_power(GfxList *l, float p);
enum { GFX_CM_AMBIENT = 1, GFX_CM_DIFFUSE = 2, GFX_CM_SPECULAR = 4 };
void gfx_color_material(GfxList *l, int from_vertex);   /* GFX_CM_*: taken from vertex colours */

/* Textures. */
void gfx_texture(GfxList *l, const GfxTexture *t);          /* its first palette */
void gfx_texture_pal(GfxList *l, const GfxTexture *t, const GfxPalette *p);
void gfx_texture_target(GfxList *l, const GfxTarget *t);    /* NULL: the screen as drawn so far */
enum { GFX_TF_MODULATE, GFX_TF_DECAL, GFX_TF_BLEND, GFX_TF_REPLACE, GFX_TF_ADD };
void gfx_tex_func(GfxList *l, int func, int use_alpha);
void gfx_tex_double(GfxList *l, int on);            /* fragment colour doubled */
void gfx_tex_env_color(GfxList *l, GfxColor c);
void gfx_tex_wrap(GfxList *l, int clamp_u, int clamp_v);    /* 0 repeat, 1 clamp */
enum { GFX_NEAREST, GFX_LINEAR, GFX_NEAREST_MIP_NEAREST = 4, GFX_LINEAR_MIP_NEAREST,
       GFX_NEAREST_MIP_LINEAR, GFX_LINEAR_MIP_LINEAR };
void gfx_tex_filter(GfxList *l, int min, int mag);
enum { GFX_LEVEL_AUTO, GFX_LEVEL_CONST, GFX_LEVEL_SLOPE };
void gfx_tex_level(GfxList *l, int mode, float bias);
void gfx_tex_scale(GfxList *l, float su, float sv);
void gfx_tex_offset(GfxList *l, float ou, float ov);
enum { GFX_TG_UV, GFX_TG_MATRIX, GFX_TG_ENV };      /* coordinates: the vertex's, through GFX_TEXMTX,
                                                       or from the normal against two lights */
enum { GFX_TS_POSITION, GFX_TS_UV, GFX_TS_NORMALIZED_NORMAL, GFX_TS_NORMAL };
void gfx_tex_gen(GfxList *l, int mode, int matrix_source, int env_light_u, int env_light_v);

/* Targets. */
GfxTarget *gfx_target_new(int w, int h, int fixed, int depth);
void gfx_target_free(GfxTarget *t);
void gfx_target(GfxList *l, const GfxTarget *t);    /* NULL: the screen */
/* The picture shown last frame, for gfx_texture_target: the game's front buffer. */
const GfxTarget *gfx_last_frame(void);
enum { GFX_CLEAR_COLOR = 1, GFX_CLEAR_STENCIL = 2, GFX_CLEAR_DEPTH = 4 };
void gfx_clear(GfxList *l, int flags, GfxColor color, int stencil, int depth);

/* ---- where 2D sits in a window of any shape (rr_view.h) ----
   A 2D draw keeps its size and shape and moves with the part of the window it is anchored to. FILL
   stretches the 480 x 272 over the whole window (fades, flashes, letterbox bands), COVER scales it
   evenly until it covers the window (backgrounds, pictures). The scissor and visibility squares
   follow the anchor too; a scissor edge at the edge of the 480 x 272 or past it reaches the window's.
   In an upright window (RrView.tall) what is anchored to an edge is larger too, by RrView.edge_k. RACE goes with the
   edges, or alone for the middle: a race's display, which then lies below the mirror and above the pedals. MIRROR goes
   with TOP: the race's mirror. Both are smaller on a large screen, by RrView.race_k. It holds until changed; a frame starts at GFX_ANCHOR_CENTRE. In a target
   of the game's own it means nothing. */
enum { GFX_ANCHOR_CENTRE = 0, GFX_ANCHOR_LEFT = 1, GFX_ANCHOR_RIGHT = 2, GFX_ANCHOR_TOP = 4,
       GFX_ANCHOR_BOTTOM = 8, GFX_ANCHOR_FILL = 16, GFX_ANCHOR_COVER = 32, GFX_ANCHOR_RACE = 64,
       GFX_ANCHOR_MIRROR = 128 };
void gfx_anchor(GfxList *l, int anchor);
/* Before the anchor: all 2D, scissors and viewports of an own frame are scaled and moved, x * sx + ox, y * sy + oy.
   Not under FILL and COVER. It holds until changed: 1, 0, 1, 0 is none, as at a frame's start. */
void gfx_place(GfxList *l, float sx, float ox, float sy, float oy);
/* A target with the window's shape and resolution: 480 x 272 in the middle of rr_view()'s area. */
GfxTarget *gfx_target_new_screen(int depth);
/* Goes up each time the pictures in the game's targets were lost with the graphics device. Code that
   paints a target only once compares it with what it was then, and paints again. */
uint32_t gfx_target_losses(void);

/* ---- drawing ---- */
void gfx_draw(GfxList *l, GfxPrim prim, int vflags, const GfxVtx *v, int n);
void gfx_draw_indexed(GfxList *l, GfxPrim prim, int vflags, const GfxVtx *v, int nv,
                      const uint16_t *idx, int n);
void gfx_draw_2d(GfxList *l, GfxPrim prim, int vflags, const GfxVtx *v, int n);
void gfx_mesh(GfxList *l, const GfxMesh *m);

/* How much of a square of the screen passes a depth test: the sun's and the lamps' flares. The
   answer (0 hidden .. 1 clear) is written to *result one or two frames later, never waited for. */
void gfx_visibility(GfxList *l, float x, float y, int z, int size, float *result);

/* ---- motion between ticks ----
   The game steps 60 times a second; the picture is drawn as often as the display refreshes, each
   time at its own moment between the last two ticks. For that the executor pairs what this tick
   drew with what the last one drew. gfx_object names what follows, until the next name: the same
   owner and part in both ticks is the same thing, and its matrices, bones and, when their number
   and kind are the same, its streamed vertices move smoothly from one to the other. NULL: nothing is
   paired and it is drawn as this tick has it (text, counters, flashes). The projection, view, lights
   and fog are paired without a name. */
void gfx_object(GfxList *l, const void *owner, int part);
/* The camera has jumped (a cut, a new view, a restart): this tick is not joined to the last one. */
void gfx_cut(void);
/* The object named by owner has jumped (put back on the course, a particle slot used again). */
void gfx_object_cut(const void *owner);

/* ---- the frame ---- */
GfxList *gfx_frame(void);               /* the list being recorded for this tick */
/* The tick's list is complete: it becomes the newest one and the next is begun. Nothing is shown. */
void gfx_submit(void);
/* Draws and shows the picture at a moment between the last two ticks: 0 the one before, 1 the newest.
   The platform calls it once per refresh (os_frame_wait). Work that belongs to the tick, not to the
   picture (fixed targets, palettes, visibility tests, targets that feed back into themselves), is done
   once, the first time. */
void gfx_present(float alpha);
void gfx_reset_state(GfxList *l);       /* the state the game starts a frame with */

#endif
