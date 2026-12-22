/* Draws a sprite of the Rally-X game. */
#include "sequence/SpriteQuad.h"

/* @from 0x0e7a54 */
void DrawSpriteQuad(int x, int y, int u, int v)
{
    GfxVtx *q = gfx_vtx(2);

    q[0] = (GfxVtx){ .x = (float)(x + 96), .y = (float)(y + 10), .u = (float)u, .v = (float)v };
    q[1] = (GfxVtx){ .x = (float)(x + 96 + g_spriteWidth), .y = (float)(y + 10 + g_spriteHeight),
                     .u = (float)(u + g_spriteWidth), .v = (float)(v + g_spriteHeight) };
    gfx_draw_2d(g_spriteListCursor, GFX_SPRITES, GFX_V_UV, q, 2);
}
