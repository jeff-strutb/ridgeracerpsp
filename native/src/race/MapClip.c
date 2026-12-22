/* What of the course is drawn for one camera: every tick it finds the section and the cell the camera is in
 * and lists the objects, pieces and events that can be seen from there. */
#include <stdlib.h>
#include <string.h>

#include "race/MapClip.h"
#include "race/MapManager.h"
#include "race/RenderInit.h"
#include "rr/rr_os.h"
#include "sequence/RaceView.h"

int8_t g_clipFlag254370;
int8_t g_clipFrozen;

/* @from 0x0d54c8 0x0d54d0 */
void CMapClip_Ctor(CMapClip *self)
{
    memset(self, 0, sizeof *self);
    self->mark = -1;
}

/* @from 0x0d54d8 0x0d54e0 */
void CMapClip_Fini(CMapClip *self)
{
    free(self->list);
    self->list = NULL;
    self->count = self->cap = 0;
    self->mark = -1;
}

/* The list keeps its room from one tick to the next. */
void CMapClip_Put(CMapClip *self, int32_t word)
{
    if (self->count == self->cap) {
        int32_t cap = self->cap ? self->cap * 2 : 2048;
        int16_t *p = realloc(self->list, (size_t)cap * sizeof *p);

        if (!p)
            abort();
        self->list = p;
        self->cap = cap;
    }
    self->list[self->count++] = (int16_t)word;
}

/* @from 0x0d54e8
   Starts at the first section and cell, with the events to draw or none. */
void CMapClip_Init(CMapClip *self, EventList *shade)
{
    self->shade = shade;
    self->cell = 0;
    self->section = 0;
    self->count = 0;
    self->mark = -1;
    self->planesSet = 0;
    g_clipFlag254370 = 0;
    g_clipFrozen = 0;
}

int32_t CMapClip_InView(const CMapClip *self, const Vec4 *s)
{
    for (int i = 0; i < 4; i++) {
        const Vec4 *a = &self->plane[0][i];
        const Vec4 *b = &self->plane[1][i];

        if (a->x * s->x + a->y * s->y + a->z * s->z + a->w + s->w <= 0.0f
            && b->x * s->x + b->y * s->y + b->z * s->z + b->w + s->w <= 0.0f)
            return 0;
    }
    return 1;
}

/* The view's sides, and those of the tick before; after a cut the pictures do not join the two. */
static void TakePlanes(CMapClip *self, const RaceView *view)
{
    if (self->planesSet && !view->cameraCut)
        memcpy(self->plane[1], self->plane[0], sizeof self->plane[1]);
    else
        memcpy(self->plane[1], view->base.planeA, sizeof self->plane[1]);
    memcpy(self->plane[0], view->base.planeA, sizeof self->plane[0]);
    self->planesSet = 1;
}

/* @from 0x0d5514
   Finds the camera's section and cell and lists what is seen from there. */
void CMapClip_Update(CMapClip *self, RaceView *view)
{
    uint32_t t = os_time_low();

    if (!g_clipFrozen)
        self->cell = CourseEvents_Locate(g_currentCourseEvents, rr_f2i(view->coursePos), &self->section,
                                         self->section, view->base.pos.x, view->base.pos.z, self->cell);
    self->buildTime = (int32_t)(os_time_low() - t);
    TakePlanes(self, view);
    CMapClip_Build(self, self->cell, view);
    FinishClipList(self);
}

static void Put2(CMapClip *self, int32_t command, int32_t arg)
{
    CMapClip_Put(self, command);
    CMapClip_Put(self, arg);
}

/* The far part starts here, at the first thing 3001 or more away: it is drawn on its own later, so it
   begins with what it needs to know. */
static void PutMark(CMapClip *self, int32_t kind, int32_t command)
{
    CMapClip_Put(self, CLIP_MARK);
    self->mark = self->count;
    Put2(self, CLIP_FAR, kind);
    CMapClip_Put(self, command);
}

static void PieceSphere(const CourseObject *o, int32_t i, Vec4 *s)
{
    const Vec4U *b = &o->boxes[i];

    *s = v4_make(b->x, b->y, b->z, b->w);
}

/* Lists the events farther away than limit, or all that are left; *n counts them. */
static const EventBand *PutBands(CMapClip *self, const EventBand *band, float limit, int all, int32_t *n)
{
    Put2(self, CLIP_FAR, 1);
    CMapClip_Put(self, CLIP_FOG);
    while (band->buf && (all || limit > band->dist)) {
        if (self->mark < 0 && 3001.0f <= band->dist)
            PutMark(self, 1, CLIP_FOG);
        band++;
        CMapClip_Put(self, (*n)++);
    }
    return band;
}

