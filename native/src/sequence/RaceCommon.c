/* RaceCommon.c: what every kind of race shares: the start and end of its drawing, a tick of the player's
 * view and the mirror's, and the drawing of the race: the course, the cars, the mirror in its frame and
 * the scenery the cars' paint reflects. */
#include "sequence/RaceCommon.h"

#include "race/CarJobCtrl.h"
#include "race/CarManager.h"
#include "race/CarWheelEffects.h"
#include "race/FadeSequence.h"
#include "race/MapEnv.h"
#include "race/MapLight.h"
#include "race/MapManager.h"
#include "race/MapReflect.h"
#include "race/PolygonClip.h"
#include "race/Race2DBase.h"
#include "race/RaceEffects.h"
#include "rr/rr_math.h"
#include "rr/rr_os.h"
#include "sequence/FadeStateReaders.h"
#include "sequence/InfoBase.h"
#include "system/Graphics.h"
#include "system/GraphicsDraw.h"
#include "system/MainLoopJob.h"
#include "system/Pad.h"
#include "system/TextureManager.h"

enum { RACE_TEXTURE_ID = 0x0a000200, RACE_TEXTURE_SIZE = 64 };
enum { SCREEN_W = 480, SCREEN_H = 272, SCREEN_CENTRE = 2048 };
enum { SEQUENCE_WIRELESS = 3 };                 /* SequenceNumber of the race table */
enum { CAMERA_WITHOUT_EFFECTS = 0x20003 };      /* the kind of camera that shows none */
enum { PEEK_AFTER = 20 };                       /* ticks the button is held before the display comes back */

int32_t g_defaultLens = 1;
int32_t g_raceMirrored;
int32_t g_raceMirroredCopy;
int32_t g_showRivalNames;
int8_t g_viewsStepped;
int8_t g_overlayHideMode;
int8_t g_overlayPeek;
uint8_t g_overlayPeekFrames;
int32_t g_subScreenBorderRed;
int32_t g_subScreenBorderGreen;
int32_t g_subScreenBorderBlue;
uint16_t g_subScreenBorderWidth = 1;
void *g_raceSequenceObject;
GfxTarget *g_raceTexture;

static bool game_paused(void)
{
    return g_mainLoopJob->pauseMenuOpen || g_mainLoopJob->paused;
}

static float wrapped(float angle)
{
    Angle a = { angle };

    WrapAngle(&a);
    return a.a;
}

/* Points a view: its matrices and clip planes from its eye and its angles. */
static void aim_view(RaceView *v)
{
    Matrix m;

    PushTransform();
    SetIdentityTransform();
    RotateY(wrapped(v->angleY));
    RotateX(wrapped(v->angleX));
    RotateZ(wrapped(v->angleZ));
    SetTranslation(v->base.pos.x, v->base.pos.y, v->base.pos.z);
    InvertTransform();
    StoreTransform(&m);
    PopTransform();
    CView_SetView(&v->base, &m);
}

/* The view's picture: its size, mirrored when the view is, and its middle. */
static void set_picture(CView *v, int w, int h, int x, int y)
{
    v->x = x;
    v->y = y;
    v->w = v->widthSign * w;
    v->h = h;
    v->halfW = (float)w * 0.5f;
    v->halfH = (float)h * 0.5f;
}

/* @from 0x0ea8b4
   A tick of the two views: the cameras, the light and the course as they see them, the fade and the
   effects. SELECT steps what of the 2D display is hidden: in a replay all or nothing, with the view from the
   car also the mirror alone. Holding DOWN shows a hidden display for as long. */
