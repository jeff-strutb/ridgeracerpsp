/* The reflective course part object file (retail 0x02bbc0 to 0x02c93c). The map manager draws
   course part 2 (the reflective surfaces) through here: a soft edged ring display list drawn
   into a 64 x 64 reflection texture, the course part's drawing with its texture changes and
   reflection mapped meshes, and the global reflection settings object with its defaults. */

#include <math.h>

void PushTransform();
void PopTransform();

extern "C" {
void *f_021b38(unsigned int size);
unsigned int *WriteTextureSelect(void *tex, unsigned int *p);
unsigned int *WriteDitherCourse(unsigned int *p);
void f_02b854(int reflect, void *buf, unsigned int *p, void *mesh, void **bufp, unsigned int **pp);
}

/* The game database's tables: records found by index or by name. */
struct CTable {
    int vtable;
    int cols;
    int count;
    int p12[3];
    int *index;
};
extern CTable g_courseDataBase;
extern "C" char *DataBaseLookup(CTable *t, const char *key, int i, int *index, int count)
    __asm__("_ZN2DB9CDataBase6LookupEPKciPij");

/* A record found in a database table. */
struct Rec {
    char *rec;
    int unread4;
};

/* The reflection settings. */
class MapReflect {
public:
    MapReflect();
    Rec scenery;        /* the reflected scenery's record */
    int drawMirrored;
    int w;
    int h;
    int y;
    float pitch;
    float nearDistance;
    float farDistance;
    float fov;
    int lift;
    float aspect;
    int depth;
    int setAtStart52;
    int setAtStart56;
    int maskMode;
    float textureFov;
    float textureNear;
    float textureFar;
    float textureClipPush;
    float textureScale;
    int ringAlpha;
    float ringInnerRadius;
    int drawRing;
    float setAtStart96;
    float viewDistance;
    int clearedAtStart104;
    float setAtStart108;
    float setAtStart112;
    void *clearedAtStart116;         /* cleared on the global settings by the constructor */
    int unset120;
    int texBiasOn;
    int texBias;
    int unset132;
    int setAtStart136;
    int clearedAtStart140;
    int setAtStart144;
    int clearedAtStart148;
    int setAtStart152;
    int clearedAtStart156;
    int setAtStart160;
    int clearedAtStart164;
};
extern MapReflect g_mapReflect;

/* One vertex of the ring: colour, then a 16 bit screen position. */
struct RingVert {
    unsigned char r, g, b, a;
    short x, y, z;
    short pad;
};

/* The ring's display list: its render state and draw command, then the vertices of a
   triangle strip of 33 inner and outer pairs. */
struct RingList {
    unsigned int cmd[13];
    RingVert v[66];
};
extern RingList g_reflectionRingList;

/* @implements 0x02bbc0 us BuildReflectionRing
   WHAT IT DOES: Builds the ring display list once per course: render state (blending on,
   depth test off, through mode 16 bit positions with 32 bit colour), then a triangle strip
   ring round the centre of a 64 x 64 texture, from radius 33 at the settings' alpha out to the
   settings' inner radius at half alpha.
   HOW: a pointer to the list, taken first, serves the vertices' address and the loop; the
   commands name the global list, so the compiler knows their stores apart. The centre 32.0 is
   a local of the loop: loop.c hoists the constants in body order (33, 32, 1/32, pi).
   WAITS: no
   entry: nothing; exit: the list built */
void BuildReflectionRing(void)
{
    RingList *l = &g_reflectionRingList;
    int a = (int)l->v;

    g_reflectionRingList.cmd[0] = 0x21000001;
    g_reflectionRingList.cmd[1] = 0xe0000000;
    g_reflectionRingList.cmd[2] = 0xdf00006a;
    g_reflectionRingList.cmd[3] = 0x23000000;
    g_reflectionRingList.cmd[4] = 0x1d000000;
    g_reflectionRingList.cmd[5] = 0x22000000;
    g_reflectionRingList.cmd[6] = 0x17000000;
    g_reflectionRingList.cmd[7] = 0x1e000000;
    g_reflectionRingList.cmd[8] = 0x1280011c;
    g_reflectionRingList.cmd[9] = ((a >> 24) & 0xf) << 16 | 0x10000000;
    g_reflectionRingList.cmd[10] = (a & 0xffffff) | 0x01000000;
    g_reflectionRingList.cmd[11] = 0x04040042;
    g_reflectionRingList.cmd[12] = 0x0b000000;
    for (int i = 0; i < 33; i++) {
        float r0 = 33.0f;
        float c = 32.0f;
        float r1 = g_mapReflect.ringInnerRadius;
        float t = (float)i / 32.0f * 2.0f * 3.24159f;
        RingVert *v = &l->v[i * 2];
        v[0].x = (int)(cosf(t) * r0 + c);
        v[0].y = (int)(sinf(t) * r0 + c);
        v[0].z = 0;
        v[0].r = 255;
        v[0].g = 255;
        v[0].b = 255;
        v[0].a = g_mapReflect.ringAlpha;
        v[1].x = (int)(cosf(t) * r1 + c);
        v[1].y = (int)(sinf(t) * r1 + c);
        v[1].z = 0;
        v[1].r = 255;
        v[1].g = 255;
        v[1].b = 255;
        v[1].a = 0x80;
    }
}

