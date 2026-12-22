/* conv_course.c: the course files that hold offsets or run-on lists: the ground's polygons, the trees
   of light, shadow and wall polygons, the course map, the events and the replay's cameras. The rest
   (the road, the cross sections, the computer cars' line, animations, tables) are numbers without
   pointers and go in as they are. race/CourseFiles.h has the disc's layouts. */
#include "conv.h"
#include "race/CamTV.h"
#include "race/CourseEvents.h"
#include "race/CourseFiles.h"
#include "race/EventData.h"
#include "race/PolySetQuery.h"
#include "race/PolyTree.h"

/* A copy of n bytes of the file, NULL for none. */
static void *copy(RrConv *c, const RrcFile *in, uint64_t offset, uint64_t n)
{
    const uint8_t *p = conv_at(c, in, offset, n);
    return n ? rrc_memdup(c, p, (size_t)n, 16) : NULL;
}

/* ---- RoadPoly, RunOffPoly ---- */

/* The next list: takes its count (not negative) and steps over it. */
static int32_t list_count(RrConv *c, const RrcFile *in, uint64_t *at)
{
    int32_t n = rrc_s32(conv_at(c, in, *at, 4));
    if (n < 0)
        rrc_fail(c, "a list of %d entries", n);
    *at += 4;
    return n;
}

static void *take(RrConv *c, const RrcFile *in, uint64_t *at, int32_t n, size_t record)
{
    void *p = copy(c, in, *at, (uint64_t)n * record);
    *at += (uint64_t)n * record;
    return p;
}

static PolySetFile *poly_set(RrConv *c, const RrcFile *in)
{
    PolySetFile *f = RRC_NEW(c, PolySetFile);
    uint64_t at = 0;
    DiscPolySetBox box;

    f->nLists = list_count(c, in, &at);
    RRC_SET(c, f->listA, take(c, in, &at, f->nLists, 4));
    RRC_SET(c, f->listB, take(c, in, &at, f->nLists, 4));
    f->vertCount = list_count(c, in, &at);
    RRC_SET(c, f->verts, take(c, in, &at, f->vertCount, sizeof(Vec3)));
    f->triCount = list_count(c, in, &at);
    RRC_SET(c, f->tris, take(c, in, &at, f->triCount, sizeof(DiscPolySetTri)));
    memcpy(&box, conv_at(c, in, at, sizeof box), sizeof box);
    at += sizeof box;
    memcpy(f->lo, box.lo, sizeof f->lo);
    memcpy(f->size, box.size, sizeof f->size);
    f->blockCount = list_count(c, in, &at);
    RRC_SET(c, f->blocks, take(c, in, &at, f->blockCount, sizeof(PolySetBlock)));
    f->cellCount = list_count(c, in, &at);
    RRC_SET(c, f->cells, take(c, in, &at, f->cellCount, sizeof(DiscPolySetCell)));
    if (in->size - at >= 16)
        rrc_fail(c, "%u bytes follow the polygons", (unsigned)(in->size - at));
    return f;
}
_Static_assert(sizeof(PolySetTri) == sizeof(DiscPolySetTri) && sizeof(PolySetCell) == sizeof(DiscPolySetCell),
               "the polygon records are the disc's");

/* ---- ShadePoly, LightPoint, WallHit ---- */

static PolyTreeFile *poly_tree(RrConv *c, const RrcFile *in)
{
    DiscPolyTree h;
    PolyTreeFile *f;
    uint64_t at = sizeof h, blocks;

    if (rrc_u32(conv_at(c, in, 0, 4)) == 0)
        return NULL;            /* the course has none */
    memcpy(&h, conv_at(c, in, 0, sizeof h), sizeof h);
    if (h.magic != 512 || h.nodes < 0 || h.blocks < 0 || h.idScale <= 0)
        rrc_fail(c, "a polygon tree of kind %d", h.magic);
    f = RRC_NEW(c, PolyTreeFile);
    f->rect = (PolyTreeRect){ h.x, h.z, h.w, h.h };
    f->nodes = h.nodes;
    f->blocks = h.blocks;
    f->idScale = h.idScale;
    f->roots = h.roots;
    RRC_SET(c, f->node, copy(c, in, at, (uint64_t)h.nodes * sizeof(PolyTreeNode)));
    blocks = at + (uint64_t)h.nodes * sizeof(PolyTreeNode);
    RRC_SET(c, f->block, copy(c, in, blocks, (uint64_t)h.blocks * 32));
    at = blocks + (uint64_t)h.blocks * 32;
    f->npolys = (int32_t)((in->size - at) / (uint32_t)h.idScale);
    RRC_SET(c, f->polys, copy(c, in, at, (uint64_t)f->npolys * (uint32_t)h.idScale));
    return f;
}

