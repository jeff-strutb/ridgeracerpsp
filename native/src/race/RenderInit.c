/* The drawing of the course from the list a CMapClip made (MapClip.c), and the setting up and freeing of the
 * course's models and textures.
 *
 * Meshes are drawn whole: the original's cutting of strips at the sides of the view, and its test of each
 * strip, served only the limits of its graphics chip (race/PolygonClip.h). */
#include <stdio.h>

#include "race/EventJob.h"
#include "race/Fireworks.h"
#include "race/GeStateReset.h"
#include "race/MapLight.h"
#include "race/MapManager.h"
#include "race/MapReflect.h"
#include "race/RenderInit.h"
#include "system/CameraView.h"
#include "system/Dither.h"
#include "system/PackReloc.h"
#include "system/TextureGroup.h"
#include "system/TextureManager.h"
#include "course_draw.h"

int32_t g_clipModelAmbientOn;
GfxColor g_clipModelAmbient;
int32_t g_clipModelSparkState;

/* What the pictures between two ticks know the drawn things by: the scenery that goes with the eye moves,
   the rest stands still and needs no name. */
static const void *s_owner;
static int32_t s_part;
static void Name(GfxList *l, const void *owner, int32_t part)
{
    s_owner = owner;
    s_part = part;
    gfx_object(l, owner, part);
}

/* The view's projection with another far plane. */
static void PutProjection(const CView *v, float zFar, GfxList *l)
{
    Mat44 m = v->proj;

    m.f[10] = -(zFar + v->zNear) / (zFar - v->zNear);
    m.f[14] = zFar * -2.0f * v->zNear / (zFar - v->zNear);
    gfx_matrix(l, GFX_PROJ, m.f);
}

/* Marks in the stencil where an object is drawn; the water is drawn only on marks. */
static void StencilMark(GfxList *l)
{
    gfx_stencil_op(l, GFX_KEEP, GFX_KEEP, GFX_REPLACE);
    gfx_stencil_func(l, GFX_ALWAYS, 0xff, 0xff);
    gfx_enable(l, GFX_STENCIL_TEST);
}

/* The state an object's type and flags ask for. */
static void BeginObject(const CourseObject *o, int32_t marks, GfxList *l)
{
    WriteDither(l);
    g_clipModelAmbientOn = 0;
    if (o->type == 1) {
        StencilMark(l);
    } else if (o->type == 5) {
        gfx_stencil_op(l, GFX_KEEP, GFX_KEEP, GFX_KEEP);
        gfx_stencil_func(l, GFX_NOTEQUAL, 0, 0xff);
        gfx_enable(l, GFX_STENCIL_TEST);
        WriteDither2(l);
        g_clipModelAmbientOn = 1;
        g_clipModelAmbient = g_mapManager.env.ambient;
    } else if (!marks) {
        gfx_disable(l, GFX_STENCIL_TEST);
    } else {
        StencilMark(l);
    }
    g_clipModelSparkState = (o->flags & COURSE_OBJ_FIREWORKS) != 0;
    gfx_set(l, GFX_FOG, o->fogOff == 0 && (o->flags & COURSE_OBJ_FOG));
}

/* Queues the meshes of a piece that are in view. */
static void QueuePiece(const CMapClip *self, const CoursePiece *p, CTexGroupTable *table, int32_t mirrored)
{
    for (uint32_t i = 0; i < p->ngroups; i++) {
        const CourseMeshGroup *g = p->group[i];
        int reflect = g->anim && g->anim->kind == COURSE_TEX_TURN && !mirrored;

        for (uint32_t j = 0; j < g->nmeshes; j++)
            if (CMapClip_InView(self, &g->mesh[j]->sphere))
                CTexGroupTable_Add(table, g->mesh[j], 0, reflect);
    }
}

/* @from 0x0d6280
   Walks a list of commands. A number is an event, which draws itself, or a piece of the current object,
   which is queued; the queue is drawn when the next command comes. */
