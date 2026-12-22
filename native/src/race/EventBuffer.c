/* Which of the course's events run now. The event list walks the events as the camera moves round the
 * course: two cursors (one ahead in the order the events begin, one behind in the order they end) find
 * those whose stretch of road the camera has entered, and each one taken is given a buffer of a ring.
 * Every tick the handler of its type gives each running event a score; those that want to draw go into a
 * list sorted by it, which the drawing of the course reads. Events left behind give their buffers back
 * and the ring is closed up. */
#include "race/EventBuffer.h"

#include <stdlib.h>

#include "race/CourseEmitter.h"
#include "race/EventJob.h"
#include "race/MapManager.h"
#include "rr/rr_math.h"
#include "sequence/RaceView.h"

const CEventBufferVtbl CEventBuffer_vtbl = { CEventBuffer_Fini, CEventBuffer_Delete };
const CEventDataMgrVtbl CEventDataMgr_vtbl = { CEventDataMgr_Fini, CEventDataMgr_Delete };

CEventDataMgr g_eventDataMgr = { .vt = &CEventDataMgr_vtbl };

static inline int32_t IsActive(const EventList *l, int32_t i)
{
    return (l->active[i >> 5] >> (i & 31)) & 1;
}

static inline int32_t Prev(const EventList *l, int32_t i)
{
    return (i + l->size - 1) % l->size;
}

void CEventBuffer_Clear(CEventBuffer *self)
{
    self->ev = NULL;
    self->data = NULL;
    self->index = -1;
    self->count = -1;
    self->state = 0;
    self->clearedWithState = 0;
    self->typeState = 0;
    self->typeData = NULL;
}

void CEventBuffer_Init(CEventBuffer *self)
{
    self->vt = &CEventBuffer_vtbl;
    CEventBuffer_Clear(self);
}

/* @from 0x0cfa50 */
void CEventBuffer_Fini(CEventBuffer *self)
{
    self->vt = &CEventBuffer_vtbl;
}

/* @from 0x0cfa60 */
void CEventBuffer_Delete(CEventBuffer *self)
{
    CEventBuffer_Fini(self);
    free(self);
}

void CEventDataMgr_Init(CEventDataMgr *self)
{
    self->vt = &CEventDataMgr_vtbl;
    EventDataMgrClear(self);
}

/* @from 0x0cfa88 */
void CEventDataMgr_Fini(CEventDataMgr *self)
{
    self->vt = &CEventDataMgr_vtbl;
}

/* @from 0x0cfab4 */
void CEventDataMgr_Delete(CEventDataMgr *self)
{
    CEventDataMgr_Fini(self);
    free(self);
}

/* @from 0x0ce454
   An empty list. */
void EventListInit(EventList *l)
{
    l->bufs = NULL;
    l->active = NULL;
    l->order = NULL;
    l->bands = NULL;
    l->size = 0;
}

/* @from 0x0ce46c
   Allocates the ring of buffers and the list of those that want to draw, then takes the events. */
void EventListCreate(EventList *l, CEventDataMgr *m)
{
    int32_t need = m->blk[0].count + 1;

    l->size = need > 512 ? need : 512;
    l->bufs = calloc((size_t)l->size, sizeof *l->bufs);
    for (int i = 0; i < l->size; i++)
        CEventBuffer_Init(&l->bufs[i]);
    l->bands = calloc((size_t)l->size, sizeof *l->bands);
    EventListSetData(l, m);
}

/* @from 0x0ce520 */
void EventListFree(EventList *l)
{
    free(l->bufs);
    l->bufs = NULL;
    free(l->active);
    l->active = NULL;
    free(l->order);
    l->order = NULL;
    free(l->bands);
    l->bands = NULL;
}

/* @from 0x0ce5e8
   Whether an event is taken on this lap: it may be there on some laps only, or by chance. */
int32_t EventListTakesEvent(EventList *l, const Event *e, int32_t lap)
{
    (void)l;
    if ((e->flags & EVENT_LAP) && !EventIsActiveOnLap(e, lap))
        return 0;
    if (e->flags & EVENT_PROB) {
        float p = *(const float *)GetEventParam(e, EVENT_PROB, 0);
        if (rr_f2i(p * 32767.0f) < MapManager_Rand(&g_mapManager))
            return 0;
    }
    return 1;
}

/* @from 0x0ce6c4
   Takes the events of the first block; clears every buffer and empties the ring, and puts the events in
   the order they end. */
