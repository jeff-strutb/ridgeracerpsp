/* The course lighting object file (retail 0x02c93c to 0x02db68). Reflection mapping of the
   reflective course meshes on the vector unit (each vertex gets sphere map coordinates from
   the camera position and its normal), and the light the course casts on a car: the car's
   position is looked up in two sets of shadow polygons, whose vertex colours give the light
   intensity there, and the course's light colours are blended from it into the packed
   ambient, diffuse and specular colours the car is drawn with. */

#include <math.h>

void SaveVfpuMatrices(void *);
void RestoreVfpuMatrices(const void *);

extern "C" {
extern "C" int puts(const char *s);
void DebugPrint(void *buf, int size, int x, int y, int color, const char *fmt, ...);
}

/* The vector unit code is written in assembly with the assembler's reordering off. */
#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* A colour with its alpha. */
struct Colour4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* A position of three floats. */
struct Pos3 {
    float x, y, z;
};

extern "C" Vec4 *Vec3Scale(Vec4 *d, const Vec4 *a, float s);

/* The camera position (x, y, z) and, in w, the reflection's horizontal turn. */
extern Vec4 g_reflectEye;
extern float g_reflectTurn;

/* Constants for the reflection: 0, 0.5, 1 and 2. */
extern Vec4 kReflectMapConstants;

/* The map manager's lighting setup (src/race/MapManager.cpp: the motion system at +12512). */
struct LightSetup {
    char p0[32];
    Vec4 diffuse;
    Vec4 diffDir;
    Vec4 shadowDir;
    Vec4 mapDiffuse;
    Vec4 ambient;
    Vec4 mapSpecular;
    Vec4 specular;
    char p144[144];
    Colour4 shadow;
    float floor;
    char p308[28];
    Vec4 dir;
    char p352[8];
    float shadowLo, shadowHi;
    float specLo, specHi;
};
struct MapMgr {
    char p0[12248];
    int length;
    char p12252[260];
    LightSetup light;
};
extern MapMgr g_mapManager;
/* The manager a lighting setup belongs to. */
static inline MapMgr *ManagerOf(LightSetup *light)
{
    return (MapMgr *)((char *)light - 12512);
}
extern char g_debugText[];
extern "C" float MapEnvFogAt(LightSetup *l, float dir, float n) __asm__("_ZN3Map7CMapEnv5FogAt");

/* A smooth step from 0 at lo to 1 at hi. */
static inline float Smooth(float x, float lo, float hi)
{
    float t;
    if (x <= lo)
        return 0;
    if (hi <= x)
        return 1.0f;
    t = (x - lo) / (hi - lo);
    return t * -2.0f * t * t + t * 3.0f * t;
}

/* @implements 0x02c93c us SetReflectionTurn
   WHAT IT DOES: Sets the reflection's horizontal turn from an angle in radians (as a fraction
   of a full turn, which moves the reflection texture sideways). */
extern "C" void SetReflectionTurn(float angle)
{
    g_reflectTurn = angle / 3.14159f * 0.5f;
}

/* @implements 0x02c960 us SetReflectionEye
   WHAT IT DOES: Records the camera position the reflections are computed from. */
extern "C" void SetReflectionEye(float *pos)
{
    g_reflectEye.x = pos[0];
    g_reflectEye.y = pos[1];
    g_reflectEye.z = pos[2];
}

/* A source vertex (colour, normal, position) and the vertex written for the GE (sphere map
   coordinates, colour, position). */
struct SrcVert {
    unsigned int color;
    float nx, ny, nz;
    float x, y, z;
};
struct EnvVert {
    float u, v;
    unsigned int color;
    float x, y, z;
};

/* The sphere map coordinates of a batch of vertices on the vector unit, with the camera
   position in C730 and the constants in C720. Each vertex has a matrix R (0, 2 or 4), the next
   matrix T for its temporaries, and its index K in the batch; every step is done for the whole
   batch before the next one. %[in] is the source vertex, %[out] the vertex written. */
/* The vertex's position (CR00). */
#define ENV_POS(R, T, K) \
    "lv.s S" #R "00, 16+28*" #K "(%[in])\n\t" \
    "lv.s S" #R "01, 20+28*" #K "(%[in])\n\t" \
    "lv.s S" #R "02, 24+28*" #K "(%[in])\n\t"
