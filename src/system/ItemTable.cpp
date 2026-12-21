/* A table of 36-byte items searched by id (retail 0x15fe3c and 0x160454). */

#define _IN_GCC_LIB
#include <algorithm>
#include <vector>

/* A way out of an item: the item reached and the sound to play for it. */
struct Link {
    int next;
    int sound;
};

struct Item36 {
    int id;
    Link link[4];
};

/* The predicate: an item matches when its id equals the one searched for. */
struct IdMatch {
    int id;
    bool operator()(const Item36 &item) const { return item.id == id; }
};

/* The selector's item array: first, one past the last, and the count. */
struct ItemVec {
    Item36 *first;
    Item36 *last;
    int n;
    ItemVec() : n(0) {}
    ~ItemVec()
    {
        for (Item36 *q = first; q != last; ++q) {
        }
    }
    void Init(Item36 *p, int cnt)
    {
        first = p;
        last = first + cnt;
        n = cnt;
        if (last < p)
            for (Item36 *q = last; q != p; ++q) {
            }
    }
    Item36 *begin() { return first; }
    Item36 *end() { return last; }
};

class ItemTable {
public:
    void SelectById(int id);

    int p0;
    int p4;
    int p8;
    ItemVec items;
    int p24;
    int selected;
};

/* @implements 0x15fe3c us _ZN9ItemTable10SelectByIdEi
   WHAT IT DOES: selects the item with the given id: its index, or -1 when there is none.
   HOW: find_if over the item array with an id predicate; the index is the distance from the
   start in 36-byte items.
   WAITS: no
   entry: a0 = this, a1 = id; exit: writes selected */
void ItemTable::SelectById(int id)
{
    IdMatch match;
    match.id = id;
    Item36 *found = std::find_if(items.begin(), items.end(), match);
    if (found == items.end())
        selected = -1;
    else
        selected = found - items.begin();
}

/* @implements 0x160454 us _ZSt7find_ifIP6Item367IdMatchET_S3_S3_T0_St26random_access_iterator_tag
   WHAT IT DOES: the 4-way unrolled find_if over 36-byte items.
   HOW: libstdc++'s random-access __find_if; the tag argument is unused.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = predicate; exit: v0 = match or last */


template Item36 *std::find_if<Item36 *, IdMatch>(Item36 *, Item36 *, IdMatch, std::random_access_iterator_tag);

struct EventTable {
    char p0[28];
    union {
        unsigned flags;
        struct {
            unsigned a : 1;
            unsigned b : 1;
        };
    };
    bool Audible() const { return !b; }
};
extern "C" void FireEventTable(EventTable *t, unsigned mask) __asm__("_Z14FireEventTableP10EventTablej");

struct TableLookup {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual EventTable *Find(int id);
};

struct ItemOwner {
    char p0[220];
    TableLookup *lookup;
    char p224[20];
    int rootClip;
    char p248[20];
    bool follow;
};

struct Command {
    int op;
    int id;
};

/* A pointer query: where it points (x, y) and whether an item has taken it. */
struct HitQuery {
    int p0;
    float x, y;
    bool taken;
};

struct SwgFile {
    char *base;
};

/* Where one selector's items sit in the movie file: byte offset, count, and a start index. */
struct ItemRecord {
    int offset;
    int count;
    int start;
};
extern "C" int SwgFindName(SwgFile *file, int kind, const char *name);

struct NavInput {
    int p0;
    int dir;
};
/* The link of an item each input direction follows. */
extern "C" int g_linkOfDirection[];

struct ItemSelector;
typedef void (ItemSelector::*CommandHandler)(const Command *);
extern "C" CommandHandler g_itemCommands[];

struct ItemSelector {
    ItemOwner *owner;
    void *p4;
    ItemRecord *p8;
    ItemVec items;
    int p24;
    int current;
    int hot;
    int p36, p40;
    int cantPressName, cantPassName, noFocusName;
    void RunCommand(const Command *c);
    void PressHotItem();
    void ReleaseHotItem();
    void SelectItemAt(HitQuery *q);
    void SelectItemById(const Command *c);
    void MoveHotItem(const NavInput *in);
    ItemSelector(ItemOwner *o, void *a, SwgFile *file, int b, ItemRecord *rec);
};

extern "C" EventTable *FindObject(ItemOwner *o, int id) __asm__("_ZN3swg5Movie10FindObjectEv");
extern "C" int WidgetContains(EventTable *t, float x, float y);
extern "C" void CallFunction(ItemOwner *o, int name, int clip, int provider) __asm__("_ZN3swg5Movie12CallFunctionEv");
extern "C" void SetHotItem(ItemSelector *s, int index);

/* @implements 0x15fe18 us _Z14RefreshHotItemP12ItemSelector
   WHAT IT DOES: clears the hot item and re-selects the current one.
   HOW: sets the hot index to -1, then calls SetHotItem with the current index.
   WAITS: no
   entry: a0 = selector; exit: nothing */
