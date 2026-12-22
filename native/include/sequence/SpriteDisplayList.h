/* SpriteDisplayList.h: the plain sprites of the Rally-X game: the list they are written to, their
 * colour and size. The three files that draw them share this state.
 *
 * None of the writers touches the list's anchor (gfx_anchor): it is the caller's. RallyXFrame keeps
 * it at GFX_ANCHOR_CENTRE, which shows the game's own picture in the middle of any window, in its own
 * shape and as large as fits. */
#ifndef SEQUENCE_SPRITEDISPLAYLIST_H
#define SEQUENCE_SPRITEDISPLAYLIST_H

#include "rr/rr_types.h"
#include "rr/rr_gfx.h"

extern GfxList *g_spriteListCursor;     /* the list written to */
extern uint32_t g_spriteColour;         /* the last colour set, 0xAABBGGRR */
extern int32_t g_spriteWidth;
extern int32_t g_spriteHeight;

void SetSpriteListCursor(GfxList *l);
GfxList *GetSpriteListCursor(void);
void AppendSpriteColour(uint32_t colour);
void AppendTextureEnable(int on);
void SetSpriteSize(int w, int h);

#endif