/* Its normal (CR10). */
#define ENV_NORMAL(R, T, K) \
    "lv.s S" #R "10, 4+28*" #K "(%[in])\n\t" \
    "lv.s S" #R "11, 8+28*" #K "(%[in])\n\t" \
    "lv.s S" #R "12, 12+28*" #K "(%[in])\n\t"
/* The direction to the camera. */
#define ENV_TO_EYE(R, T, K) \
    "vsub.t C" #R "00, C730, C" #R "00\n\t"
/* Its length, inverted, and the unit direction. */
#define ENV_LEN2(R, T, K) \
    "vdot.t S" #T "30, C" #R "00, C" #R "00\n\t"
#define ENV_INV(R, T, K) \
    "vrsq.s S" #T "30, S" #T "30\n\t"
#define ENV_UNIT(R, T, K) \
    "vscl.t C" #R "00, C" #R "00, S" #T "30\n\t"
/* The direction reflected about the normal: 2 (d . n) n - d. */
#define ENV_DOT(R, T, K) \
    "vdot.t S" #T "30, C" #R "00, C" #R "10\n\t"
#define ENV_SCALE(R, T, K) \
    "vscl.t C" #T "20, C" #R "10, S" #T "30\n\t"
#define ENV_TWICE(R, T, K) \
    "vadd.t C" #T "20, C" #T "20, C" #T "20\n\t"
#define ENV_REFLECT(R, T, K) \
    "vsub.t C" #R "20, C" #T "20, C" #R "00\n\t"
/* V is half of one minus the height. */
#define ENV_DOWN(R, T, K) \
    "vneg.s S" #R "21, S" #R "21\n\t"
#define ENV_V_HALF(R, T, K) \
    "vmul.s S" #R "31, S" #R "21, S721\n\t"
#define ENV_V(R, T, K) \
    "vadd.s S" #R "31, S" #R "31, S721\n\t"
/* The horizontal direction, bent towards the viewer. */
#define ENV_FLAT(R, T, K) \
    "vadd.s S" #R "21, S" #R "22, S720\n\t"
#define ENV_FLAT_LEN2(R, T, K) \
    "vdot.p S" #T "32, C" #R "20, C" #R "20\n\t"
#define ENV_FLAT_INV(R, T, K) \
    "vrsq.s S" #T "32, S" #T "32\n\t"
#define ENV_FLAT_UNIT(R, T, K) \
    "vscl.p C" #R "20, C" #R "20, S" #T "32\n\t"
#define ENV_BEND(R, T, K) \
    "vadd.s S" #R "21, S" #R "21, S723\n\t"
/* U is half of one plus its sine, plus the turn. */
#define ENV_U_SIN(R, T, K) \
    "vmul.s S" #R "30, S" #T "32, S" #R "20\n\t"
#define ENV_U_HALF(R, T, K) \
    "vmul.s S" #R "30, S" #R "30, S721\n\t"
#define ENV_U_MID(R, T, K) \
    "vadd.s S" #R "30, S" #R "30, S721\n\t"
#define ENV_U_TURN(R, T, K) \
    "vadd.s S" #R "30, S" #R "30, S733\n\t"
/* The coordinates into the written vertex. */
#define ENV_STORE(R, T, K) \
    "sv.s S" #R "30, 24*" #K "(%[out])\n\t" \
    "sv.s S" #R "31, 4+24*" #K "(%[out])\n\t"

#define ENV_EACH1(STEP) STEP(0, 1, 0)
#define ENV_EACH2(STEP) STEP(0, 1, 0) STEP(2, 3, 1)
#define ENV_EACH3(STEP) STEP(0, 1, 0) STEP(2, 3, 1) STEP(4, 5, 2)

/* All the steps after the loads. */
#define ENV_STEPS(EACH)                                                                    \
    EACH(ENV_LEN2) EACH(ENV_INV) EACH(ENV_UNIT) EACH(ENV_DOT) EACH(ENV_SCALE)              \
    EACH(ENV_TWICE) EACH(ENV_REFLECT) EACH(ENV_DOWN) EACH(ENV_V_HALF) EACH(ENV_V)          \
    EACH(ENV_FLAT) EACH(ENV_FLAT_LEN2) EACH(ENV_FLAT_INV) EACH(ENV_FLAT_UNIT)              \
    EACH(ENV_BEND) EACH(ENV_FLAT_LEN2) EACH(ENV_FLAT_INV) EACH(ENV_U_SIN)                  \
    EACH(ENV_U_HALF) EACH(ENV_U_MID) EACH(ENV_U_TURN) EACH(ENV_STORE)

