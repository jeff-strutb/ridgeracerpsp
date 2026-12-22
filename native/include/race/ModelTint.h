/* ModelTint.h: the darkening of a car's colour. */
#ifndef RACE_MODELTINT_H
#define RACE_MODELTINT_H

#include "rr/rr_gfx.h"

typedef struct CModel CModel;           /* system/Model.h: a CCarModel's model */

/* Sets the environment picture's colour (envColour) and the paint's gloss under it (colour[3], from the
   untinted colour[2]): white 0xffffff leaves it, 0 makes it black, any other scales it by the tint's
   lowest byte. */
void SetModelTint(CModel *m, GfxColor tint);

#endif
