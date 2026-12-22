/* The plain sprites of the Rally-X game: the list, the colour and the size they are drawn with. */
#include "sequence/SpriteDisplayList.h"

GfxList *g_spriteListCursor;
uint32_t g_spriteColour;
int32_t g_spriteWidth;
int32_t g_spriteHeight;

/* @from 0x0e79b0 */
void SetSpriteListCursor(GfxList *l)
{
    g_spriteListCursor = l;
}

/* @from 0x0e79bc */
GfxList *GetSpriteListCursor(void)
{
    return g_spriteListCursor;
}

/* @from 0x0e79c8 */
void AppendSpriteColour(uint32_t colour)
{
    g_spriteColour = colour;
    gfx_color(g_spriteListCursor, colour);
}

/* @from 0x0e7a10 */
void AppendTextureEnable(int on)
{
    gfx_set(g_spriteListCursor, GFX_TEXTURE, on);
}

/* @from 0x0e7a40 */
void SetSpriteSize(int w, int h)
{
    g_spriteWidth = w;
    g_spriteHeight = h;
}
