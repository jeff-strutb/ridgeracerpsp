/* The swg Flash-player button controller object file (retail 0x1607cc to 0x16089c): the
   constructor of swg::ButtonController (vtable pointer 0x1a4868 = _ZTVN3swg16ButtonControllerE + 8). */

struct Pair8 {
    int a, b;
};

struct SwgTable {
    int m0;
    int count;
    int m8, m12, m16;
    Pair8 items[1];
};

/* Lets go of the entries of a range: nothing to do for these plain types, the loop stays. */
inline void Destroy(Pair8 *first, Pair8 *last)
{
    for (; first != last; ++first)
        ;
}

/* A table of entries that lie elsewhere: first, end and count. Set lets go of the old entries and
   of those between the new end and the new start (never any). */
struct Span {
    Pair8 *first;
    Pair8 *last;
    int n;
    Span() : first(0), last(0), n(0) {}
    void Set(Pair8 *p, int cnt)
    {
        Destroy(first, last);
        first = p;
        n = cnt;
        last = first + cnt;
        if (last < p)
            Destroy(last, p);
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

/* @implements 0x160834 us _ZN3swg16ButtonControllerC1EP8SwgTable
   WHAT IT DOES: The complete-object constructor of a button controller: a second copy of the
   base-object constructor below (no virtual bases).
   WAITS: no
   entry: as 0x1607cc; exit: none */

/* @implements 0x1607cc us _ZN3swg16ButtonControllerC2EP8SwgTable
   WHAT IT DOES: Base-object constructor of a button controller: sets its vtable, clears two
   words, stores the source table and the table's item range (first, end = first + count, count),
   sets the state to 1 and clears the last word.
   HOW: the table lets go of its old entries before it takes the new ones. first and last are still
   0 there, so the loop goes away, but only after the first scheduling pass's dependences and
   blocks are laid out: that is what puts the vtable address behind this + 16. The count is
   stored before the end.
   WAITS: no
   entry: a0 this, a1 table (+4 count, items from +20, 8 bytes each); exit: none */
swg::ButtonController::ButtonController(SwgTable *t)
    : command(0), cursor(0), shape(t), state(ButtonStateUp), parent(0)
{
    span.Set(t->items, t->count);
}
