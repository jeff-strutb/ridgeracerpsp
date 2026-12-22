/* Car event list object file (retail 0x0be854 to 0x0be874 and 0x0bf190 to 0x0bf23c): the global event
   list at 0x245ec0 with its start-up and shut-down code. It is the end of the object that begins at 0x0be854 with the
   list's own constructor and destructor and goes on with CarEventDispatch.cpp's functions. */

class CCarEventList {
public:
    CCarEventList();
    ~CCarEventList();
    char data[0x100];
};

/* Empty, and out of line. They stand above the global list: the compiler then knows that the two
   calls do nothing to memory, leaves the call arms in line and stores ra first in the two entries
   below. */

/* @implements 0x0be854 us _ZN13CCarEventListC2Ev
   WHAT IT DOES: the list's empty constructor, for a class built on it; not called. */
/* @implements 0x0be85c us _ZN13CCarEventListC1Ev
   WHAT IT DOES: the list's empty constructor, run on g_carEventList at startup. */
CCarEventList::CCarEventList()
{
}

/* @implements 0x0be864 us _ZN13CCarEventListD2Ev
   WHAT IT DOES: the list's empty destructor, for a class built on it; not called. */
/* @implements 0x0be86c us _ZN13CCarEventListD1Ev
   WHAT IT DOES: the list's empty destructor, run on g_carEventList at shutdown. */
CCarEventList::~CCarEventList()
{
}

CCarEventList g_carEventList;

/* @implements 0x0bf190 us __static_initialization_and_destruction_0
   WHAT IT DOES: constructs the global car event list at startup (event 1, priority 0xffff)
   and destroys it at shutdown (event 0, priority 0xffff). Compiler generated.
   HOW: the compiler makes it from the definition of g_carEventList above.
   WAITS: no
   entry: the initialize flag and the priority; exit: none */
/* @implements 0x0bf1fc us _GLOBAL__I_
   WHAT IT DOES: startup entry of the object file's static data: calls the function above with
   (1, 0xffff). Compiler generated. */
/* @implements 0x0bf21c us _GLOBAL__D_
   WHAT IT DOES: shutdown entry of the object file's static data: calls the function above with
   (0, 0xffff). Compiler generated. */
