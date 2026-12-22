/* CarData.h: the packages and textures of a race's cars. CarData.c defines the car table, g_carDataBase
 * (system/DataBase.h).
 */
#ifndef RACE_CARDATA_H
#define RACE_CARDATA_H

#include "rr/rr_types.h"

/* The name being put together. The decomp also calls it g_resourceName (CarBuffer.cpp) and g_carBlockName. */
extern char g_sceneName[64];

void RequestCarFreeScenes(void);
void RequestPlayerCarScenes(void);
void RequestRivalScenes(void);
void RequestEachRivalSceneTwice(void);
void LoadCarTextures(void);
void LoadRivalTextures(void);

#endif
