/* The darkening of a car's shine with its distance. */
#include "race/ModelTint.h"
#include "system/Model.h"

/* @from 0x0cb358
   Sets the tint and the specular colour under it: the paint's own for white, black for 0, else each of
   its three bytes scaled by the tint's low byte over 255. */
void SetModelTint(CModel *m, GfxColor tint)
{
    GfxColor c = m->colour[2];

    m->envColour = tint;
    if (tint == 0xffffff) {
        m->colour[3] = c;
    } else {
        uint32_t k = tint & 0xff;
        m->colour[3] = tint == 0 ? 0
            : (c & 0xff) * k / 255 | ((c >> 8 & 0xff) * k / 255) << 8 | ((c >> 16) * k / 255) << 16;
    }
}
