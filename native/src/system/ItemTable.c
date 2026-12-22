/* The cursor over the buttons of one group of a movie: which item is hot, how it moves along the
   items' links, and what a press or a release does with it. */
#include "swg/Swg.h"
#include "system/ItemTable.h"
#include "system/WidgetHit.h"

enum { BUTTON_LEAVE = 0x800, BUTTON_ENTER = 0x400, BUTTON_PRESS = 0x100, BUTTON_RELEASE = 0x200 };
enum { STATE_SILENT = 2, STATE_BLOCKED = 4, STATE_SKIPPED = 8 };        /* ButtonController.state */

/* The table at 0x1d8438. A pointer event is number 1 and so looks for an item by its id. */
const ItemCommand g_itemCommands[7] = {
    ItemSelector_MoveHotItem,
    ItemSelector_SelectItemById,
    ItemSelector_SelectItemAt,
    ItemSelector_PressHotItem,
    ItemSelector_ReleaseHotItem,
    NULL,
    NULL
};

static ButtonController *ButtonOf(ItemSelector *self, int index)
{
    return SwgMemoryGetButtonController(self->owner->memory, self->items[index].id);
}

static void Say(ItemSelector *self, int name)
{
    Movie_CallFunction(self->owner, name, self->owner->root, NULL);
}

/* @from 0x15fc18 0x15fd18
   The cursor over the items of one group of the movie's file, with the names of its three sounds. */
void ItemSelector_Init(ItemSelector *self, Movie *owner, SwgMemory *memory, const SwgData *file, int index,
                       const SwgSelectorDef *def)
{
    self->index = index;
    self->current = def->start;
    self->owner = owner;
    self->memory = memory;
    self->def = def;
    self->items = def->items;
    self->nitems = def->count;
    self->cantPressName = SwgFindName(file, SWG_NAMES_COMMAND, "_CANTPRESSBUTTON");
    self->cantPassName = SwgFindName(file, SWG_NAMES_COMMAND, "_CANTTHROUGHBUTTON");
    self->noFocusName = SwgFindName(file, SWG_NAMES_COMMAND, "_NOFOCUSRULE");
}

/* @from 0x15fe18
   Lights the current item again. */
void RefreshHotItem(ItemSelector *self)
{
    self->hot = -1;
    SetHotItem(self, self->current);
}

/* The index of the item with that id, or -1. */
static int FindItem(const ItemSelector *self, int id)
{
    int i;

    for (i = 0; i < self->nitems; i++)
        if (self->items[i].id == id)
            return i;
    return -1;
}

/* @from 0x15fe3c 0x160454
   Makes the item with that id the current one: -1 when there is none. */
void ItemSelector_SelectById(ItemSelector *self, int id)
{
    self->current = FindItem(self, id);
}

/* @from 0x15feb4
   Makes another item hot (-1: none): the old one hears that it is left, the new one that it is
   entered. */
void SetHotItem(ItemSelector *self, int index)
{
    ButtonController *b;

    if (self->hot == index)
        return;
    if (self->hot != -1) {
        b = ButtonOf(self, self->hot);
        if (b)
            FireEventTable(b, BUTTON_LEAVE);
    }
    if (index != -1) {
        b = ButtonOf(self, index);
        if (b)
            FireEventTable(b, BUTTON_ENTER);
    }
    self->hot = index;
    if (self->owner->currentFollowsHot)
        self->current = index;
}

/* @from 0x15ff90
   Does what belongs to an event. */
void ItemSelector_RunCommand(ItemSelector *self, SwgEvent *event)
{
    ItemCommand command = event->type >= 0 && event->type < RR_COUNT(g_itemCommands)
                              ? g_itemCommands[event->type] : NULL;

    if (command)
        command(self, event);
}

/* @from 0x160000
   Moves the cursor a step in the event's direction: along the current item's link, over the items
   that are to be skipped, to the next that takes it. It sounds the link's own sound, and those for
   a blocked item and for a way that leads nowhere. */
void ItemSelector_MoveHotItem(ItemSelector *self, SwgEvent *event)
{
    ButtonController *b;
    const SwgLink *l;
    int k;

    if (self->hot == -1)
        self->hot = self->current;
    if (self->hot == -1 || !(b = ButtonOf(self, self->hot))
        || (b->state & (STATE_BLOCKED | STATE_SKIPPED))) {
        self->hot = -1;
        return;
    }
    if (event->a.id == 0)
        return;
    k = g_linkOfDirection[event->a.id - 1];
    l = &self->items[self->hot].link[k];
    if (l->sound != -1)
        Say(self, l->sound);
    for (; l->next != -1; l = &self->items[l->next].link[k]) {
        b = ButtonOf(self, l->next);
        if (!b || b->state == STATE_SKIPPED)
            continue;
        if (b->state == STATE_BLOCKED) {
            Say(self, self->cantPassName);
            return;
        }
        SetHotItem(self, l->next);
        return;
    }
    Say(self, self->noFocusName);
}

/* @from 0x1601c4
   Makes the item the event names hot; none when it is not there. */
void ItemSelector_SelectItemById(ItemSelector *self, SwgEvent *event)
{
    SetHotItem(self, event->a.id == -1 ? -1 : FindItem(self, event->a.id));
}

/* @from 0x160250 0x160544
   Makes the item under the pointer hot, unless another one has answered it; none when there is
   none there. */
void ItemSelector_SelectItemAt(ItemSelector *self, SwgEvent *event)
{
    int i;

    for (i = 0; i < self->nitems && !event->taken; i++) {
        if (WidgetContains(Movie_FindObject(self->owner, self->items[i].id), event->a.x, event->y)) {
            event->taken = 1;
            SetHotItem(self, i);
            return;
        }
    }
    SetHotItem(self, -1);
}

/* A press or a release of the hot item; a silent one only sounds that it cannot be pressed. */
static void FireHotItem(ItemSelector *self, unsigned what)
{
    ButtonController *b;

    if (self->hot == -1 || self->items[self->hot].id == -1)
        return;
    b = ButtonOf(self, self->hot);
    if (!b)
        return;
    if (b->state & STATE_SILENT)
        Say(self, self->cantPressName);
    else
        FireEventTable(b, what);
}

/* @from 0x1602ec */
void ItemSelector_PressHotItem(ItemSelector *self, SwgEvent *event)
{
    (void)event;
    FireHotItem(self, BUTTON_PRESS);
}

/* @from 0x1603a0 */
void ItemSelector_ReleaseHotItem(ItemSelector *self, SwgEvent *event)
{
    (void)event;
    FireHotItem(self, BUTTON_RELEASE);
}