/* Copies a vertex's colour and position after its sphere map coordinates. */
static inline void EnvCopy(EnvVert *d, SrcVert *s)
{
    d->color = s->color;
    d->x = s->x;
    d->y = s->y;
    d->z = s->z;
}

/* @implements 0x02c984 us WriteReflectedMesh
   WHAT IT DOES: Converts a reflective mesh's display list for reflection mapping. It copies
   the list's first three commands, sets a vertex type of float texture coordinates, 32 bit
   colour and float positions, then for each triangle strip of the source (base, vertex
   address and draw commands; a vertex type command there is reported as an error) writes the
   vertex address of a new vertex buffer and the strip's draw command, and fills the buffer:
   each vertex gets sphere map coordinates from the camera position and its normal (three, two
   or one vertex at a time on the vector unit), then its colour and position. Ends the new
   list with a return and hands back the ends of the vertex buffer and of the list. The
   vector unit registers are saved around it.
   HOW: the vector unit code does each step for the whole batch; the two pointers are stepped in
   place after each vertex copy, so the arms end alike and the compiler joins them.
   The vector unit code names the vertices it reads and writes as operands instead of being
   volatile, so the count may be taken down across it. The masked count is a value of its own,
   copied into the loop's counter. */
extern "C" void WriteReflectedMesh(EnvVert *out, unsigned int *dl, unsigned int *src, EnvVert **outEnd,
                         unsigned int **dlEnd)
{
    char save[192];
    unsigned int base, next;

    SaveVfpuMatrices(save);
    __asm__ volatile(VFPU_BEGIN "lv.q C730, %0\n\tlv.q C720, %1" VFPU_END
                     : : "m"(g_reflectEye), "m"(kReflectMapConstants));
    *dl++ = *src++;
    *dl++ = *src++;
    *dl++ = *src;
    src += 2;
    *dl++ = 0x1200019f;
    base = *src;
    do {
        unsigned int vaddr;
        unsigned int count;
        SrcVert *v;

        if ((base & 0xff000000) == 0x12000000) {
            puts("Vetex Format Error!!");
            base = *src;
        }
        src++;
        vaddr = *src++;
        count = *src++;
        v = (SrcVert *)(((base & 0xff0000) << 8) | (vaddr & 0xffffff));
        *dl++ = (((int)out >> 24) & 0xf) << 16 | 0x10000000;
        *dl++ = ((int)out & 0xffffff) | 0x01000000;
        unsigned int left = count & 0xff;
        *dl++ = left | 0x04040000;
        int n = left;
        do {
            if (n >= 4) {
                __asm__(VFPU_BEGIN ENV_EACH3(ENV_POS) ENV_EACH3(ENV_TO_EYE)
                        ENV_EACH3(ENV_NORMAL) ENV_STEPS(ENV_EACH3) VFPU_END
                        : "=m"(out[0]), "=m"(out[1]), "=m"(out[2])
                        : [in] "r"(v), [out] "r"(out), "m"(v[0]), "m"(v[1]), "m"(v[2]));
                n -= 3;
                EnvCopy(out, v);
                v++;
                out++;
                EnvCopy(out, v);
                v++;
                out++;
                EnvCopy(out, v);
                v++;
                out++;
            } else if (n >= 3) {
                __asm__(VFPU_BEGIN ENV_EACH2(ENV_POS) ENV_EACH2(ENV_NORMAL)
                        ENV_EACH2(ENV_TO_EYE) ENV_STEPS(ENV_EACH2) VFPU_END
                        : "=m"(out[0]), "=m"(out[1])
                        : [in] "r"(v), [out] "r"(out), "m"(v[0]), "m"(v[1]));
                n -= 2;
                EnvCopy(out, v);
                v++;
                out++;
                EnvCopy(out, v);
                v++;
                out++;
            } else {
                __asm__(VFPU_BEGIN ENV_EACH1(ENV_POS) ENV_EACH1(ENV_NORMAL)
                        ENV_EACH1(ENV_TO_EYE) ENV_STEPS(ENV_EACH1) VFPU_END
                        : "=m"(out[0])
                        : [in] "r"(v), [out] "r"(out), "m"(v[0]));
                n -= 1;
                EnvCopy(out, v);
                v++;
                out++;
            }
        } while (n);
        next = *src;
        base = next;
    } while ((next >> 24) != 0x0b);
    *dl++ = 0x0b000000;
    *outEnd = out;
    *dlEnd = dl;
    RestoreVfpuMatrices((const void *)save);
}

