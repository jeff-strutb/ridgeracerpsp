/* The map clipper (retail 0x0d54c8 to 0x0d5d80): one per course part. Each frame it finds the
   course section and grid cell the camera is in, builds a list of draw commands for the
   parts of the course visible from there, and later hands that list to the drawing code.
   Debug flags shared by every clipper sit in .bss beside it. */

struct ClipEvents;

extern "C" {
unsigned int sceKernelGetSystemTimeLow(void);
int puts(const char *fmt, ...);
int CViewInSphere(void *view, void *box, float r);
void FinishClipList(void *clip, short *list, void *out);
int LocateCourseCell(ClipEvents *events, int dist, int *out, int start, float x, float z, int def)
    __asm__("_ZN12CourseEvents6Locate");
int DrawClipList(void *clip, short *list, int arg, void *view, int mode, int marked);
}

/* The camera: its position at +688, its distance along the course at +704. */
struct Vec4 {
    float x, y, z, w;
};

struct ClipView {
    char m0[688];
    Vec4 pos;
    float dist;
};

/* The course event data, as the clipper reads it (src/race/CourseEvents.cpp). */
struct ClipBox {
    float x, y, z, r;
};

struct ClipObject {
    char *name;
    int m4[2];
    int type;           /* 1: drawn inside a group of its own */
    void *data;
    int nBoxes;
    ClipBox *boxes;
    int m28[4];
    float dist;
    int m48[2];
    int loaded;
    int m60;
};

struct ClipRef {
    int obj;
    int m4;
};

struct ClipGroup {
    int m0[4];
    int *first;         /* object references drawn first, ended by -1 */
    int *inner;         /* those drawn inside a type 1 run */
    int *boxed;         /* those drawn box by box */
    char **runs;        /* per cell: (skip, count) box runs per object, ended by 255 */
};

struct ClipHeader {
    int m0[12];
    int nObjects;
};

struct ClipEvents {
    ClipHeader *header;
    ClipObject *objs;
    int m8;
    ClipRef *firstRefs;
    ClipRef *innerRefs;
    ClipRef *boxedRefs;
    ClipRef *order;
    int m28[2];
    ClipGroup *groups;
    int group;
};

/* The fog bands of the shading setup: a nonzero tag and a start distance, ended by tag 0. */
struct FogBand {
    int tag;
    float dist;
};

struct ClipShade {
    int m0[12];
    FogBand *bands;
};

extern signed char D_254370;
extern signed char g_clipFrozen;      /* nonzero: keep the last section and cell */
extern signed char D_254372;
extern ClipEvents *g_currentCourseEvents;      /* the course event data */

class CMapClip {
public:
    CMapClip();
    ~CMapClip();
    void Init(ClipShade *shade);
    void Update(ClipView *view);
    void Build(int cell, ClipView *view);
    int Draw(ClipView *view, int mode, int arg, int flag);

    int section;
    int cell;
    ClipShade *shade;
    int buildTime;
    int drawTime;
    short list[2000];
    int finished[4];
    short *mark;
    int m4040[2];
};

/* @implements 0x0d54c8 us _ZN8CMapClipC2Ev
   WHAT IT DOES: Base object constructor: nothing to do. */
/* @implements 0x0d54d0 us _ZN8CMapClipC1Ev
   WHAT IT DOES: Complete object constructor: the same. */
CMapClip::CMapClip()
{
}

/* @implements 0x0d54d8 us _ZN8CMapClipD2Ev
   WHAT IT DOES: Base object destructor: nothing to do. */
/* @implements 0x0d54e0 us _ZN8CMapClipD1Ev
   WHAT IT DOES: Complete object destructor: the same. */
CMapClip::~CMapClip()
{
}

/* @implements 0x0d54e8 us _ZN8CMapClip4Init
   WHAT IT DOES: Takes the shading setup, starts at section and cell 0, and resets the shared
   debug flags. */
void CMapClip::Init(ClipShade *s)
{
    shade = s;
    cell = 0;
    section = 0;
    D_254372 = -1;
    D_254370 = 0;
    g_clipFrozen = 0;
}

