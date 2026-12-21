/* The swg Flash-player button controller object file (retail 0x1607cc to 0x16089c).
   The only function here without source is the base-object constructor of
   swg::ButtonController (its vtable pointer is 0x1a4868 = _ZTVN3swg16ButtonControllerE + 8). */

struct Pair8 {
    int a, b;
};

struct SwgTable {
    int m0;
    int count;
    int m8, m12, m16;
    Pair8 items[1];
};

struct Span {
    Pair8 *first;
    Pair8 *last;
    int n;
    Span() : n(0) {}
    void Init(Pair8 *p, int cnt)
    {
        first = p;
        last = p + cnt;
        n = cnt;
        if (last < first)
            for (Pair8 *q = last; q != p; ++q) {
            }
    }
};

namespace swg {
struct Record;
class MovieController;

class Controller {
public:
    virtual ~Controller() {}
};

enum ButtonState { ButtonStateNone, ButtonStateUp };

/* A button of a clip. The clip's PlaceButton (src/system/SwgMovieController.cpp) sets the
   command, the cursor and the parent. */
class ButtonController : public Controller {
public:
    ButtonController(SwgTable *t);
    virtual ~ButtonController();

    const Record *command;
    int *cursor;
    SwgTable *shape;
    Span span;
    ButtonState state;
    MovieController *parent;
};
}

/* @draft 0x160834 us _ZN3swg16ButtonControllerC1EP8SwgTable
   WHAT IT DOES: The complete-object constructor of a button controller: a second copy of the
   base-object constructor below (no virtual bases), same differences.
   WAITS: no
   entry: as 0x1607cc; exit: none */

/* @draft 0x1607cc us _ZN3swg16ButtonControllerC2EP8SwgTable
   WHAT IT DOES: Base-object constructor of a button controller: sets its vtable, clears two
   words, stores the source table and the table's item range (first, end = first + count, count),
   then sets a flag word to 1 and clears the last.
   HOW: the flag stores m28 and m32 come before the range constructor: retail has them in
   the first block, above the loop, so they cannot follow it in the source. The loop bounds
   against the parameter `p` (a user variable), not the member `first`: reading the member in
   the loop makes cse_around_loop copy it into a new register before the loop (one extra
   move, size 108); against `p` the size is 104 and the loop is retail's branch-likely.
   Fields are typed int: with pointer or long fields the stores no longer chain to the count
   load and sched1 orders differently from retail.
   Remaining (16 of 26 words): sched1 order of the first insns. Retail issues `this+16`, the
   n store, the vtable lui/addiu and then the count load; here the vtable lui (priority 12,
   the vtable store chains to the count load) comes first and the registers shift. The cause
   in the store priorities (retail's vtable store has a lower priority than the count load) is
   not pinned down; the stub class has no real vptr, which may be the difference.
   WAITS: no
   entry: a0 this, a1 table (+4 count, items from +20, 8 bytes each); exit: none */
swg::ButtonController::ButtonController(SwgTable *t)
    : command(0), cursor(0), shape(t), state(ButtonStateUp), parent(0)
{
    span.Init(t->items, t->count);
}
