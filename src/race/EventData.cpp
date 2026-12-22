/* The course event data (retail 0x0da414 to 0x0db2c4): the event list loaded from a course's
   event file, the table of optional event parameters (each present a number of times given by
   a bit field of the event's flags, stored one after another behind the fixed header), the
   lookups, copies and dumps built on it, and the event packer used by replays. */

extern "C" {
int iprintf(const char *fmt, ...);
int puts(const char *s, ...);
void *memcpy(void *d, const void *s, unsigned int n);
}

struct Vec3 {
    float x, y, z;
};

/* A course event: a fixed header, then its parameters. */
struct Event {
    short type;
    unsigned short scene;
    unsigned int flags;
    int rzpBegin;       /* the course distances it lasts between */
    int rzpEnd;
    Vec3 pos;
    int obj;
    int params[1];
};

/* One kind of optional parameter. */
struct EventParam {
    int key;            /* negative ends the table */
    const char *name;
    int m8[7];
    int type;           /* 0: vector, 1: float, 2 to 4: integers */
    int size;           /* in words */
    unsigned int shift;
    unsigned int mask;  /* the count's bit field in the event flags */
    int m52;
    int offset;         /* where the unpacked event keeps it */
};

extern EventParam g_eventParams[];

/* The event list: the events of a loaded event file. */
struct EventList {
    int count;
    Event **events;
    int *work;
};

/* The event file: a count and the offsets of its events, from +16. */
struct EventFile {
    int magic;
    int count;
    int m8[2];
    int offs[1];
};

/* An event unpacked: the header and every parameter at a fixed place (the last of each
   kind). */
struct EventFull {
    int w[61];
};

extern int g_courseLength;   /* the lap time wrap */
extern EventParam *g_eventParamsEnd;

