/* SpriteRect.h: the clipping rectangle and the blinking of the Rally-X game's sprites. */
#ifndef SEQUENCE_SPRITERECT_H
#define SEQUENCE_SPRITERECT_H

#include "sequence/SpriteDisplayList.h"

extern int32_t g_spriteCounter;         /* 0 to 31 */

/* What is drawn next shows only inside the rectangle, given in the game's own picture;
   the rectangle follows the list's anchor, which is the caller's. */
void AppendRect(int x, int y, int w, int h);
int  StepSpriteCounter(void);
int  SpriteCounterHigh(void);           /* the counter is 16 or more */

#endif
