/* The scenery that the cars' bodywork reflects: the course's mountains drawn small into a texture, bent
 * outwards, with a ring over it that fades it out at the edge. Also the settings of the back mirror. */
#include "race/MapManager.h"
#include "race/MapReflect.h"
#include "race/PolygonClip.h"
#include "sequence/RaceView.h"
#include "system/Dither.h"
#include "system/TextureManager.h"
#include "course_draw.h"

#define MAP_REFLECT_DEFAULTS { \
    .w = 180, .h = 38, .y = 10, .pitch = -6.0f, .nearDistance = 0.9f, .farDistance = 2000.0f, \
    .fov = 45.0f, .aspect = 0.9f, .depth = 300, .setAtStart52 = 64, .setAtStart56 = 64, \
    .textureFov = 100.0f, .textureNear = 1.0f, .textureFar = 4000.0f, .textureClipPush = 0.9f, \
    .textureScale = 1.0f, .ringAlpha = 255, .ringInnerRadius = 28.0f, .drawRing = 1, \
    .setAtStart96 = 1000.0f, .viewDistance = 1.0f, .setAtStart108 = 1.0f, .setAtStart112 = -1.0f, \
    .setAtStart136 = 10, .setAtStart144 = 11, .setAtStart152 = 10, .setAtStart160 = 11 }

/* @from 0x02c8d8 0x02c91c */
MapReflect g_mapReflect = MAP_REFLECT_DEFAULTS;
GfxList *g_reflectionRingList;

enum { RING_STEPS = 33 };
static GfxVtx s_ring[RING_STEPS * 2];

/* @from 0x02bbc0
   Records the ring: round the middle of the 64 x 64 texture, from outside its edge in to the inner
   radius. It multiplies the picture by twice its alpha. */
void BuildReflectionRing(void)
{
    GfxList *l;

    if (!g_reflectionRingList)
        g_reflectionRingList = gfx_list_new();
    else
        gfx_list_reset(g_reflectionRingList);
    for (int i = 0; i < RING_STEPS; i++) {
        const float centre = 32.0f;
        float t = (float)i / 32.0f * 2.0f * 3.24159f;
        float radius[2] = { 33.0f, g_mapReflect.ringInnerRadius };
        int32_t alpha[2] = { g_mapReflect.ringAlpha, 0x80 };

        for (int k = 0; k < 2; k++) {
            GfxVtx v = { 0 };

            v.x = (float)rr_f2i(rr_cosf(t) * radius[k] + centre);
            v.y = (float)rr_f2i(rr_sinf(t) * radius[k] + centre);
            v.color = GFX_RGBA(255, 255, 255, alpha[k] & 0xff);
            s_ring[i * 2 + k] = v;
        }
    }
    l = g_reflectionRingList;
    gfx_enable(l, GFX_BLEND);
    gfx_blend(l, GFX_OP_ADD, GFX_F_FIX, GFX_F_2SRC_ALPHA, 0x000000, 0xffffff);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_ALPHA_TEST);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_TEXTURE);
    gfx_draw_2d(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR, s_ring, RING_STEPS * 2);
}

/* Draws a piece of an object: every mesh pushed away from the camera, and named, so that it bends smoothly
   between ticks. */
static void DrawPiece(const CourseObject *o, int32_t piece, int32_t withEye, CInfo **last, GfxList *l)
{
    const CoursePiece *p = o->model->piece[piece];

    for (uint32_t i = 0; i < p->ngroups; i++) {
        const CourseMeshGroup *g = p->group[i];

        PutGroupState(&g->state, l);
        if (!g->anim)
            gfx_tex_offset(l, 0.0f, 0.0f);
        else if (g->anim->kind == COURSE_TEX_SCROLL)
            PutScroll(g->anim, l);
        if (o->flags & 1) {
            const Vec4 *c = &g_mapManager.env.dEnv;

            gfx_ambient(l, GFX_RGBA(rr_f2i(c->x * 255.0f), rr_f2i(c->y * 255.0f), rr_f2i(c->z * 255.0f),
                                    255));
        } else {
            gfx_ambient(l, 0xffffffff);
        }
        for (uint32_t j = 0; j < g->nmeshes; j++) {
            const CourseMesh *m = g->mesh[j];

            if (!m->texture) {
                gfx_disable(l, GFX_TEXTURE);
            } else if (m->texture != *last) {
                WriteTextureSelect(m->texture, l);
                gfx_enable(l, GFX_TEXTURE);
                *last = m->texture;
            }
            gfx_object(l, m, 2);
            PushStripsFromCamera(withEye, m, l);
        }
    }
}

/* @from 0x02bdcc
   Draws the reflection's list of the course: the objects that go with the eye, then those that stand on
   the course, then the ring. */
void DrawReflectedCourse(CMapClip *part, RaceView *view, GfxList *l)
{
    const CourseObject *objects = g_mapManager.events.objects;
    const CourseObject *o = NULL;
    const int16_t *cmd = part->list;
    CInfo *last = (CInfo *)(intptr_t)-1;        /* none yet */
    int32_t withEye = 0;

    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_tex_double(l, 1);
    for (int i = 0; i < 4; i++)
        gfx_disable(l, (GfxCap)(GFX_LIGHT0 + i));
    g_reflectEyeWorldMatrix.f[9] = view->base.pos.x * g_mapReflect.textureScale;
    g_reflectEyeWorldMatrix.f[10] = 0.0f;
    g_reflectEyeWorldMatrix.f[11] = view->base.pos.z * g_mapReflect.textureScale;
    if (g_mapReflect.maskMode == 3) {
        gfx_disable(l, GFX_DITHER);
        gfx_write_mask(l, 0xff000000);
    }
    WriteDitherCourse(l);
    gfx_enable(l, GFX_DITHER);
    for (;;) {
        int32_t c = (uint16_t)*cmd++;

        if (c == CLIP_END)
            break;
        switch (c) {
        case CLIP_RESET:
        case CLIP_FAR:
            cmd++;
            break;
        case CLIP_OBJECT:
            o = &objects[*cmd++];
            break;
        case CLIP_FIRST:
            gfx_depth_write(l, 0);
            gfx_disable(l, GFX_FOG);
            gfx_disable(l, GFX_DEPTH_TEST);
            PutWorld43(&g_reflectEyeWorldMatrix, l);
            withEye = 1;
            break;
        case CLIP_COURSE:
            gfx_depth_write(l, 1);
            gfx_disable(l, GFX_FOG);
            gfx_enable(l, GFX_DEPTH_TEST);
            PutWorld43(&g_reflectFixedWorldMatrix, l);
            withEye = 0;
            break;
        default:
            if (c < 0x8000 && o && o->model)
                DrawPiece(o, c, withEye, &last, l);
            break;
        }
    }
    gfx_object(l, NULL, 0);
    if (g_mapReflect.drawRing && g_reflectionRingList)
        gfx_call(l, g_reflectionRingList);
    gfx_tex_double(l, 0);
    gfx_front_face(l, 1);
    gfx_write_mask(l, 0);
    gfx_enable(l, GFX_DITHER);
}

/* @from 0x02c650 0x02c760
   The settings as the game starts with them; g_mapReflect has them from the beginning. The scenery is
   left as it is. */
void MapReflect_Init(MapReflect *self)
{
    MapReflect m = MAP_REFLECT_DEFAULTS;

    m.scenery = self->scenery;
    *self = m;
}

/* @from 0x02c870 */
void SelectReflectionScenery(void)
{
    g_mapReflect.scenery = DbFindRow(&g_courseDataBase, "Mountain_N", 0);
}
