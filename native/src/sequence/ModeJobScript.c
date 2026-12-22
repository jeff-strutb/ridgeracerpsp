/* ModeJobScript.c: the script that drives every mode job. */
#include "sequence/ModeJobScript.h"

/* Leaves the state for another one. */
static void go_to(CModeJob *self, int state)
{
    CModeJob_Vt(self)->LeaveState(self);
    self->entered = true;
    self->state = state;
    self->frames = 0;
}

/* @from 0x099948
   Looks for the event among the state's bytes and runs the commands behind it, up to the first byte
   that is no command. */
int CModeJob_ModeJobDeliverEvent(CModeJob *self, int state, int event)
{
    const uint8_t *code = self->code;
    int end = self->table[state].end;

    self->pc = self->table[state].start;
    while (self->pc < end) {
        if (code[self->pc++] - 0xc0 != event) {
            /* on to the next event */
            while (self->pc < end && !(code[self->pc] >= 0xc0 && code[self->pc] < 0xf0))
                self->pc++;
            continue;
        }
        do {
            int next;

            switch (code[self->pc++]) {
            case SCRIPT_GO:
                next = code[self->pc++];
                go_to(self, next);
                break;
            case SCRIPT_CALL:
                next = code[self->pc++];
                self->stack[self->sp++] = self->state;
                go_to(self, next);
                break;
            case SCRIPT_RETURN:
                next = self->stack[--self->sp];
                go_to(self, next);
                break;
            case SCRIPT_PUSH:
                self->stack[self->sp++] = code[self->pc++];
                break;
            case SCRIPT_DROP:
                self->sp--;
                break;
            case SCRIPT_CLEAR:
                self->sp = 0;
                break;
            case SCRIPT_STOP:
                return 1;
            case SCRIPT_RUN:
                next = code[self->pc++];
                CModeJob_Vt(self)->RunState(self, next);
                break;
            }
        } while (self->pc < end && (code[self->pc] & 0xf0) == 0xf0);
        break;
    }
    return 0;
}

/* @from 0x00d394 */
void CModeJob_RunState(CModeJob *self, int state)
{
    (void)self;
    (void)state;
}

/* @from 0x00d38c */
void CModeJob_LeaveState(CModeJob *self)
{
    (void)self;
}
