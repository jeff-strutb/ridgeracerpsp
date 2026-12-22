/* Car event block object file (retail 0x0bf190 to 0x0bf23c, object 229): the static data of the
   object file after CarEventDispatch.cpp. It has no exception frames, unlike its neighbours,
   and holds only the start-up and shut-down code of the global block at 0x245ec0. */

/* @cflags: -fno-schedule-insns2 */

/* The global event block at g_carEventList is constructed and destroyed by a pair of out-of-line
   functions of another object (0x0be85c, 0x0be86c; each is only a return). */
class CCarEventBlock {
public:
    CCarEventBlock();
    ~CCarEventBlock();
    char m0[0x100];
};

CCarEventBlock g_carEventBlock;

/* @draft 0x0bf190 us __static_initialization_and_destruction_0
   WHAT IT DOES: constructs the global car event block at startup (event 1, priority 0xffff)
   and destroys it at shutdown (event 0, priority 0xffff). Compiler generated.
   HOW: the compiler makes it from the definition of g_carEventBlock above.
   WAITS: no
   entry: the initialize flag and the priority; exit: none
   Remaining difference: retail's body is the compiler's own text, with the calls left in line
   (-fno-reorder-blocks gives that layout; the default moves the call blocks out of line) and
   the prologue stores mixed into the body by the second scheduling pass. The two wrappers
   below need -fno-schedule-insns2 (with it the store of ra comes first; without it the load
   of a0 does). Both cannot hold at once in one TU, so 11 of 27 words differ here. With
   -fno-reorder-blocks and scheduling on, this function alone is EXACT (108 bytes). */
/* @implements 0x0bf1fc us _GLOBAL__I_
   WHAT IT DOES: startup entry of the object file's static data: calls the function above with
   (1, 0xffff). Compiler generated. */
/* @implements 0x0bf21c us _GLOBAL__D_
   WHAT IT DOES: shutdown entry of the object file's static data: calls the function above with
   (0, 0xffff). Compiler generated. */
