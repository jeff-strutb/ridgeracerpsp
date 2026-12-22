/* rdr_null.c: the renderer without a picture, for running headless. It takes every call and hands out
 * handles, so the game and platform/gfx run exactly as with a real one. Lamps and the sun read as clear. */
#include "../rdr.h"

static uint32_t s_next = 1;

int rdr_init(void *window)
{
    (void)window;
    return 1;
}

void rdr_shutdown(void) {}

const char *rdr_name(void)
{
    return "null";
}

RdrTex rdr_tex_new(int w, int h, int levels, const uint32_t *const *level)
{
    (void)w; (void)h; (void)levels; (void)level;
    return s_next++;
}

void rdr_tex_update(RdrTex t, int level, const uint32_t *rgba) { (void)t; (void)level; (void)rgba; }
void rdr_tex_free(RdrTex t) { (void)t; }

RdrBuf rdr_mesh_new(const GfxVtx *v, const GfxSkin *skin, uint32_t nv, const uint32_t *idx, uint32_t nidx)
{
    (void)v; (void)skin; (void)nv; (void)idx; (void)nidx;
    return s_next++;
}

void rdr_mesh_free(RdrBuf b) { (void)b; }

RdrTarget rdr_target_new(int w, int h, int fixed, int depth)
{
    (void)w; (void)h; (void)fixed; (void)depth;
    return s_next++;
}

void rdr_target_free(RdrTarget t) { (void)t; }

RdrTex rdr_target_tex(RdrTarget t)
{
    (void)t;
    return s_next++;
}

uint32_t rdr_target_losses(void)
{
    return 0;
}

int rdr_frame_begin(int win_w, int win_h, float view_w, float view_h)
{
    (void)win_w; (void)win_h; (void)view_w; (void)view_h;
    return 1;
}

void rdr_set_target(RdrTarget t) { (void)t; }

void rdr_clear(int flags, const float rgb[3], int stencil, float depth, const int scissor[4])
{
    (void)flags; (void)rgb; (void)stencil; (void)depth; (void)scissor;
}

void rdr_draw(const RdrDraw *d) { (void)d; }

void rdr_visibility(float x, float y, float size, float depth, float *result)
{
    (void)x; (void)y; (void)size; (void)depth;
    *result = 1.0f;
}

void rdr_frame_end(void) {}
void rdr_set_vsync(int on) { (void)on; }

uint32_t *rdr_read_frame(int *w, int *h)
{
    *w = *h = 0;
    return NULL;
}
