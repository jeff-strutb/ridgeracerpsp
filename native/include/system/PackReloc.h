/* PackReloc.h: setting up a loaded course model. */
#ifndef SYSTEM_PACKRELOC_H
#define SYSTEM_PACKRELOC_H

#include "race/CourseModel.h"

/* Finds the textures of a model's meshes and builds its texture group table; returns the model. */
CourseModel *RelocatePackage(CourseModel *p);
void PackInitPartTexture(CourseModel *p, int i);

#endif
