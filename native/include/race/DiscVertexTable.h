/* DiscVertexTable.h: the shape of the map disc's mask. */
#ifndef RACE_DISCVERTEXTABLE_H
#define RACE_DISCVERTEXTABLE_H

#include "rr/rr_gfx.h"
#include "rr/rr_types.h"

enum { DISC_RIM = 80 };                 /* points on the rim */

/* In 127ths of the disc's radius, about its middle: WriteDiscMask (DiscDisplayList.h) puts them on the
   screen, as the original's list of commands did with its matrices. */
extern GfxVtx g_discVertices[1 + DISC_RIM];     /* a fan: the centre, then the rim, radius 127 */
extern GfxVtx g_discQuad[2];                    /* the corners of a sprite that clears the stencil */

void InitDisc(int32_t id, int32_t mask);
void RunDiscInit(void);                 /* called at start-up */
void BuildDisc(void *unused);

#endif