/* The model data of the loaded course: groups of objects, 64 bytes each. */
struct ObjList {
    unsigned int count;
    struct Mesh *mesh[1];
};
struct ObjLists {
    int drawGroups;
    int unread4;
    ObjList *lists[1];
};
struct ObjGroup {
    int name;
    unsigned int flags;
    int fogOff;
    int type;
    ObjLists *objs;
    int p20[11];
};
struct ModelData {
    int header;
    ObjGroup *group;
};

/* The course colour, each part 0 to 1. */
struct CourseColor {
    float r;
    float g;
    float b;
};

/* The map manager (src/race/MapManager.cpp): the course's models, its colour and the frame
   counter. */
struct MapMgr {
    /* The material colour command for the course colour. */
    unsigned int ColourCommand() const
    {
        const CourseColor *c = &colour;
        int r = (int)(c->r * 255.0f);
        int g = (int)(c->g * 255.0f);
        int b = (int)(c->b * 255.0f);
        return (r | g << 8 | b << 16) | 0x5c000000;
    }

    char p0[12144];
    ModelData models;
    char p12152[520];
    CourseColor colour;     /* +12672 */
    char p12684[320];
    int frame;              /* +13004 */
};
extern MapMgr g_mapManager;

/* A scrolling texture: kind 1 scrolls by (u, v) every (uFrames, vFrames) frames. */
struct Scroll {
    int kind;
    float u;
    float v;
    float uFrames;
    float vFrames;
};

/* One textured piece of a mesh: its texture and the offset of its vertex data. */
struct Piece {
    unsigned int tex;   /* the texture's address, 0 for none */
    int unread4;
    int unread8;
    unsigned short data;
};

/* A mesh: its display list, its scroll setting and its pieces. */
struct Mesh {
    unsigned int list;
    Scroll *scroll;
    int unread8;
    unsigned int count;
    Piece *piece[1];
};

/* A 4 x 3 texture matrix: read as raw words, its translation written as floats. */
union TexMtx {
    unsigned int w[12];
    float f[12];
};

/* The two texture matrices the reflection uses. */
extern TexMtx g_reflectEyeWorldMatrix;
extern TexMtx g_reflectFixedWorldMatrix;

struct Vec4 {
    float x, y, z, w;
};

/* Writes a GE base and call pair for the display list at address a. */
#define GE_CALL(p, a)                                              \
    do {                                                           \
        int a_ = (a);                                              \
        *(p)++ = ((a_ >> 24) & 0xf) << 16 | 0x10000000;            \
        *(p)++ = (a_ & 0xffffff) | 0x0a000000;                     \
    } while (0)

/* A matrix word as a GE float (the top 24 bits of the float) in a command. */
#define MTX_WORD(m, k) ((((m).w[k] >> 8) & 0xffffff) | 0x3b000000)

/* Uploads a texture matrix: the start command, then its twelve words. */
#define TEX_MATRIX(p, m)                                           \
    do {                                                           \
        *(p)++ = 0x3a000000;                                       \
        *(p)++ = MTX_WORD(m, 0);                                   \
        *(p)++ = MTX_WORD(m, 1);                                   \
        *(p)++ = MTX_WORD(m, 2);                                   \
        *(p)++ = MTX_WORD(m, 3);                                   \
        *(p)++ = MTX_WORD(m, 4);                                   \
        *(p)++ = MTX_WORD(m, 5);                                   \
        *(p)++ = MTX_WORD(m, 6);                                   \
        *(p)++ = MTX_WORD(m, 7);                                   \
        *(p)++ = MTX_WORD(m, 8);                                   \
        *(p)++ = MTX_WORD(m, 9);                                   \
        *(p)++ = MTX_WORD(m, 10);                                  \
        *(p)++ = MTX_WORD(m, 11);                                  \
    } while (0)

