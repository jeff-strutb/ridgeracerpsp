/* A course's files: showing its scenes, handing each file of the scene to the part of the race that
 * reads it, and the course database. */
#include <stdio.h>

#include "race/CamTV.h"
#include "race/CourseData.h"
#include "race/MapManager.h"
#include "race/WallHit.h"
#include "sequence/SequenceManager.h"
#include "system/LoadJob.h"

/* @from 0x037a00 0x037a7c 0x037a9c
   The course database, empty until its table is loaded. */
CDataBase g_courseDataBase = { .vt = &g_CDataBaseVtbl };

typedef struct SceneName {
    char s[256];
} SceneName;

/* "Course<name><after>" for the race's course. */
static SceneName CourseScene(const char *after)
{
    SceneName n;

    snprintf(n.s, sizeof n.s, "Course%s%s", CSequence_GetCourse(&g_sequence).name, after);
    return n;
}

static void *CourseFile(const SceneName *scene, const char *file)
{
    return CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, scene->s), file);
}

/* @from 0x037448
   Shows the scene with the course's textures. */
void ShowFreeScene(void)
{
    SceneName scene = CourseScene("_Free");

    CSequence_RequestScene(&g_sequence, scene.s);
}

/* @from 0x03749c
   Shows the scene with the course's other files. */
void ShowScene(void)
{
    SceneName scene = CourseScene("");

    CSequence_RequestScene(&g_sequence, scene.s);
}

/* @from 0x0374f0
   Loads the course's textures into the race's texture area. */
void LoadFreeTextures(void)
{
    SceneName scene = CourseScene("_Free");

    MapManager_AllocateFree(&g_mapManager, CourseFile(&scene, "TexVram"), 1);
}

/* @from 0x037568
   Loads the course: the road and the ground, the walls with none added, and all the rest through the map
   manager, with the database's word on whether the course runs the other way. */
void LoadCourse(void)
{
    SceneName scene = CourseScene("");
    uint32_t roadSize = (uint32_t)GetFileSize(FindFileIndex("RoadArea", scene.s));
    uint32_t runOffSize = (uint32_t)GetFileSize(FindFileIndex("RunOffArea", scene.s));
    const RoadPoint *roadArea = CourseFile(&scene, "RoadArea");
    const Danmen *danmen = CourseFile(&scene, "Danmen");
    const RunOffPoint *runOffArea = CourseFile(&scene, "RunOffArea");
    const PolySetFile *roadPoly = CourseFile(&scene, "RoadPoly");
    const PolySetFile *runOffPoly = CourseFile(&scene, "RunOffPoly");
    const PolyTreeFile *wallHit = CourseFile(&scene, "WallHit");

    CourseAreas_Setup(&g_courseAreas, roadArea, roadSize, danmen, runOffArea, runOffSize, roadPoly,
                      runOffPoly);
    WallHitManager_Load(&g_wallHit, wallHit);
    memcpy(&g_cellCopy, CDataBase_Get(&g_courseDataBase, "IsReverse", CSequence_GetCourse(&g_sequence).name,
                                      0, 0), (size_t)s_cellSize[DB_CELL_1]);
    MapManager_Allocate(&g_mapManager, CourseFile(&scene, "Model"), CourseFile(&scene, "TexMem"),
                        CourseFile(&scene, "MapClip"), CourseFile(&scene, "Event"),
                        CourseFile(&scene, "MapEnvC"), CourseFile(&scene, "MapEnvD"),
                        CourseFile(&scene, "Motion"), roadArea, danmen, runOffArea, runOffPoly, roadPoly,
                        wallHit, CourseFile(&scene, "LightPoint"), CourseFile(&scene, "ShadePoly"),
                        *(const uint8_t *)&g_cellCopy);
}

/* @from 0x037938
   The course's replay cameras. */
const ReplayFile *GetReplayData(void)
{
    SceneName scene = CourseScene("");

    return CourseFile(&scene, "Replay");
}

/* @from 0x03799c
   The computer cars' line on the course. */
const ComCarLinePoint *GetComCarLine(void)
{
    SceneName scene = CourseScene("");

    return CourseFile(&scene, "ComCarLine");
}
