/* EventBuffer.h: which of the course's events run now: a ring of buffers taken as the camera reaches
 * the events, and the list of those that want to draw, by distance. */
#ifndef RACE_EVENTBUFFER_H
#define RACE_EVENTBUFFER_H

#include "race/EventData.h"
#include "rr/rr_types.h"

typedef struct RaceView RaceView;               /* sequence/RaceView.h */
typedef struct CourseAreas CourseAreas;
typedef struct EventBand EventBand;
typedef struct CEventBuffer CEventBuffer;
typedef struct CEventDataMgr CEventDataMgr;

typedef struct CEventBufferVtbl {
    void (*Fini)(CEventBuffer *self);
    void (*Delete)(CEventBuffer *self);
} CEventBufferVtbl;

/* An event that runs. */
struct CEventBuffer {
    const CEventBufferVtbl *vt;
    Event *ev;                  /* NULL: the buffer is free */
    void **data;                /* the event's place for its work object (EventBlock.work) */
    void *typeData;             /* what its type's events share */
    int32_t count;              /* frames it has run, -1 before the first */
    int32_t index;              /* the event's number */
    int32_t typeState;          /* a word the type's handlers keep */
    int16_t state;
    int16_t clearedWithState;
    EventBand *band;            /* its place in the band list */
};
RR_SIZE32(CEventBuffer, 0x24);

/* An event that wants to draw. */
struct EventBand {
    CEventBuffer *buf;
    float dist;                 /* its score: larger is drawn earlier */
};
RR_SIZE32(EventBand, 0x8);

typedef struct EventList {
    CEventBuffer *bufs;         /* a ring */
    int32_t size;
    int32_t head, tail;
    Event **events;
    void **data;
    int32_t n;                  /* events */
    void **table;
    uint32_t *active;           /* a bit per event */
    int32_t cur0;               /* the next event to begin, */
    int32_t cur1;               /* and the next to end */
    int16_t *order;             /* the events by where they end, last first */
    EventBand *bands;           /* ended by one without a buffer */
} EventList;
RR_SIZE32(EventList, 0x34);

typedef struct CEventDataMgrVtbl {
    void (*Fini)(CEventDataMgr *self);
    void (*Delete)(CEventDataMgr *self);
} CEventDataMgrVtbl;

struct CEventDataMgr {
    const CEventDataMgrVtbl *vt;
    EventBlock blk[3];          /* only the first is used */
};
RR_SIZE32(CEventDataMgr, 0x124);

extern CEventDataMgr g_eventDataMgr;
extern const CEventBufferVtbl CEventBuffer_vtbl;
extern const CEventDataMgrVtbl CEventDataMgr_vtbl;

void CEventBuffer_Init(CEventBuffer *self);
void CEventBuffer_Clear(CEventBuffer *self);
void CEventBuffer_Fini(CEventBuffer *self);
void CEventBuffer_Delete(CEventBuffer *self);
void CEventDataMgr_Init(CEventDataMgr *self);
void CEventDataMgr_Fini(CEventDataMgr *self);
void CEventDataMgr_Delete(CEventDataMgr *self);

void EventListInit(EventList *l);
void EventListCreate(EventList *l, CEventDataMgr *m);       /* 512 buffers, or as many as there are events */
void EventListFree(EventList *l);
int32_t EventListTakesEvent(EventList *l, const Event *e, int32_t lap);
void EventListSetData(EventList *l, CEventDataMgr *m);
void EventListRestart(EventList *l, int32_t lap, int32_t pos);
void EventListBuildEndOrder(EventList *l);
void EventListStep(EventList *l, RaceView *v, CourseAreas *areas, int32_t b);
void EventListScoreBuffers(EventList *l, RaceView *v, CourseAreas *areas, int32_t b, int32_t pos);
void EventListSortBands(EventList *l, int32_t n);
void EventListTakeBuffer(EventList *l, Event *e, void **data, int32_t i);
void EventListReleaseBuffer(EventList *l, int32_t i);
void EventListCompact(EventList *l, int32_t len, int32_t pos);
int32_t EventListFindNextStart(EventList *l, int32_t pos);
int32_t EventListFindLastEnd(EventList *l, int32_t pos);    /* its place in the end order */
uint32_t EventListEventEnd(EventList *l, const Event *e);

void EventDataMgrLoad(CEventDataMgr *m, EventFile *file, int32_t source);
void EventDataMgrFree(CEventDataMgr *m);
void EventDataMgrClear(CEventDataMgr *m);
void EventDataMgrNothing(void);

/* What MapManager calls. */
void StartCourseEvents(EventFile *file, int32_t source);
void StopCourseEvents(void);
void ResetEventList(EventList *l);
void AllocEventList(EventList *l, int32_t b);
void FreeEventList(EventList *l);
void StepEventList(EventList *l, int32_t a, RaceView *v, CourseAreas *areas);
void UpdateCourseEvents(int32_t a, RaceView *v, CourseAreas *areas);
void RestartEventList(EventList *l, RaceView *v);
void ResetCourseEventCameraCuts(void);

#endif
