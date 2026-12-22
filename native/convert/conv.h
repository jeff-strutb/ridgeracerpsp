/* conv.h: what the converters of the graphics formats share: texels (conv_tex.c) and the ready-made
   command lists inside the disc's models (conv_ge.c). Build time only. */
#ifndef RR_CONV_H
#define RR_CONV_H

#include "rr/rr_gfx.h"
#include "rr/rr_pack.h"
#include "system/DiscFiles.h"

/* A bounds check: n bytes at offset in the file, or the conversion stops. Returns their address. */
const uint8_t *conv_at(RrConv *c, const RrcFile *in, uint64_t offset, uint64_t n);

/* A part of a file, treated as a file of its own (an entry of a pack inside a file). */
RrcFile conv_sub(RrConv *c, const RrcFile *in, uint64_t offset, uint64_t size);

/* The pack format of src/system/PackFile.cpp: a count, a word, the offset of the names (0: none),
   and from +16 an offset and a size per entry. */
int conv_pack_count(RrConv *c, const RrcFile *in);
RrcFile conv_pack_entry(RrConv *c, const RrcFile *in, int i);
const char *conv_pack_name(RrConv *c, const RrcFile *in, int i);       /* "" without names */

/* ---- textures ---- */
/* Converts the DiscTexture at offset in a texture file; its data offsets count from the
   header. The pixels, palettes and mip levels go into the file being converted. */
void conv_texture(RrConv *c, const RrcFile *in, uint32_t offset, GfxTexture *out);
/* Draws the lettering of a menu's texture anew in high resolution, if it is a font or has words (conv_type.c).
   done: the pack as far as it is converted. */
struct TexPack;
void conv_lettering(RrConv *c, const RrcFile *pack, const struct TexPack *done, int slot, GfxTexture *t);
/* n palette colours of a format (0 565, 1 5551, 2 4444, 3 8888) as GfxColor. */
GfxColor conv_color(int format, const uint8_t *p, int i);

/* ---- command lists ---- */
/* The state a list sets. Only what has its bit in set was in the list. */
enum {
    GE_SET_LIGHTING = 1 << 0, GE_SET_LIGHTS = 1 << 1, GE_SET_CLIP_PLANES = 1 << 2, GE_SET_CULL = 1 << 3,
    GE_SET_TEXTURE = 1 << 4, GE_SET_FOG = 1 << 5, GE_SET_BLEND = 1 << 6, GE_SET_DEPTH_CENTER = 1 << 7,
    GE_SET_COLOR_MATERIAL = 1 << 8, GE_SET_EMISSIVE = 1 << 9, GE_SET_AMBIENT = 1 << 10,
    GE_SET_DIFFUSE = 1 << 11, GE_SET_SPECULAR = 1 << 12, GE_SET_AMBIENT_ALPHA = 1 << 13,
    GE_SET_SPECULAR_POWER = 1 << 14, GE_SET_SCENE_AMBIENT = 1 << 15, GE_SET_SCENE_ALPHA = 1 << 16,
    GE_SET_SEPARATE_SPECULAR = 1 << 17, GE_SET_FILTER = 1 << 18, GE_SET_WRAP = 1 << 19,
    GE_SET_LEVEL = 1 << 20, GE_SET_TEX_FUNC = 1 << 21, GE_SET_ALPHA_FUNC = 1 << 22,
    GE_SET_BLEND_FUNC = 1 << 23, GE_SET_DEPTH_FUNC = 1 << 24, GE_SET_DEPTH_WRITE = 1 << 25,
    GE_SET_FRONT_FACE = 1 << 26, GE_SET_SHADE = 1 << 27, GE_SET_ALPHA_TEST = 1 << 28,
    GE_SET_DEPTH_TEST = 1 << 29
};
typedef struct GeState {
    uint32_t set;
    uint8_t lighting;
    uint8_t lights, lights_set;     /* a bit per light: on, and named in the list */
    uint8_t clip_planes, cull, texture, fog, blend, alpha_test, depth_test;
    uint8_t color_material;         /* GFX_CM_* */
    uint8_t separate_specular;
    uint8_t min_filter, mag_filter; /* the numbers of gfx_tex_filter */
    uint8_t clamp_u, clamp_v;
    uint8_t level_mode;
    uint8_t tex_func, tex_alpha, tex_double;
    uint8_t alpha_func, alpha_ref, alpha_mask;
    uint8_t blend_op, blend_src, blend_dst;
    uint8_t depth_func, depth_write;
    uint8_t front_cw, smooth;
    uint8_t ambient_alpha, scene_alpha;
    float level_bias;
    float depth_center;             /* 32767 is where the game has it */
    float specular_power;
    uint32_t emissive, ambient, diffuse, specular, scene_ambient;   /* 0x00bbggrr */
} GeState;

/* One primitive of a list: a run of the list's vertices, or of its indices when it has any. */
typedef struct GePrim {
    uint8_t prim;                   /* GfxPrim */
    uint32_t first, count;
} GePrim;

/* A whole list: its state, and the vertices of its primitives one after another. */
typedef struct GeList {
    GeState state;
    int vflags;                     /* GFX_V_* */
    uint32_t vtype;                 /* the vertex type as the list gives it */
    GfxVtx *vtx;
    GfxSkin *skin;                  /* NULL unless the vertices have weights */
    uint32_t nvtx, vtx_cap;
    uint32_t *idx;
    uint32_t nidx, idx_cap;
    GePrim *prims;
    uint32_t nprims, prim_cap;
} GeList;

/* Reads the list at offset up to its return command. The offsets in its address commands count from
   base (the record that holds the list). A command the reader does not know stops the conversion.
   Free the result with ge_free. */
void ge_read(RrConv *c, const RrcFile *in, uint32_t offset, uint32_t base, GeList *out);
void ge_free(GeList *g);

/* Builds a mesh out of every primitive of the list. The vertices keep their order, so a strip of
   the list is still the vertices prims[i].first to first + count - 1 of the mesh; what is drawn
   goes through indices, with strips and fans turned into triangles. */
void ge_mesh(RrConv *c, const GeList *g, GfxMesh *out);

#endif
