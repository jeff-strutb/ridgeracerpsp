/* The drawing of one course object at a matrix of the caller's, for the events: its world matrix, then
 * every mesh group of the object's first piece with its state and every mesh with its texture. What was set
 * last is remembered from one object to the next (GeStateReset.c). */
#include "race/GeModelDisplayList.h"
#include "system/TextureManager.h"
#include "course_draw.h"

Mat44 g_scaledWorldMatrix;

/* @from 0x0fea50
   The object's world matrix, with its three axes made 50000 times longer for a scaled object; the others
   have their fog switched on or off by their flag. */
void WriteWorldMatrix(const Mat44 *m, GfxList *l, uint32_t flags)
{
    Mat44 w = *m;

    w.m[0][3] = w.m[1][3] = w.m[2][3] = 0.0f;
    w.m[3][3] = 1.0f;
    if (flags & COURSE_OBJ_SCALED) {
        for (int i = 0; i < 3; i++)
            for (int k = 0; k < 3; k++)
                w.m[i][k] *= 50000.0f;
        g_scaledWorldMatrix = w;
        gfx_matrix(l, GFX_WORLD, w.f);
        return;
    }
    gfx_matrix(l, GFX_WORLD, w.f);
    gfx_set(l, GFX_FOG, (flags & COURSE_OBJ_FOG) != 0);
}

/* @from 0x0fed1c */
void WritePartListEnd(GfxList *l)
{
    gfx_ambient(l, 0xffffffff);
    gfx_enable(l, GFX_DITHER);
}

/* A group's meshes. A mesh without a texture switches texturing off and the next one that has the texture
   set last does not switch it on again, as in the original. */
static void PutMeshes(const CourseMeshGroup *g, GfxList *l)
{
    for (uint32_t j = 0; j < g->nmeshes; j++) {
        const CourseMesh *mesh = g->mesh[j];

        if (!mesh->texture) {
            gfx_disable(l, GFX_TEXTURE);
        } else if (mesh->texture != g_lastMeshTexture) {
            WriteTextureSelect(mesh->texture, l);
            gfx_enable(l, GFX_TEXTURE);
            g_lastMeshTexture = mesh->texture;
        }
        PutMesh(mesh, l);
    }
}

/* The object's first piece; NULL for an object without a model. */
static const CoursePiece *ObjectPiece(const CourseObject *o)
{
    return o->model && o->model->npieces ? o->model->piece[0] : NULL;
}

/* @from 0x0fed54
   Draws an object with its textures where their groups place them. */
void WriteModelListAtMatrix(int32_t idx, const Mat44 *mat, GfxList *l, GfxColor color)
{
    const CourseObject *o = &g_mapManager.events.objects[idx];
    const CoursePiece *p = ObjectPiece(o);

    WriteWorldMatrix(mat, l, o->flags);
    for (uint32_t i = 0; p && i < p->ngroups; i++) {
        CourseMeshGroup *g = p->group[i];

        if (g_lastMaterialGroup != g) {
            PutGroupState(&g->state, l);
            g_lastMaterialGroup = g;
            PutTexAnim(g->anim, l);
        }
        gfx_ambient(l, color);
        PutMeshes(g, l);
    }
    WritePartListEnd(l);
}

/* @from 0x0ff0ec
   Draws an object with every texture shifted by (u, v). */
void WriteModelListAtScreenPoint(int32_t idx, const Mat44 *mat, GfxList *l, GfxColor color, float u,
                                 float v)
{
    const CourseObject *o = &g_mapManager.events.objects[idx];
    const CoursePiece *p = ObjectPiece(o);

    WriteWorldMatrix(mat, l, o->flags);
    for (uint32_t i = 0; p && i < p->ngroups; i++) {
        CourseMeshGroup *g = p->group[i];

        if (g_lastMaterialGroup != g) {
            PutGroupState(&g->state, l);
            g_lastMaterialGroup = g;
        }
        gfx_tex_offset(l, u, v);
        gfx_ambient(l, color);
        PutMeshes(g, l);
    }
    WritePartListEnd(l);
}

/* @from 0x0ff388
   Draws an object lit by the fourth light too, with its material colours white. It does not note the
   group it set, so the next object sets its own again unless it was the one noted before. */
void WriteModelListFromMatrixFloats(int32_t idx, const Mat44 *mat, GfxList *l, GfxColor color)
{
    const CourseObject *o = &g_mapManager.events.objects[idx];
    const CoursePiece *p = ObjectPiece(o);

    WriteWorldMatrix(mat, l, o->flags);
    for (uint32_t i = 0; p && i < p->ngroups; i++) {
        CourseMeshGroup *g = p->group[i];

        if (g_lastMaterialGroup != g) {
            PutGroupState(&g->state, l);
            PutTexAnim(g->anim, l);
        }
        gfx_ambient(l, color);
        gfx_enable(l, GFX_LIGHT3);
        gfx_material(l, 0, 0xffffff, 0xffffff, 0xffffff);
        PutMeshes(g, l);
    }
    gfx_disable(l, GFX_LIGHT3);
    WritePartListEnd(l);
}
