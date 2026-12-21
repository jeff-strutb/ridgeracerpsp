/* The course event buffers (retail 0x0ce454 to 0x0cfaf4). The course event data (the global
   Map::CEventDataMgr, one block per data set) lists every event placed along the course with
   its start distance and length. The event list owned by the map manager walks that data as
   the camera moves round the course: two cursors (one ahead in start order, one behind in end
   order) find the events whose range the camera has entered, and each one taken is given a
   Map::CEventBuffer from a ring of 512. Every frame the live buffers are scored by their
   event type's handler; those that want to run are put in a band list sorted by score (a heap
   sort), which the map clipper reads. Buffers whose event has been left behind are released
   and the ring is compacted. */

struct Event {
    short type;
    short m2;
    int flags;
    int start;
    int len;
};

/* The camera: the lap at +572, its distance along the course at +704. */
struct View {
    char m0[572];
    int lap;
    char m576[128];
    float dist;
};

/* The map manager (src/race/MapManager.cpp): its random seed at +13020. */
struct MapMgr {
    char m0[13020];
    unsigned int seed;

    int Rand()
    {
        seed = seed * 0x19660d + 0x3c6ef35f;
        return (int)(seed >> 1) % 32768;
    }
};

namespace Map {

struct Band;

class CEventBuffer {
public:
    CEventBuffer() { Clear(); }
    virtual ~CEventBuffer() {}
    void Clear()
    {
        ev = 0;
        data = 0;
        index = -1;
        count = -1;
        state = 0;
        m30 = 0;
        typeState = 0;
        typeData = 0;
    }

    Event *ev;
    void *data;
    void *typeData;
    int count;
    int index;
    int typeState;      /* kept by the type's handlers (EventJob.cpp) */
    short state;
    short m30;
    Band *band;
};

/* One entry of the band list: a buffer that wants to run, and its score. */
struct Band {
    CEventBuffer *buf;
    float dist;
};

/* One set of event data. */
struct Block {
    Block() : count(0), events(0), data(0) {}
    ~Block() {}
    int count;
    Event **events;
    int *data;
    int file;           /* the event file it was loaded from, twice */
    int source;
    int m20;
    void *table[18];
};

class CEventDataMgr;
}
extern "C" void EventDataMgrClear(Map::CEventDataMgr *m);
namespace Map {

class CEventDataMgr {
public:
    CEventDataMgr() { EventDataMgrClear(this); }
    virtual ~CEventDataMgr() {}
    Block *First() { return &blk[0]; }
    Block blk[3];
};

}

using namespace Map;

/* The event list kept by the map manager. */
struct EventList {
    CEventBuffer *bufs;
    int size;
    int head;
    int tail;
    Event **events;
    int *data;
    int n;
    void **table;
    unsigned int *active;
    int cur0;
    int cur1;
    short *order;
    Band *bands;

    int Active(int i) { return active[i >> 5] & (1 << (i & 31)); }
    int Prev(int i) { return (i + size - 1) % size; }
};

typedef float (*EvalFn)(CEventBuffer *b);
typedef void (*ReleaseFn)(CEventBuffer *b);

extern "C" {
float *GetEventParam(Event *e, int flag, int arg);
int EventIsActiveOnLap(Event *e, int arg);
void LoadEventBlock(Block *b);
void FreeEventBlock(Block *b);
void CreateEventWorks(Block *b);
void StopEventWorks(void);
void UpdateEventWorks(int a, View *v, void *s);
void ResetEventWorkCameraCuts(void);
void ResetCourseEmitters(void *p);
void CourseEmittersStop(void *p);
void CourseEmittersStep(void *p);
}

extern MapMgr g_mapManager;
extern int g_courseLength;
extern char g_courseEmitters[];
extern EvalFn g_eventEvalHandlers[];
extern ReleaseFn g_eventReleaseHandlers[];