/* A set of shadow polygons (another object file's class): loaded from course data, freed, and
   searched for the polygons under a point. */
extern "C" {
void PolyTreeLoad(void *set, void *data);
void PolyTreeFree(void *set);
int PolyTreeGather(void *set, void **found, int max, float x, float z);
}
struct PolySet {
    PolySet()
    {
        type = 0;
        data = 0;
        header = 0;
        node = 0;
        block = 0;
        ids = 0;
    }
    ~PolySet() { PolyTreeFree(this); }
    int type, data, header, node, block, ids;
};
struct ShadowSet : PolySet {
    ~ShadowSet() { PolyTreeFree(this); }
};

/* The light on the car: the two shadow polygon sets (the second holds the light intensity),
   then the colours worked out each frame. */
class MapLight {
public:
    MapLight() {}
    ShadowSet shadowSet;  /* the shadow polygons */
    ShadowSet lightSet;   /* the light polygons (their corner colours give the light) */
    char hasShadow;
    char hasLight;
    unsigned int colours[6];
    unsigned int shadowColour;
    Vec4 diffDir;
    float upX;
    float upY;
    float upZ;
    float upW;
    Vec4 shadowDir;
    int activeLights;
};

/* @implements 0x02cec4 us LoadLightPolygons
   WHAT IT DOES: Loads the course's two shadow polygon sets, when the course has them, and
   records which are present. */
extern "C" void LoadLightPolygons(MapLight *l, void *light, void *shadow)
{
    if (*(int *)light) {
        PolyTreeLoad(&l->lightSet, light);
        l->hasLight = 1;
    } else {
        l->hasLight = 0;
    }
    if (*(int *)shadow) {
        PolyTreeLoad(&l->shadowSet, shadow);
        l->hasShadow = 1;
    } else {
        l->hasShadow = 0;
    }
}

/* A shadow polygon: a triangle (or, with bit 0 of the flags, a parallelogram) on the ground
   given by a corner and two edges, its height, and a colour at each of its three corners. */
struct ShadowPoly {
    unsigned int flags;
    float x;
    float y;
    float z;
    float e1x, e1z;
    float e2x, e2z;
    unsigned char col[3][4];
};

/* Sets a colour to white and returns it. */
static inline Vec4 *White(Vec4 *c)
{
    c->w = 1.0f;
    c->z = 1.0f;
    c->y = 1.0f;
    c->x = 1.0f;
    return c;
}

/* @implements 0x02cf3c us LightAtPoint
   WHAT IT DOES: Works out the light at a point on the course. Of the light polygons under the
   point it takes the lowest one that contains it (points just outside an edge count while
   nothing has been found yet), blends the polygon's corner colours at the point, and returns
   that colour brightened towards white by one minus its alpha. Without light polygons, when
   none contains the point, or for a degenerate polygon (reported), the light is plain white.
   HOW: out->w = 1 is stored after the three blends: the constant 1.0 then outlives the 1 - a
   subtraction, which sched1 therefore issues after the three products.
   WAITS: no
   entry: light, output colour, point, size of the polygon list; exit: out */