/* ---- MapClip ---- */

/* A list of indices that a negative one ends. */
static int32_t *ended_list(RrConv *c, const RrcFile *in, uint32_t offset, int32_t limit)
{
    uint32_t n = 0;
    for (;; n++) {
        int32_t i = rrc_s32(conv_at(c, in, (uint64_t)offset + 4 * n, 4));
        if (i < 0)
            break;
        if (i >= limit)
            rrc_fail(c, "entry %d of a list of %d objects", i, limit);
    }
    return copy(c, in, offset, 4 * ((uint64_t)n + 1));
}

/* A list of object references, all of them inside the map. */
static CourseRef *refs(RrConv *c, const RrcFile *in, uint32_t offset, int32_t n, int32_t objects)
{
    CourseRef *r;
    if (n < 0)
        rrc_fail(c, "a list of %d objects", n);
    r = copy(c, in, offset, (uint64_t)n * sizeof(CourseRef));
    for (int32_t i = 0; i < n; i++)
        if (r[i].obj < 0 || r[i].obj >= objects)
            rrc_fail(c, "object %d of %d", r[i].obj, objects);
    return r;
}

static CourseEventsFile *course_map(RrConv *c, const RrcFile *in)
{
    DiscCourseMap h;
    CourseEventsFile *f = RRC_NEW(c, CourseEventsFile);
    CourseGroup *groups;
    uint64_t name;

    memcpy(&h, conv_at(c, in, 0, sizeof h), sizeof h);
    if (h.nObjects < 0 || h.nEntries < 0 || h.nSections < 0 || h.nGroups < 0)
        rrc_fail(c, "not a course map");
    f->nObjects = h.nObjects;
    f->nEntries = h.nEntries;
    f->nSections = h.nSections;
    f->nGroups = h.nGroups;
    f->nOrder = h.nOrder;
    f->cellW = h.cellW;
    f->cellD = h.cellD;
    f->originX = h.originX;
    f->originZ = h.originZ;

    RRC_SET(c, f->objects, RRC_ARRAY(c, CourseObject, h.nObjects));
    name = h.names;
    for (int32_t i = 0; i < h.nObjects; i++) {
        CourseObject *o = &f->objects[i];
        DiscCourseObject d;
        const char *s;
        memcpy(&d, conv_at(c, in, h.objects + (uint64_t)i * sizeof d, sizeof d), sizeof d);
        conv_at(c, in, name, 1);
        s = (const char *)in->data + name;
        if (!memchr(s, 0, in->size - (size_t)name))
            rrc_fail(c, "the objects' names do not end");
        name += strlen(s) + 1;
        RRC_SET(c, o->name, rrc_strdup(c, s));
        o->flags = d.flags;
        o->fogOff = d.fogOff;
        o->type = d.type;
        o->nBoxes = d.nBoxes;
        if (d.nBoxes < 0)
            rrc_fail(c, "object %s has %d pieces", s, d.nBoxes);
        RRC_SET(c, o->boxes, copy(c, in, d.boxes, (uint64_t)d.nBoxes * sizeof(Vec4U)));
        memcpy(o->unk_1c, d.unk_1c, sizeof o->unk_1c);
        o->dist = d.dist;
        memcpy(o->unk_30, d.unk_30, sizeof o->unk_30);
        o->loaded = d.loaded;
        o->radius = d.radius;
    }
    RRC_SET(c, f->entries, copy(c, in, h.entries, (uint64_t)h.nEntries * sizeof(CourseEntry)));
    RRC_SET(c, f->sections, copy(c, in, h.sections, (uint64_t)h.nSections * sizeof(CourseSection)));
    RRC_SET(c, f->firstRefs, refs(c, in, h.firstRefs, h.nFirstRefs, h.nObjects));
    RRC_SET(c, f->boxedRefs, refs(c, in, h.boxedRefs, h.nBoxedRefs, h.nObjects));
    RRC_SET(c, f->innerRefs, refs(c, in, h.innerRefs, h.nInnerRefs, h.nObjects));
    RRC_SET(c, f->order, refs(c, in, h.order, h.nOrder, h.nObjects));

    groups = RRC_ARRAY(c, CourseGroup, h.nGroups);
    RRC_SET(c, f->groups, groups);
    for (int32_t i = 0; i < h.nGroups; i++) {
        DiscCourseGroup d;
        const uint8_t **runs = RRC_ARRAY(c, const uint8_t *, h.nEntries);
        const uint8_t **shown = RRC_ARRAY(c, const uint8_t *, h.nOrder);
        memcpy(&d, conv_at(c, in, h.groups + (uint64_t)i * sizeof d, sizeof d), sizeof d);
        RRC_SET(c, groups[i].first, ended_list(c, in, d.first, h.nFirstRefs));
        RRC_SET(c, groups[i].inner, ended_list(c, in, d.inner, h.nInnerRefs));
        RRC_SET(c, groups[i].boxed, ended_list(c, in, d.boxed, h.nBoxedRefs));
        RRC_SET(c, groups[i].runs, runs);
        RRC_SET(c, groups[i].shown, shown);
        for (int32_t o = 0; o < h.nOrder; o++)
            RRC_SET(c, shown[o], RRC_ARRAY(c, uint8_t, f->objects[f->order[o].obj].nBoxes));
        for (int32_t k = 0; k < h.nEntries; k++) {
            uint32_t from = rrc_u32(conv_at(c, in, d.runs + (uint64_t)k * 4, 4));
            uint64_t at = from;
            /* for each object of the order: pairs of bytes, then 255 */
            for (int32_t o = 0; o < h.nOrder; o++) {
                int32_t piece = 0, pieces = f->objects[f->order[o].obj].nBoxes;
                while (*conv_at(c, in, at, 1) != 255) {
                    const uint8_t *pair = conv_at(c, in, at, 2);
                    piece += pair[0];
                    if (piece + pair[1] > pieces)
                        rrc_fail(c, "a cell shows piece %d of %d", piece + pair[1], pieces);
                    memset((uint8_t *)shown[o] + piece, 1, pair[1]);
                    piece += pair[1];
                    at += 2;
                }
                at++;
            }
            RRC_SET(c, runs[k], copy(c, in, from, at - from));
        }
    }
    return f;
}
_Static_assert(sizeof(CourseEntry) == sizeof(DiscCourseEntry) && sizeof(CourseRef) == sizeof(DiscCourseRef)
               && sizeof(CourseSection) == sizeof(DiscCourseSection), "the map's records are the disc's");

