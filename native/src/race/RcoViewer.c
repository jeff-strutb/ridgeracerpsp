/* The scene in which a new car is shown: a small course of its own, on which the car and the camera are moved
 * by an animation each, lit by the course's light and two spot lights over the car. */
#include "race/RcoViewer.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "race/EventData.h"
#include "race/FadeSequence.h"
#include "race/RecordTable.h"
#include "sequence/FadeColourState.h"
#include "sequence/FadeStateReaders.h"
#include "system/Graphics.h"
#include "system/MainLoopJob.h"
#include "system/Model.h"
#include "system/TextureManager.h"

/* A move of more than this in one tick, or a turn, is a cut of the camera or the animation's new start, not a
   movement: 5 metres, which is 300 metres a second, and 20 degrees. */
#define CUT_DISTANCE    5000.0f
#define CUT_ANGLE       0.349f

/* The lens, half its vertical angle. */
static void SetLens(CView *v, float half)
{
    v->halfFov = half;
    v->scale = 1.0f / TanRational(half);
}

/* @from 0x0e5460 0x0e55c0
   A full-screen camera at the origin with a lens of 60 degrees, and the screen in full colours. */
void RcoViewer_Init(RcoViewer *self)
{
    CView *v = &self->base.base;

    memset(self, 0, sizeof *self);
    v->widthSign = 1;
    SetLens(v, 1.0471967f * 0.5f);
    v->aspect = 1.7647059f;
    v->zNear = 300.0f;
    v->zFar = 3000000.0f;
    v->halfW = 240.0f;
    v->halfH = 136.0f;
    v->clipHalfWidth = 1400.0f;
    v->clipHalfHeight = 1400.0f;
    v->x = 2048;
    v->y = 2048;
    v->w = v->widthSign * 480;
    v->h = 272;
    SwitchPixelFormat(3, 0);
}

/* @from 0x0e5720 0x0e5740 */
void RcoViewer_Fini(RcoViewer *self)
{
    (void)self;
    SwitchPixelFormat(1, 0);
}

/* The number of the texture the paint reflects: that of the course's groups whose texture turns or is an
   environment, the last one of the pieces that have any. 0: none. */
static uint32_t FindEnvMap(const CourseEvents *events)
{
    uint32_t found = 0;

    for (int32_t i = 0; i < events->header->nObjects; i++) {
        const CourseModel *model = events->objects[i].model;

        for (uint32_t j = 0; model && j < model->npieces; j++) {
            const CoursePiece *piece = model->piece[j];

            for (uint32_t k = 0; k < piece->ngroups; k++) {
                const CourseMeshGroup *g = piece->group[k];

                if (g->anim && (g->anim->kind == COURSE_TEX_TURN || g->anim->kind == COURSE_TEX_ENV))
                    found = g->nmeshes ? g->mesh[0]->textureId : 0;
                if (found)
                    break;
            }
        }
    }
    return found;
}

/* @from 0x0e5760
   Loads the course and the car, starts the two animations and sets the spot lights up for the course's kind of
   light. */
void RcoViewerInit(RcoViewer *v, CModelHeader *carModel, TexFile *carTextures, PalFile *clut,
                   CourseModelPack *model, TexFile *texVram, TexFile *texMem, CourseEventsFile *mapClip,
                   EventFile *event, const void *envC, const void *envD, const ExcelFile *motion,
                   const RoadPoint *roadArea, const Danmen *danmen, int32_t roadSize,
                   const void *carMotion, const void *cameraMotion, int32_t colour)
{
    MapManager *map = &g_mapManager;

    CourseAreas_SetupRoad(&map->areas, roadArea, (uint32_t)roadSize, danmen);
    MapManager_AllocateFree(map, texVram, 2);
    MapManager_Allocate(map, model, texMem, mapClip, event, envC, envD, motion, NULL, NULL, NULL, NULL, NULL,
                        NULL, NULL, NULL, 0);
    RcoViewerResetCamera(v, v);
    v->scene = calloc(1, sizeof *v->scene);
    CCarModel_Init(v->scene);
    gfx_object_cut(v->scene);
    if (!LoadTexturesIntoArea(2, carTextures, 0)) {
        fprintf(stderr, "RcoViewerInit: the car has no texture file\n");
        abort();
    }
    CCarModel_SetupCarModel(v->scene, carModel, 2, clut, colour);
    v->scene->model.texSet = colour;
    MotionClear(&v->camera, cameraMotion);
    MotionClear(&v->car, carMotion);
    v->wheelTurn0 = v->wheelTurn1 = 0.0f;
    v->lastCarPos.x = v->lastCarPos.y = v->lastCarPos.z = 0.0f;
    v->envMap = FindEnvMap(&map->events);
    PictureFadeStart(3);
    g_pictureFadeOn = 1;
    SetupSpotLight(&v->spot1, 0, map->env.cls);
    SetupSpotLight(&v->spot2, 1, map->env.cls);
}