void RefreshHotItem(ItemSelector *s)
{
    s->hot = -1;
    SetHotItem(s, s->current);
}

/* @implements 0x15feb4 us SetHotItem
   WHAT IT DOES: moves the hot item to another index: the old item's event table gets mask 0x800
   (leave) and the new one's gets mask 0x400 (enter).
   HOW: looks each item's id up through the owner's lookup and runs FireEventTable on the table found;
   follows the hot index with the current one when the owner asks for it.
   WAITS: no
   The item's address is formed as a pointer value (first + index in a local), which expands
   as base + offset; indexing in place builds offset + base.
   entry: a0 = selector, a1 = new index (-1 for none); exit: nothing */
void SetHotItem(ItemSelector *s, int index)
{
    if (s->hot != index) {
        if (s->hot != -1) {
            Item36 *it = s->items.first + s->hot;
            EventTable *t = s->owner->lookup->Find(it->id);
            if (t)
                FireEventTable(t, 0x800);
        }
        if (index != -1) {
            Item36 *it = s->items.first + index;
            EventTable *t = s->owner->lookup->Find(it->id);
            if (t)
                FireEventTable(t, 0x400);
        }
        s->hot = index;
        if (s->owner->follow)
            s->current = index;
    }
}

/* @implements 0x15ff90 us _ZN12ItemSelector10RunCommandEPK7Command
   WHAT IT DOES: runs a command: the member function the command's first word picks from a table.
   HOW: indexes the handler table (g_itemCommands) by the command's op and calls the handler with the
   command when the table has one.
   WAITS: no
   entry: this, the command; exit: nothing */
void ItemSelector::RunCommand(const Command *c)
{
    CommandHandler h = g_itemCommands[c->op];
    if (h)
        (this->*h)(c);
}

/* @implements 0x1602ec us _ZN12ItemSelector12PressHotItemEv
   WHAT IT DOES: acts on the current item's event table: when it is not marked, fires mask 0x100
   at it, else plays the selector's first sound.
   HOW: finds the current item's id (or -1), looks its table up through the owner and tests bit 1
   of the table's flags.
   WAITS: no
   entry: this; exit: nothing */
void ItemSelector::PressHotItem()
{
    int id;
    if (hot == -1)
        id = -1;
    else {
        Item36 *p = items.begin() + hot;
        id = p->id;
    }
    if (id == -1)
        return;
    EventTable *t = owner->lookup->Find(id);
    if (!t)
        return;
    if (t->Audible())
        FireEventTable(t, 0x100);
    else {
        ItemOwner *o = owner;
        int h = o->rootClip;
        CallFunction(o, cantPressName, h, 0);
    }
}

/* @implements 0x1603a0 us _ZN12ItemSelector14ReleaseHotItemEv
   WHAT IT DOES: as PressHotItem with mask 0x200.
   WAITS: no
   entry: this; exit: nothing */
void ItemSelector::ReleaseHotItem()
{
    int id;
    if (hot == -1)
        id = -1;
    else {
        Item36 *p = items.begin() + hot;
        id = p->id;
    }
    if (id == -1)
        return;
    EventTable *t = owner->lookup->Find(id);
    if (!t)
        return;
    if (t->Audible())
        FireEventTable(t, 0x200);
    else {
        ItemOwner *o = owner;
        int h = o->rootClip;
        CallFunction(o, cantPressName, h, 0);
    }
}

/* The predicate of the pointer search: an item matches when its event table holds the query's
   point and the query has not been taken yet; a match marks the query taken. */
struct HitTest {
    ItemOwner *owner;
    HitQuery *q;
    float x, y;
    HitTest(ItemOwner *o, HitQuery *query) : owner(o), q(query), x(query->x), y(query->y) {}
    bool operator()(const Item36 &item)
    {
        if (q->taken)
            return false;
        EventTable *t = FindObject(owner, item.id);
        if (!WidgetContains(t, x, y))
            return false;
        q->taken = true;
        return true;
    }
};

/* @implements 0x160250 us _ZN12ItemSelector12SelectItemAtEP8HitQuery
   WHAT IT DOES: makes the item under a pointer the hot one.
   HOW: find_if over the items with a HitTest on the query's point, then SetHotItem with the
   index found, or -1.
   WAITS: no
   entry: this, the query; exit: nothing */
void ItemSelector::SelectItemAt(HitQuery *q)
{
    Item36 *found = std::find_if(items.begin(), items.end(), HitTest(owner, q));
    if (found == items.end())
        SetHotItem(this, -1);
    else
        SetHotItem(this, found - items.begin());
}

/* @implements 0x1601c4 us _ZN12ItemSelector14SelectItemByIdEPK7Command
   WHAT IT DOES: makes the item whose id the command names the hot one.
   WAITS: no
   entry: this, the command; exit: nothing */
