/* The course map: the course section a position lies in, through a grid of cells and a list of where
 * the sections begin. */
#include "race/CourseEvents.h"

/* @from 0x0d5d80
   Takes a course's map: its tables, and for each object its model (none without a pack) and the mark that
   it is loaded. */
void CourseEvents_Setup(CourseEvents *self, CourseEventsFile *h, CourseModelPack *pack)
{
    self->header = h;
    self->objects = h->objects;
    self->entries = h->entries;
    self->sections = h->sections;
    self->firstRefs = h->firstRefs;
    self->innerRefs = h->innerRefs;
    self->boxedRefs = h->boxedRefs;
    self->order = h->order;
    self->names = NULL;
    self->groups = h->groups;
    for (int i = 0; i < h->nObjects; i++) {
        self->objects[i].model = pack && i < pack->count ? pack->model[i] : NULL;
        self->objects[i].loaded = 1;
    }
}

/* @from 0x0d5f70 */
void CourseEvents_UnusedEventHook(CourseEvents *self)
{
    (void)self;
}

/* @from 0x0d5f78
   The last section that begins at or before a distance (measured from the other end when the course runs
   the other way), or -1. */
int32_t CourseEvents_FindSection(CourseEvents *self, int32_t dist)
{
    if (self->reverseLength != -1)
        dist = self->reverseLength - dist - 1;
    for (int i = self->header->nSections - 1; i >= 0; i--) {
        if (dist >= self->sections[i].start)
            return i;
    }
    return -1;
}

/* @from 0x0d5fd8
   The cell that holds a place: from the section of the distance (or the given one) on, every section is
   tried once, wrapping round. */
int32_t CourseEvents_Locate(CourseEvents *self, int32_t dist, int32_t *out, int32_t start, float x, float z,
                            int32_t def)
{
    int32_t cx = CourseEvents_CellX(self, x);
    int32_t cz = CourseEvents_CellZ(self, z);
    int32_t n = self->header->nSections;
    int32_t s = CourseEvents_FindSection(self, dist);

    if (s >= 0)
        start = s;
    for (int32_t i = 0; i < n; i++) {
        int32_t r = CourseEvents_FindCell(self, start, cx, cz);
        if (r >= 0) {
            def = r;
            break;
        }
        start++;
        if (start == n)
            start = 0;
    }
    if (out)
        *out = start;
    return def;
}

/* @from 0x0d60d4
   The index of a section's cell at a column and row, or -1. */
int32_t CourseEvents_FindCell(CourseEvents *self, int32_t section, int32_t x, int32_t z)
{
    const CourseSection *sec = &self->sections[section];
    const CourseEntry *e = &self->entries[sec->first];

    for (int32_t i = 0; i < sec->count; i++, e++) {
        if (e->x == x && e->z == z)
            return sec->first + i;
    }
    return -1;
}

/* @from 0x0d6138
   The grid column of an x coordinate. */
int32_t CourseEvents_CellX(CourseEvents *self, float x)
{
    const CourseEventsFile *h = self->header;

    return rr_f2i((x - h->cellW * (float)h->originX) / h->cellW);
}

/* @from 0x0d6164
   The grid row of a z coordinate. */
int32_t CourseEvents_CellZ(CourseEvents *self, float z)
{
    const CourseEventsFile *h = self->header;

    return rr_f2i((z - h->cellD * (float)h->originZ) / h->cellD);
}

/* @from 0x0d6190
   The x coordinate of a column's edge. */
float CourseEvents_CellToX(CourseEvents *self, int32_t i)
{
    return ((float)i + (float)self->header->originX) * self->header->cellW;
}

/* @from 0x0d61b4
   The z coordinate of a row's edge. */
float CourseEvents_CellToZ(CourseEvents *self, int32_t i)
{
    return ((float)i + (float)self->header->originZ) * self->header->cellD;
}

/* @from 0x0d61d8
   The middle of the columns in use. */
int32_t CourseEvents_MidX(CourseEvents *self)
{
    int32_t hi = self->entries[0].x;
    int32_t lo = hi;

    for (int32_t i = 1; i < self->header->nEntries; i++) {
        lo = rr_mini(lo, self->entries[i].x);
        hi = rr_maxi(hi, self->entries[i].x);
    }
    return (lo + hi) / 2;
}

/* @from 0x0d622c
   The middle of the rows in use. */
int32_t CourseEvents_MidZ(CourseEvents *self)
{
    int32_t hi = self->entries[0].z;
    int32_t lo = hi;

    for (int32_t i = 1; i < self->header->nEntries; i++) {
        lo = rr_mini(lo, self->entries[i].z);
        hi = rr_maxi(hi, self->entries[i].z);
    }
    return (lo + hi) / 2;
}
