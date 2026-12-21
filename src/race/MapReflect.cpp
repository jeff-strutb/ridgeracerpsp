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
    int m0;
    int m4;
    int count;
    int m12[3];
    int *index;
};
extern CTable g_courseDataBase;
extern "C" char *DataBaseLookup(CTable *t, const char *key, int i, int *index, int count)
    __asm__("_ZN2DB9CDataBase6LookupEPKciPij");

/* A record found in a database table. */
struct Rec {
    char *rec;
    int m4;
};

/* The reflection settings. */
class MapReflect {
public:
    MapReflect();
    Rec scenery;        /* the reflected scenery's record */
    int m8;
    int m12;
    int m16;
    int m20;
    float m24;
    float m28;
    float m32;
    float m36;
    int m40;
    float m44;
    int m48;
    int m52;
    int m56;
    int m60;
    float m64;
    float m68;
    float m72;
    float m76;
    float m80;
    int m84;
    float m88;
    int m92;
    float m96;
    float m100;
    int m104;
    float m108;
    float m112;
    void *m116;         /* cleared on the global settings by the constructor */
    int m120;
    int m124;
    int m128;
    int m132;
    int m136;
    int m140;
    int m144;
    int m148;
    int m152;
    int m156;
    int m160;
    int m164;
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
extern RingList D_23fbb0;

/* @draft 0x02bbc0 us BuildReflectionRing
   WHAT IT DOES: Builds the ring display list once per course: render state (blending on,
   depth test off, through mode 16 bit positions with 32 bit colour), then a triangle strip
   ring round the centre of a 64 x 64 texture, from radius 33 at the settings' alpha out to the
   settings' inner radius at half alpha.
   HOW: the commands name the global list (retail stores the first through the symbol's own high
   half), the vertices go through a pointer to it. The centre 32.0 is a local of the loop: loop.c
   hoists the constants in body order (33, 32, 1/32, pi).
   DIFFERS: 30 words, all in the opening: retail keeps the list's own address as the base of the
   stores, here the base is the address of the first vertex (list + 52), which renames the
   constants' registers. */
void BuildReflectionRing(void)
{
    int a = (int)D_23fbb0.v;

    D_23fbb0.cmd[0] = 0x21000001;
    D_23fbb0.cmd[1] = 0xe0000000;
    D_23fbb0.cmd[2] = 0xdf00006a;
    D_23fbb0.cmd[3] = 0x23000000;
    D_23fbb0.cmd[4] = 0x1d000000;
    D_23fbb0.cmd[5] = 0x22000000;
    D_23fbb0.cmd[6] = 0x17000000;
    D_23fbb0.cmd[7] = 0x1e000000;
    D_23fbb0.cmd[8] = 0x1280011c;
    D_23fbb0.cmd[9] = ((a >> 24) & 0xf) << 16 | 0x10000000;
    D_23fbb0.cmd[10] = (a & 0xffffff) | 0x01000000;
    D_23fbb0.cmd[11] = 0x04040042;
    D_23fbb0.cmd[12] = 0x0b000000;
    RingList *l = &D_23fbb0;
    for (int i = 0; i < 33; i++) {
        float r0 = 33.0f;
        float c = 32.0f;
        float r1 = g_mapReflect.m88;
        float t = (float)i / 32.0f * 2.0f * 3.24159f;
        RingVert *v = &l->v[i * 2];
        v[0].x = (int)(cosf(t) * r0 + c);
        v[0].y = (int)(sinf(t) * r0 + c);
        v[0].z = 0;
        v[0].r = 255;
        v[0].g = 255;
        v[0].b = 255;
        v[0].a = g_mapReflect.m84;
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
    int m0;
    int m4;
    ObjList *lists[1];
};
struct ObjGroup {
    int m0;
    unsigned int flags;
    int m8;
    int m12;
    ObjLists *objs;
    int m20[11];
};
struct ModelData {
    int m0;
    ObjGroup *group;
};
extern ModelData D_23f790;

/* The course colour: green and blue (the red comes from the map manager). */
struct CourseColor {
    int m0;
    float g;
    float b;
};
extern CourseColor D_23f9a0;

/* The map manager (src/race/MapManager.cpp): the course red and its frame counter. */
extern char g_mapManager[];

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
    void *tex;
    int m4;
    int m8;
    unsigned short data;
};

/* A mesh: its display list, its scroll setting and its pieces. */
struct Mesh {
    unsigned int list;
    Scroll *scroll;
    int m8;
    unsigned int count;
    Piece *piece[1];
};

/* A 4 x 3 texture matrix: read as raw words, its translation written as floats. */
union TexMtx {
    unsigned int w[12];
    float f[12];
};

/* The two texture matrices the reflection uses. */
extern TexMtx D_1d1a1c;
extern TexMtx D_1d1a4c;

struct Vec4 {
    float x, y, z, w;
};

/* Reads a float's bits. */
static inline int FloatBits(float f)
{
    union {
        float f;
        int i;
    } u;
    u.f = f;
    return u.i;
}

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
   Remaining difference: 1924 bytes against 2180. The two matrix uploads are still merged into
   one by cross jumping, where retail keeps both (its two arms use different registers).
   WAITS: no
   entry: the course part, the view, the list's end; exit: the new end */
extern "C" unsigned int *DrawReflectedCourse(char *part, Vec4 *view, unsigned int *p)
{
    Vec4 pos;
    void *buf = f_021b38(0x30000);
    TexMtx *tm;
    unsigned short *c;
    int lastTex, group, reflect, step;

    PushTransform();
    tm = (TexMtx *)((int)&D_1d1a1c | 0x40000000);
    tm->f[10] = 0.0f;
    pos = *view;
    tm->f[9] = pos.x * g_mapReflect.m80;
    pos = *view;
    tm->f[11] = pos.z * g_mapReflect.m80;
    *p++ = 0xc9010100;
    *p++ = 0x18000000;
    *p++ = 0x19000000;
    *p++ = 0x1a000000;
    *p++ = 0x1b000000;
    c = (unsigned short *)(part + 20);
    lastTex = -1;
    group = -1;
    reflect = 0;
    if (g_mapReflect.m60 == 3) {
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
                TEX_MATRIX(p, D_1d1a1c);
                reflect = 1;
                break;
            case 2:
                *p++ = 0xe7000000;
                *p++ = 0x1f000000;
                *p++ = 0x23000001;
                TEX_MATRIX(p, D_1d1a4c);
                reflect = 0;
                break;
            }
        } else {
            ObjGroup *g = &D_23f790.group[group];
            ObjList *ol = g->objs->lists[*c];
            unsigned int i, j;
            for (i = 0; i < ol->count; i++) {
                Mesh *m = ol->mesh[i];
                Scroll *s = m->scroll;
                GE_CALL(p, m->list);
                if (s == 0) {
                    *p++ = 0x4a000000;
                    *p++ = 0x4b000000;
                } else if (s->kind == 1) {
                    int frame = *(int *)(g_mapManager + 13004);
                    float u = s->u * (float)(frame / (int)s->uFrames);
                    float v = s->v * (float)(frame / (int)s->vFrames);
                    u -= floorf(u);
                    v -= floorf(v);
                    if (u < 0)
                        u += 1.0f;
                    if (v < 0)
                        v += 1.0f;
                    *p++ = (FloatBits(u) >> 8) | 0x4a000000;
                    *p++ = (FloatBits(v) >> 8) | 0x4b000000;
                }
                if (g->flags & 1) {
                    int r = (int)(*(float *)(g_mapManager + 12672) * 255.0f);
                    int gr = (int)(D_23f9a0.g * 255.0f);
                    int b = (int)(D_23f9a0.b * 255.0f);
                    *p++ = (r | gr << 8 | b << 16) | 0x5c000000;
                } else {
                    *p++ = 0x5cffffff;
                }
                for (j = 0; j < m->count; j++) {
                    Piece *pc = m->piece[j];
                    if (pc->tex == 0) {
                        *p++ = 0x1e000000;
                    } else if ((int)pc->tex != lastTex) {
                        p = WriteTextureSelect(pc->tex, p);
                        *p++ = 0x1e000001;
                        lastTex = (int)pc->tex;
                    }
                    f_02b854(reflect, buf, p, (char *)pc + pc->data * 16 + 96, &buf, &p);
                }
            }
        }
        c += step;
    }
    if (g_mapReflect.m92)
        GE_CALL(p, (int)&D_23fbb0);
    *p++ = 0xc9000100;
    *p++ = 0x9b000001;
    *p++ = 0xe9000000;
    *p++ = 0x20000001;
    PopTransform();
    return p;
}