/* ---- Event ---- */

/* The parameters an event carries, as the game's table g_eventParams counts them: words per value
   and the bits of the flags that hold how many there are. */
static uint32_t event_size(uint32_t flags)
{
    static const struct { uint8_t words, shift, bits; } params[] = {
        { 3, 0, 1 }, { 3, 1, 1 }, { 1, 2, 1 }, { 1, 3, 1 }, { 1, 4, 1 }, { 1, 5, 3 }, { 1, 8, 3 },
        { 1, 11, 3 }, { 1, 14, 3 }, { 1, 17, 1 }, { 1, 18, 1 }, { 1, 19, 1 }, { 1, 20, 1 }, { 1, 21, 3 },
    };
    uint32_t words = 0;
    for (size_t i = 0; i < RR_COUNT(params); i++)
        words += params[i].words * (flags >> params[i].shift & ((1u << params[i].bits) - 1));
    return (uint32_t)sizeof(DiscEvent) + 4 * words;
}

static EventFile *events(RrConv *c, const RrcFile *in)
{
    DiscEventFile h;
    EventFile *f = RRC_NEW(c, EventFile);

    memcpy(&h, conv_at(c, in, 0, sizeof h), sizeof h);
    if (memcmp(h.magic, "EVE", 3) != 0 || h.count < 0)
        rrc_fail(c, "not an event file");
    memcpy(f->magic, h.magic, sizeof f->magic);
    f->count = h.count;
    RRC_SET(c, f->events, RRC_ARRAY(c, Event *, h.count));
    for (int32_t i = 0; i < h.count; i++) {
        uint32_t at = rrc_u32(conv_at(c, in, sizeof h + (uint64_t)i * 4, 4));
        uint32_t flags = rrc_u32(conv_at(c, in, (uint64_t)at + 4, 4));
        RRC_SET(c, f->events[i], copy(c, in, at, event_size(flags)));
    }
    return f;
}
_Static_assert(sizeof(Event) == sizeof(DiscEvent), "the events are the disc's");

/* ---- Replay ---- */

/* Where the part of the file that starts at offset ends: at the next part, or with the file. */
static uint32_t part_end(const RrcFile *in, const uint32_t *starts, int n, uint32_t offset)
{
    uint32_t end = in->size;
    for (int i = 0; i < n; i++)
        if (starts[i] > offset && starts[i] < end)
            end = starts[i];
    return end;
}

/* A list of cameras, up to and with the entry of a negative time. */
static ReplayEvent *replay_events(RrConv *c, const RrcFile *in, uint32_t offset)
{
    uint32_t n = 0;
    if (!offset)
        return NULL;
    while (rrc_f32(conv_at(c, in, offset + (uint64_t)n * sizeof(DiscReplayEvent), 4)) >= 0.0f)
        n++;
    return copy(c, in, offset, ((uint64_t)n + 1) * sizeof(DiscReplayEvent));
}

