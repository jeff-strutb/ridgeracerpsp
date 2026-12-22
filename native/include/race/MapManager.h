/* MapManager.h: MapManager, the loaded course: its map with the events on it, the road and the ground,
 * the light, and the three lists of what is drawn (the main view, the mirror, the reflection). */
#ifndef RACE_MAPMANAGER_H
#define RACE_MAPMANAGER_H

#include "race/CourseAreas.h"
#include "race/CourseEvents.h"
#include "race/EventBuffer.h"
#include "race/EventData.h"
#include "race/MapClip.h"
#include "race/MapEnv.h"
#include "race/PolyTree.h"
#include "rr/rr_gfx.h"
#include "rr/rr_types.h"

typedef struct TexFile TexFile;     /* a converted pack of textures, system/TextureManager.h */

typedef struct MapManager {
    CMapClip parts[3];          /* the main view, the mirror (group 2), the reflection (group 3) */
    CourseEvents events;
    CourseModelPack *models;    /* Model: a model per object of the map */
    TexFile *textures;          /* TexMem */
    CourseAreas areas;
    EventList eventList;
    CMapEnv env;
    CExcelData mapClass;        /* Motion: the events' animations */
    int32_t clearedAtAllocate12992;
    int32_t clearedAtAllocate12996;
    uint8_t m_isValid;          /* a course is loaded */
    int8_t paused;              /* also while a replay is held */
    int32_t frameCount;
    float clearedAtAllocate13008;       /* frames counted by the viewer of a new car; nobody reads it */
    int32_t textureArea;        /* where AllocateFree put the textures */
    uint8_t restartEvents;
    uint32_t seed;              /* of the course's own random numbers */
} MapManager;

extern MapManager g_mapManager;

/* Parts of g_mapManager that the decompiled sources name on their own. */
#define g_courseAreas   (g_mapManager.areas)
#define g_courseLength  (g_mapManager.areas.n)
#define g_lensAngle     (g_mapManager.env.fovY)
#define g_frameCounter  (g_mapManager.frameCount)

void MapManager_Init(MapManager *self);
/* Loads a pack of textures (TexVram) into a texture area. */
void MapManager_AllocateFree(MapManager *self, TexFile *textures, int32_t area);
/* Loads a course from its files, named as in race/CourseFiles.h. */
void MapManager_Allocate(MapManager *self, CourseModelPack *model, TexFile *texMem,
                         CourseEventsFile *mapClip, EventFile *event, const void *envC,
                         const void *envD, const ExcelFile *motion, const RoadPoint *roadArea,
                         const Danmen *danmen, const RunOffPoint *runOffArea,
                         const PolySetFile *runOffPoly, const PolySetFile *roadPoly,
                         const PolyTreeFile *wallHit, const PolyTreeFile *lightPoint,
                         const PolyTreeFile *shadePoly, int32_t reverse);
void MapManager_Delete(MapManager *self);
/* mode 0: the main view, 1: the mirror, 2: the reflection. */
void MapManager_Update(MapManager *self, int32_t mode, RaceView *view);
/* As Update; 4: the main view's far part. A view drawn to a target of its own (the mirror, the reflection)
   needs its target set and wholly cleared first, colour, depth and stencil: only then does it move at the
   picture's rate. The original cleared the reflection's depth alone. */
void MapManager_Draw(MapManager *self, int32_t mode, RaceView *view, GfxList *l);
void MapManager_RequestShadeRefresh(MapManager *self);      /* also sets the frame count to 0 */

/* The course's random numbers. */
static inline int32_t MapManager_Rand(MapManager *self)     /* -32767..32767 */
{
    self->seed = self->seed * 0x19660du + 0x3c6ef35fu;
    return (int32_t)(self->seed >> 1) % 32768;
}
static inline float MapManager_Rand01(MapManager *self)     /* 0..1 */
{
    self->seed = self->seed * 0x19660du + 0x3c6ef35fu;
    return (float)(int32_t)((self->seed >> 1) & 0xffff) / 65535.0f;
}

#endif