extern "C" {

int GetEventSize(Event *e);
int *GetEventParam(Event *e, int key, int i);
void PrintEvent(EventList *l, Event *e);

/* @implements 0x0da414 us GetPackTimeShift
   WHAT IT DOES: Returns 0 (no time shift for the packed events). */
int GetPackTimeShift()
{
    return 0;
}

/* @implements 0x0da41c us LoadEventBlock
   WHAT IT DOES: Takes an event file: turns its event offsets into pointers in place, marks
   events whose scene bits are clear but for bit 3 with scene bit 0, and allocates a work
   word per event. With no file the list is empty. */
void LoadEventBlock(EventList *l, EventFile *f)
{
    if (f == 0) {
        l->count = 0;
        l->events = 0;
        l->work = 0;
        return;
    }
    int n = f->count;
    l->events = (Event **)f->offs;
    l->count = n;
    l->work = new int[n];
    for (int i = 0; i < l->count; i++) {
        Event *e = (Event *)((int)l->events[i] + (int)f);
        l->events[i] = e;
        if ((e->scene & ~8) == 0)
            e->scene |= 1;
    }
}

/* @implements 0x0da4c0 us FreeEventBlock
   WHAT IT DOES: Frees the work words and empties the list. */
int FreeEventBlock(EventList *l)
{
    if (l->work)
        delete[] l->work;
    l->count = 0;
    l->events = 0;
    l->work = 0;
    return 0;
}

/* Whether an event belongs to a group: group 0 holds those without a group parameter. */
#define IN_GROUP(e, group)                                                  \
    (((group == 0) & (((e->flags >> 19) ^ 1) & 1)) ||                       \
     ((e->flags & 0x80000) && group == *GetEventParam(e, 0x80000, 0)))

/* @implements 0x0da50c us PackEventGroup
   WHAT IT DOES: Packs the events of a file that belong to a group (group 0: those without
   a group parameter) into one new block: "EVE", the count, the offsets, then the events.
   HOW: the group test is written in the condition itself (a macro): the event count is then
   reloaded only after the calls. As an inline function its two outcomes meet before the test
   and the count is read again on every pass. The new block is an event file like the one read:
   its magic word and the read file's count are then different fields, so the count is loaded
   ahead of the magic's store. The offset table's size is a variable of its own, apart from the
   running offset.
   WAITS: no
   entry: the list (not used), the event file, the group; exit: the new block, 0 without a file */
int *PackEventGroup(EventList *l, EventFile *f, int group)
{
    int shift;
    int *offs;
    int wrap, i, count, table, off;
    unsigned int size;
    EventFile *out;
    int *o;
    Event *e;

    if (f == 0)
        return 0;
    size = 16;
    shift = GetPackTimeShift();
    wrap = g_courseLength;
    count = 0;
    offs = f->offs;
    for (i = 0; i < f->count; i++) {
        e = (Event *)(offs[i] + (int)f);
        if (IN_GROUP(e, group)) {
            size += GetEventSize(e);
            count++;
        }
    }
    table = (count + 3) / 4 * 16;
    size += table;
    size += (size + 15) & ~15;
    out = (EventFile *)new int[size / 4];
    out->count = count;
    out->magic = 0x455645;
    off = table + 16;
    o = out->offs;
    for (i = 0; i < f->count; i++) {
        e = (Event *)(offs[i] + (int)f);
        if (IN_GROUP(e, group)) {
            *o = off;
            Event *d = (Event *)((char *)out + off);
            memcpy(d, e, GetEventSize(e));
            o++;
            if (shift && d->rzpBegin && d->rzpEnd) {
                d->rzpBegin -= 200;
                if (d->rzpBegin < 0)
                    d->rzpBegin += wrap;
                d->rzpEnd += 400;
            }
            off += GetEventSize(e);
        }
    }
    return (int *)out;
}

/* @implements 0x0da780 us UnpackEvent
   WHAT IT DOES: Unpacks an event: copies its first 244 bytes, then puts the last of each
   parameter kind at that kind's fixed place.
   HOW: one case per parameter kind (2, 3 and 4 spelled separately) keeps the jump table; a
   vector is copied as three float stores through float pointers, which stops the stores moving
   (as in the packer PackEvent).
   WAITS: no
   entry: out (the unpacked event), e (the packed one); globals: the parameter table g_eventParams up
   to g_eventParamsEnd; exit: nothing. */
void UnpackEvent(EventFull *out, Event *e)
{
    *out = *(EventFull *)e;
    int *p = e->params;
    for (EventParam *t = g_eventParams; t != g_eventParamsEnd; t++) {
        for (int k = ((e->flags & t->mask) >> t->shift) - 1; k >= 0; k--) {
            switch (t->type) {
            case 0:
                ((float *)((char *)out + t->offset))[0] = ((float *)p)[0];
                ((float *)((char *)out + t->offset))[1] = ((float *)p)[1];
                ((float *)((char *)out + t->offset))[2] = ((float *)p)[2];
                break;
            case 1:
                *(float *)((char *)out + t->offset) = *(float *)p;
                break;
            case 2:
                *(int *)((char *)out + t->offset) = *p;
                break;
            case 3:
                *(int *)((char *)out + t->offset) = *p;
                break;
            case 4:
                *(int *)((char *)out + t->offset) = *p;
                break;
            }
            p += t->size;
        }
    }
}

/* @implements 0x0da8a0 us PackEvent
   WHAT IT DOES: Packs an unpacked event (the inverse of UnpackEvent): the header field by field,
   then every parameter present by the flags, from its fixed place in the unpacked form.
   HOW: the header is read through the unpacked form's word array and cast pointers, so no loads
   move above the stores to the packed header (retail keeps each load behind the previous store
   of its type); a vector is three separate float copies through float pointers, for the same
   reason. The switch has a case per kind (2, 3 and 4 spelled separately) so it keeps its
   five-entry jump table.
   WAITS: no
   entry: out (the packed event), in (the unpacked one); globals: the parameter table g_eventParams up
   to g_eventParamsEnd; exit: nothing. */
void PackEvent(Event *out, EventFull *in)
{
    Event *h = (Event *)in;
    out->flags = in->w[1];
    out->pos.x = *(float *)&in->w[4];
    out->rzpBegin = in->w[2];
    out->type = *(unsigned short *)&in->w[0];
    out->rzpEnd = in->w[3];
    out->pos.y = *(float *)&in->w[5];
    out->scene = *((unsigned short *)&in->w[0] + 1);
    out->pos.z = *(float *)&in->w[6];
    out->obj = in->w[7];
    int *p = out->params;
    for (EventParam *t = g_eventParams; t != g_eventParamsEnd; t++) {
        int n = (h->flags & t->mask) >> t->shift;
        for (int k = 0; k < n; k++) {
            switch (t->type) {
            case 0:
                {
                    ((float *)p)[0] = ((float *)&((Vec3 *)((char *)in + t->offset))[k])[0];
                    ((float *)p)[1] = ((float *)&((Vec3 *)((char *)in + t->offset))[k])[1];
                    ((float *)p)[2] = ((float *)&((Vec3 *)((char *)in + t->offset))[k])[2];
                }
                p += 3;
                break;
            case 1:
                *(float *)p = ((float *)((char *)in + t->offset))[k];
                p++;
                break;
            case 2:
                *p = ((int *)((char *)in + t->offset))[k];
                p++;
                break;
            case 3:
                *p = ((int *)((char *)in + t->offset))[k];
                p++;
                break;
            case 4:
                *p = ((int *)((char *)in + t->offset))[k];
                p++;
                break;
            }
        }
    }
}

/* @implements 0x0da9e4 us PrintEvents
   WHAT IT DOES: Prints every event of the list. */
void PrintEvents(EventList *l)
{
    puts("==================================================");
    puts("\xa5\xa4\xa5\xd9\xa5\xf3\xa5\xc8\xa5\xc7\xa1\xbc\xa5\xbf");
    puts("==================================================");
    for (int i = 0; i < l->count; i++) {
        iprintf("%d--------------------------------------------------\n", i);
        PrintEvent(l, l->events[i]);
    }
}

/* @implements 0x0daa80 us PrintEvent
   WHAT IT DOES: Prints one event: its header, then every parameter present. */
void PrintEvent(EventList *l, Event *e)
{
    iprintf("    Type:%d\n", e->type);
    iprintf("   Model:%d\n", e->obj);
    iprintf("   Scene:0x%x\n", e->scene);
    iprintf("RzpBegin:%d\n", e->rzpBegin);
    iprintf("  RzpEnd:%d\n", e->rzpEnd);
    iprintf("   Trans:%f %f %f\n", e->pos.x, e->pos.y, e->pos.z);
    int *p = e->params;
    for (EventParam *t = g_eventParams; t != g_eventParamsEnd; t++) {
        for (int k = ((e->flags & t->mask) >> t->shift) - 1; k >= 0; k--) {
            switch (t->type) {
            case 0:
                iprintf("%8s:%f %f %f\n", t->name, ((float *)p)[0], ((float *)p)[1], ((float *)p)[2]);
                break;
            case 1:
                iprintf("%8s:%f\n", t->name, *(float *)p);
                break;
            case 3:
                iprintf("%8s:0x%x\n", t->name, *p);
                break;
            case 2:
            case 4:
                iprintf("%8s:%d\n", t->name, *p);
                break;
            }
            p += t->size;
        }
    }
}

/* @implements 0x0dacb4 us GetEventPosition
   WHAT IT DOES: The event's position (as three floats written to out, which is returned). */
float *GetEventPosition(float *out, Event *e)
{
    out[0] = e->pos.x;
    out[1] = e->pos.y;
    out[2] = e->pos.z;
    return out;
}

/* @implements 0x0dacd4 us GetEventRotation
   WHAT IT DOES: The event's rotation (zero without flag 1). */
float *GetEventRotation(float *out, Event *e)
{
    if (e->flags & 1) {
        Vec3 *p = (Vec3 *)e->params;
        out[0] = p->x;
        out[1] = p->y;
        out[2] = p->z;
    } else {
        out[2] = 0;
        out[1] = 0;
        out[0] = 0;
    }
    return out;
}

/* @implements 0x0dad14 us GetEventScale
   WHAT IT DOES: The event's scale (after the rotation when there is one; one without
   flag 2). */
float *GetEventScale(float *out, Event *e)
{
    if (e->flags & 2) {
        Vec3 *p = (Vec3 *)e->params;
        if (e->flags & 1)
            p = (Vec3 *)&e->params[3];
        out[0] = p->x;
        out[1] = p->y;
        out[2] = p->z;
    } else {
        out[0] = out[1] = out[2] = 1.0f;
    }
    return out;
}

/* @implements 0x0dad68 us GetEventParam
   WHAT IT DOES: The i-th value of the event's parameter of the given key, or 0 when it has
   fewer. */
int *GetEventParam(Event *e, int key, int i)
{
    int *p = e->params;
    for (EventParam *t = g_eventParams; t != g_eventParamsEnd; t++) {
        int n = (e->flags & t->mask) >> t->shift;
        if (key & t->mask) {
            if (i < n)
                return p + i * t->size;
            return 0;
        }
        p += n * t->size;
    }
    return 0;
}

/* @implements 0x0dadf0 us GetEventSize
   WHAT IT DOES: The event's size in bytes. */
int GetEventSize(Event *e)
{
    int size = 32;
    for (EventParam *t = g_eventParams; t != g_eventParamsEnd; t++)
        size += ((e->flags & t->mask) >> t->shift) * t->size * 4;
    return size;
}

/* @implements 0x0dae44 us EventIsActiveOnLap
   WHAT IT DOES: Whether the event is active on a lap, by its lap parameter: 100 even laps,
   0 odd laps, -1000 from lap 0 on, 1000 before it, a negative n every lap but -n-1,
   otherwise lap n-1 only. */
int EventIsActiveOnLap(Event *e, int lap)
{
    int v = *GetEventParam(e, 4, 0);
    int odd = lap & 1;
    if (v == 100)
        return odd == 0;
    if (v == 0)
        return odd;
    if (v == -1000)
        return lap >= 0;
    if (v == 1000)
        return lap < 0;
    if (v < 0)
        return lap != ~v;
    return lap == v - 1;
}

}