extern "C" Vec4 *LightAtPoint(MapLight *l, Vec4 *out, Vec4 *pos, int max)
{
    float b[3];
    ShadowPoly *found[32];
    float best;
    int hit, n, i;

    if (!l->hasLight)
        return White(out);
    best = 10000000.0f;
    n = PolyTreeGather(&l->lightSet, (void **)found, max, pos->x, pos->z);
    hit = -1;
    for (i = 0; i < n; i++) {
        ShadowPoly *t = found[i];
        float e1x = t->e1x * 0.001f;
        float e1z = t->e1z * 0.001f;
        float e2x = t->e2x * 0.001f;
        float e2z = t->e2z * 0.001f;
        float dx = (pos->x - t->x) * 0.001f;
        float dz = (pos->z - t->z) * 0.001f;
        float d11 = e1x * e1x + e1z * e1z;
        float d22 = e2x * e2x + e2z * e2z;
        float d12 = e1x * e2x + e1z * e2z;
        float d1 = e1x * dx + e1z * dz;
        float d2 = e2x * dx + e2z * dz;
        float det = d11 * d22 - d12 * d12;
        float u = d22 * d1 - d12 * d2;
        float v = d11 * d2 - d12 * d1;
        int clamped;

        if (det == 0) {
            puts("Error!! Shadow Polygon det = 0");
            return White(out);
        }
        clamped = 0;
        if (9999999.0f < best) {
            if (u < 0 && det * -0.01f < u) {
                u = 0;
                clamped = 1;
            }
            if (v < 0 && det * -0.01f < v) {
                v = 0;
                clamped = 1;
            }
        }
        if (0 <= u && 0 <= v &&
            (((t->flags & 1) && u <= det && v <= det) || u + v <= det) && t->y < best) {
            if (!clamped)
                best = t->y;
            hit = i;
            b[1] = u / det;
            if (b[1] < 0)
                b[1] = 0;
            b[2] = v / det;
            if (b[2] < 0)
                b[2] = 0;
            b[0] = 1.0f - b[1] - b[2];
        }
    }
    if (hit < 0)
        return White(out);
    {
        ShadowPoly *t = found[hit];
        float a;
        out->x = (b[0] * t->col[0][0] + b[1] * t->col[1][0] + b[2] * t->col[2][0]) * (1.0f / 255.0f);
        out->y = (b[0] * t->col[0][1] + b[1] * t->col[1][1] + b[2] * t->col[2][1]) * (1.0f / 255.0f);
        out->z = (b[0] * t->col[0][2] + b[1] * t->col[1][2] + b[2] * t->col[2][2]) * (1.0f / 255.0f);
        a = (b[0] * t->col[0][3] + b[1] * t->col[1][3] + b[2] * t->col[2][3]) * (1.0f / 255.0f);
        out->x = (1.0f - a) + a * out->x;
        out->y = (1.0f - a) + a * out->y;
        out->z = (1.0f - a) + a * out->z;
        out->w = 1.0f;
    }
    return out;
}

/* @implements 0x02d370 us PackColour3
   WHAT IT DOES: Packs a colour of three components (0 to 1) into GE colour bytes. */
extern "C" unsigned int PackColour3(Vec4 *c)
{
    return (int)(c->x * 255.0f) | (int)(c->y * 255.0f) << 8 | (int)(c->z * 255.0f) << 16;
}

/* @implements 0x02d3bc us PackColour4
   WHAT IT DOES: Packs a colour of four components (0 to 1) into GE colour bytes. */
extern "C" unsigned int PackColour4(Colour4 *c)
{
    return (int)(c->x * 255.0f) | (int)(c->y * 255.0f) << 8 | (int)(c->z * 255.0f) << 16 |
           (int)(c->w * 255.0f) << 24;
}

/* @draft 0x02d420 us LightCar
   WHAT IT DOES: Works out the light on a car at the given position for this frame. It looks
   up the light colour 3000 units below the position, takes its brightness along the light
   direction, and from that the specular and shadow strengths (smooth steps between the
   course's limits). The course's ambient colour is tinted by the light, the diffuse colour
   tinted towards it, the specular colour scaled by the specular strength and the shadow
   alpha by the shadow strength. A direction rate from the motion system then splits each of
   ambient, diffuse and specular into two packed colours (for the two directions blended), and
   records which of them dominates. The values are printed to the (compiled out) debug
   text.
   HOW: the two copies into the light go through a pointer to the member (retail: 48(t9) for x,
   then 4, 8 and 12 off the member's address).
   The point looked up is a three float position filled in ahead of the colour copies, and the
   direction is copied after the colours are tinted.
   The shadow colour is a type of its own (a colour with its alpha), so its copy and the
   others are apart for the scheduler.
   DIFFERS: 4 of 386 words, order only: retail loads and scales the shadow alpha one place ahead of
   the specular colour's blue, though it stores them in the order written here. */
