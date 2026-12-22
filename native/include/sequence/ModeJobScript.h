/* ModeJobScript.h: the base of the game's mode jobs, and the script that drives them.
 *
 * Each mode of the game (title, main menu, single race, wireless battle, save and load, options)
 * is a job the game mode job makes and steps (system/GameModeJob.h). A mode job is a state machine:
 * a table of handlers, one per state, a queue of events the handlers push, and a small script that
 * says for every state what each event does.
 *
 * The script is a byte array with a table giving each state its range of bytes. A state's bytes are
 * event markers (0xC0 + event), each followed by the commands (0xF0 to 0xF7) the event runs. */
#ifndef SEQUENCE_MODEJOBSCRIPT_H
#define SEQUENCE_MODEJOBSCRIPT_H

#include "rr/rr_types.h"
#include "system/GameModeJob.h"         /* CJob */

/* The bytes of the script that belong to a state: start .. end - 1. */
typedef struct ScriptRange {
    uint16_t start;
    uint16_t end;
} ScriptRange;
RR_SIZE32(ScriptRange, 0x4);

/* The commands of a script. */
enum {
    SCRIPT_GO = 0xf0,           /* go to the state in the next byte */
    SCRIPT_CALL = 0xf1,         /* the same, remembering this state */
    SCRIPT_RETURN = 0xf2,       /* go back to the state remembered */
    SCRIPT_PUSH = 0xf3,         /* push the next byte */
    SCRIPT_DROP = 0xf4,
    SCRIPT_CLEAR = 0xf5,
    SCRIPT_STOP = 0xf6,         /* the job is over */
    SCRIPT_RUN = 0xf7           /* run the handler in the next byte */
};

/* The events every job uses alike; the numbers above are the handlers' own. */
enum {
    MODE_EVENT_ENTER = 0,       /* the first step of a state */
    MODE_EVENT_FRAME = 1,       /* every step */
    MODE_EVENT_DONE = 2,        /* the usual "go on" of a handler */
    MODE_EVENT_LEAVE = 3        /* what LeaveState pushes (the title pushes 5) */
};

/* The events waiting for the script: a ring of 16. */
typedef struct CStateQueue {
    int32_t buf[16];
    int32_t head;
    int32_t tail;
} CStateQueue;
RR_SIZE32(CStateQueue, 0x48);

static inline void CStateQueue_Push(CStateQueue *q, int event)
{
    q->buf[q->tail++] = event;
    q->tail &= 15;
}
/* The next event, -1 when there is none. */
static inline int CStateQueue_Pop(CStateQueue *q)
{
    int event;

    if (q->tail == q->head) return -1;
    event = q->buf[q->head++];
    q->head &= 15;
    return event;
}

typedef struct CModeJob CModeJob;

/* The vtable of every mode job; the first three slots are CJob's own. */
typedef struct CModeJobVtbl {
    CJobVtbl base;                              /* Begin, Step (returns whether the job is over), End */
    void (*RunState)(CModeJob *self, int state);        /* runs one state's handler */
    void (*LeaveState)(CModeJob *self);                 /* pushes the event of a state being left */
    void (*Fini)(CModeJob *self);
    void (*Delete)(CModeJob *self);
} CModeJobVtbl;
RR_SIZE32(CModeJobVtbl, 0x1c);

struct CModeJob {
    CJob base;                  /* its vt points at a CModeJobVtbl */
    int32_t sp;                 /* the script's stack */
    int32_t pc;
    int32_t stack[10];
    const ScriptRange *table;
    const uint8_t *code;
    bool entered;               /* set when the state changes: its next step gives event 0 first */
    int32_t state;
    int32_t frames;             /* spent in the state */
    CStateQueue queue;
};
RR_SIZE32(CModeJob, 0x90);
RR_OFF32(CModeJob, table, 0x34);
RR_OFF32(CModeJob, state, 0x40);
RR_OFF32(CModeJob, queue, 0x48);

/* One entry of a job's own table of handlers. The table's type is the job's: XState has
   void (*run)(X *self). adjust is the second word of the original's entry, always 0. */

/* The script's virtual calls. */
static inline const CModeJobVtbl *CModeJob_Vt(const CModeJob *self)
{
    return (const CModeJobVtbl *)self->base.vt;
}

/* Delivers one event to the script of the given state and runs its commands. Returns 1 when a
   command stopped the script. */
int CModeJob_ModeJobDeliverEvent(CModeJob *self, int state, int event);

/* The base class's own Begin, Step, End, RunState and LeaveState do nothing; Step returns 0. */
void CModeJob_RunState(CModeJob *self, int state);
void CModeJob_LeaveState(CModeJob *self);

#endif
