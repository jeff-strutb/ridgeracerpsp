/* WidgetHit.c: running the scripts a button has for an event, and whether a point lies on a button. */
#include "system/WidgetHit.h"

/* @from 0x16089c
   One trigger: runs when it shares a bit with the event; a key's (0x1000) only when it is the same key. */
void FireEventEntry(ButtonController *b, const SwgTrigger *t, unsigned mask)
{
    unsigned event = (unsigned)t->event;

    if ((event & mask) && (!(mask & 0x1000) || (event & 0xff) == (mask & 0xff)))
        RunReplayProviderScript(SwgMemoryGetReplayer(b->parent->memory->memory), t->script, b);
}

/* @from 0x16091c */
void FireEventTable(ButtonController *b, unsigned event)
{
    const SwgTrigger *t = b->triggers;
    const SwgTrigger *end = t + b->ntriggers;

    for (; t != end; t++)
        FireEventEntry(b, t, event);
}

/* @from 0x160980 */
int WidgetContains(ButtonController *b, float x, float y)
{
    MovieController_ToPlaced(b->parent, &x, &y, b->shape->matrix, b->command, b->cursor);
    return x >= 0.0f && x < b->shape->width && y >= 0.0f && y < b->shape->height;
}
