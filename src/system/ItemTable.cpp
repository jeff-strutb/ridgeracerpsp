/* A table of 36-byte items searched by id (retail 0x15fe3c and 0x160454). */

#define _IN_GCC_LIB
#include <algorithm>
#include <vector>

struct Item36 {
    int id;
    char rest[32];
};

/* The predicate: an item matches when its id equals the one searched for. */
struct IdMatch {
    int id;
    bool operator()(const Item36 &item) const { return item.id == id; }
};

class ItemTable {
public:
    void SelectById(int id);

    int p0;
    int p4;
    int p8;
    std::vector<Item36> items;
    int p24;
    int selected;
};

/* @draft 0x15fe3c us _ZN9ItemTable10SelectByIdEi
   WHAT IT DOES: selects the item with the given id: its index, or -1 when there is none.
   HOW: find_if over the item array with an id predicate; the index is the distance from the
   start in 36-byte items.
   WAITS: no
   NOTE: DRAFT, 120 bytes in retail against 104 here: retail keeps this+12 (the item vector) in s0 and
   reloads the end through it but the begin through this; the source shape that gives that is not found.
   entry: a0 = this, a1 = id; exit: writes selected */
void ItemTable::SelectById(int id)
{
    IdMatch match;
    match.id = id;
    Item36 *found = std::find_if(items.begin().base(), items.end().base(), match);
    selected = (found == items.end().base()) ? -1 : found - items.begin().base();
}

/* @implements 0x160454 us _ZSt7find_ifIP6Item367IdMatchET_S3_S3_T0_St26random_access_iterator_tag
   WHAT IT DOES: the 4-way unrolled find_if over 36-byte items.
   HOW: libstdc++'s random-access __find_if; the tag argument is unused.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = predicate; exit: v0 = match or last */


template Item36 *std::find_if<Item36 *, IdMatch>(Item36 *, Item36 *, IdMatch, std::random_access_iterator_tag);

struct EventTable;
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
    char p224[44];
    unsigned char follow;
};

struct ItemSelector {
    ItemOwner *owner;
    int p4;
    int p8;
    Item36 *items;
    int p16;
    int p20;
    int p24;
    int current;
    int hot;
};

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

/* @draft 0x15feb4 us SetHotItem
   WHAT IT DOES: moves the hot item to another index: the old item's event table gets mask 0x800
   (leave) and the new one's gets mask 0x400 (enter).
   HOW: looks each item's id up through the owner's lookup and runs FireEventTable on the table found;
   follows the hot index with the current one when the owner asks for it.
   WAITS: no
   NOTE: DRAFT, 224 bytes against retail's 220: ours reloads the owner after the hot-index store
   (retail loads it once before the store); the source shape that gives one load is not found.
   entry: a0 = selector, a1 = new index (-1 for none); exit: nothing */
void SetHotItem(ItemSelector *s, int index)
{
    if (s->hot != index) {
        if (s->hot != -1) {
            EventTable *t = s->owner->lookup->Find(s->items[s->hot].id);
            if (t)
                FireEventTable(t, 0x800);
        }
        if (index != -1) {
            EventTable *t = s->owner->lookup->Find(s->items[index].id);
            if (t)
                FireEventTable(t, 0x400);
        }
        s->hot = index;
        if (s->owner->follow)
            s->current = index;
    }
}