/* @implements 0x0d5514 us _ZN8CMapClip6Update
   WHAT IT DOES: Unless the section is frozen, locates the camera's section and cell from its
   distance and position; then builds the draw list for that cell and finishes it, timing the
   locate and build. */
void CMapClip::Update(ClipView *view)
{
    buildTime = sceKernelGetSystemTimeLow();
    if (!g_clipFrozen) {
        Vec4 p = view->pos;
        Vec4 q = view->pos;
        cell = LocateCourseCell(g_currentCourseEvents, (int)view->dist, &section, section, p.x, q.z, cell);
    }
    buildTime = sceKernelGetSystemTimeLow() - buildTime;
    Build(cell, view);
    FinishClipList(this, list, finished);
}

/* The commands of a draw list; a word below 0x8000 is a command's argument or an index. */
enum {
    CLIP_FIRST = 0,     /* the objects drawn whole */
    CLIP_BOXED = 1,     /* the objects drawn box by box */
    CLIP_COURSE = 2,    /* the course objects */
    CLIP_FOG = 3,       /* the fog bands that follow */
    CLIP_OBJECT = 4,    /* an object, then its boxes */
    CLIP_RESET = 5,
    CLIP_FAR = 6,
    CLIP_END = 7,
    CLIP_MARK = 8       /* where the far pass starts */
};

/* The list word of a command. */
static inline int ClipCommand(int command)
{
    return 0x8000 | command;
}

/* @draft 0x0d55ec us _ZN8CMapClip5Build
   WHAT IT DOES: Builds the draw list for a grid cell. The list is 16-bit words: commands
   (0x8000 and up) and indices. First every object the cell's group draws whole (each with all
   its boxes when loaded), then every object drawn box by box (the boxes the camera can see),
   then the course objects in order: entering and leaving the inner objects around type 1
   runs, opening a fog band whenever an object lies beyond the next band, and listing the boxes
   of each object's runs for this cell (every box in group 3, otherwise those in view). The
   point where objects first lie at 3001 or more is marked for the far pass. Overflowing the
   2000-word list stops with a message.
   HOW: a command word comes from an inline function: its body steps the list pointer before the
   store, so the store goes through a copy of the pointer (18 such copies in retail). Plain values step the pointer after the store. The object's type is
   read where it is used, not into a local.
   DIFFERS: 1732 bytes against 1744: retail loads the commands as int constants (ori 0x8006),
   here they are cut to 16 bits first (li -32762), and retail's frame is 16 bytes larger.
   entry: the grid cell, the camera; exit: list and mark filled in */