void StepViews(int unused, RaceView *view, RaceView *mirror, int resultPulse)
{
    uint32_t buttons;

    (void)unused;
    (void)resultPulse;
    if (!game_paused()) {
        g_mapManager.frameCount++;
        g_mapManager.clearedAtAllocate13008 += 1.0f;
    }
    g_secondViewInUse = mirror->cameraMode != -1;
    g_defaultLens = view->lens == 0;
    if (g_raceMirrored) {
        g_courseDrawMirrored = 1;
        mirror->base.widthSign = -1;
        view->base.widthSign = -1;
        set_picture(&view->base, SCREEN_W, SCREEN_H, SCREEN_CENTRE, SCREEN_CENTRE);
    } else {
        g_courseDrawMirrored = 0;
    }
    if (SecondViewInUse() && mirror) {
        mirror->base.ownFrame = 1;
        aim_view(mirror);
        MapManager_Update(&g_mapManager, 1, mirror);
    }
    aim_view(view);
    CCarManager_StepCarLights(&g_carManager, view);
    CMapEnv_Update(&g_mapManager.env, view->coursePos, (float)g_courseLength);
    MapManager_Update(&g_mapManager, 0, view);
    CFadeSequence_Update(&g_fadeSequence);
    CRaceEffects_StepFrame(&g_raceEffects);

    buttons = g_padReader.buttons;
    if (g_padReader.pressed & PAD_SELECT) {
        if (g_raceInfo->replay) {
            g_overlayHideMode = (int8_t)((g_overlayHideMode + 1) % 2);
        } else if (g_defaultLens) {
            g_overlayHideMode = (int8_t)((g_overlayHideMode + 1) % 3);
        } else {
            if (g_overlayHideMode > 1)
                g_overlayHideMode = 1;
            g_overlayHideMode = (int8_t)((g_overlayHideMode + 1) % 2);
        }
    }
    if ((buttons & (PAD_RIGHT | PAD_DOWN | PAD_LEFT)) == PAD_DOWN && g_overlayHideMode) {
        if (g_overlayPeekFrames > PEEK_AFTER) {
            g_overlayPeek = 1;
        } else {
            g_overlayPeekFrames++;
            g_overlayPeek = 0;
        }
    } else {
        g_overlayPeek = 0;
        g_overlayPeekFrames = 0;
    }
    g_viewsStepped = 1;
}

/* @from 0x0eac84 */
int RaceCommonReturnZero(void)
{
    return 0;
}

/* @from 0x0eac8c */
void RaceCommonEmptyHook(void)
{
}

/* @from 0x0eac94 */
GfxTarget *GetRaceTexture(void)
{
    return g_raceTexture;
}

/* How the car manager draws a car: the player's, a ghost, or any other. */
static int manager_kind(const CRidgeCar *car)
{
    switch (car->base.carType) {
    case CAR_PLAYER:
    case CAR_NET_PLAYER:
        return 0;
    case CAR_GHOST:
        return 2;
    default:
        return 1;
    }
}

/* @from 0x0eaca0
   The race's cars are given to the effects and to the car manager, and the 2D display is shown. */
void BeginRaceSequence(CCarJobCtrlPSP *cars, int mirrored, void *sequence)
{
    int n = cars->myCarCount + cars->otherCarCount;

    g_raceMirroredCopy = mirrored;
    g_secondViewInUse = 1;
    g_raceSequenceObject = sequence;
    g_defaultLens = 1;
    g_raceMirrored = mirrored;
    CFadeSequence_Start(&g_fadeSequence);
    SetUpRaceTexture();
    g_showRivalNames = *(const uint8_t *)CDataBase_Get(&g_raceDataBase, "SequenceNumber",
                                                       g_raceInfo->sequence.name, 0, 0) == SEQUENCE_WIRELESS;
    /* By the list that keeps its order: allCars changes with every overtaking, and a car's flames, sparks and skid
       marks would go to another. */
    for (int i = 0; i < n; i++)
        g_raceEffects.carEffects.cars[i].car = cars->sortedCars[i];
    CCarManager_CarListAllocate(&g_carManager, n);
    for (int i = 0; i < n; i++) {
        CRidgeCar *car = cars->sortedCars[i];

        car->base.model.model.ownColour = 0xff000000;
        CCarManager_CarListSet(&g_carManager, i, &car->base.model, manager_kind(car), car->base.playerName);
    }
    g_viewsStepped = 0;
    g_overlayHideMode = 0;
    g_overlayPeek = 0;
    g_overlayPeekFrames = 0;
    gfx_cut();
}

/* @from 0x0eae7c */
void EndRaceSequence(void)
{
    CFadeSequence_Stop(&g_fadeSequence);
    CCarManager_CarListFree(&g_carManager);
    ReleaseRaceTexture();
}

/* The light on the cars, summed over its ambient and diffuse colours: what the tyre smoke is tinted with. */
static uint32_t smoke_colour(const MapLight *light)
{
    uint32_t sum = 0;

    for (int shift = 0; shift < 24; shift += 8) {
        int c = 0;

        for (int i = 0; i < 4; i++)
            c += (int)(light->colours[i] >> shift & 0xff);
        sum |= (uint32_t)(c > 255 ? 255 : c) << shift;
    }
    return sum;
}