extern "C" void EventListSetData(EventList *l, CEventDataMgr *m);
extern "C" void EventListBuildEndOrder(EventList *l);
extern "C" void EventListScoreBuffers(EventList *l, View *v, void *a, int b, int pos);
extern "C" void EventListSortBands(EventList *l, int n);
extern "C" void EventListTakeBuffer(EventList *l, Event *e, int *data, int i);
extern "C" void EventListReleaseBuffer(EventList *l, int i);
extern "C" void EventListCompact(EventList *l, int len, int pos);
extern "C" int EventListFindNextStart(EventList *l, int pos);
extern "C" int EventListFindLastEnd(EventList *l, int pos);
extern "C" unsigned int EventListEventEnd(EventList *l, Event *e);
extern "C" void EventDataMgrClear(CEventDataMgr *m);

/* @implements 0x0ce454 us EventListInit
   WHAT IT DOES: Constructs an empty event list. */
extern "C" void EventListInit(EventList *l)
{
    l->bufs = 0;
    l->active = 0;
    l->order = 0;
    l->bands = 0;
    l->size = 0;
}

/* @implements 0x0ce46c us EventListCreate
   WHAT IT DOES: Allocates the ring of 512 event buffers and the band list, then sets the list
   up for the given event data. */
extern "C" void EventListCreate(EventList *l, CEventDataMgr *m)
{
    l->size = 512;
    l->bufs = new CEventBuffer[512];
    l->bands = new Band[l->size];
    l->bands[0].buf = 0;
    EventListSetData(l, m);
}

/* @implements 0x0ce520 us EventListFree
   WHAT IT DOES: Frees the buffers, the active bits, the end order and the band list. */
extern "C" void EventListFree(EventList *l)
{
    delete[] l->bufs;
    l->bufs = 0;
    if (l->active)
        delete[] l->active;
    l->active = 0;
    if (l->order)
        delete[] l->order;
    l->order = 0;
    if (l->bands)
        delete[] l->bands;
    l->bands = 0;
}

/* @implements 0x0ce5e8 us EventListTakesEvent
   WHAT IT DOES: Decides whether an event is taken on this lap: flag 4 asks the event data,
   flag 0x20000 takes it with the probability stored in the event. */
extern "C" int EventListTakesEvent(EventList *l, Event *e, int lap)
{
    if ((e->flags & 4) && !EventIsActiveOnLap(e, lap))
        return 0;
    if (e->flags & 0x20000) {
        float *p = GetEventParam(e, 0x20000, 0);
        if ((int)(*p * 32767.0f) < g_mapManager.Rand())
            return 0;
    }
    return 1;
}

/* @implements 0x0ce6c4 us EventListSetData
   WHAT IT DOES: Takes the first event data block: its events, their data and the type table;
   reallocates the active bits, clears every buffer and empties the ring, and builds the end
   order. */
extern "C" void EventListSetData(EventList *l, CEventDataMgr *m)
{
    int i, n;
    unsigned int *p;

    Block *b = m->First();

    l->n = b->count;
    l->events = b->events;
    l->table = b->table;
    l->data = b->data;
    if (l->active)
        delete[] l->active;
    l->active = 0;
    if (l->order)
        delete[] l->order;
    l->order = 0;
    n = (l->n + 31) / 32;
    if (n == 0)
        n = 1;
    p = new unsigned int[n];
    l->active = p;
    for (i = 0; i < n; i++)
        p[i] = 0;
    for (i = 0; i < l->size; i++)
        l->bufs[i].Clear();
    l->head = l->tail = 0;
    EventListBuildEndOrder(l);
}

/* @draft 0x0ce7e4 us EventListRestart
   WHAT IT DOES: Restarts the list at a position: releases every buffer, places both cursors
   and takes every event whose range holds the position.
   DIFFERS: 3 words after the second cursor call: retail stores the cursor before loading the
   event count (`sw v0,40(s2); lui; lw a1,24(s2)`), ours loads the count first.
   -da (2026-11-16): the count load is the loop's duplicated entry test (jump.c's header copy,
   insn 231). In sched1 it is ready at the same clock as the cur1 store (both after the call
   result copy) and wins on priority (it feeds the branch); the two addresses are s2+24 and
   s2+40, so no dependence holds it back. Retail needs the load not ready before the store;
   the source shape is not yet known. */