void CMapClip::Build(int c, ClipView *view)
{
    ClipEvents *ev = g_currentCourseEvents;
    short *p = list;
    FogBand *band;
    char *run = ev->groups[ev->group].runs[c];
    int *ref;
    short n;
    int prev;
    int k;

    if (shade)
        band = shade->bands;
    else
        band = 0;
    ref = ev->groups[ev->group].first;
    *p++ = ClipCommand(CLIP_FAR);
    n = 0;
    *p++ = 0;
    mark = 0;
    if (*ref >= 0) {
        *p++ = ClipCommand(CLIP_FIRST);
        do {
            ClipRef *r = &ev->firstRefs[*ref];
            ClipObject *o = &ev->objs[r->obj];
            int i;
            *p++ = ClipCommand(CLIP_OBJECT);
            *p++ = r->obj;
            if (o->loaded)
                for (i = 0; i < o->nBoxes; i++)
                    *p++ = i;
            ref++;
        } while (*ref >= 0);
    }
    ref = ev->groups[ev->group].boxed;
    if (*ref >= 0) {
        *p++ = ClipCommand(CLIP_BOXED);
        do {
            ClipRef *r = &ev->boxedRefs[*ref];
            ClipObject *o = &ev->objs[r->obj];
            int i;
            *p++ = ClipCommand(CLIP_OBJECT);
            *p++ = r->obj;
            for (i = 0; i < o->nBoxes; i++) {
                ClipBox *b = &o->boxes[i];
                if (CViewInSphere(view, b, b->r) && o->loaded)
                    *p++ = i;
            }
            ref++;
        } while (*ref >= 0);
    }
    *p++ = ClipCommand(CLIP_COURSE);
    prev = -1;
    for (k = 0; k < ev->header->nObjects; k++) {
        ClipRef *r = &ev->order[k];
        ClipObject *o = &ev->objs[r->obj];
        ClipBox *boxes = o->boxes;
        int bi;

        if (prev == 1 && o->type != 1) {
            int *q = ev->groups[ev->group].inner;
            if (*q >= 0) {
                *p++ = ClipCommand(CLIP_FIRST);
                do {
                    ClipRef *r2 = &ev->innerRefs[*q];
                    ClipObject *o2 = &ev->objs[r2->obj];
                    *p++ = ClipCommand(CLIP_OBJECT);
                    q++;
                    *p++ = r2->obj;
                    if (o2->loaded)
                        *p++ = 0;
                } while (*q >= 0);
                *p++ = ClipCommand(CLIP_RESET);
                *p++ = 0;
                *p++ = ClipCommand(CLIP_COURSE);
            }
        }
        if (band && band->tag && band->dist < o->dist) {
            *p++ = ClipCommand(CLIP_FAR);
            *p++ = 1;
            *p++ = ClipCommand(CLIP_FOG);
            do {
                if (o->dist <= band->dist)
                    break;
                if (!mark && 3001.0f <= band->dist) {
                    *p++ = ClipCommand(CLIP_MARK);
                    mark = p;
                    *p++ = ClipCommand(CLIP_FAR);
                    *p++ = 1;
                    *p++ = ClipCommand(CLIP_FOG);
                }
                band++;
                *p++ = n++;
            } while (band->tag);
            *p++ = ClipCommand(CLIP_FAR);
            *p++ = 0;
            *p++ = ClipCommand(CLIP_RESET);
            *p++ = 0;
            *p++ = ClipCommand(CLIP_COURSE);
        }
        prev = o->type;
        bi = 0;
        if ((unsigned char)*run != 255) {
            if (!mark && 3001.0f <= o->dist) {
                *p++ = ClipCommand(CLIP_MARK);
                mark = p;
                *p++ = ClipCommand(CLIP_FAR);
                *p++ = 0;
                *p++ = ClipCommand(CLIP_COURSE);
            }
            *p++ = ClipCommand(CLIP_OBJECT);
            *p++ = r->obj;
        }
        while ((unsigned char)*run != 255) {
            int j;
            bi += (unsigned char)*run++;
            for (j = 0; j < (unsigned char)*run; j++, bi++) {
                ClipBox *b = &boxes[bi];
                if (ev->group == 3) {
                    if (ev->objs[r->obj].loaded)
                        *p++ = bi;
                } else if (ev->objs[r->obj].loaded) {
                    if (CViewInSphere(view, b, b->r))
                        *p++ = bi;
                }
            }
            run++;
        }
        run++;
    }
    if (band && band->tag) {
        *p++ = ClipCommand(CLIP_FAR);
        *p++ = 1;
        *p++ = ClipCommand(CLIP_FOG);
        do {
            if (!mark && 3001.0f <= band->dist) {
                *p++ = ClipCommand(CLIP_MARK);
                mark = p;
                *p++ = ClipCommand(CLIP_FAR);
                *p++ = 1;
                *p++ = ClipCommand(CLIP_FOG);
            }
            band++;
            *p++ = n++;
        } while (band->tag);
    }
    *p++ = ClipCommand(CLIP_END);
    if (p - list >= 2000) {
        puts("MapClip Buffer overflow");
        __asm__ volatile ("break");
    }
}

/* @implements 0x0d5cbc us _ZN8CMapClip4Draw
   WHAT IT DOES: Draws the list (from the marked point when asked, which does nothing when no
   point was marked and returns the argument), timing it. */
int CMapClip::Draw(ClipView *view, int mode, int arg, int flag)
{
    int r;

    drawTime = sceKernelGetSystemTimeLow();
    if (!flag)
        r = DrawClipList(this, list, arg, view, mode, 0);
    else if (mark)
        r = DrawClipList(this, mark, arg, view, mode, 1);
    else
        r = arg;
    drawTime = sceKernelGetSystemTimeLow() - drawTime;
    return r;
}