/* @draft 0x02bdcc us DrawReflectedCourse
   WHAT IT DOES: Draws the reflective course part into the display list and returns the new
   end of the list. It moves the reflection texture matrix with the camera, sets the texture
   function and dither, then walks the part's command list: 0x8004 picks an object group,
   0x8000 and 0x8002 upload one of the two texture matrices (the first turns reflection
   mapping on for the meshes that follow), 0x8005 and 0x8006 skip a value, 0x8007 ends it, and
   any other number draws that object of the current group. Each mesh calls its display list,
   sets its (possibly scrolling) texture offset and the course colour, then each piece
   selects its texture when it changes and has its vertices drawn by f_02b854. Finally the
   ring list is called when enabled and the render state restored.
   HOW: the list's end is copied from the argument into a local ahead of the frame's vertex
   buffer; f_02b854 moves both on, so both live in the frame, the buffer first. The two matrix
   uploads are written out in full; the second reads its matrix through a reference, which gives
   its first word the shared address and keeps the two uploads apart. A piece's texture is an
   address kept as a number: it is read again after the select command is stored.
   The texture matrix is written as plain floats: as a union it moves the first five commands.
   DIFFERS: 24 words, the right size, order only: retail loads each textureScale one store later
   than here, and stores the list's end one place later in two blocks. Written as two *p++ stores,
   the two commands of a mesh with no scroll are stored off the same register as in retail, but
   their constants still come after the store of the list's end (25 words):
   reload forms the first constant in v0, behind that store, where retail's has v1. In the first
   block retail's first scheduling pass has the store of pos.x ahead of the textureScale load. */
extern "C" unsigned int *DrawReflectedCourse(char *part, Vec4 *view, unsigned int *list)
{
    Vec4 pos;
    void *buf;
    unsigned int *p = list;
    float *tm;
    unsigned short *c;
    unsigned int lastTex;
    int group, reflect, step;
    ModelData *models = &g_mapManager.models;

    buf = f_021b38(0x30000);
    PushTransform();
    *p++ = 0xc9010100;
    *p++ = 0x18000000;
    *p++ = 0x19000000;
    *p++ = 0x1a000000;
    *p++ = 0x1b000000;
    tm = (float *)((int)&g_reflectEyeWorldMatrix | 0x40000000);
    pos = *view;
    tm[9] = pos.x * g_mapReflect.textureScale;
    tm[10] = 0.0f;
    pos = *view;
    tm[11] = pos.z * g_mapReflect.textureScale;
    c = (unsigned short *)(part + 20);
    lastTex = -1;
    group = -1;
    reflect = 0;
    if (g_mapReflect.maskMode == 3) {
        *p++ = 0x20000000;
        *p++ = 0xe90000ff;
    }
    p = WriteDitherCourse(p);
    *p++ = 0x20000001;
    while (*c != 0x8007) {
        step = 1;
        if (*c == 0x8005) {
            step = 2;
        } else if (*c == 0x8004) {
            step = 2;
            group = c[1];
        } else if (*c == 0x8006) {
            step = 2;
        } else if ((short)*c < 0) {
            switch (*c & 0x7fff) {
            case 0:
                *p++ = 0xe7000001;
                *p++ = 0x1f000000;
                *p++ = 0x23000000;
                TEX_MATRIX(p, g_reflectEyeWorldMatrix);
                reflect = 1;
                break;
            case 2:
                *p++ = 0xe7000000;
                *p++ = 0x1f000000;
                *p++ = 0x23000001;
                {
                    const TexMtx &fixed = g_reflectFixedWorldMatrix;
                    TEX_MATRIX(p, fixed);
                }
                reflect = 0;
                break;
            }
        } else {
            ObjGroup *g = &models->group[group];
            ObjList *ol = g->objs->lists[*c];
            unsigned int i, j;
            for (i = 0; i < ol->count; i++) {
                Mesh *m = ol->mesh[i];
                Scroll *s = m->scroll;
                GE_CALL(p, m->list);
                if (s == 0) {
                    p[0] = 0x4a000000;
                    p[1] = 0x4b000000;
                    p += 2;
                } else if (s->kind == 1) {
                    int frame = g_mapManager.frame;
                    float us = (float)(frame / (int)s->uFrames);
                    float vs = (float)(frame / (int)s->vFrames);
                    float u = s->u * us;
                    float v = s->v * vs;
                    u -= floorf(u);
                    v -= floorf(v);
                    if (u < 0)
                        u += 1.0f;
                    if (v < 0)
                        v += 1.0f;
                    *p++ = 0x4a000000 | (*(int *)&u >> 8);
                    *p++ = 0x4b000000 | (*(int *)&v >> 8);
                }
                if (g->flags & 1)
                    *p++ = g_mapManager.ColourCommand();
                else
                    *p++ = 0x5cffffff;
                for (j = 0; j < m->count; j++) {
                    Piece *pc = m->piece[j];
                    if (pc->tex) {
                        if (pc->tex != lastTex) {
                            p = WriteTextureSelect((void *)pc->tex, p);
                            *p++ = 0x1e000001;
                            lastTex = pc->tex;
                        }
                    } else {
                        *p++ = 0x1e000000;
                    }
                    f_02b854(reflect, buf, p, (char *)pc + pc->data * 16 + 96, &buf, &p);
                }
            }
        }
        c += step;
    }
    if (g_mapReflect.drawRing)
        GE_CALL(p, (int)&g_reflectionRingList);
    *p++ = 0xc9000100;
    *p++ = 0x9b000001;
    *p++ = 0xe9000000;
    *p++ = 0x20000001;
    PopTransform();
    return p;
}

