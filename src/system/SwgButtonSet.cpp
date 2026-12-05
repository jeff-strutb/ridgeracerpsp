/* The swg Flash-player button controller object file (retail 0x1607cc to 0x16089c).
   The only function here without source is the base-object constructor of
   swg::ButtonController (its vtable pointer is 0x1a4868 = _ZTVN3swg16ButtonControllerE + 8). */

extern char D_1a4868[];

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
            for (Pair8 *q = last; q != first; ++q) {
            }
    }
};

namespace swg {
struct ButtonController {
    void *vt;
    int m4, m8;
    SwgTable *src;
    Span span;
    int m28;
    int m32;
    ButtonController(SwgTable *t);
};
}

/* @draft 0x1607cc us _ZN3swg16ButtonControllerC2EP8SwgTable
   WHAT IT DOES: Base-object constructor of a button controller: sets its vtable, clears two
   words, stores the source table and the table's item range (first, end = first + count, count),
   then sets a flag word to 1 and clears the last.
   HOW: the range constructor ends in a loop over [end, first) that does nothing (it only runs
   when the count is negative); the loop shape matches (guard end < first, then pointer != first)
   but retail keeps `this` in a0 and the loop counter in v1 where this source copies this and
   uses v0, and retail's loop branch is a branch-likely where ours is plain.
   WAITS: no
   entry: a0 this, a1 table (+4 count, items from +20, 8 bytes each); exit: none */
swg::ButtonController::ButtonController(SwgTable *t)
{
    vt = D_1a4868;
    m4 = 0;
    m8 = 0;
    src = t;
    span.Init(t->items, t->count);
    m28 = 1;
    m32 = 0;
}