/* @from 0x0d55ec
   Builds the list for a cell of the grid: the objects drawn whole, those drawn piece by piece, then the
   course's own in their order, each with the pieces that the cell's runs name and that are in view. The
   inner objects come once the objects of type 1 are done, and an event before the first object whose
   distance is larger than its own. */
void CMapClip_Build(CMapClip *self, int32_t cell, RaceView *view)
{
    CourseEvents *ev = g_currentCourseEvents;
    const CourseGroup *group = &ev->groups[ev->group];
    const EventBand *band = self->shade ? self->shade->bands : NULL;
    const uint8_t *run = group->runs[cell];
    int32_t n = 0;
    int32_t prev = -1;
    Vec4 s;

    (void)view;
    self->count = 0;
    self->mark = -1;
    Put2(self, CLIP_FAR, 0);
    if (*group->first >= 0) {
        CMapClip_Put(self, CLIP_FIRST);
        for (const int32_t *f = group->first; *f >= 0; f++) {
            int32_t obj = ev->firstRefs[*f].obj;
            const CourseObject *o = &ev->objects[obj];

            Put2(self, CLIP_OBJECT, obj);
            for (int32_t i = 0; o->loaded && i < o->nBoxes; i++)
                CMapClip_Put(self, i);
        }
    }
    if (*group->boxed >= 0) {
        CMapClip_Put(self, CLIP_BOXED);
        for (const int32_t *b = group->boxed; *b >= 0; b++) {
            int32_t obj = ev->boxedRefs[*b].obj;
            const CourseObject *o = &ev->objects[obj];

            Put2(self, CLIP_OBJECT, obj);
            for (int32_t i = 0; o->loaded && i < o->nBoxes; i++) {
                PieceSphere(o, i, &s);
                if (CMapClip_InView(self, &s))
                    CMapClip_Put(self, i);
            }
        }
    }
    CMapClip_Put(self, CLIP_COURSE);
    for (int32_t k = 0; k < ev->header->nOrder; k++) {
        int32_t obj = ev->order[k].obj;
        const CourseObject *o = &ev->objects[obj];
        int32_t piece = 0;

        if (prev == 1 && o->type != 1 && *group->inner >= 0) {
            CMapClip_Put(self, CLIP_FIRST);
            for (const int32_t *q = group->inner; *q >= 0; q++) {
                int32_t in = ev->innerRefs[*q].obj;

                Put2(self, CLIP_OBJECT, in);
                if (ev->objects[in].loaded)
                    CMapClip_Put(self, 0);
            }
            Put2(self, CLIP_RESET, 0);
            CMapClip_Put(self, CLIP_COURSE);
        }
        if (band && band->buf && o->dist > band->dist) {
            band = PutBands(self, band, o->dist, 0, &n);
            Put2(self, CLIP_FAR, 0);
            Put2(self, CLIP_RESET, 0);
            CMapClip_Put(self, CLIP_COURSE);
        }
        prev = o->type;
        if (*run != 255) {
            if (self->mark < 0 && 3001.0f <= o->dist)
                PutMark(self, 0, CLIP_COURSE);
            Put2(self, CLIP_OBJECT, obj);
        }
        while (*run != 255) {
            piece += *run++;
            for (int32_t j = *run++; j > 0; j--, piece++) {
                if (!o->loaded)
                    continue;
                if (ev->group != 3) {
                    PieceSphere(o, piece, &s);
                    if (!CMapClip_InView(self, &s))
                        continue;
                }
                CMapClip_Put(self, piece);
            }
        }
        run++;
    }
    if (band && band->buf)
        PutBands(self, band, 0.0f, 1, &n);
    CMapClip_Put(self, CLIP_END);
}

/* @from 0x0d5cbc
   Draws the list up to its mark, or from there on. */
void CMapClip_Draw(CMapClip *self, RaceView *view, int32_t mode, GfxList *l, int32_t resume)
{
    uint32_t t = os_time_low();

    if (!resume)
        DrawClipList(self, self->list, l, &view->base, mode, 0);
    else if (self->mark >= 0)
        DrawClipList(self, self->list + self->mark, l, &view->base, mode, 1);
    self->drawTime = (int32_t)(os_time_low() - t);
}