/* @from 0x0e5a1c */
void RcoViewerFree(RcoViewer *v)
{
    MapManager_Delete(&g_mapManager);
    CCarModel_Release(v->scene);
    free(v->scene);
    v->scene = NULL;
    PictureFadeUpdate();
}

/* A colour of 0..1 as packed bytes, no alpha. */
static GfxColor Pack(const Vec4 *c)
{
    return (uint32_t)rr_f2i(c->x * 255.0f) | (uint32_t)rr_f2i(c->y * 255.0f) << 8 |
           (uint32_t)rr_f2i(c->z * 255.0f) << 16;
}

/* @from 0x0e5a60
   The scene at frame t. The camera and the car go to their places; the wheels turn by the way the car has
   gone, once the course's frame for it has passed; then the course is drawn under its own light and the car
   under the course's light for cars, with the two spot lights added. */
void RcoViewerDraw(RcoViewer *v, float t)
{
    MapManager *map = &g_mapManager;
    CMapEnv *env = &map->env;
    CCarModel *car = v->scene;
    Vec4 way;
    GfxList *l;

    if (g_mainLoopJob->catchUp)
        return;
    RcoViewerPlaceCamera(v, v, t);
    v->car.wantedTime = t;
    MotionSeek(&v->car);
    car->model.lightAmbient[0] = Pack(&env->cAmb);
    car->model.lightDiffuse[0] = Pack(&env->cDiff);
    car->model.lightSpecular[0] = Pack(&env->cSpec);
    car->model.lightDir[0].x = env->diffDir.x;
    car->model.lightDir[0].y = env->diffDir.y;
    car->model.lightDir[0].z = env->diffDir.z;
    car->pos = v->car.pos;
    car->rot = v->car.rot;
    float front = car->model.data->frontRadius * 6.28318f;
    float rear = car->model.data->rearRadius * 6.28318f;
    Vec3Sub(&way, &v->car.pos, &v->lastCarPos);
    float d = Vec3Length(&way);
    v->lastCarPos = v->car.pos;
    if (d > CUT_DISTANCE)
        gfx_object_cut(car);
    if (env->tireRot < t) {
        v->wheelTurn0 -= d / front * 3.14159f * 2.0f;
        v->wheelTurn1 -= d / rear * 3.14159f * 2.0f;
    }
    car->wheelRot[0].x = v->wheelTurn0;
    car->wheelRot[1].x = v->wheelTurn0;
    car->wheelRot[2].x = v->wheelTurn1;
    car->wheelRot[3].x = v->wheelTurn1;
    CCarModel_PlaceDefaultLight(car, &v->base.base.view);
    car->detail = 0;
    car->model.lights = 1;
    if (v->envMap)
        CCarModel_SetTexture(car, v->envMap);

    l = BeginCallList();
    CView_Apply(&v->base.base);
    const float *dir = &env->diffDir.x;
    GfxColor amb = Pack(&env->mAmb), diff = Pack(&env->mDiff), spec = Pack(&env->mSpec);
    gfx_specular_power(l, env->mSpecP);
    gfx_light_separate_specular(l, 1);
    gfx_light_color(l, 0, 0, 0, spec);
    gfx_light(l, 0, GFX_LIGHT_DIRECTIONAL, GFX_LC_DIFFUSE_SPECULAR, dir);
    gfx_light_color(l, 1, amb, diff, 0);
    gfx_light(l, 1, GFX_LIGHT_DIRECTIONAL, GFX_LC_DIFFUSE, dir);
    gfx_light_color(l, 2, amb, diff, spec);
    gfx_light(l, 2, GFX_LIGHT_DIRECTIONAL, GFX_LC_DIFFUSE_SPECULAR, dir);
    gfx_disable(l, GFX_LIGHT0);
    gfx_disable(l, GFX_LIGHT1);
    gfx_disable(l, GFX_LIGHT2);
    gfx_disable(l, GFX_LIGHT3);
    SendSpotLight(&v->spot1, 3, NULL);
    gfx_fog(l, env->fog.start, env->fog.end, env->fog.color);
    map->frameCount++;
    map->clearedAtAllocate13008 += 1.0f;
    MapManager_Update(map, 0, &v->base);
    MapManager_Draw(map, 0, &v->base, l);

    gfx_ambient(l, 0xff000000);
    gfx_specular_power(l, env->cSpecP);
    SendSpotLight(&v->spot1, 2, &car->model.lightSpace);
    SendSpotLight(&v->spot2, 3, &car->model.lightSpace);
    gfx_enable(l, GFX_LIGHT0);
    gfx_enable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_LIGHT1);
    gfx_enable(l, GFX_LIGHT2);
    gfx_enable(l, GFX_LIGHT3);
    WriteRenderState(l);
    car->model.list = l;
    CCarModel_Draw(car, MODEL_PASS_VIEW, l);
    WriteStencilEnd(l);
    gfx_object(l, NULL, 0);
    EndCallList();
}