static ReplayFile *replay(RrConv *c, const RrcFile *in)
{
    enum { LAPS = 7 };
    DiscReplay h;
    ReplayFile *f = RRC_NEW(c, ReplayFile);
    uint32_t starts[4 + 2 * LAPS], first = 0, end;
    int n = 0;

    memcpy(&h, conv_at(c, in, 0, sizeof h), sizeof h);
    starts[n++] = h.opening;
    starts[n++] = h.events2;
    starts[n++] = h.spots;
    starts[n++] = h.zones;
    for (int i = 0; i < LAPS; i++) {
        starts[n++] = h.lap[i].events;
        starts[n++] = h.lap[i].track;
    }
    f->length0 = h.length0;
    f->raceEnd = h.raceEnd;
    f->length = h.length;
    RRC_SET(c, f->opening, replay_events(c, in, h.opening));
    RRC_SET(c, f->events2, replay_events(c, in, h.events2));
    if (h.spots) {
        f->nSpots = (int32_t)((part_end(in, starts, n, h.spots) - h.spots) / sizeof(BurialPoint));
        RRC_SET(c, f->spots, copy(c, in, h.spots, (uint64_t)f->nSpots * sizeof(BurialPoint)));
    }
    if (h.zones) {
        f->nZones = (int32_t)((part_end(in, starts, n, h.zones) - h.zones) / sizeof(SceneryPoint));
        RRC_SET(c, f->zones, copy(c, in, h.zones, (uint64_t)f->nZones * sizeof(SceneryPoint)));
    }

    /* the shots lie one after another; the lists of the laps say where the first one is */
    for (int i = 0; i < LAPS; i++)
        for (uint32_t at = h.lap[i].track; at; at += sizeof(DiscReplayTrackRef)) {
            DiscReplayTrackRef r;
            memcpy(&r, conv_at(c, in, at, sizeof r), sizeof r);
            if (r.time < 0.0f)
                break;
            if (!first || r.shot < first)
                first = r.shot;
        }
    if (first) {
        end = part_end(in, starts, n, first);
        f->nShots = (int32_t)((end - first) / sizeof(TVShot));
        RRC_SET(c, f->shots, copy(c, in, first, (uint64_t)f->nShots * sizeof(TVShot)));
    }
    for (int i = 0; i < LAPS; i++) {
        uint32_t count = 0;
        ReplayTrackRef *t;
        RRC_SET(c, f->lap[i].events, replay_events(c, in, h.lap[i].events));
        if (!h.lap[i].track)
            continue;
        while (rrc_f32(conv_at(c, in, h.lap[i].track + (uint64_t)count * 8, 8)) >= 0.0f)
            count++;
        t = RRC_ARRAY(c, ReplayTrackRef, count + 1);
        RRC_SET(c, f->lap[i].track, t);
        for (uint32_t k = 0; k <= count; k++) {
            DiscReplayTrackRef r;
            memcpy(&r, conv_at(c, in, h.lap[i].track + (uint64_t)k * 8, sizeof r), sizeof r);
            t[k].time = r.time;
            if (k == count)
                break;
            if ((r.shot - first) % sizeof(TVShot) || (r.shot - first) / sizeof(TVShot) >= (uint32_t)f->nShots)
                rrc_fail(c, "a shot at 0x%x, which is not one of the file's", r.shot);
            RRC_SET(c, t[k].shot, &f->shots[(r.shot - first) / sizeof(TVShot)]);
        }
    }
    return f;
}
_Static_assert(sizeof(TVShot) == DISC_TV_SHOT_SIZE && sizeof(BurialPoint) == DISC_BURIAL_POINT_SIZE
               && sizeof(SceneryPoint) == DISC_SCENERY_POINT_SIZE
               && sizeof(ReplayEvent) == sizeof(DiscReplayEvent), "the cameras' records are the disc's");

/* ---- the file ---- */

void *rrc_conv_course(RrConv *c, const RrcFile *in)
{
    if (strcmp(in->name, "RoadPoly") == 0 || strcmp(in->name, "RunOffPoly") == 0)
        return poly_set(c, in);
    if (strcmp(in->name, "ShadePoly") == 0 || strcmp(in->name, "LightPoint") == 0
        || strcmp(in->name, "WallHit") == 0)
        return poly_tree(c, in);
    if (strcmp(in->name, "MapClip") == 0)
        return course_map(c, in);
    if (strcmp(in->name, "Event") == 0)
        return events(c, in);
    if (strcmp(in->name, "Replay") == 0)
        return replay(c, in);
    return rrc_memdup(c, in->data, in->size, 64);
}