/* @implements 0x02c650 us _ZN10MapReflectC2Ev
   WHAT IT DOES: Sets the reflection settings to their defaults (the base object constructor;
   the same body as the complete object constructor that follows).
   HOW: the word cleared by name on the global settings (0x23ff70) is g_mapReflect + 116. The
   fields from setAtStart136 on are set in address order, then that word, then drawMirrored: the scheduler issues
   the last user of each register (setAtStart152, setAtStart160, setAtStart108, setAtStart112, clearedAtStart116, and drawMirrored for the object itself)
   ahead of the others, which gives retail's order.
   WAITS: no */
MapReflect::MapReflect()
{
    w = 180;
    h = 38;
    y = 10;
    pitch = -6.0f;
    nearDistance = 0.9f;
    farDistance = 2000.0f;
    fov = 45.0f;
    lift = 0;
    aspect = 0.9f;
    depth = 300;
    setAtStart52 = 64;
    setAtStart56 = 64;
    textureFov = 100.0f;
    textureNear = 1.0f;
    textureFar = 4000.0f;
    textureClipPush = 0.9f;
    textureScale = 1.0f;
    ringAlpha = 255;
    ringInnerRadius = 28.0f;
    drawRing = 1;
    setAtStart96 = 1000.0f;
    maskMode = 0;
    texBiasOn = 0;
    texBias = 0;
    setAtStart136 = 10;
    clearedAtStart140 = 0;
    setAtStart144 = 11;
    clearedAtStart148 = 0;
    setAtStart152 = 10;
    clearedAtStart156 = 0;
    setAtStart160 = 11;
    clearedAtStart164 = 0;
    viewDistance = 1.0f;
    clearedAtStart104 = 0;
    setAtStart108 = 1.0f;
    setAtStart112 = -1.0f;
    g_mapReflect.clearedAtStart116 = 0;
    drawMirrored = 0;
}

/* @implements 0x02c760 us _ZN10MapReflectC1Ev
   WHAT IT DOES: The complete object constructor: the same defaults as above. */

/* @implements 0x02c870 us SelectReflectionScenery
   WHAT IT DOES: Points the reflection settings at the Mountain_N record of the course table
   (the reflected scenery). */
extern "C" void SelectReflectionScenery(void)
{
    MapReflect *m = &g_mapReflect;
    Rec r;
    const char *n = "Mountain_N";
    if (n)
        r.rec = DataBaseLookup(&g_courseDataBase, n, 0, g_courseDataBase.index, g_courseDataBase.count);
    else
        r.rec = 0;
    m->scenery = r;
}

MapReflect g_mapReflect;

/* @implements 0x02c8d8 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global reflection settings at start up. */
/* @implements 0x02c91c us _GLOBAL__I
   WHAT IT DOES: Runs the above at start up. */