void DrawClipList(CMapClip *self, const int16_t *cmd, GfxList *l, CView *v, int32_t mirrored,
                  int32_t resume)
{
    const CourseObject *objects = g_mapManager.events.objects;
    const CourseObject *o = NULL;
    CTexGroupTable *pend = NULL;
    int32_t kind = -1;
    int32_t marks = 0;
    const Mat44 *m = &v->view;
    Mat44 t = mat44_identity();

    (void)resume;
    CView_LoadClip(v);
    gfx_front_face(l, g_courseDrawMirrored ? mirrored != 0 : mirrored == 0);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_tex_double(l, 1);
    gfx_enable(l, GFX_ALPHA_TEST);
    /* Environment maps: the normal turned into the view, from -1..1 to the texture's 0..1. The third
       row is one number off, as in the original. */
    t.m[0][0] = m->f[0];
    t.m[0][1] = m->f[1];
    t.m[1][0] = m->f[4];
    t.m[1][1] = m->f[5];
    t.m[2][0] = m->f[7];
    t.m[2][1] = m->f[8];
    t.m[2][2] = 0.0f;
    t.m[3][0] = t.m[3][1] = 0.5f;
    t.m[3][2] = 1.0f;
    gfx_matrix(l, GFX_TEXMTX, t.f);
    gfx_color_material(l, GFX_CM_AMBIENT);
    gfx_ambient(l, 0xffffffff);
    g_clipEyeWorldMatrix.f[9] = v->pos.x;
    g_clipEyeWorldMatrix.f[10] = 0.0f;
    g_clipEyeWorldMatrix.f[11] = v->pos.z;
    Name(l, NULL, 0);

    for (;;) {
        int32_t c = (uint16_t)*cmd++;

        if (c >= 0x8000 && pend) {
            DrawTextureGroups(pend, v, l);
            pend = NULL;
        }
        if (c == CLIP_END || c == CLIP_MARK)
            break;
        switch (c) {
        case CLIP_RESET:
            cmd++;
            break;
        case CLIP_OBJECT:
            o = &objects[*cmd++];
            BeginObject(o, marks, l);
            pend = o->model ? o->model->table : NULL;
            if (pend)
                CTexGroupTable_Reset(pend);
            break;
        case CLIP_FAR:
            kind = *cmd++;
            if (kind == 1)
                gfx_disable(l, GFX_STENCIL_TEST);
            ResetLastMeshState();
            break;
        case CLIP_FIRST:
            gfx_depth_write(l, 0);
            gfx_disable(l, GFX_DEPTH_TEST);
            Name(l, self, CLIP_FIRST);
            PutWorld43(&g_clipEyeWorldMatrix, l);
            marks = 0;
            break;
        case CLIP_BOXED:
            gfx_depth_write(l, 0);
            gfx_disable(l, GFX_DEPTH_TEST);
            Name(l, NULL, 0);
            PutWorld43(&g_clipFixedWorldMatrix, l);
            PutProjection(v, 3000000.0f, l);
            marks = 0;
            break;
        case CLIP_COURSE:
            gfx_depth_write(l, 1);
            gfx_enable(l, GFX_DEPTH_TEST);
            Name(l, NULL, 0);
            PutWorld43(&g_clipFixedWorldMatrix, l);
            PutProjection(v, v->zFar, l);
            marks = !mirrored;
            break;
        case CLIP_FOG:
            break;
        default:
            if (kind == 1) {
                CEventBuffer *b = self->shade->bands[c].buf;

                g_eventRunHandlers[b->ev->type](b, l);
                gfx_object(l, s_owner, s_part);
            } else if (pend) {
                QueuePiece(self, o->model->piece[c], pend, mirrored);
            }
            break;
        }
    }
    Name(l, NULL, 0);
    gfx_tex_double(l, 0);
    gfx_front_face(l, 1);
    gfx_tex_offset(l, 0.0f, 0.0f);
    gfx_ambient(l, 0xffffffff);
    gfx_depth_write(l, 1);
    gfx_disable(l, GFX_STENCIL_TEST);
    gfx_enable(l, GFX_ALPHA_TEST);
    gfx_alpha_func(l, GFX_GEQUAL, 1, 0xff);
}