extern "C" void EventListRestart(EventList *l, int lap, int pos)
{
    int i, len, d;
    Event *e;

    i = l->head;
    while (i != l->tail) {
        i = (i + l->size - 1) % l->size;
        EventListReleaseBuffer(l, i);
    }
    l->head = l->tail = 0;
    l->cur0 = EventListFindNextStart(l, pos);
    l->cur1 = EventListFindLastEnd(l, pos);
    len = g_courseLength;
    for (i = 0; i < l->n; i++) {
        e = l->events[i];
        d = pos - e->start;
        while (d < 0)
            d += len;
        if (e->len < d)
            continue;
        if (EventListTakesEvent(l, e, lap - (pos < e->start)))
            EventListTakeBuffer(l, e, &l->data[i], i);
    }
}

/* @implements 0x0ce944 us EventListBuildEndOrder
   WHAT IT DOES: Builds the end order: the events sorted by where they end, last first. */
extern "C" void EventListBuildEndOrder(EventList *l)
{
    int n = l->n;
    int i, j, best;
    unsigned int max;
    int *used;
    unsigned int *ends;

    if (n == 0)
        return;
    l->order = new short[n];
    used = new int[n];
    ends = new unsigned int[n];
    for (i = 0; i < n; i++) {
        used[i] = 0;
        ends[i] = EventListEventEnd(l, l->events[i]);
    }
    for (i = 0; i < n; i++) {
        best = -1;
        max = 0;
        for (j = 0; j < n; j++) {
            if (used[j])
                continue;
            if (ends[j] < max)
                continue;
            max = ends[j];
            best = j;
        }
        l->order[i] = best;
        used[best] = 1;
    }
    if (used)
        delete[] used;
    if (ends)
        delete[] ends;
}

/* @implements 0x0ceaac us EventListStep
   WHAT IT DOES: The per frame step: moves both cursors over the events the camera has reached
   (ahead in start order, behind in end order), taking each one not yet active, then scores
   the live buffers. */
extern "C" void EventListStep(EventList *l, View *v, void *a, int b)
{
    int n = l->n;
    int pos, len, lap, k, first, i, d;
    int *cur;
    Event *e;

    if (n == 0)
        return;
    pos = (int)v->dist;
    len = g_courseLength;
    lap = v->lap;
    for (k = 0; k < 2; k++) {
        if (k == 0) {
            cur = &l->cur0;
            first = l->cur0;
        } else {
            cur = &l->cur1;
            first = l->cur1;
        }
        do {
            if (k == 0)
                i = *cur;
            else
                i = l->order[*cur];
            if (!l->Active(i)) {
                e = l->events[i];
                d = pos - e->start;
                while (d < 0)
                    d += len;
                if (!(d < e->len) && e->len)
                    break;
                if (EventListTakesEvent(l, e, k ? lap - (pos < e->start) : lap + (len < pos + (e->start - pos) % len)))
                    EventListTakeBuffer(l, e, &l->data[i], i);
            }
            *cur = (*cur + 1) % n;
        } while (*cur != first);
    }
    EventListScoreBuffers(l, v, a, b, pos);
}

/* Whether the position has gone past an event's range (events of length 0 never end). */
static inline int Passed(Event *e, int pos, int len)
{
    int r = e->len;
    int d;

    if (r != 0) {
        d = pos - e->start;
        while (d < 0)
            d += len;
        if (d <= r)
            r = 0;
    }
    return r;
}

/* @implements 0x0cec9c us EventListScoreBuffers
   WHAT IT DOES: Scores every live buffer with its type's handler; marks those left behind
   for release, lists those that want to run in the band list, then compacts the ring and
   sorts the bands. */
