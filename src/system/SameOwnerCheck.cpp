/* A one function object file (retail 0x160a30 to 0x160a88): a check that an object belongs to
   the same owner as another and, if so, has it refresh itself. */

struct Item;

class Owned {
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Refresh();
    int m4;
    unsigned char m8;
    bool SameOwnerIdle(const Item *other);
};

struct Item {
    char m0[164];
    int owner;
};

/* @draft 0x160a30 us _ZN5Owned13SameOwnerIdleEPK4Item
   WHAT IT DOES: Returns false when the other item's owner (+164) is not this object's owner
   (+4). Otherwise has this object refresh itself (virtual slot 2) and returns whether its
   busy byte (+8) is now clear.
   HOW: compares the two words, makes the virtual call, tests the byte.
   WAITS: no
   entry: this, other item; exit: 1 when same owner and the byte is clear, else 0
   Remaining difference: three words: retail loads the two owners into a2 and v1, here into v1
   and v0. */
bool Owned::SameOwnerIdle(const Item *other)
{
    if (other->owner != m4 || (Refresh(), m8 != 0))
        return false;
    return true;
}
