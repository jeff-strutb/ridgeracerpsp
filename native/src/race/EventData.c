/* The course's events: the list loaded from a course's event file, the table of the parameters an event
 * may have (each present as many times as a bit field of the event's flags says, stored one after another
 * behind the fixed header), the lookups, copies and prints built on it, and the reading of animation
 * records. */
#include "race/EventData.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "race/MapManager.h"

/* The table's last entry, the one with a negative key. */
const EventParam *g_eventParamsEnd = &g_eventParams[RR_COUNT(g_eventParams) - 1];

/* How many values of a parameter the event has. */
static inline int32_t ParamCount(const Event *e, const EventParam *t)
{
    return (int32_t)((e->flags & t->mask) >> t->shift);
}

/* @from 0x0da414
   No time shift for the packed events. */
int32_t GetPackTimeShift(void)
{
    return 0;
}

/* @from 0x0da41c
   Takes an event file: marks events whose scene bits are clear but for bit 3 with scene bit 0, and
   allocates a place for a work object per event. Without a file the list is empty. */
void LoadEventBlock(EventBlock *l, EventFile *f)
{
    if (!f) {
        l->count = 0;
        l->events = NULL;
        l->work = NULL;
        return;
    }
    l->events = f->events;
    l->count = f->count;
    l->work = calloc(f->count ? (size_t)f->count : 1, sizeof *l->work);
    for (int i = 0; i < l->count; i++) {
        Event *e = l->events[i];
        if ((e->scene & ~8) == 0)
            e->scene |= 1;
    }
}

/* @from 0x0da4c0
   Frees the work places and empties the list. */
int32_t FreeEventBlock(EventBlock *l)
{
    free(l->work);
    l->count = 0;
    l->events = NULL;
    l->work = NULL;
    return 0;
}

/* Whether an event belongs to a group: group 0 holds those without a group parameter. */
static int InGroup(const Event *e, int32_t group)
{
    if (!(e->flags & EVENT_PROG))
        return group == 0;
    return group == *GetEventParam(e, EVENT_PROG, 0);
}

/* @from 0x0da50c
   Packs the events of a file that belong to a group into one new block, laid out as an event file: the
   header, the list of events, the events. */
EventFile *PackEventGroup(EventBlock *l, const EventFile *f, int32_t group)
{
    (void)l;
    if (!f)
        return NULL;
    int32_t shift = GetPackTimeShift();
    int32_t wrap = g_courseLength;
    int32_t count = 0;
    size_t size = 0;
    for (int i = 0; i < f->count; i++) {
        if (InGroup(f->events[i], group)) {
            size += (size_t)GetEventSize(f->events[i]);
            count++;
        }
    }
    EventFile *out = malloc(sizeof *out + (size_t)count * sizeof *out->events + size);
    out->count = count;
    memcpy(out->magic, "EVE", 4);
    out->events = (Event **)(out + 1);
    uint8_t *at = (uint8_t *)(out->events + count);
    Event **o = out->events;
    for (int i = 0; i < f->count; i++) {
        const Event *e = f->events[i];
        if (!InGroup(e, group))
            continue;
        Event *d = (Event *)at;
        memcpy(d, e, (size_t)GetEventSize(e));
        *o++ = d;
        if (shift && d->rzpBegin && d->rzpEnd) {
            d->rzpBegin -= 200;
            if (d->rzpBegin < 0)
                d->rzpBegin += wrap;
            d->rzpEnd += 400;
        }
        at += GetEventSize(e);
    }
    return out;
}

/* @from 0x0da780
   Unpacks an event: copies the header (and what follows it, as far as the event goes), then puts the last
   value of each parameter at that parameter's fixed place. */
void UnpackEvent(EventFull *out, const Event *e)
{
    size_t size = (size_t)GetEventSize(e);

    memset(out, 0, sizeof *out);
    memcpy(out, e, size < sizeof *out ? size : sizeof *out);
    const uint8_t *p = (const uint8_t *)e->params;
    for (const EventParam *t = g_eventParams; t != g_eventParamsEnd; t++) {
        for (int32_t k = ParamCount(e, t); k > 0; k--) {
            memcpy((uint8_t *)out + t->offset, p, t->type == EVENT_PARAM_VEC3 ? sizeof(Vec3) : sizeof(int32_t));
            p += t->size * 4;
        }
    }
}

