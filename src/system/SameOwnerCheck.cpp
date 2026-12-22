/* A one function object file (retail 0x160a30 to 0x160a88): runs a queued movie command on a movie
   controller when it is meant for it. The class is SwgMovieCommand.cpp's MovieCommandBase, whose
   fields and slot 2 these are; MovieCommandListRunFor (0x05c698) calls this for a new controller. */

struct Item;

class Owned {
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Execute(const Item *item);
    int commandId;
    unsigned char immediate;
    bool SameOwnerIdle(const Item *other);
};

struct Item {
    char m0[164];
    int owner;
};

/* @implements 0x160a30 us _ZN5Owned13SameOwnerIdleEPK4Item
   WHAT IT DOES: Returns false when the command is meant for another controller: its id (+4) is not
   the controller's (+164). Otherwise runs the command on it (virtual slot 2) and returns whether
   the command is done: true unless it is an immediate one (+8), which stays queued.
   HOW: compares the two words, makes the virtual call with the controller still in a1, tests the byte.
   WAITS: no
   entry: this = the command, other = the controller; exit: 1 when run and done, else 0 */
bool Owned::SameOwnerIdle(const Item *other)
{
    if (other->owner != commandId || (Execute(other), immediate != 0))
        return false;
    return true;
}
