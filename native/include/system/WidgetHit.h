/* WidgetHit.h: a button's triggers, and whether a point lies on a button. */
#ifndef SYSTEM_WIDGETHIT_H
#define SYSTEM_WIDGETHIT_H

#include "swg/Swg.h"                    /* ButtonController, SwgTrigger; FireEventTable */

void FireEventEntry(ButtonController *b, const SwgTrigger *t, unsigned mask);
int  WidgetContains(ButtonController *b, float x, float y);

#endif