void EventListSetData(EventList *l, CEventDataMgr *m)
{
    EventBlock *b = &m->blk[0];

    l->n = b->count;
    l->events = b->events;
    l->table = b->table;
    l->data = b->work;
    free(l->active);
    free(l->order);
    l->order = NULL;
    l->active = calloc((size_t)(l->n + 31) / 32 + 1, sizeof *l->active);
    for (int i = 0; i < l->size; i++)
        CEventBuffer_Clear(&l->bufs[i]);
    l->head = l->tail = 0;
    EventListBuildEndOrder(l);
}

/* @from 0x0ce7e4
   Starts again at a position: gives every buffer back, places both cursors and takes every event whose
   stretch holds the position. */
void EventListRestart(EventList *l, int32_t lap, int32_t pos)
{
    int32_t i = l->head;

    while (i != l->tail) {
        i = Prev(l, i);
        EventListReleaseBuffer(l, i);
    }
    l->head = l->tail = 0;
    l->cur0 = EventListFindNextStart(l, pos);
    l->cur1 = EventListFindLastEnd(l, pos);
    int32_t len = g_courseLength;
    for (i = 0; i < l->n; i++) {
        Event *e = l->events[i];
        int32_t d = pos - e->rzpBegin;
        while (d < 0)
            d += len;
        if (e->rzpEnd < d)
            continue;
        if (EventListTakesEvent(l, e, lap - (pos < e->rzpBegin)))
            EventListTakeBuffer(l, e, &l->data[i], i);
    }
}

/* @from 0x0ce944
   The events sorted by where they end, last first. */
void EventListBuildEndOrder(EventList *l)
{
    int32_t n = l->n;

    if (n == 0)
        return;
    l->order = malloc((size_t)n * sizeof *l->order);
    uint8_t *used = calloc((size_t)n, 1);
    uint32_t *ends = malloc((size_t)n * sizeof *ends);
    for (int i = 0; i < n; i++)
        ends[i] = EventListEventEnd(l, l->events[i]);
    for (int i = 0; i < n; i++) {
        int best = -1;
        uint32_t max = 0;
        for (int j = 0; j < n; j++) {
            if (used[j] || ends[j] < max)
                continue;
            max = ends[j];
            best = j;
        }
        l->order[i] = (int16_t)best;
        used[best] = 1;
    }
    free(used);
    free(ends);
}

/* @from 0x0ceaac
   Once a tick: moves both cursors over the events the camera has reached, taking each one that does not
   run yet, then scores the running ones. */
void EventListStep(EventList *l, RaceView *v, CourseAreas *areas, int32_t b)
{
    int32_t n = l->n;

    if (n == 0)
        return;
    int32_t pos = rr_f2i(v->coursePos);
    int32_t len = g_courseLength;
    int32_t lap = v->lapsDone;
    for (int k = 0; k < 2; k++) {
        int32_t *cur = k == 0 ? &l->cur0 : &l->cur1;
        int32_t first = *cur;
        do {
            int32_t i = k == 0 ? *cur : l->order[*cur];
            if (!IsActive(l, i)) {
                Event *e = l->events[i];
                int32_t d = pos - e->rzpBegin;
                while (d < 0)
                    d += len;
                if (d >= e->rzpEnd && e->rzpEnd)
                    break;
                int32_t on = k ? lap - (pos < e->rzpBegin)
                               : lap + (len < pos + (e->rzpBegin - pos) % len);
                if (EventListTakesEvent(l, e, on))
                    EventListTakeBuffer(l, e, &l->data[i], i);
            }
            *cur = (*cur + 1) % n;
        } while (*cur != first);
    }
    EventListScoreBuffers(l, v, areas, b, pos);
}

/* Whether the position has gone past an event's stretch (events of length 0 never end). */
static int32_t Passed(const Event *e, int32_t pos, int32_t len)
{
    if (e->rzpEnd == 0)
        return 0;
    int32_t d = pos - e->rzpBegin;
    while (d < 0)
        d += len;
    return d > e->rzpEnd;
}

/* @from 0x0cec9c
   Scores every running event with its type's handler, marks those left behind, lists those that want to
   draw, then closes up the ring and sorts the list. */
void EventListScoreBuffers(EventList *l, RaceView *v, CourseAreas *areas, int32_t b, int32_t pos)
{
    (void)v;
    (void)areas;
    (void)b;
    EventBand *band = l->bands;
    int32_t len = g_courseLength;
    int32_t n = 0;

    band->buf = NULL;
    for (int32_t i = l->tail; i != l->head;) {
        CEventBuffer *buf = &l->bufs[i];
        const Event *e = buf->ev;
        if (Passed(e, pos, len)) {
            buf->state = -1;
        } else {
            buf->count++;
            band->dist = g_eventEvalHandlers[e->type](buf);
            if (band->dist >= 0.0f) {
                band->buf = buf;
                n++;
                buf->band = band;
                band++;
                band->buf = NULL;
            } else {
                buf->band = NULL;
            }
        }
        if (++i == l->size)
            i = 0;
    }
    EventListCompact(l, len, pos);
    EventListSortBands(l, n);
}