/* The light at the car's place goes to its model. The car's shadow fades as the car leaves the ground in a
   jump, and is gone at a metre. */
static void light_model(CRidgeCar *car)
{
    const MapLight *light = &g_mapLight;
    CModel *model = &car->base.model.model;
    GfxColor shadow = light->shadowColour;

    if (car->base.jumpEvent) {
        float t = 1.0f - car->base.groundClearance / 1000.0f;

        if (t < 0.0f)
            t = 0.0f;
        shadow = (shadow & 0xffffff) | (uint32_t)(uint8_t)rr_f2i((float)(shadow >> 24) * t) << 24;
    }
    model->ownColour = shadow;
    CCarModel_SetTexture(&car->base.model, RACE_TEXTURE_ID);
    for (int k = 0; k < 2; k++) {
        const Vec4 *dir = k ? &light->up : &light->diffDir;

        model->lightAmbient[k] = light->colours[2 + k];
        model->lightDiffuse[k] = light->colours[k];
        model->lightSpecular[k] = light->colours[4 + k];
        model->lightDir[k].x = dir->x;
        model->lightDir[k].y = dir->y;
        model->lightDir[k].z = dir->z;
    }
    model->lights = (int8_t)light->activeLights;
}

/* @from 0x0eaeb0
   Places and lights every car, lets the wheels throw their smoke when the race has moved on since the last
   drawing, and draws the skid marks and the cars. */
void DrawRaceCars(int unused, RaceView *view, CCarJobCtrlPSP *cars, CRidgeCar *unusedCar)
{
    GfxList *l;
    int flags;

    (void)unused;
    (void)unusedCar;
    for (int i = 0; i < cars->myCarCount + cars->otherCarCount; i++) {
        CRidgeCar *car = cars->sortedCars[i];
        const CarPhys *course = &car->base.course;
        Vec4 pos, ground, up;

        if (car->base.hidden) {
            CCarModel_PlaceModelFromCar(&car->base.model, &car->base, NULL, NULL, NULL, NULL);
            continue;
        }
        pos = v4_make(car->base.pos.x, car->base.pos.y, car->base.pos.z, 0.0f);
        LightCar(&g_mapLight, &pos, 0, course->courseT);
        ground = v4_make(course->posX, course->posY, course->posZ, 0.0f);
        up = v4_make(course->normal.x, course->normal.y, course->normal.z, 0.0f);
        CCarModel_PlaceModelFromCar(&car->base.model, &car->base, &view->base.view, &ground, &up,
                                    &g_mapLight.shadowDir);
        light_model(car);
        if (g_viewsStepped) {
            int all = g_defaultLens ? !(car->base.carType & 1) : 1;

            StepWheelEffects(car, i, smoke_colour(&g_mapLight), all);
        }
    }
    CCarManager_SortCars(&g_carManager);
    CRaceEffects_DrawSkidMarks(&g_raceEffects, view);

    l = gfx_frame();
    gfx_ambient(l, 0xff000000);
    gfx_enable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_LIGHT2);
    gfx_disable(l, GFX_LIGHT3);
    gfx_enable(l, GFX_FOG);
    if (g_raceInfo->replay && !view->firstPerson)
        flags = 0;
    else if (g_raceInfo->replay ? view->lens != 0 : !g_defaultLens)
        flags = CARDRAW_NO_PLAYER_TRAILS;
    else
        flags = CARDRAW_NO_PLAYER | CARDRAW_NO_PLAYER_TRAILS | CARDRAW_THIRD_KIND_NEAR;
    CCarManager_DrawCars(&g_carManager, flags, &view->base, l);
    if (g_showRivalNames)
        CCarManager_DrawNames(&g_carManager, flags, &view->base, l);
}

/* @from 0x0eb3a4 */
void SetUpRaceTexture(void)
{
    g_raceTexture = gfx_target_new(RACE_TEXTURE_SIZE, RACE_TEXTURE_SIZE, 0, 1);
    AddVramTexture(g_raceTexture, RACE_TEXTURE_SIZE, RACE_TEXTURE_SIZE, RACE_TEXTURE_ID);
}

/* @from 0x0eb41c */
void ReleaseRaceTexture(void)
{
    ReleaseTexture(RACE_TEXTURE_ID);
    gfx_target_free(g_raceTexture);
    g_raceTexture = NULL;
}