/* @from 0x0da8a0
   Packs an unpacked event: the header, then every parameter present by the flags, from its fixed place. */
void PackEvent(Event *out, const EventFull *in)
{
    out->type = in->type;
    out->scene = in->scene;
    out->flags = in->flags;
    out->rzpBegin = in->rzpBegin;
    out->rzpEnd = in->rzpEnd;
    out->pos = in->pos;
    out->obj = in->obj;
    uint8_t *p = (uint8_t *)out->params;
    for (const EventParam *t = g_eventParams; t != g_eventParamsEnd; t++) {
        size_t each = t->type == EVENT_PARAM_VEC3 ? sizeof(Vec3) : sizeof(int32_t);
        int32_t n = ParamCount(out, t);
        for (int32_t k = 0; k < n; k++) {
            memcpy(p, (const uint8_t *)in + t->offset + (size_t)k * each, each);
            p += each;
        }
    }
}

/* @from 0x0da9e4
   Prints every event of the list. */
void PrintEvents(const EventBlock *l)
{
    puts("==================================================");
    puts("イベントデータ");
    puts("==================================================");
    for (int i = 0; i < l->count; i++) {
        printf("%d--------------------------------------------------\n", i);
        PrintEvent(l, l->events[i]);
    }
}

/* @from 0x0daa80
   Prints one event: its header, then every parameter it has. */
void PrintEvent(const EventBlock *l, const Event *e)
{
    (void)l;
    printf("    Type:%d\n", e->type);
    printf("   Model:%d\n", e->obj);
    printf("   Scene:0x%x\n", e->scene);
    printf("RzpBegin:%d\n", e->rzpBegin);
    printf("  RzpEnd:%d\n", e->rzpEnd);
    printf("   Trans:%f %f %f\n", e->pos.x, e->pos.y, e->pos.z);
    int32_t at = 0;
    for (const EventParam *t = g_eventParams; t != g_eventParamsEnd; t++) {
        for (int32_t k = ParamCount(e, t); k > 0; k--) {
            switch (t->type) {
            case EVENT_PARAM_VEC3:
                printf("%8s:%f %f %f\n", t->name[0], e->params[at].f, e->params[at + 1].f, e->params[at + 2].f);
                break;
            case EVENT_PARAM_FLOAT:
                printf("%8s:%f\n", t->name[0], e->params[at].f);
                break;
            case EVENT_PARAM_MOTION:
                printf("%8s:0x%x\n", t->name[0], (unsigned)e->params[at].i);
                break;
            case EVENT_PARAM_INT:
            case EVENT_PARAM_INT4:
                printf("%8s:%d\n", t->name[0], e->params[at].i);
                break;
            }
            at += t->size;
        }
    }
}

/* @from 0x0dacb4
   The event's position. */
Vec3 *GetEventPosition(Vec3 *out, const Event *e)
{
    *out = e->pos;
    return out;
}

/* @from 0x0dacd4
   The event's rotation. */
Vec3 *GetEventRotation(Vec3 *out, const Event *e)
{
    if (e->flags & EVENT_ROTATION) {
        out->x = e->params[0].f;
        out->y = e->params[1].f;
        out->z = e->params[2].f;
    } else {
        out->x = out->y = out->z = 0.0f;
    }
    return out;
}

/* @from 0x0dad14
   The event's scale, which lies behind the rotation when there is one. */
Vec3 *GetEventScale(Vec3 *out, const Event *e)
{
    if (e->flags & EVENT_SCALE) {
        int at = e->flags & EVENT_ROTATION ? 3 : 0;
        out->x = e->params[at].f;
        out->y = e->params[at + 1].f;
        out->z = e->params[at + 2].f;
    } else {
        out->x = out->y = out->z = 1.0f;
    }
    return out;
}

/* @from 0x0dad68 */
const int32_t *GetEventParam(const Event *e, int32_t key, int32_t i)
{
    int32_t at = 0;

    for (const EventParam *t = g_eventParams; t != g_eventParamsEnd; t++) {
        int32_t n = ParamCount(e, t);
        if ((uint32_t)key & t->mask)
            return i < n ? &e->params[at + i * t->size].i : NULL;
        at += n * t->size;
    }
    return NULL;
}