/* Animation data: a header, its first frame table and the frame and key tables, given as
   offsets from the base. */
struct AnimHdr {
    unsigned short flags;   /* 2: per record off switch, 4: keyed by frame, 8: by table */
    char pad2[4];
    unsigned short frameSize;
    char pad8[4];
    unsigned int mode;      /* top 4 bits: frame divider */
};

struct AnimRec {
    char pad0[4];
    unsigned char kind;
    char pad5[2];
    unsigned char flags;    /* 2: off, 4: still */
    int start;
    int still;
};

struct AnimTab {
    char pad0[12];
    int stride;
    unsigned int n;
    char pad20[44];
    unsigned int w[1];
};

struct AnimData {
    AnimHdr *hdr;
    int *head;
    AnimRec *recs;
    char *b;
    AnimTab *tab;
};

extern int g_recordKindFrameSize[];  /* the frame size of each record kind */

extern "C" {

/* @implements 0x0daf30 us SetupParamBlock
   WHAT IT DOES: Sets a parameter block up from its data. */
void SetupParamBlock(AnimData *pb, char *d)
{
    int *h = (int *)(d + 32);
    pb->recs = (AnimRec *)(d + h[0]);
    pb->b = d + h[1];
    pb->hdr = (AnimHdr *)d;
    pb->head = h;
    pb->tab = (AnimTab *)(d + h[2]);
}

/* The data of a frame table step: the entry's own offset, moved on by whole frames of the
   record's kind when the entry covers a continuous run. The entry's word becomes the offset in
   place, which keeps the masking inside each arm. */
static inline char *StepData(AnimData *pb, unsigned int frame, int idx)
{
    AnimTab *t = pb->tab;
    unsigned int *e = &t->w[frame / t->n + idx * t->stride];
    unsigned int w = *e;

    if ((w & 0xff000000) == 0)
        w &= 0xffffff;
    else {
        w &= 0xffffff;
        w += g_recordKindFrameSize[pb->recs[idx].kind] * (frame % t->n);
    }
    return (char *)t + w;
}

/* @implements 0x0daf64 us GetRecordData
   WHAT IT DOES: The data of record idx at a frame: none when the record is switched off;
   from the frame table (a word per step: offset, and a top byte saying the step is
   continuous); else the still frame or the record's frames laid out by frame size.
   HOW: the header is reached through the block at every use, so its flags are read again after
   the switch-off test; the frame table step is StepData, whose remainder is taken only in the
   continuous arm. The keyed test and the frame's are nested, one branch each, and the still
   record's arm comes first. The table's address is one variable, set in the keyed and in the
   still arm.
   WAITS: no
   entry: the block, the frame, the record; exit: the data or 0 */
char *GetRecordData(AnimData *pb, unsigned int frame, int idx)
{
    char *base;

    if ((pb->hdr->flags & 2) && (pb->recs[idx].flags & 2))
        return 0;
    if (pb->hdr->flags & 8)
        return StepData(pb, frame, idx);
    if (pb->hdr->flags & 4) {
        if (frame) {
            if (pb->recs[idx].flags & 4)
                frame = 0;
            else {
                base = (char *)pb->tab;
                return base + (pb->head[3] + (frame - 1) * pb->hdr->frameSize + pb->recs[idx].start);
            }
        }
    }
    base = (char *)pb->tab;
    return base + (frame * pb->head[3] + pb->recs[idx].still);
}

/* The offset of a record's still data at a frame, the frame scaled by the divider k. */
static inline int StillOffset(AnimData *pb, int frame, int idx, unsigned int k)
{
    if (k < 2)
        return frame * pb->head[3] + pb->recs[idx].still;
    return frame / (int)k * pb->head[3] + pb->recs[idx].still;
}

/* @implements 0x0db0d0 us GetRecordDataDivided
   WHAT IT DOES: The same with the frame first divided by the header's divider.
   HOW: the header is reached through the block at every use. The frame itself is divided, in
   place, before the frame table and the keyed frames; the still frame's offset is an inline
   function with a return for the plain and one for the divided frame. The divider and the
   table's address are one variable each for all arms. The nesting is GetRecordData's.
   WAITS: no
   entry: the block, the frame, the record; exit: the data or 0 */
char *GetRecordDataDivided(AnimData *pb, int frame, int idx)
{
    unsigned int divider;
    char *base;

    if ((pb->hdr->flags & 2) && (pb->recs[idx].flags & 2))
        return 0;
    if (pb->hdr->flags & 8) {
        divider = pb->hdr->mode >> 28;
        if (divider >= 2)
            frame /= (int)divider;
        return StepData(pb, frame, idx);
    }
    if (pb->hdr->flags & 4) {
        if (frame) {
            if (pb->recs[idx].flags & 4)
                frame = 0;
            else {
                divider = pb->hdr->mode >> 28;
                if (divider >= 2)
                    frame /= (int)divider;
                base = (char *)pb->tab;
                return base + (pb->head[3] + (frame - 1) * pb->hdr->frameSize + pb->recs[idx].start);
            }
        }
    }
    divider = pb->hdr->mode >> 28;
    base = (char *)pb->tab;
    return base + StillOffset(pb, frame, idx, divider);
}

}

/* @implements 0x0daec8 us __static_initialization_and_destruction_0
   WHAT IT DOES: Finds the end of the parameter table at start up. */
/* @implements 0x0daf10 us _GLOBAL__I_
   WHAT IT DOES: Static initialisation of this object file. */

/* The end of the parameter table, found at start up. */
static inline EventParam *ParamEnd()
{
    EventParam *p = g_eventParams;
    while (p->key >= 0)
        p++;
    return p;
}

EventParam *g_eventParamsEnd = ParamEnd();