extern "C" void LightCar(MapLight *l, Vec4 *pos, int max, float dir)
{
    MapMgr *mgr = &g_mapManager;
    LightSetup *ls = &mgr->light;
    Vec4 p = *pos;
    Vec4 amb, dif, spc;
    Colour4 shd;
    Vec4 r;
    float k, lit, spec, shadow, rate, rest;

    Pos3 q = { p.x, p.y - 3000.0f, p.z };
    Vec4 d, t0, t1, t2, t3, t4, t5;
    const Vec4 &ambient = mgr->light.ambient;
    amb = ambient;
    const Vec4 &diffuse = mgr->light.diffuse;
    dif = diffuse;
    const Vec4 &specular = mgr->light.specular;
    spc = specular;
    const Colour4 &shade = mgr->light.shadow;
    shd = shade;
    LightAtPoint(l, &r, (Vec4 *)&q, max);
    k = ls->floor;
    amb.x = amb.x * r.x;
    amb.y = amb.y * r.y;
    amb.z = amb.z * r.z;
    dif.x = dif.x * (r.x * (1.0f - k) + k);
    dif.y = dif.y * (r.y * (1.0f - k) + k);
    dif.z = dif.z * (r.z * (1.0f - k) + k);
    const Vec4 &lightDir = mgr->light.dir;
    d = lightDir;
    lit = r.x * d.x + r.y * d.y + r.z * d.z;
    spec = Smooth(lit, ls->specLo, ls->specHi);
    shadow = Smooth(lit, ls->shadowLo, ls->shadowHi);
    const Vec4 &first = ls->diffDir;
    l->diffDir = first;
    spc.x = spc.x * spec;
    spc.y = spc.y * spec;
    spc.z = spc.z * spec;
    shd.w = shd.w * shadow;
    l->upY = 1.0f;
    l->upX = 0;
    l->upZ = 0;
    const Vec4 &second = ls->shadowDir;
    l->shadowDir = second;
    l->shadowColour = PackColour4(&shd);
    rate = MapEnvFogAt(ls, dir, (float)ManagerOf(ls)->length);
    rest = 1.0f - rate;
    Vec3Scale(&t0, &amb, rest);
    Vec3Scale(&t1, &amb, rate);
    Vec3Scale(&t2, &dif, rest);
    Vec3Scale(&t3, &dif, rate);
    Vec3Scale(&t4, &spc, rest);
    Vec3Scale(&t5, &spc, rate);
    l->colours[0] = PackColour3(&t0) & 0xffffff;
    l->colours[2] = PackColour3(&t2) & 0xffffff;
    l->colours[4] = PackColour3(&t4) & 0xffffff;
    l->colours[1] = PackColour3(&t1) & 0xffffff;
    l->colours[3] = PackColour3(&t3) & 0xffffff;
    l->colours[5] = PackColour3(&t5) & 0xffffff;
    if (rate < 0.01f)
        l->activeLights = 1;
    else if (0.99f < rate)
        l->activeLights = 2;
    else
        l->activeLights = 3;
    DebugPrint(g_debugText, 1024, 32, 20, -1, "Intensity : %5.2f%5.2f%5.2f", r.x, r.y, r.z);
    DebugPrint(g_debugText, 1024, 32, 21, -1, "Lit       : %5.2f", lit);
    DebugPrint(g_debugText, 1024, 32, 22, -1, "Specular  : %5.2f", spec);
    DebugPrint(g_debugText, 1024, 32, 23, -1, "Shadow    : %5.2f", shadow);
    DebugPrint(g_debugText, 1024, 32, 24, -1, "DirRate   : %5.2f %d", rate, l->activeLights);
}

MapLight g_mapLight;

/* @implements 0x02da28 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the course light at start up (empty shadow polygon sets) and frees
   its shadow polygons at exit. */
/* @implements 0x02db28 us _GLOBAL__I
   WHAT IT DOES: Runs the start up half of the above. */
/* @implements 0x02db48 us _GLOBAL__D
   WHAT IT DOES: Runs the exit half of the above. */