/* @from 0x0dadf0
   The event's size in bytes, its parameters included. */
int32_t GetEventSize(const Event *e)
{
    int32_t size = (int32_t)sizeof(Event);

    for (const EventParam *t = g_eventParams; t != g_eventParamsEnd; t++)
        size += ParamCount(e, t) * t->size * 4;
    return size;
}

/* @from 0x0dae44
   Whether the event is there on a lap, by its lap parameter: 100 even laps, 0 odd laps, -1000 from lap 0
   on, 1000 before it, a negative n every lap but -n-1, otherwise lap n-1 only. */
int32_t EventIsActiveOnLap(const Event *e, int32_t lap)
{
    int32_t v = *GetEventParam(e, EVENT_LAP, 0);
    int32_t odd = lap & 1;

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

/* @from 0x0daf30
   Points an animation at its data. */
void SetupParamBlock(AnimData *pb, const void *d)
{
    uint8_t *base = (uint8_t *)d;
    AnimHead *h = (AnimHead *)(base + 32);

    pb->hdr = (AnimHdr *)base;
    pb->head = h;
    pb->recs = (AnimRec *)(base + h->recs);
    pb->nodes = base + h->nodes;
    pb->tab = (AnimTab *)(base + h->data);
}

/* The data of a step of the frame table: the entry's own offset, moved on by whole frames of the record's
   kind when the entry covers a run of frames. */
static const uint8_t *StepData(const AnimData *pb, uint32_t frame, int32_t idx)
{
    const AnimTab *t = pb->tab;
    uint32_t e = t->w[frame / t->n + (uint32_t)(idx * t->stride)];
    uint32_t w = e & 0xffffff;

    if (e & 0xff000000)
        w += (uint32_t)g_recordKindFrameSize[pb->recs[idx].kind] * (frame % t->n);
    return (const uint8_t *)t + w;
}

/* @from 0x0daf64
   A record's data at a frame: through the frame table; or for a keyed animation the block of that frame
   (frame 0 is a still one, and so is every frame of a still record); or the still frames one after
   another. */
const uint8_t *GetRecordData(const AnimData *pb, uint32_t frame, int32_t idx)
{
    const AnimRec *rec = &pb->recs[idx];
    const uint8_t *base = (const uint8_t *)pb->tab;

    if ((pb->hdr->flags & ANIM_SWITCHED) && (rec->flags & ANIM_REC_OFF))
        return NULL;
    if (pb->hdr->flags & ANIM_TABLE)
        return StepData(pb, frame, idx);
    if ((pb->hdr->flags & ANIM_KEYED) && frame) {
        if (!(rec->flags & ANIM_REC_STILL))
            return base + (pb->head->stillSize + (int32_t)(frame - 1) * pb->hdr->frameSize + rec->start);
        frame = 0;
    }
    return base + ((int32_t)frame * pb->head->stillSize + rec->still);
}

/* @from 0x0db0d0
   The same with the frame first divided by how many frames share a block of data. */
const uint8_t *GetRecordDataDivided(const AnimData *pb, int32_t frame, int32_t idx)
{
    const AnimRec *rec = &pb->recs[idx];
    const uint8_t *base = (const uint8_t *)pb->tab;
    int32_t divider = (int32_t)(pb->hdr->mode >> 28);

    if ((pb->hdr->flags & ANIM_SWITCHED) && (rec->flags & ANIM_REC_OFF))
        return NULL;
    if (pb->hdr->flags & ANIM_TABLE) {
        if (divider >= 2)
            frame /= divider;
        return StepData(pb, (uint32_t)frame, idx);
    }
    if ((pb->hdr->flags & ANIM_KEYED) && frame) {
        if (!(rec->flags & ANIM_REC_STILL)) {
            if (divider >= 2)
                frame /= divider;
            return base + (pb->head->stillSize + (frame - 1) * pb->hdr->frameSize + rec->start);
        }
        frame = 0;
    }
    if (divider >= 2)
        frame /= divider;
    return base + (frame * pb->head->stillSize + rec->still);
}