/* @from 0x0d710c */
void FinishClipList(CMapClip *self)
{
    (void)self;
}

/* @from 0x0d7114 */
void RenderNothing1(void *self)
{
    (void)self;
}

/* @from 0x0d711c */
void InitModel(CourseModel *model)
{
    if (!RelocatePackage(model))
        fprintf(stderr, "Model Init Failed\n");
}

/* @from 0x0d7154
   Enters a file's textures, in an area to be freed with it or on their own. */
void InitTexture(TexFile *file, int32_t unused, int32_t area)
{
    (void)unused;
    if (!(area == -1 ? EnterTextureFile(file, 0) : LoadTexturesIntoArea(area, file, 0)))
        fprintf(stderr, "Texture Init Failed\n");
}

/* @from 0x0d71b8 */
void FreeModel(CourseModel *model)
{
    FreeTexGroups(model);
}

/* @from 0x0d71d4 */
void FreeTexture(TexFile *file)
{
    DropTextureFile(file);
}

/* @from 0x0d71f0 */
void RenderNothing2(void *self)
{
    (void)self;
}

/* @from 0x0d71f8
   Draws what is queued, group by group and texture by texture; a group's state is set before its first
   mesh. */
void DrawTextureGroups(CTexGroupTable *tg, CView *view, GfxList *l)
{
    for (int32_t i = 0; i < tg->n; i++) {
        const TexGroup *g = &tg->groups[i];
        int started = 0;

        for (int32_t j = 0; j < g->n; j++) {
            const TexBucket *b = &g->b[j];

            if (!b->head)
                continue;
            if (!started) {
                const CourseTexAnim *a = g->owner->anim;

                PutGroupState(&g->owner->state, l);
                if (a && a->kind == COURSE_TEX_TURN)
                    SetReflectionTurn(a->u);
                PutTexAnim(a, l);
                started = 1;
            }
            if (b->key)
                WriteTextureSelect(b->key, l);
            gfx_set(l, GFX_TEXTURE, b->key != NULL);
            for (const DrawRec *r = b->head; r; r = r->next)
                DrawQueuedObject(r->obj, view, r->reflect, l);
        }
    }
}

/* @from 0x0d7568
   Draws a mesh. One with soft edges is drawn again without depth, letting through what the alpha test
   held back; the depth writes then stay off for the rest of its group, as in the original. */
void DrawQueuedObject(CourseMesh *obj, CView *view, int32_t reflect, GfxList *l)
{
    float bias = g_mapReflect.texBiasOn ? g_mapReflect.texBias : obj->lodBias;
    const GfxVtx *v = NULL;

    (void)view;
    gfx_tex_level(l, GFX_LEVEL_AUTO, (float)(int8_t)rr_round(bias * 16.0f) / 16.0f);
    if (reflect && obj->mesh.nvtx) {
        v = WriteReflectedMesh(&obj->mesh);
        gfx_object(l, obj, 1);
    }
    if (g_clipModelAmbientOn)
        gfx_ambient(l, g_clipModelAmbient | 0xff000000u);
    if (g_clipModelSparkState)
        WriteSparkRenderState(&g_effectMgr, l);
    PutMeshState(obj, l);
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1) {
            if (!(obj->flags & COURSE_MESH_SOFT_EDGE))
                break;
            gfx_depth_write(l, 0);
            gfx_alpha_func(l, GFX_LEQUAL, 0xfe, 0xff);
        }
        if (v)
            PutMeshVertices(&obj->mesh, GFX_V_COLOR | GFX_V_UV, v, l);
        else
            gfx_mesh(l, &obj->mesh);
    }
    if (v)
        gfx_object(l, s_owner, s_part);
}
