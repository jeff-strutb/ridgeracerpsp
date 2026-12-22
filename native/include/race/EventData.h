/* EventData.h: the course's events (the Event file: objects that move, turn to the camera, flash, fly
 * away...), their optional parameters, and the reading of animation records. */
#ifndef RACE_EVENTDATA_H
#define RACE_EVENTDATA_H

#include "race/AnimData.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

enum {                          /* Event.flags: which parameters it carries. A kind with more than one
                                   value keeps their number there, three bits wide. */
    EVENT_ROTATION = 0x1,       /* three angles */
    EVENT_SCALE = 0x2,
    EVENT_LAP = 0x4,
    EVENT_WIDTH = 0x8,
    EVENT_TEND = 0x10,
    EVENT_MOTIONS = 0xe0,
    EVENT_RZP_STEPS = 0x700,
    EVENT_FRAMES = 0x3800,
    EVENT_MODELS = 0x1c000,
    EVENT_PROB = 0x20000,
    EVENT_NUM = 0x40000,
    EVENT_PROG = 0x80000,       /* its group (PackEventGroup); such objects do not face the camera */
    EVENT_GROUP = 0x100000,
    EVENT_PARAMS = 0xe00000
};

/* An event as the file has it: the parameters follow in the order of g_eventParams. */
typedef struct Event {
    int16_t type;               /* which handler: g_eventEvalHandlers, race/EventJob.h */
    uint16_t scene;             /* bit 3 aside, 0 becomes 1 when loaded */
    uint32_t flags;
    int32_t rzpBegin, rzpEnd;   /* the road points it lasts between */
    Vec3 pos;
    int32_t obj;                /* the course object it draws */
    union { int32_t i; float f; } params[];
} Event;
RR_SIZE32(Event, 0x20);

typedef struct EventFile {
    char magic[4];              /* "EVE" */
    int32_t count;
    Event **events;             /* in the order of where they begin */
} EventFile;

/* An event with every parameter at a fixed place (UnpackEvent, PackEvent). */
typedef struct EventFull {
    int16_t type;
    uint16_t scene;
    uint32_t flags;
    int32_t rzpBegin, rzpEnd;
    Vec3 pos;
    int32_t obj;
    Vec3 rotation;
    Vec3 scale;
    int32_t rzpStep[8];
    int32_t motion[8];
    int32_t frame[8];
    int32_t model[8];
    int32_t lap;
    float prob;
    int32_t num;
    int32_t prog;
    int32_t group;
    float width;
    float tend;
    int32_t param[8];
} EventFull;
RR_SIZE32(EventFull, 0xf4);
RR_OFF32(EventFull, lap, 0xb8);
RR_OFF32(EventFull, param, 0xd4);

enum { EVENT_PARAM_VEC3, EVENT_PARAM_FLOAT, EVENT_PARAM_INT, EVENT_PARAM_MOTION, EVENT_PARAM_INT4 };

/* A kind of parameter. */
typedef struct EventParam {
    int32_t key;                /* -1 ends the table */
    const char *name[8];        /* the names of its values, for printing */
    int32_t type;               /* EVENT_PARAM_* */
    int32_t size;               /* words per value */
    uint32_t shift;             /* where in the flags its number is, */
    uint32_t mask;
    int32_t max;                /* the most there can be */
    int32_t offset;             /* its place in EventFull */
} EventParam;
RR_SIZE32(EventParam, 0x3c);
RR_OFF32(EventParam, mask, 0x30);

extern const EventParam g_eventParams[15] RR_DATA(0x1d4cfc);
extern const EventParam *g_eventParamsEnd;              /* its last entry, found at start-up */
extern const int32_t g_recordKindFrameSize[16] RR_DATA(0x1d547c);   /* bytes a frame, by AnimRec.kind */

/* Events and the memory their handlers' work hangs on. */
typedef struct EventBlock {
    int32_t count;
    Event **events;
    void **work;                /* per event: its work object (race/EventJob.h), or NULL */
    EventFile *file;
    int32_t source;
    int32_t unk_14;
    void *table[18];            /* per type of event: data its events share. The game never fills
                                   it, and types from 18 on have no place in it: theirs is NULL */
} EventBlock;
RR_SIZE32(EventBlock, 0x60);

int32_t GetPackTimeShift(void);         /* 0 */
void LoadEventBlock(EventBlock *l, EventFile *f);
int32_t FreeEventBlock(EventBlock *l);
/* A new event file with the events of one group; group 0: those without a group. */
EventFile *PackEventGroup(EventBlock *l, const EventFile *f, int32_t group);
void UnpackEvent(EventFull *out, const Event *e);
void PackEvent(Event *out, const EventFull *in);
void PrintEvents(const EventBlock *l);
void PrintEvent(const EventBlock *l, const Event *e);
Vec3 *GetEventPosition(Vec3 *out, const Event *e);
Vec3 *GetEventRotation(Vec3 *out, const Event *e);      /* 0 without EVENT_ROTATION */
Vec3 *GetEventScale(Vec3 *out, const Event *e);         /* 1 without EVENT_SCALE */
/* The i-th value of the parameter with that key (an EVENT_* flag), or NULL. Floats are read through
   the same pointer. */
const int32_t *GetEventParam(const Event *e, int32_t key, int32_t i);
int32_t GetEventSize(const Event *e);
int32_t EventIsActiveOnLap(const Event *e, int32_t lap);

/* Animations. */
void SetupParamBlock(AnimData *pb, const void *d);
/* A record's data at a frame, or NULL when it is switched off; the second divides the frame by the
   header's divider first. */
const uint8_t *GetRecordData(const AnimData *pb, uint32_t frame, int32_t idx);
const uint8_t *GetRecordDataDivided(const AnimData *pb, int32_t frame, int32_t idx);

#endif