/* @from 0x0e6124
   The camera back to the origin; what it shows next has nothing to do with what it showed. */
void RcoViewerResetCamera(RcoViewer *unused, RcoViewer *v)
{
    (void)unused;
    v->base.base.pos = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    v->base.clearedAtReset568 = 0;
    v->base.angleX = 0.0f;
    v->base.angleY = 0.0f;
    v->base.angleZ = 0.0f;
    v->base.lapsDone = 0;
    v->base.coursePos = 0.0f;
    v->base.cameraCut = 0;
    gfx_cut();
}

/* An angle as WrapAngle leaves it. */
static float Wrapped(float a)
{
    Angle w = { a };

    WrapAngle(&w);
    return w.a;
}

/* @from 0x0e617c
   Puts c where v's camera animation is at frame t, with the course's lens (in degrees). */
void RcoViewerPlaceCamera(RcoViewer *v, RcoViewer *c, float t)
{
    CView *view = &c->base.base;
    Motion *s = &v->camera;
    Matrix m;
    Vec4 way;

    s->wantedTime = t;
    MotionSeek(s);
    Vec3Sub(&way, &s->pos, &view->pos);
    if (Vec3Length(&way) > CUT_DISTANCE || fabsf(Wrapped(s->rot.x - c->base.angleX)) > CUT_ANGLE ||
        fabsf(Wrapped(s->rot.y - c->base.angleY)) > CUT_ANGLE ||
        fabsf(Wrapped(s->rot.z - c->base.angleZ)) > CUT_ANGLE)
        gfx_cut();
    SetLens(view, g_lensAngle / 180.0f * 3.14159f * 0.5f);
    view->pos.x = s->pos.x;
    view->pos.y = s->pos.y;
    view->pos.z = s->pos.z;
    c->base.angleX = s->rot.x;
    c->base.angleY = s->rot.y;
    c->base.angleZ = s->rot.z;
    c->base.eyeKept.x = s->pos.x;
    c->base.eyeKept.y = s->pos.y;
    c->base.eyeKept.z = s->pos.z;
    PushTransform();
    SetIdentityTransform();
    RotateZ(Wrapped(c->base.angleZ));
    RotateY(Wrapped(c->base.angleY));
    RotateX(Wrapped(c->base.angleX));
    SetTranslation(view->pos.x, view->pos.y, view->pos.z);
    InvertTransform();
    StoreTransform(&m);
    PopTransform();
    CView_SetView(view, &m);
}

/* @from 0x0e62d0 */
float RcoViewerLength(RcoViewer *v)
{
    float camera = MotionLength(&v->camera);
    float car = MotionLength(&v->car);

    return car < camera ? camera : car;
}

