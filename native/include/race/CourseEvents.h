/* CourseEvents.h: CourseEvents, the course map: the objects the scenery is made of, the grid of cells
 * with what is seen from each, and the sections of the course (the MapClip file). */
#ifndef RACE_COURSEEVENTS_H
#define RACE_COURSEEVENTS_H

#include "race/CourseModel.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

enum {                                      /* CourseObject.flags */
    COURSE_OBJ_FIREWORKS = 0x2,             /* drawn with the fireworks' colour and blending */
    COURSE_OBJ_CLIP = 0x4,                  /* its strips are clipped one by one */
    COURSE_OBJ_FOG = 0x10,
    COURSE_OBJ_SCALED = 0x20                /* its world matrix goes through a fixed scale, without fog */
};
/* CourseObject.type: 1 is drawn see-through before the inner objects, 5 is water (its own ambient). */

typedef struct CourseObject {
    const char *name;
    uint32_t flags;
    int32_t fogOff;
    int32_t type;
    CourseModel *model;                     /* from the Model file; NULL until the map is set up */
    int32_t nBoxes;
    const Vec4U *boxes;                     /* a sphere (centre, radius) per piece of the model */
    uint8_t unk_1c[16];
    float dist;                             /* events farther than this are drawn before it */
    uint8_t unk_30[8];
    int32_t loaded;                         /* 0 hides it */
    float radius;
} CourseObject;
RR_SIZE32(CourseObject, 0x40);
RR_OFF32(CourseObject, dist, 0x2c);
RR_OFF32(CourseObject, loaded, 0x38);

typedef struct CourseEntry {                /* a cell of the grid that something is seen from */
    int32_t unk_0, unk_4;
    int32_t x, z;
} CourseEntry;
RR_SIZE32(CourseEntry, 0x10);

typedef struct CourseSection {
    int32_t start;                          /* the road point it begins at */
    int32_t first, count;                   /* its cells */
    int32_t unk_c;
} CourseSection;
RR_SIZE32(CourseSection, 0x10);

typedef struct CourseRef {
    int32_t obj;
    int32_t unk_4;
} CourseRef;
RR_SIZE32(CourseRef, 0x8);

/* What is drawn for one way of looking at the course: 0 the main view, 2 the mirror, 3 the reflection.
   The sets are worked out beforehand, one per cell of the grid, for all directions and not for the
   original's lens; they leave out what other scenery hides. So the main view may be as wide as it likes:
   what it draws is its cell's list, less what lies outside its opened planes. The mirror's and the
   reflection's views are small, and those keep their own shape. */
typedef struct CourseGroup {
    const int32_t *first, *inner, *boxed;   /* indices into the refs of that name, ended by -1 */
    const uint8_t **runs;                   /* per cell: for each object in draw order, pairs of pieces to
                                               skip and pieces to draw, ended by 255 */
    const uint8_t **shown;                  /* per entry of the draw order: a byte per piece of its object,
                                               1 when any cell's run draws it */
} CourseGroup;
enum { COURSE_GROUPS = 4 };                 /* 0..3; 3 draws without looking whether a piece is in view */

/* The file. */
typedef struct CourseEventsFile {
    int32_t nObjects, nEntries, nSections, nGroups;
    int32_t nOrder;                         /* entries of order: fewer than there are objects */
    CourseObject *objects;
    const CourseEntry *entries;
    const CourseSection *sections;
    const CourseRef *firstRefs;             /* drawn first, before the course */
    const CourseRef *boxedRefs;             /* the same, but the pieces out of view are left out */
    const CourseRef *innerRefs;             /* drawn once the objects of type 1 are done */
    const CourseRef *order;                 /* nOrder: the order the course is drawn in */
    const CourseGroup *groups;
    float cellW, cellD;                     /* a cell's size */
    int32_t originX, originZ;               /* the first cell */
} CourseEventsFile;

typedef struct CourseEvents {
    const CourseEventsFile *header;
    CourseObject *objects;
    const CourseEntry *entries;
    const CourseRef *firstRefs;
    const CourseRef *innerRefs;
    const CourseRef *boxedRefs;
    const CourseRef *order;
    const CourseSection *sections;
    const char *names;                      /* unused here: the objects have their names */
    const CourseGroup *groups;
    int32_t group;                          /* the group drawn now */
    int32_t reverseLength;                  /* the course's length when it runs the other way, else -1 */
} CourseEvents;
RR_SIZE32(CourseEvents, 0x30);
RR_OFF32(CourseEvents, reverseLength, 0x2c);

extern CourseEvents *g_currentCourseEvents;

/* pack: the models, one per object; NULL leaves the objects without. */
void CourseEvents_Setup(CourseEvents *self, CourseEventsFile *h, CourseModelPack *pack);
void CourseEvents_UnusedEventHook(CourseEvents *self);      /* nothing */
int32_t CourseEvents_FindSection(CourseEvents *self, int32_t dist);
/* The section and cell of a place (*out: the section): from the section of the distance, or from start
   when that is given, through all of them; def when none has it. */
int32_t CourseEvents_Locate(CourseEvents *self, int32_t dist, int32_t *out, int32_t start, float x, float z,
                            int32_t def);
int32_t CourseEvents_FindCell(CourseEvents *self, int32_t section, int32_t x, int32_t z);   /* -1: none */
int32_t CourseEvents_CellX(CourseEvents *self, float x);
int32_t CourseEvents_CellZ(CourseEvents *self, float z);
float CourseEvents_CellToX(CourseEvents *self, int32_t i);
float CourseEvents_CellToZ(CourseEvents *self, int32_t i);
int32_t CourseEvents_MidX(CourseEvents *self);      /* the middle of the cells that are in use */
int32_t CourseEvents_MidZ(CourseEvents *self);

#endif