/* Lets t sink from place i of a heap of n, counted from 1. */
static void SinkBand(EventBand *a, int32_t n, int32_t i, EventBand t)
{
    int32_t j;

    while ((j = 2 * i) <= n) {
        if (j < n && a[j].dist < a[j + 1].dist)
            j++;
        if (t.dist >= a[j].dist)
            break;
        a[i] = a[j];
        i = j;
    }
    a[i] = t;
}

/* @from 0x0cee28
   Sorts the first n by score, the highest last. */
void EventListSortBands(EventList *l, int32_t n)
{
    EventBand *a = l->bands - 1;

    for (int32_t k = n / 2; k >= 1; k--)
        SinkBand(a, n, k, a[k]);
    while (n > 1) {
        EventBand t = a[n];
        a[n] = a[1];
        n--;
        SinkBand(a, n, 1, t);
    }
}

/* @from 0x0cefe8
   Takes the next buffer of the ring for an event (the oldest one's when the ring is full) and marks the
   event as running. */
void EventListTakeBuffer(EventList *l, Event *e, void **data, int32_t i)
{
    int32_t next = (l->head + 1) % l->size;

    if (next == l->tail) {
        EventListReleaseBuffer(l, next);
        l->tail = (l->tail + 1) % l->size;
    }
    CEventBuffer *b = &l->bufs[l->head];
    b->index = i;
    b->count = -1;
    b->typeState = 0;
    b->ev = e;
    l->active[i >> 5] |= 1u << (i & 31);
    b->typeData = e->type < RR_COUNT(((EventBlock *)0)->table) ? l->table[e->type] : NULL;
    l->head = next;
    b->state = 0;
    b->clearedWithState = 0;
    b->data = data;
}

/* @from 0x0cf104
   Gives a buffer back: lets its type's handler go, and marks the event as not running. */
void EventListReleaseBuffer(EventList *l, int32_t i)
{
    if (l->head == l->tail)
        return;
    CEventBuffer *b = &l->bufs[i];
    if (b->index >= 0) {
        g_eventReleaseHandlers[b->ev->type](b);
        b->ev = NULL;
        l->active[b->index >> 5] &= ~(1u << (b->index & 31));
        b->index = -1;
    }
    b->state = -1;
}

/* @from 0x0cf1c0
   Closes up the ring (moving running buffers over dead ones towards the head), moves the tail past dead
   buffers, then moves both cursors back over events that do not run and are still in reach. */
void EventListCompact(EventList *l, int32_t len, int32_t pos)
{
    int32_t i = l->head;

    while (i != l->tail) {
        i = Prev(l, i);
        if (l->bufs[i].state != -1)
            continue;
        EventListReleaseBuffer(l, i);
        for (int32_t from = i; from != l->tail;) {
            from = Prev(l, from);
            if (l->bufs[from].state != -1) {
                if (l->bufs[from].band)
                    l->bufs[from].band->buf = &l->bufs[i];
                l->bufs[i] = l->bufs[from];
                l->bufs[from].index = -1;
                EventListReleaseBuffer(l, from);
                break;
            }
            EventListReleaseBuffer(l, from);
        }
    }
    for (i = l->tail; i != l->head; i = (i + 1) % l->size) {
        if (l->bufs[i].state == -1)
            l->tail = (i + 1) % l->size;
    }

    int32_t n = l->n;
    int32_t cur = l->cur0;
    int32_t best = cur;
    const Event *e = l->events[cur];
    int32_t dist = (e->rzpBegin - pos + len) % len;
    if (dist == 0)
        dist = len;
    for (int32_t j = (cur + n - 1) % n; j != cur; j = (j + n - 1) % n) {
        if (IsActive(l, j))
            continue;
        e = l->events[j];
        if (e->rzpEnd % len == 0)
            continue;
        if (dist < (e->rzpBegin - pos + len) % len)
            break;
        best = j;
    }
    l->cur0 = best;

    cur = l->cur1;
    best = cur;
    e = l->events[l->order[cur]];
    dist = (pos + len * 2 - (e->rzpBegin + e->rzpEnd)) % len;
    for (int32_t j = (cur + n - 1) % n; j != cur; j = (j + n - 1) % n) {
        int32_t k = l->order[j];
        if (IsActive(l, k))
            continue;
        e = l->events[k];
        if (e->rzpEnd % len == 0)
            continue;
        if ((pos + len * 2 - (e->rzpBegin + e->rzpEnd)) % len >= dist)
            break;
        best = j;
    }
    l->cur1 = best;
}

