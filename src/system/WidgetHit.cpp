/* Hit testing and event matching of an on-screen widget (retail 0x16089c to 0x160a30): the
   screen point is converted into the widget's own space and compared with its size; the event
   table of the widget is walked to find the entries a mask selects. */

struct WidgetShape {
    int p0;
    int p4;
    float width;
    float height;
    int index;
};

struct WidgetBase {
    int p0;
    int p4;
    char *mats;
};

struct WidgetOwner {
    char p0[32];
    WidgetBase *base;
};

struct Widget {
    int p0;
    int command;
    int cursor;
    WidgetShape *shape;
    int m16;
    int m20;
    int m24;
    int m28;
    WidgetOwner *owner;
};

extern "C" void MovieControllerToPlaced(WidgetOwner *owner, float *x, float *y, char *mat, int a, int b) __asm__("_ZN3swg15MovieController8ToPlacedEPfS1_PKNS_6MatrixEPKNS_6RecordES7_");

struct EventEntry {
    unsigned flags;
    int value;
};

struct EventSource {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void *Current();
};

struct EventTarget {
    char p0[16];
    EventSource *source;
};

struct EventTable {
    char p0[16];
    EventEntry *begin;
    EventEntry *end;
    char p24[8];
    EventTarget *target;
};

extern "C" void RunReplayProviderScript(void *a, int b, EventTable *c);

/* @implements 0x16089c us _Z14FireEventEntryP10EventTableP10EventEntryj
   WHAT IT DOES: fires one event table entry when the mask selects it.
   HOW: the entry fires when its flags share a bit with the mask and, if the mask has bit 0x1000,
   when its low byte also equals the mask's low byte; it then asks the target's source for its
   current object and passes it, the entry's value and the table to RunReplayProviderScript.
   WAITS: no
   entry: a0 = table, a1 = entry, a2 = mask; exit: nothing */
void FireEventEntry(EventTable *t, EventEntry *e, unsigned mask)
{
    if (e->flags & mask) {
        if (!(mask & 0x1000) || (e->flags & 0xff) == (mask & 0xff))
            RunReplayProviderScript(t->target->source->Current(), e->value, t);
    }
}

/* @implements 0x16091c us _Z14FireEventTableP10EventTablej
   WHAT IT DOES: fires every entry of the event table the mask selects.
   HOW: walks the entries from begin to the end read once on entry and calls FireEventEntry on each.
   WAITS: no
   entry: a0 = table, a1 = mask; exit: nothing */
void FireEventTable(EventTable *t, unsigned mask)
{
    EventEntry *e = t->begin;
    EventEntry *end = t->end;
    for (; e != end; e++)
        FireEventEntry(t, e, mask);
}

/* @implements 0x160980 us WidgetContains
   WHAT IT DOES: tells whether the screen point (x, y) lies inside the widget.
   HOW: converts the point into the widget's own space with the owner's matrix for the widget's
   index (64 bytes each), then compares it with the shape's width and height.
   WAITS: no
   entry: a0 = widget, f12 = x, f13 = y; exit: v0 = 1 inside, 0 outside */
int WidgetContains(Widget *w, float x, float y)
{
    float pt[2];
    pt[0] = x;
    pt[1] = y;
    MovieControllerToPlaced(w->owner, &pt[0], &pt[1], w->owner->base->mats + (w->shape->index << 6), w->command, w->cursor);
    if (pt[0] >= 0 && pt[0] < w->shape->width && pt[1] >= 0 && pt[1] < w->shape->height)
        return 1;
    return 0;
}
