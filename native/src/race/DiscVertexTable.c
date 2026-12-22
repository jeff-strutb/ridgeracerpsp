/* The shape of the round mask of the race's map: a fan of 80 points about its centre, and the square
 * around it. */
#include "race/DiscVertexTable.h"
#include "rr/rr_math.h"

GfxVtx g_discVertices[1 + DISC_RIM];
GfxVtx g_discQuad[2];

/* @from 0x0e71f0 */
void InitDisc(int32_t id, int32_t mask)
{
    if (mask == 0xffff && id == 1)
        BuildDisc(NULL);
}

/* @from 0x0e7234 */
void RunDiscInit(void)
{
    InitDisc(1, 0xffff);
}

/* @from 0x0e7254
   Works out the points; the rim's lie on whole 127ths, as the original's bytes do, and the last one closes
   the circle. */
void BuildDisc(void *unused)
{
    (void)unused;
    g_discQuad[0] = (GfxVtx){ .x = -127.0f, .y = -127.0f, .color = 0xffffffff };
    g_discQuad[1] = (GfxVtx){ .x = 127.0f, .y = 127.0f, .color = 0xffffffff };
    g_discVertices[0] = (GfxVtx){ .color = 0xffffffff };
    for (int i = 0; i < DISC_RIM; i++) {
        float a = (float)i / 79.0f * 2.0f * 3.1415920f;

        g_discVertices[1 + i] = (GfxVtx){
            .x = (float)rr_f2i(rr_cosf(a) * 127.0f),
            .y = (float)rr_f2i(rr_sinf(a) * 127.0f),
            .color = 0xffffffff
        };
    }
}
