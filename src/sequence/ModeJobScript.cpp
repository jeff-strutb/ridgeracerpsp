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
    int ModeJobDeliverEvent(int state, int event);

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

/* @implements 0x099948 us _ZN8Sequence8CModeJob19ModeJobDeliverEventEii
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
   entry: state, event; the job's script fields. exit: 1 or 0; may change the job's state,
   stack and frame count. */
int Sequence::CModeJob::ModeJobDeliverEvent(int s, int event)
{
    pc = table[s].start;
    while (pc < table[s].end) {
        int marker = code[pc++];
        marker -= 192;
        if (marker == event) {
            do {
                switch (code[pc++]) {
                case 0xf0: {
                    int n = code[pc++];
                    f_4();
                    entered = 1;
                    state = n;
                    frames = 0;
                    break;
                }
                case 0xf1: {
                    int n = code[pc++];
                    stack[sp++] = state;
                    f_4();
                    entered = 1;
                    state = n;
                    frames = 0;
                    break;
                }
                case 0xf2: {
                    int n = stack[--sp];
                    f_4();
                    entered = 1;
                    state = n;
                    frames = 0;
                    break;
                }
                case 0xf3:
                    stack[sp++] = code[pc++];
                    break;
                case 0xf4:
                    sp--;
                    break;
                case 0xf5:
                    sp = 0;
                    break;
                case 0xf6:
                    return 1;
                case 0xf7:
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
