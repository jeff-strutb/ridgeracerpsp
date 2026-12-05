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
