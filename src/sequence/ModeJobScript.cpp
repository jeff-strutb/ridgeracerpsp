/* The mode job script interpreter (retail 0x099948 to 0x099b98): the one routine of the base
   class of every mode job (title, main menu, option, save and load, single race, ...) that
   runs the job's script. The script is a byte array (code) with a table (table) giving, for
   each state, the range of bytes that belong to it. A state's bytes are a series of event
   handlers: an event marker byte (0xC0 + event) followed by that event's commands. */

namespace Ng {
class CJob {
public:
    virtual void Begin() = 0;
    virtual int Step() = 0;
    virtual void End() = 0;
};
}

namespace Sequence {
struct ScriptRange {
    unsigned short start;
    unsigned short end;
};

class CModeJob : public Ng::CJob {
public:
    virtual void f_3(int);
    virtual void f_4();
    int f_099948(int state, int event);

    int sp;
    int pc;
    int stack[10];
    const ScriptRange *table;
    const unsigned char *code;
    bool entered;
    int state;
    int frames;
};
}

/* @draft 0x099948 us _ZN8Sequence8CModeJob8f_099948Eii
   WHAT IT DOES: Delivers one event to the script of the job's given state: finds the state's
   handler for the event and runs its commands. The commands (0xF0 to 0xF7) are: go to a state,
   call a state (remembering the current one), return to the remembered state, push a byte,
   drop the top of the stack, clear the stack, stop (return 1), and call the job's f_3 with a
   byte. Changing state first calls the job's f_4 (the leave hook), then marks the new state as
   not yet entered. Returns 1 when a command stopped the script, 0 otherwise (also when the
   state has no handler for the event).
   HOW: scans the state's byte range for the event marker, skipping each handler's commands
   up to the next marker; then runs commands until a byte that is not a command.
   WAITS: no
   Remaining difference (about 19 words, all register allocation; structure and size are
   exact, 592 bytes): retail keeps the script position in a3 and the command byte in a0, here
   the position takes a0 and the command byte a1. Retail's command byte (a0) is allocated
   before the position (a3), which then cannot share a0; here global-alloc ranks the
   position first (pseudo 319/320 before the byte). Both are one pseudo set twice each, so the
   ranking comes from reference counts and live lengths; no source shape found that changes it.
   entry: state, event; the job's script fields. exit: 1 or 0; may change the job's state,
   stack and frame count. */
int Sequence::CModeJob::f_099948(int s, int event)
{
    pc = table[s].start;
    while (pc < table[s].end) {
        int marker = code[pc++];
        marker -= 192;
        if (marker == event) {
            do {
                int op = code[pc++];
                op -= 240;
                switch (op) {
                case 0: {
                    int n = code[pc++];
                    f_4();
                    entered = 1;
                    state = n;
                    frames = 0;
                    break;
                }
                case 1: {
                    int n = code[pc++];
                    stack[sp++] = state;
                    f_4();
                    entered = 1;
                    state = n;
                    frames = 0;
                    break;
                }
                case 2: {
                    int n = stack[--sp];
                    f_4();
                    entered = 1;
                    state = n;
                    frames = 0;
                    break;
                }
                case 3:
                    stack[sp++] = code[pc++];
                    break;
                case 4:
                    sp--;
                    break;
                case 5:
                    sp = 0;
                    break;
                case 6:
                    return 1;
                case 7:
                    f_3(code[pc++]);
                    break;
                }
            } while ((code[pc] & 0xf0) == 0xf0);
            break;
        }
        while (!((unsigned char)(code[pc] + 64) < 48))
            pc++;
    }
    return 0;
}
