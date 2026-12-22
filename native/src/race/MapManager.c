/* The loaded course: brings up and takes down everything that a course's files hold, and each tick updates
 * and draws it for the main view, the mirror and the reflection. */
#include <stdio.h>

#include "race/EventJob.h"
#include "race/MapLight.h"
#include "race/MapManager.h"
#include "race/MapReflect.h"
#include "race/MotionCurrent.h"
#include "race/PolygonClip.h"
#include "race/RenderInit.h"
#include "sequence/RaceView.h"
#include "system/MainLoopJob.h"
#include "system/TextureManager.h"

MapManager g_mapManager;
CourseEvents *g_currentCourseEvents;

/* @from 0x0296b0 0x0297e4 0x029804 0x029824
   Nothing is loaded yet. */
void MapManager_Init(MapManager *self)
{
    for (int i = 0; i < 3; i++)
        CMapClip_Ctor(&self->parts[i]);
    self->events.reverseLength = -1;
    EventListInit(&self->eventList);
    ResetEventList(&self->eventList);
    CMapEnv_Init(&self->env);
    CExcelData_Ctor(&self->mapClass);
    self->seed = 0;
    self->m_isValid = 0;
}

/* The original's constructor ran before main; here the first load of a course does it. */
static void Ready(MapManager *self)
{
    if (!self->env.vt)
        MapManager_Init(self);
}

/* @from 0x028f80
   Loads the textures that a course has in video memory, and keeps the area for Delete. */
void MapManager_AllocateFree(MapManager *self, TexFile *textures, int32_t area)
{
    Ready(self);
    if (self->m_isValid)
        fprintf(stderr, "MapManager::Allocate  m_isValid == 0  in AllocateFree\n");
    InitTexture(textures, 0, area);
    self->textureArea = area;
}

/* @from 0x029040
   Loads a course from its files: light, map, textures and models, animations, the three lists, events and
   the light polygons. */
void MapManager_Allocate(MapManager *self, CourseModelPack *model, TexFile *texMem,
                         CourseEventsFile *mapClip, EventFile *event, const void *envC,
                         const void *envD, const ExcelFile *motion, const RoadPoint *roadArea,
                         const Danmen *danmen, const RunOffPoint *runOffArea,
                         const PolySetFile *runOffPoly, const PolySetFile *roadPoly,
                         const PolyTreeFile *wallHit, const PolyTreeFile *lightPoint,
                         const PolyTreeFile *shadePoly, int32_t reverse)
{
    /* The caller sets the road, the ground and the walls up from these. */
    (void)roadArea;
    (void)danmen;
    (void)runOffArea;
    (void)runOffPoly;
    (void)roadPoly;
    (void)wallHit;
    Ready(self);
    if (self->m_isValid)
        fprintf(stderr, "MapManager::Allocate  m_isValid == 0  in Allocate\n");
    self->models = model;
    self->textures = texMem;
    CMapEnv_Load(&self->env, envC, envD, reverse, self->areas.n);
    CourseEvents_Setup(&self->events, mapClip, model);
    self->events.group = 0;
    self->events.reverseLength = reverse ? self->areas.n : -1;
    if (texMem && texMem->count)
        InitTexture(texMem, 0, -1);
    for (int32_t i = 0; i < model->count; i++) {
        SetCurrentMotionId(i);
        if (model->model[i])
            InitModel(model->model[i]);
    }
    CExcelData_Set(&self->mapClass, motion);
    g_currentCourseEvents = &self->events;
    CMapClip_Init(&self->parts[0], &self->eventList);
    CMapClip_Init(&self->parts[1], NULL);
    CMapClip_Init(&self->parts[2], NULL);
    ResetEventList(&self->eventList);
    StartCourseEvents(event, 0);
    AllocEventList(&self->eventList, 0);
    LoadLightPolygons(&g_mapLight, shadePoly, lightPoint);
    self->seed = 0x12dfc3e;
    self->m_isValid = 1;
    self->restartEvents = 1;
    self->clearedAtAllocate12996 = 0;
    self->frameCount = 0;
    self->clearedAtAllocate13008 = 0;
    self->clearedAtAllocate12992 = 0;
    BuildReflectionRing();
}

/* @from 0x0292fc
   Frees the course. */
void MapManager_Delete(MapManager *self)
{
    if (!self->m_isValid)
        fprintf(stderr, "MapManager::Allocate  m_isValid == 1  in Delete\n");
    if (self->textures && self->textures->count)
        FreeTexture(self->textures);
    for (int32_t i = 0; self->models && i < self->models->count; i++)
        if (self->models->model[i])
            FreeModel(self->models->model[i]);
    self->textures = NULL;
    self->models = NULL;
    CMapEnv_Free(&self->env);
    ReleaseTextureArea(self->textureArea);
    FreeEventList(&self->eventList);
    StopCourseEvents();
    for (int i = 0; i < 3; i++)
        CMapClip_Fini(&self->parts[i]);
    self->m_isValid = 0;
}

/* @from 0x0293e4
   Finds what is seen in one of the views. The main view first takes the course's events a step on, and
   starts them again after a cut. */
void MapManager_Update(MapManager *self, int32_t mode, RaceView *view)
{
    self->paused = g_mainLoopJob->pauseMenuOpen || g_mainLoopJob->paused;
    if (view->cameraCut)
        self->restartEvents = 1;
    switch (mode) {
    case 0:
        BeginEventFrame(view, &self->eventList, 0);
        self->events.group = 0;
        UpdateCourseEvents(0, view, &self->areas);
        if (self->restartEvents) {
            self->restartEvents = 0;
            RestartEventList(&self->eventList, view);
        }
        StepEventList(&self->eventList, 0, view, &self->areas);
        CMapClip_Update(&self->parts[0], view);
        break;
    case 1:
        self->events.group = 2;
        CMapClip_Update(&self->parts[1], view);
        break;
    case 2:
        self->events.group = 3;
        CMapClip_Update(&self->parts[2], view);
        break;
    }
}

/* @from 0x029524
   Draws one of the views, or the far part of the main one. */
void MapManager_Draw(MapManager *self, int32_t mode, RaceView *view, GfxList *l)
{
    SetReflectionEye(&view->base.pos);
    switch (mode) {
    case 0:
        BeginEventFrame(view, &self->eventList, 0);
        CMapClip_Draw(&self->parts[0], view, 0, l, 0);
        break;
    case 1:
        CMapClip_Draw(&self->parts[1], view, 1, l, 0);
        break;
    case 2: {
        const float *m = view->base.view.f;
        Vec4 dir = { -m[2], -m[6], -m[10], 0.0f };

        SetPushOrigin(&view->base.pos);
        SetPushDirection(&dir);
        DrawReflectedCourse(&self->parts[2], view, l);
        break;
    }
    case 4:
        BeginEventFrame(view, &self->eventList, 4);
        CMapClip_Draw(&self->parts[0], view, 0, l, 1);
        break;
    }
}

/* @from 0x029688
   Starts the events and the frame count again. */
void MapManager_RequestShadeRefresh(MapManager *self)
{
    self->restartEvents = 1;
    self->frameCount = 0;
    ResetCourseEventCameraCuts();
}