extern "C" void EventListScoreBuffers(EventList *l, View *v, void *a, int b, int pos)
{
    Band *band = l->bands;
    int i = l->tail;
    int len = g_courseLength;
    int n = 0;
    CEventBuffer *buf;
    Event *e;
    int d;

    band->buf = 0;
    while (i != l->head) {
        buf = &l->bufs[i];
        e = buf->ev;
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
                band->buf = 0;
            } else {
                buf->band = 0;
            }
        }
        i++;
        if (i == l->size)
            i = 0;
    }
    EventListCompact(l, len, pos);
    EventListSortBands(l, n);
}

/* @draft 0x0cee28 us EventListSortBands
   WHAT IT DOES: Sorts the first n bands by score (a heap sort, highest last).
   DIFFERS: registers only, 29 words: retail keeps the child offset j*8 in a0 (ours v1) in both
   loops; in the second loop the next child is in v0 (ours a0), which moves the child's address to
   a1, the hole's to t2, the element pointer to t3 and the loop's flag to t4. */
extern "C" void EventListSortBands(EventList *l, int n)
{
    Band *a = l->bands - 1;
    Band t;
    int i, j, k;

    for (k = n / 2; k > 0; k--) {
        i = k;
        t = a[i];
        for (j = k * 2; j <= n; j *= 2) {
            if (j < n && a[j].dist < a[j + 1].dist)
                j++;
            if (a[j].dist <= t.dist)
                break;
            a[i] = a[j];
            i = j;
        }
        a[i] = t;
    }
    while (n >= 2) {
        t = a[n];
        a[n] = a[1];
        n--;
        i = 1;
        for (j = 2; j <= n; ) {
            if (j < n && a[j].dist < a[j + 1].dist)
                j++;
            if (a[j].dist <= t.dist)
                break;
            a[i] = a[j];
            int next = j * 2;
            i = j;
            j = next;
        }
        a[i] = t;
    }
}

/* @implements 0x0cefe8 us EventListTakeBuffer
   WHAT IT DOES: Takes the next buffer of the ring for an event (releasing the oldest when the
   ring is full) and marks the event active. */
extern "C" void EventListTakeBuffer(EventList *l, Event *e, int *data, int i)
{
    int next = (l->head + 1) % l->size;
    CEventBuffer *b;

    if (next == l->tail) {
        EventListReleaseBuffer(l, next);
        l->tail = (l->tail + 1) % l->size;
    }
    b = &l->bufs[l->head];
    b->index = i;
    b->count = -1;
    b->typeState = 0;
    b->ev = e;
    l->active[i >> 5] |= 1 << (i & 31);
    b->typeData = l->table[e->type];
    l->head = next;
    b->state = 0;
    b->m30 = 0;
    b->data = data;
}

/* @implements 0x0cf104 us EventListReleaseBuffer
   WHAT IT DOES: Releases a buffer: lets its type's handler go, clears its event's active bit
   and marks it dead. */
extern "C" void EventListReleaseBuffer(EventList *l, int i)
{
    CEventBuffer *b;

    if (l->head == l->tail)
        return;
    b = &l->bufs[i];
    if (b->index >= 0) {
        g_eventReleaseHandlers[b->ev->type](b);
        b->ev = 0;
        l->active[b->index >> 5] &= ~(1 << (b->index & 31));
        b->index = -1;
    }
    b->state = -1;
}

/* @draft 0x0cf1c0 us EventListCompact
   WHAT IT DOES: Compacts the ring (moving live buffers over dead ones toward the head),
   advances the tail past dead buffers, then moves both cursors back over inactive events that
   are still in reach.
   HOW: each compaction loop steps its own index, i = Prev(i); the function's result and the index
   are then two registers, the first used to the loop's test, the second for the next step. The
   index of the tail's loop is the first loop's, the cursor scans have their own.
   DIFFERS: 33 words, the right size, registers only but for one copy: retail gives the position s6
   and the constant -1 s7 (ours the other way), the first scan's reach t0 and the event count t1
   (ours the other way), and sets the scan's index one block earlier. */
