/* SpriteQuad.h: draws a sprite of the Rally-X game. */
#ifndef SEQUENCE_SPRITEQUAD_H
#define SEQUENCE_SPRITEQUAD_H

#include "sequence/SpriteDisplayList.h"

/* The set size at (x, y) of the game's 288 by 224 picture, which begins at (96, 10) of the screen,
   from the texture's (u, v). The list's anchor is the caller's.
   RallyX.cpp and RallyXHud.cpp call it DrawSprite. */
void DrawSpriteQuad(int x, int y, int u, int v);

#endif
