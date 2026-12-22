/* MenuTouch.h: the menus by tapping what one sees (MenuTouch.c). The port's own. */
#ifndef SEQUENCE_MENUTOUCH_H
#define SEQUENCE_MENUTOUCH_H

#include "sequence/MenuBase.h"

/* Each tick, after the menu's movie was drawn. */
void MenuTouchStep(CBaseMenu *self);
/* Instead, in a tick that draws nothing: a tap waits for the next that does. */
void MenuTouchHold(void);

/* For what is drawn without a movie, below a gfx_anchor: whether a tap lies in the rectangle, which it is then
   taken for. */
int TouchTapped(float x0, float y0, float x1, float y1, int anchor);

#endif