extern "C" void EventListCompact(EventList *l, int len, int pos)
{
    int i, j, cur, best, dist;
    Event *e;

    i = l->head;
    while (i != l->tail) {
        i = l->Prev(i);
        if (l->bufs[i].state == -1) {
            EventListReleaseBuffer(l, i);
            for (int from = i; from != l->tail; ) {
                from = l->Prev(from);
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
    }
    for (i = l->tail; i != l->head; i = (i + 1) % l->size)
        if (l->bufs[i].state == -1)
            l->tail = (i + 1) % l->size;

    cur = l->cur0;
    e = l->events[cur];
    best = cur;
    j = cur;
    dist = (e->start - pos + len) % len;
    if (dist == 0)
        dist = len;
    for (;;) {
        j = (j + l->n - 1) % l->n;
        if (j == cur)
            break;
        if (l->Active(j))
            continue;
        e = l->events[j];
        if (e->len % len == 0)
            continue;
        if (dist < (e->start - pos + len) % len)
            break;
        best = j;
    }
    l->cur0 = best;

    cur = l->cur1;
    e = l->events[l->order[cur]];
    best = cur;
    dist = (pos + len * 2 - (e->start + e->len)) % len;
    j = cur;
    for (;;) {
        j = (j + l->n - 1) % l->n;
        if (j == cur)
            break;
        int k = l->order[j];
        if (l->Active(k))
            continue;
        e = l->events[k];
        if (e->len % len == 0)
            continue;
        if (!((pos + len * 2 - (e->start + e->len)) % len < dist))
            break;
        best = j;
    }
    l->cur1 = best;
}

/* @implements 0x0cf5e0 us EventListFindNextStart
   WHAT IT DOES: Returns the event whose start is the nearest ahead of a position. */
extern "C" int EventListFindNextStart(EventList *l, int pos)
{
    int len = g_courseLength;
    int min = len;
    int best = 0;
    int i, d;

    for (i = 0; i < l->n; i++) {
        d = (l->events[i]->start + len - pos) % len;
        if (d <= min) {
            min = d;
            best = i;
        }
    }
    return best;
}

/* @implements 0x0cf64c us EventListFindLastEnd
   WHAT IT DOES: Returns the place in the end order of the event whose end is the nearest
   behind a position. */
extern "C" int EventListFindLastEnd(EventList *l, int pos)
{
    int len = g_courseLength;
    int min = len + 1;
    int best = 0;
    int i, d;
    Event *e;

    for (i = 0; i < l->n; i++) {
        e = l->events[l->order[i]];
        d = (pos - (e->start + e->len) + len * 2) % len;
        if (d < min) {
            min = d;
            best = i;
        }
    }
    return best;
}

/* @implements 0x0cf6d4 us EventListEventEnd
   WHAT IT DOES: Returns where an event ends, wrapped into the course length. */
extern "C" unsigned int EventListEventEnd(EventList *l, Event *e)
{
    unsigned int v = e->start + e->len;
    unsigned int len = g_courseLength;
    while (v >= len)
        v -= len;
    return v;
}

/* @implements 0x0cf70c us EventDataMgrLoad
   WHAT IT DOES: Sets up the event data from its two arguments and loads the first block. */
extern "C" void EventDataMgrLoad(CEventDataMgr *m, int a, int b)
{
    m->blk[1].file = b;
    m->blk[0].source = m->blk[0].file = a;
    LoadEventBlock(&m->blk[0]);
}

/* @implements 0x0cf738 us EventDataMgrFree
   WHAT IT DOES: Frees the event data (the first block, three times over). */
extern "C" void EventDataMgrFree(CEventDataMgr *m)
{
    int i;

    for (i = 0; i < 3; i++)
        FreeEventBlock(m->blk);
}

/* @implements 0x0cf778 us EventDataMgrClear
   WHAT IT DOES: Clears the three event data blocks. */
extern "C" void EventDataMgrClear(CEventDataMgr *m)
{
    int k, j;

    for (k = 0; k < 3; k++) {
        m->blk[k].file = 0;
        m->blk[k].source = 0;
        m->blk[k].count = 0;
        m->blk[k].events = 0;
        m->blk[k].data = 0;
        for (j = 0; j < 18; j++)
            m->blk[k].table[j] = 0;
    }
}

/* @implements 0x0cf7d4 us f_0cf7d4
   WHAT IT DOES: Nothing. */
void f_0cf7d4(void)
{
}

CEventDataMgr g_eventDataMgr;

/* @implements 0x0cf7dc us StartCourseEvents
   WHAT IT DOES: Loads the course event data and starts the event jobs and the course
   objects. */
extern "C" void StartCourseEvents(int a, int b)
{
    EventDataMgrLoad(&g_eventDataMgr, a, b);
    CreateEventWorks(g_eventDataMgr.blk);
    ResetCourseEmitters(g_courseEmitters);
}

/* @implements 0x0cf828 us StopCourseEvents
   WHAT IT DOES: Frees the course event data, the event jobs and the course objects. */
extern "C" void StopCourseEvents(void)
{
    EventDataMgrFree(&g_eventDataMgr);
    StopEventWorks();
    CourseEmittersStop(g_courseEmitters);
}

/* @implements 0x0cf85c us ResetEventList
   WHAT IT DOES: Empties an event list and clears the event data. */
extern "C" void ResetEventList(EventList *l)
{
    EventListInit(l);
    EventDataMgrClear(&g_eventDataMgr);
}

/* @implements 0x0cf884 us AllocEventList
   WHAT IT DOES: Allocates an event list over the course event data. */
extern "C" void AllocEventList(EventList *l, int b)
{
    EventListCreate(l, &g_eventDataMgr);
}

/* @implements 0x0cf8a4 us FreeEventList
   WHAT IT DOES: Frees an event list. */
extern "C" void FreeEventList(EventList *l)
{
    EventListFree(l);
}

/* @implements 0x0cf8c0 us StepEventList
   WHAT IT DOES: Runs an event list's per frame step for a view. */
extern "C" void StepEventList(EventList *l, int a, View *v)
{
    EventListStep(l, v, l, a);
}

/* @implements 0x0cf8e4 us UpdateCourseEvents
   WHAT IT DOES: Runs the event jobs and the course objects for a view. */
extern "C" void UpdateCourseEvents(int a, View *v, void *s)
{
    UpdateEventWorks(a, v, s);
    CourseEmittersStep(g_courseEmitters);
}

/* @implements 0x0cf90c us RestartEventList
   WHAT IT DOES: Restarts an event list at a view's position. */
extern "C" void RestartEventList(EventList *l, View *v)
{
    int lap = v->lap;
    EventListRestart(l, lap, (int)v->dist);
}

/* @implements 0x0cf934 us ResetCourseEventCameraCuts
   WHAT IT DOES: Resets the camera cut counters of the event jobs (the callee, ResetEventWorkCameraCuts). */
extern "C" void ResetCourseEventCameraCuts(void)
{
    ResetEventWorkCameraCuts();
}

/* @implements 0x0cf950 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs and destroys the course event data. */
/* @implements 0x0cfa10 us _GLOBAL__I_
   WHAT IT DOES: Static construction entry. */
/* @implements 0x0cfa30 us _GLOBAL__D_
   WHAT IT DOES: Static destruction entry. */
/* @implements 0x0cfa50 us _ZN3Map12CEventBufferD1Ev
   WHAT IT DOES: Destroys an event buffer. */
/* @implements 0x0cfa60 us _ZN3Map12CEventBufferD0Ev
   WHAT IT DOES: Destroys and frees an event buffer. */
/* @implements 0x0cfa88 us _ZN3Map13CEventDataMgrD1Ev
   WHAT IT DOES: Destroys the event data. */
/* @implements 0x0cfab4 us _ZN3Map13CEventDataMgrD0Ev
   WHAT IT DOES: Destroys and frees the event data. */
