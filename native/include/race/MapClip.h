/* MapClip.h: CMapClip, what of the course is drawn for one camera: it finds the camera's section and
 * cell and builds a list of commands with the objects, pieces and events that can be seen. */
#ifndef RACE_MAPCLIP_H
#define RACE_MAPCLIP_H

#include "race/CourseEvents.h"
#include "race/EventBuffer.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

/* The list is halfwords: these commands, and the numbers of pieces or events between them. */
enum {
    CLIP_FIRST = 0x8000,        /* the objects drawn whole */
    CLIP_BOXED = 0x8001,        /* the objects drawn piece by piece */
    CLIP_COURSE = 0x8002,       /* the course's own objects */
    CLIP_FOG = 0x8003,          /* the events that follow */
    CLIP_OBJECT = 0x8004,       /* an object's number, then its pieces */
    CLIP_RESET = 0x8005,        /* and an unused number */
    CLIP_FAR = 0x8006,          /* and what the numbers mean: 0 pieces, 1 events */
    CLIP_END = 0x8007,
    CLIP_MARK = 0x8008          /* where the far part starts */
};
typedef struct CMapClip {
    int32_t section;
    int32_t cell;
    EventList *shade;           /* the events to draw, or NULL */
    int32_t buildTime;          /* microseconds */
    int32_t drawTime;
    int16_t *list;              /* grows as needed (the original's held 2000): a wide view can hold */
    int32_t count, cap;         /* every piece of the course */
    int32_t mark;               /* the place after CLIP_MARK, -1: none. An index, as the list may move */
    Vec4 plane[2][4];           /* the view's side planes, of this tick and of the last one */
    int32_t planesSet;
} CMapClip;

/* Debug switches, both as Init leaves them in the finished game. */
extern int8_t g_clipFlag254370;
extern int8_t g_clipFrozen;                 /* the section and cell stay */

void CMapClip_Ctor(CMapClip *self);         /* an empty list */
void CMapClip_Fini(CMapClip *self);         /* frees the list */
void CMapClip_Put(CMapClip *self, int32_t word);        /* appends to the list */
void CMapClip_Init(CMapClip *self, EventList *shade);
/* Whether a sphere (centre, radius) is seen in the pictures drawn between the last tick and this one: it
   is left out only when one side of the view has it outside in both. */
int32_t CMapClip_InView(const CMapClip *self, const Vec4 *sphere);
/* Lists what is in view. The sets a cell's runs give (CourseGroup) hold for every direction; which of them
   the view shows is tested with its planes, which are those of the window's own shape and lens
   (rr_view.h, through CView). */
void CMapClip_Update(CMapClip *self, RaceView *view);
void CMapClip_Build(CMapClip *self, int32_t cell, RaceView *view);
/* resume: from the mark on (nothing when there is none). */
void CMapClip_Draw(CMapClip *self, RaceView *view, int32_t mode, GfxList *l, int32_t resume);

#endif
