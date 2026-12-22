/* The cars of a race: showing their scenes and loading their textures, and the car database. */
#include "race/CarData.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sequence/SequenceManager.h"
#include "system/DataBase.h"
#include "system/LoadJob.h"
#include "system/TextureManager.h"

enum { PLAYER_CARS = 2, RIVALS = 14, RACE_TEXTURES = 1 };   /* the last: a texture area */

/* @from 0x03738c 0x037408 0x037428
   The car database, empty until its table is loaded. */
CDataBase g_carDataBase = { .vt = &g_CDataBaseVtbl };
char g_sceneName[64];

static void RequestNamed(const char *name, const char *after)
{
    snprintf(g_sceneName, sizeof g_sceneName, "%s%s", name, after);
    CSequence_RequestScene(&g_sequence, g_sceneName);
}

/* Asks for the scene of the first rival's class, "C<class><after>". */
static void RequestClassScene(const char *after)
{
    DbRow rival = CSequence_GetRival(&g_sequence, 0);

    if (!rival.name)
        return;
    memcpy(&g_cellCopy, CDataBase_Get(&g_carDataBase, "Class", rival.name, 0, 0), (size_t)s_cellSize[DB_CELL_1]);
    snprintf(g_sceneName, sizeof g_sceneName, "C%d%s", *(const uint8_t *)&g_cellCopy, after);
    CSequence_RequestScene(&g_sequence, g_sceneName);
}

/* Loads the textures of a scene into the race's area. A file that is not one stops the game. */
static void LoadTextures(void *file)
{
    if (!LoadTexturesIntoArea(RACE_TEXTURES, file, 0))
        abort();
}

static void *SceneTextures(void)
{
    return CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, g_sceneName), "Tex");
}

/* @from 0x036cb8
   Shows the scenes that hold the textures of the players' cars and of the race's class. */
void RequestCarFreeScenes(void)
{
    int i;

    for (i = 0; i < PLAYER_CARS; i++) {
        DbRow car = CSequence_GetPlayerCar(&g_sequence, i);

        if (car.name)
            RequestNamed(car.name, "_M_Free");
    }
    RequestClassScene("_Free");
}

/* @from 0x036dec
   Shows the scenes of the players' cars, the one of the model and the car's own, and of the race's
   class. */
void RequestPlayerCarScenes(void)
{
    int i;

    for (i = 0; i < PLAYER_CARS; i++) {
        DbRow car = CSequence_GetPlayerCar(&g_sequence, i);

        if (car.name) {
            RequestNamed(CDataBase_Get(&g_carDataBase, "CarName", car.name, 0, 0), "_M");
            RequestNamed(car.name, "_M");
        }
    }
    RequestClassScene("");
}

/* @from 0x036f84
   Shows the scenes of the other cars. */
void RequestRivalScenes(void)
{
    int i;

    for (i = 0; i < RIVALS; i++) {
        DbRow car = CSequence_GetRival(&g_sequence, i);

        if (car.name)
            RequestNamed(car.name, "_S");
    }
}

/* @from 0x03702c
   The same, each scene twice. */
void RequestEachRivalSceneTwice(void)
{
    int i;

    for (i = 0; i < RIVALS; i++) {
        DbRow car = CSequence_GetRival(&g_sequence, i);

        if (car.name) {
            RequestNamed(car.name, "_S");
            RequestNamed(car.name, "_S");
        }
    }
}

/* @from 0x037108
   Loads the textures of the players' cars, then those of the other cars, "Tex<row in the car table>". */
void LoadCarTextures(void)
{
    int i;

    for (i = 0; i < PLAYER_CARS; i++) {
        DbRow car = CSequence_GetPlayerCar(&g_sequence, i);

        if (car.name) {
            snprintf(g_sceneName, sizeof g_sceneName, "%s_M_Free", car.name);
            LoadTextures(SceneTextures());
        }
    }
    for (i = 0; i < RIVALS; i++) {
        DbRow car = CSequence_GetRival(&g_sequence, i);

        if (car.name) {
            snprintf(g_sceneName, sizeof g_sceneName, "Tex%d",
                     CDataBase_Find(&g_carDataBase, car.name, g_carDataBase.rowName, g_carDataBase.rows));
            LoadTextures(CSequence_FindNamedData(&g_sequence, g_sceneName));
        }
    }
}

/* @from 0x037294
   Loads the textures of the other cars' own scenes. */
void LoadRivalTextures(void)
{
    int i;

    for (i = 0; i < RIVALS; i++) {
        DbRow car = CSequence_GetRival(&g_sequence, i);

        if (car.name) {
            snprintf(g_sceneName, sizeof g_sceneName, "%s_S", car.name);
            LoadTextures(SceneTextures());
        }
    }
}