void ItemSelector::SelectItemById(const Command *c)
{
    int id = c->id;
    if (id == -1)
        SetHotItem(this, -1);
    else {
        IdMatch match;
        match.id = id;
        Item36 *found = std::find_if(items.begin(), items.end(), match);
        if (found == items.end())
            SetHotItem(this, -1);
        else
            SetHotItem(this, found - items.begin());
    }
}

/* @implements 0x160544 us _ZSt7find_ifIP6Item367HitTestET_S3_S3_T0_St26random_access_iterator_tag
   WHAT IT DOES: the 4-way unrolled find_if over 36-byte items with the pointer predicate.
   HOW: libstdc++'s random-access __find_if.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = predicate by reference; exit: v0 = match or last */
template Item36 *std::find_if<Item36 *, HitTest>(Item36 *, Item36 *, HitTest, std::random_access_iterator_tag);

/* @draft 0x15fd18 us _ZN12ItemSelectorC1EP9ItemOwnerPvP7SwgFileiP10ItemRecord
   WHAT IT DOES: The complete-object constructor of ItemSelector: a second copy of the base-object
   constructor below (no virtual bases), same differences.
   WAITS: no
   entry: as 0x15fc18; exit: none */

/* @draft 0x15fc18 us _ZN12ItemSelectorC2EP9ItemOwnerPvP7SwgFileiP10ItemRecord
   WHAT IT DOES: builds a selector over the items of one record of the movie file and looks up its
   three sounds by name ("_CANTPRESSBUTTON", "_CANTTHROUGHBUTTON", "_NOFOCUSRULE").
   WAITS: no
   NOTE: DRAFT, size and cleanup pad match, 18 of 64 words differ in order only: retail issues the
   record's offset load (insn 57) before its count load (59) and the owner and current stores before
   the file's base load; sched1 here ranks the count load first (priority 9 against 7, through the
   x36 chain). The field types are settled: p4 and p8 are pointers (int fields would pin the record
   loads behind the stores), p24 and current are int.
   entry: this, owner, p4, file, p24, record; exit: this filled in */
ItemSelector::ItemSelector(ItemOwner *o, void *a, SwgFile *file, int b, ItemRecord *rec)
{
    p24 = b;
    current = rec->start;
    owner = o;
    p4 = a;
    p8 = rec;
    items.Init((Item36 *)(file->base + rec->offset), rec->count);
    cantPressName = SwgFindName(file, 5, "_CANTPRESSBUTTON");
    cantPassName = SwgFindName(file, 5, "_CANTTHROUGHBUTTON");
    noFocusName = SwgFindName(file, 5, "_NOFOCUSRULE");
}

/* @draft 0x160000 us _ZN12ItemSelector11MoveHotItemEPK8NavInput
   WHAT IT DOES: moves the hot item one step in the direction the input names: follows the
   current item's link in that direction, skipping items whose event table is of kind 8, and
   plays the sound of the link, of a blocked item (kind 4) or of running out of links.
   WAITS: no
   NOTE: DRAFT, 456 bytes against 452, all the control flow and field accesses match. Retail keeps
   one pseudo holding -1 from the entry compare through the first sound test (`li s1,-1` before the
   first call; saved register s1) and puts the input in s2; here each compare loads its own -1 and the
   input takes s1. What makes CSE share the constant across the call is not found. The item
   addresses are pointer values (it = first + i), as in SetHotItem, which gives retail's
   base + offset adds and (it + 8k) + 4 for the link. The loop's re-entry block (it = first +
   l->next) is laid out before the sound calls here and after them in retail.
   entry: this, the input; exit: nothing
   Also tried: one joined condition for the three clearing exits with the calls after the loop:
   464 bytes, not kept. */
void ItemSelector::MoveHotItem(const NavInput *in)
{
    int h = hot;
    if (h == -1) {
        h = current;
        hot = h;
        if (h == -1) {
            hot = -1;
            return;
        }
    }
    Item36 *it = items.first + h;
    EventTable *t = owner->lookup->Find(it->id);
    if (!t) {
        hot = -1;
        return;
    }
    if (t->flags & 0xc) {
        hot = -1;
        return;
    }
    if (in->dir == 0)
        return;
    int k = g_linkOfDirection[in->dir - 1];
    it = items.first + hot;
    Link *l = &it->link[k];
    if (l->sound != -1)
        CallFunction(owner, l->sound, owner->rootClip, 0);
    for (;;) {
        int n = l->next;
        if (n == -1) {
            CallFunction(owner, noFocusName, owner->rootClip, 0);
            return;
        }
        it = items.first + n;
        EventTable *u = owner->lookup->Find(it->id);
        if (u) {
            if (u->flags != 8) {
                if (u->flags == 4) {
                    CallFunction(owner, cantPassName, owner->rootClip, 0);
                    return;
                }
                SetHotItem(this, l->next);
                return;
            }
        }
        it = items.first + l->next;
        l = &it->link[k];
    }
}