/* @from 0x0cf5e0
   The event whose beginning is the nearest ahead of a position. */
int32_t EventListFindNextStart(EventList *l, int32_t pos)
{
    int32_t len = g_courseLength;
    int32_t min = len;
    int32_t best = 0;

    for (int i = 0; i < l->n; i++) {
        int32_t d = (l->events[i]->rzpBegin + len - pos) % len;
        if (d <= min) {
            min = d;
            best = i;
        }
    }
    return best;
}

/* @from 0x0cf64c
   The place in the end order of the event whose end is the nearest behind a position. */
int32_t EventListFindLastEnd(EventList *l, int32_t pos)
{
    int32_t len = g_courseLength;
    int32_t min = len + 1;
    int32_t best = 0;

    for (int i = 0; i < l->n; i++) {
        const Event *e = l->events[l->order[i]];
        int32_t d = (pos - (e->rzpBegin + e->rzpEnd) + len * 2) % len;
        if (d < min) {
            min = d;
            best = i;
        }
    }
    return best;
}

/* @from 0x0cf6d4
   Where an event ends, wrapped into the course's length. */
uint32_t EventListEventEnd(EventList *l, const Event *e)
{
    (void)l;
    uint32_t v = (uint32_t)(e->rzpBegin + e->rzpEnd);
    uint32_t len = (uint32_t)g_courseLength;

    while (v >= len)
        v -= len;
    return v;
}

/* @from 0x0cf70c
   Loads the first block from its file. */
void EventDataMgrLoad(CEventDataMgr *m, EventFile *file, int32_t source)
{
    m->blk[1].source = source;
    m->blk[0].file = file;
    LoadEventBlock(&m->blk[0], file);
}

/* @from 0x0cf738 */
void EventDataMgrFree(CEventDataMgr *m)
{
    FreeEventBlock(&m->blk[0]);
}

/* @from 0x0cf778 */
void EventDataMgrClear(CEventDataMgr *m)
{
    for (int k = 0; k < RR_COUNT(m->blk); k++) {
        EventBlock *b = &m->blk[k];
        b->file = NULL;
        b->source = 0;
        b->count = 0;
        b->events = NULL;
        b->work = NULL;
        for (int j = 0; j < RR_COUNT(b->table); j++)
            b->table[j] = NULL;
    }
}

/* @from 0x0cf7d4 */
void EventDataMgrNothing(void)
{
}

/* @from 0x0cf7dc
   Loads the course's events and makes their work objects and the course's sound sources ready. */
void StartCourseEvents(EventFile *file, int32_t source)
{
    EventDataMgrLoad(&g_eventDataMgr, file, source);
    CreateEventWorks(&g_eventDataMgr.blk[0]);
    ResetCourseEmitters(g_courseEmitters);
}

/* @from 0x0cf828 */
void StopCourseEvents(void)
{
    EventDataMgrFree(&g_eventDataMgr);
    StopEventWorks();
    ReleaseCourseEmitters(g_courseEmitters);
}

/* @from 0x0cf85c
   Empties an event list and forgets the events. */
void ResetEventList(EventList *l)
{
    EventListInit(l);
    EventDataMgrClear(&g_eventDataMgr);
}

/* @from 0x0cf884 */
void AllocEventList(EventList *l, int32_t b)
{
    (void)b;
    EventListCreate(l, &g_eventDataMgr);
}

/* @from 0x0cf8a4 */
void FreeEventList(EventList *l)
{
    EventListFree(l);
}

/* @from 0x0cf8c0
   An event list's tick for a view. */
void StepEventList(EventList *l, int32_t a, RaceView *v, CourseAreas *areas)
{
    EventListStep(l, v, areas, a);
}

/* @from 0x0cf8e4
   The tick of the events' work objects and of the course's sound sources. */
void UpdateCourseEvents(int32_t a, RaceView *v, CourseAreas *areas)
{
    UpdateEventWorks(a, v, areas);
    StepCourseEmitters(g_courseEmitters);
}

/* @from 0x0cf90c
   Starts an event list again at a view's position. */
void RestartEventList(EventList *l, RaceView *v)
{
    EventListRestart(l, v->lapsDone, rr_f2i(v->coursePos));
}

/* @from 0x0cf934 */
void ResetCourseEventCameraCuts(void)
{
    ResetEventWorkCameraCuts();
}