/* @from 0x0eb6b8
   Draws the scenery that the cars reflect: seen backwards from the player's car, or from the eye when that is
   in the car, through a wide lens of its own.
   The original clears only the depth, which it shares with the screen, and so clears it once more at the end.
   The texture has its own here, and begins with a full clear, so that the reflection moves at the
   display's rate like everything else. The picture is the same: the first thing drawn is a sky without
   blending that closes round the eye on every course, so nothing of the colour before is left. */
void DrawRaceTexture(RaceView *view, CRidgeCar *car)
{
    RaceView r = *view;
    float half = g_mapReflect.textureFov / 180.0f * 3.14159f * 0.5f;
    int w = g_raceMirrored ? -RACE_TEXTURE_SIZE : RACE_TEXTURE_SIZE;
    const Vec4 *eye = g_defaultLens ? &view->base.pos : &car->base.pos;
    GfxList *l = gfx_frame();

    r.base.ownFrame = 1;
    r.base.aspect = 1.0f;
    r.base.halfFov = half;
    r.base.scale = 1.0f / TanRational(half);
    set_picture(&r.base, w, RACE_TEXTURE_SIZE, SCREEN_CENTRE - SCREEN_W / 2 + RACE_TEXTURE_SIZE / 2,
                SCREEN_CENTRE - SCREEN_H / 2 + RACE_TEXTURE_SIZE / 2);
    r.base.zNear = g_mapReflect.textureNear * 1000.0f;
    r.base.zFar = g_mapReflect.textureFar * 1000.0f;
    SetPushScale(g_mapReflect.textureClipPush);
    r.base.pos.x = r.eyeKept.x = eye->x;
    r.base.pos.y = r.eyeKept.y = eye->y;
    r.base.pos.z = r.eyeKept.z = eye->z;
    r.angleX = -view->angleX;
    r.angleY = view->angleY + 3.14159f;
    r.angleZ = view->angleZ;
    aim_view(&r);

    WriteSetTarget(g_raceTexture, l);
    gfx_front_face(l, 1);
    for (int i = 0; i < 4; i++)
        gfx_disable(l, (GfxCap)(GFX_LIGHT0 + i));
    CView_Put(&r.base, l);
    SetClearDepth(0);
    gfx_clear(l, GFX_CLEAR_COLOR | GFX_CLEAR_STENCIL | GFX_CLEAR_DEPTH, 0xff000000, 0, 0);
    MapManager_Update(&g_mapManager, 2, &r);
    MapManager_Draw(&g_mapManager, 2, &r, l);
    WriteResetTarget(l);
}

/* @from 0x0eb440
   The mirror: a border, then the course and the cars behind in its frame, with a fog of its own. It stays at
   the middle of the window's upper edge. */
void DrawSubScreen(RaceView *mirror, RaceView *view, int unused)
{
    const MapReflect *f = &g_mapReflect;
    const Fog *fog = &g_mapManager.env.bfog;
    GfxList *l = BeginCallList();
    int left = SCREEN_W / 2 - f->w / 2;
    int right = left + f->w;
    int bottom = f->y + f->h;
    int border = g_subScreenBorderWidth;
    Pos16 r[2] = {
        { (uint16_t)(left - border), (uint16_t)(f->y - border), 0 },
        { (uint16_t)(right + border + 1), (uint16_t)(bottom + border + 1), 0 },
    };

    (void)unused;
    os_touch_below((float)(bottom + border));
    gfx_object(l, NULL, 0);
    gfx_anchor(l, GFX_ANCHOR_MIRROR | GFX_ANCHOR_TOP);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_BLEND);
    DrawRect2D(r, (GfxColor)(g_subScreenBorderBlue << 16 | g_subScreenBorderGreen << 8 | g_subScreenBorderRed)
                  | 0xff000000);
    EndCallList();

    gfx_scissor(l, left, f->y, right, bottom);
    gfx_fog(l, fog->start, fog->end, fog->color);
    SetClearDepth((uint16_t)f->depth);
    WriteClearCommands(GFX_CLEAR_COLOR | GFX_CLEAR_DEPTH, l);
    SetClearDepth(0);
    CView_Put(&mirror->base, l);
    MapManager_Draw(&g_mapManager, 1, mirror, l);
    gfx_front_face(l, g_raceMirrored != 0);
    CCarManager_DrawSubScreenCars(&g_carManager, &mirror->base, l);
    gfx_front_face(l, g_raceMirrored == 0);
    gfx_object(l, NULL, 0);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_scissor(l, 0, 0, SCREEN_W, SCREEN_H);
    CView_PutViewport(&view->base, l);
}

