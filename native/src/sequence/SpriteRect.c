/* The clipping rectangle and the blinking of the Rally-X game's sprites. */
#include "sequence/SpriteRect.h"

int32_t g_spriteCounter;

/* @from 0x0e7bc8
   The far corner is inside, as the original has it. */
void AppendRect(int x, int y, int w, int h)
{
    gfx_scissor(g_spriteListCursor, x + 96, y + 10, x + w + 96, y + h + 10);
}

/* @from 0x0e7c20 */
int StepSpriteCounter(void)
{
    g_spriteCounter = (g_spriteCounter + 1) & 31;
    return g_spriteCounter;
}

/* @from 0x0e7c38 */
int SpriteCounterHigh(void)
{
    return g_spriteCounter >= 16;
}