/* @draft 0x02c650 us _ZN10MapReflectC2Ev
   WHAT IT DOES: Sets the reflection settings to their defaults (the base object constructor;
   the same body as the complete object constructor that follows). The values that reset the
   running state come after the shared state is cleared.
   The word cleared by name on the global settings (0x23ff70) is g_mapReflect + 116.
   DIFFERS: 12 words, the order of the last stores: retail keeps the source's order from m108 on,
   here m100 and m104 are issued ahead of m160. */
MapReflect::MapReflect()
{
    m12 = 180;
    m16 = 38;
    m20 = 10;
    m24 = -6.0f;
    m28 = 0.9f;
    m32 = 2000.0f;
    m36 = 45.0f;
    m40 = 0;
    m44 = 0.9f;
    m48 = 300;
    m52 = 64;
    m56 = 64;
    m64 = 100.0f;
    m68 = 1.0f;
    m72 = 4000.0f;
    m76 = 0.9f;
    m80 = 1.0f;
    m84 = 255;
    m88 = 28.0f;
    m92 = 1;
    m96 = 1000.0f;
    m60 = 0;
    m124 = 0;
    m128 = 0;
    m136 = 10;
    m152 = 10;
    m160 = 11;
    m108 = 1.0f;
    m112 = -1.0f;
    g_mapReflect.m116 = 0;
    m8 = 0;
    m140 = 0;
    m144 = 11;
    m148 = 0;
    m156 = 0;
    m164 = 0;
    m100 = 1.0f;
    m104 = 0;
}

/* @draft 0x02c760 us _ZN10MapReflectC1Ev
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