/* A colour of 0..1 as bytes. */
static GfxColor pack_colour(const Vec4 *c)
{
    return (GfxColor)rr_f2i(c->x * 255.0f) | (GfxColor)rr_f2i(c->y * 255.0f) << 8
         | (GfxColor)rr_f2i(c->z * 255.0f) << 16;
}

/* The course's light: three lights from the one direction, which the course's meshes choose from: its
   highlights alone, its light without them, and both. All start switched off. */
static void set_course_light(GfxList *l)
{
    const CMapEnv *env = &g_mapManager.env;
    const float dir[3] = { env->diffDir.x, env->diffDir.y, env->diffDir.z };
    GfxColor ambient = pack_colour(&env->mAmb);
    GfxColor diffuse = pack_colour(&env->mDiff);
    GfxColor specular = pack_colour(&env->mSpec);

    gfx_specular_power(l, env->mSpecP);
    gfx_light_separate_specular(l, 1);
    gfx_light_color(l, 0, 0, 0, specular);
    gfx_light(l, 0, GFX_LIGHT_DIRECTIONAL, GFX_LC_DIFFUSE_SPECULAR, dir);
    gfx_light_color(l, 1, ambient, diffuse, 0);
    gfx_light(l, 1, GFX_LIGHT_DIRECTIONAL, GFX_LC_DIFFUSE, dir);
    gfx_light_color(l, 2, ambient, diffuse, specular);
    gfx_light(l, 2, GFX_LIGHT_DIRECTIONAL, GFX_LC_DIFFUSE_SPECULAR, dir);
    for (int i = 0; i < 4; i++)
        gfx_disable(l, (GfxCap)(GFX_LIGHT0 + i));
    gfx_fog(l, env->fog.start, env->fog.end, env->fog.color);
}

/* @from 0x0eba3c
   The whole race as a view sees it: the course, the cars, what of the course comes after them, the effects,
   the mirror, and the passes over the finished picture, which the player's nitro tints. */
void DrawRaceView(int player, RaceView *view, RaceView *mirror, CCarJobCtrlPSP *cars, CRidgeCar *car)
{
    GfxList *l = gfx_frame();

    if (!car)
        car = (CRidgeCar *)CCarJobCtrlPSP_GetMyCar(cars, player);
    DrawRaceTexture(view, car);

    set_course_light(l);
    CView_Put(&view->base, l);
    MapManager_Draw(&g_mapManager, 0, view, l);
    if (g_raceMirrored)
        gfx_front_face(l, 0);

    DrawRaceCars(player, view, cars, car);

    gfx_object(l, NULL, 0);
    set_course_light(l);
    CView_Put(&view->base, l);
    MapManager_Draw(&g_mapManager, 4, view, l);
    if (g_raceMirrored)
        gfx_front_face(l, 0);

    if (view->cameraMode != CAMERA_WITHOUT_EFFECTS)
        CRaceEffects_DrawView(&g_raceEffects, view);
    if (SecondViewInUse() && g_defaultLens && mirror && g_overlayHideMode != 2)
        DrawSubScreen(mirror, view, 0);

    if (g_raceInfo->replay)
        CFadeSequence_Set(&g_fadeSequence, 0, 0.0f);
    else
        CFadeSequence_Set(&g_fadeSequence, car->base.boostState, car->base.boostShare);
    gfx_object(l, NULL, 0);
    CFadeSequence_Draw(&g_fadeSequence, &view->base, l);
    if (g_raceMirrored) {
        gfx_front_face(l, 1);
        PutViewportRect(SCREEN_CENTRE, SCREEN_CENTRE, SCREEN_W, SCREEN_H, 0, l);
    } else {
        gfx_front_face(l, 0);
    }
    g_viewsStepped = 0;
}

/* @from 0x0ec1cc
   The 2D display: always stepped, drawn unless it is hidden. The pause menu brings it back. */
void DrawRaceOverlay(void)
{
    CRace2DBase *o = g_currentOverlay;

    o->vt->Step(o);
    if (game_paused() || !g_overlayHideMode || g_overlayPeek) {
        o = g_currentOverlay;
        o->vt->Draw(o);
    }
}
