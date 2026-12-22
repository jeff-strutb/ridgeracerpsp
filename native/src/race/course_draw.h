/* course_draw.h: what the drawing of the course (RenderInit.c), of its objects in events
 * (GeModelDisplayList.c) and of its reflection (MapReflect.c, PolygonClip.c) share: the state of a mesh
 * group and of a mesh, which the original keeps as ready-made command lists. */
#ifndef COURSE_DRAW_H
#define COURSE_DRAW_H

#include "race/CourseModel.h"
#include "race/MapManager.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

/* A group's state. The blend's fixed colours are the same wherever the course is drawn. */
static inline void PutGroupState(const CourseGroupState *s, GfxList *l)
{
    gfx_enable(l, GFX_LIGHTING);
    for (int i = 0; i < 3; i++)
        gfx_set(l, (GfxCap)(GFX_LIGHT0 + i), s->light[i]);
    gfx_enable(l, GFX_CLIP_PLANES);
    gfx_set(l, GFX_CULL, s->cull);
    gfx_set(l, GFX_BLEND, s->blend);
    if (s->blend)
        gfx_blend(l, GFX_OP_ADD, s->blendSrc, s->blendDst, 0x000000, 0xffffff);
    gfx_depth_write(l, s->depthWrite);
    gfx_depth_bias(l, rr_round(s->depthCentre - 32767.0f));
    gfx_color_material(l, s->vertexColour);
    gfx_ambient(l, s->ambient | 0xff000000u);
    if (s->hasSpecular) {
        /* Most of these take ambient and diffuse from the vertices; the few that take only the ambient
           keep the original's last diffuse colour, a car's paint, which is close to white. */
        gfx_material(l, 0, 0xffffff, 0xffffff, s->specular);
        gfx_specular_power(l, s->specularPower);
    }
}

/* A mesh's own state, and the mesh. */
static inline void PutMeshState(const CourseMesh *m, GfxList *l)
{
    gfx_tex_filter(l, m->filterMin, m->filterMag);
    gfx_tex_wrap(l, m->clampU, m->clampV);
    gfx_alpha_func(l, m->alphaFunc, m->alphaRef, m->alphaMask);
}
static inline void PutMesh(const CourseMesh *m, GfxList *l)
{
    PutMeshState(m, l);
    gfx_mesh(l, &m->mesh);
}

/* A mesh with vertices made for this frame, as many as it has of its own. */
static inline void PutMeshVertices(const GfxMesh *m, int vflags, const GfxVtx *v, GfxList *l)
{
    if (m->idx)
        gfx_draw_indexed(l, (GfxPrim)m->prim, vflags, v, (int)m->nvtx, m->idx, (int)m->nidx);
    else
        gfx_draw(l, (GfxPrim)m->prim, vflags, v, (int)m->nvtx);
}

/* How far a scrolling texture has moved, 0..1: a step of shift every period frames. */
static inline float ScrollShift(float shift, float period)
{
    int32_t frames = (int32_t)period;
    float u = shift * (float)(frames ? g_mapManager.frameCount / frames : 0);

    u -= floorf(u);
    return u < 0.0f ? u + 1.0f : u;
}
static inline void PutScroll(const CourseTexAnim *a, GfxList *l)
{
    gfx_tex_offset(l, ScrollShift(a->u, a->periodU), ScrollShift(a->v, a->periodV));
}

/* The place of a group's texture: scrolling, environment mapped (which leaves the shift as it is), or
   lying still. */
static inline void PutTexAnim(const CourseTexAnim *a, GfxList *l)
{
    if (a && a->kind == COURSE_TEX_ENV) {
        gfx_tex_gen(l, GFX_TG_MATRIX, GFX_TS_NORMAL, 0, 0);
        return;
    }
    if (a && a->kind == COURSE_TEX_SCROLL)
        PutScroll(a, l);
    else
        gfx_tex_offset(l, 0.0f, 0.0f);
    gfx_tex_gen(l, GFX_TG_UV, GFX_TS_POSITION, 0, 0);
}

/* A world matrix of rows of three. */
static inline void PutWorld43(const Mat43 *m, GfxList *l)
{
    Mat44 w = mat44_identity();

    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 3; k++)
            w.m[i][k] = m->m[i][k];
    gfx_matrix(l, GFX_WORLD, w.f);
}

#endif