/* @from 0x0e6334
   Starts an animation at its first frame. */
void MotionClear(Motion *p, const void *data)
{
    p->wantedTime = 0.0f;
    memset(&p->anim, 0, sizeof p->anim);
    SetupParamBlock(&p->anim, data);
}

/* @from 0x0e6378
   The place and the angles at wantedTime, or at the last frame when that has passed: the first record is the
   place, the second the turn. */
void MotionSeek(Motion *s)
{
    float last = (float)(s->anim.hdr->frames - 1);
    float t = s->wantedTime;
    PoseKey place, turn;

    s->anim.time = last <= t ? last : t;
    BuildKeyAtTime(&place, &s->anim, NULL, 0);
    BuildKeyAtTime(&turn, &s->anim, NULL, 1);
    s->pos.x = place.pos.x;
    s->pos.y = place.pos.y;
    s->pos.z = place.pos.z;
    s->rot.x = (float)(int16_t)turn.rot[0] * 6.2831855f * 1.52587890625e-05f;
    s->rot.y = (float)(int16_t)turn.rot[1] * 6.2831855f * 1.52587890625e-05f;
    s->rot.z = (float)(int16_t)turn.rot[2] * 6.2831855f * 1.52587890625e-05f;
}

/* @from 0x0e6460 */
float MotionLength(Motion *s)
{
    return (float)s->anim.hdr->frames;
}

/* @from 0x0e6474
   The two spot lights over the car, one behind the other, for each of the two kinds of light. */
void SetupSpotLight(SpotLight *l, int32_t idx, int32_t cls)
{
    static const struct {
        float exponent;
        float x, y, z;
        int32_t ambient[3];
    } kLights[2][2] = {
        { { 10.0f, -0.6f, 6.0f, -11.0f, { 60, 50, 60 } }, { 7.0f, -0.6f, 6.0f, -15.1f, { 40, 40, 40 } } },
        { { 6.0f, -0.0f, 6.0f, -9.0f, { 60, 50, 60 } }, { 1.0f, -0.6f, 6.0f, -19.1f, { 60, 60, 60 } } },
    };
    int k = cls == 1 ? 0 : 1, i = idx == 0 ? 0 : 1;

    *l = (SpotLight){
        .exponent = kLights[k][i].exponent,
        .cutoff = 0.0f,
        .constant = 1.0f, .linear = 0.0f, .quadratic = 0.0f,
        .x = kLights[k][i].x, .y = kLights[k][i].y, .z = kLights[k][i].z,
        .dirX = 0.0f, .dirY = 1.0f, .dirZ = 0.0f,
        .diffuseR = 166, .diffuseG = 156, .diffuseB = 150,
        .ambientR = kLights[k][i].ambient[0],
        .ambientG = kLights[k][i].ambient[1],
        .ambientB = kLights[k][i].ambient[2],
        .specularR = 128, .specularG = 128, .specularB = 128
    };
}

/* @from 0x0e66cc */
void SendSpotLight(SpotLight *s, int32_t idx, const Mat44 *m)
{
    GfxList *l = gfx_frame();
    Vec4 pos = { s->x * 1000.0f, s->y * 1000.0f, s->z * 1000.0f, 0.0f };
    Vec4 dir = { s->dirX, s->dirY, s->dirZ, 0.0f };

    Vec3Normalize(&dir, &dir);
    if (m) {
        PushTransform();
        LoadTransform(m);
        Vec3Project(&pos, &pos);
        Vec3TransformDirection(&dir, &dir);
        PopTransform();
    }
    gfx_light(l, idx, GFX_LIGHT_SPOT, GFX_LC_DIFFUSE_SPECULAR, &pos.x);
    gfx_light_dir(l, idx, &dir.x, s->exponent, s->cutoff);
    gfx_light_att(l, idx, s->constant, s->linear, s->quadratic);
    gfx_light_color(l, idx, GFX_RGBA(s->ambientR, s->ambientG, s->ambientB, 0),
                    GFX_RGBA(s->diffuseR, s->diffuseG, s->diffuseB, 0),
                    GFX_RGBA(s->specularR, s->specularG, s->specularB, 0));
}
