/* Fireworks.h: the fireworks over the course (an event of type 32): sixteen shells, each a ball of
 * sparks that drift out and fall while they fade from one colour to another. */
#ifndef RACE_FIREWORKS_H
#define RACE_FIREWORKS_H

#include "race/CourseModel.h"
#include "race/CurveTable.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CView CView;             /* system/CameraView.h */

enum { FIREWORK_SHELLS = 16, FIREWORK_RINGS = 4, FIREWORK_COLS = 28 };

typedef struct FireworkSpark {
    Vec4 pos;
    Vec4 vel;
} FireworkSpark;
RR_SIZE32(FireworkSpark, 0x20);

typedef struct FireworkShell {
    int32_t life;               /* frames to the burst */
    float age;                  /* how far through the burst, 0..1 */
    Vec4 pos;                   /* where it bursts */
    int32_t palette;            /* which pair of colours */
    float size;
    float duration;             /* of the burst, in entries of a curve table */
    float col[3];               /* its colour this frame */
    FireworkSpark spark[FIREWORK_RINGS][FIREWORK_COLS];
} FireworkShell;

typedef float (*FireworkCurveFn)(float x);

typedef struct FireworkSetup {
    float tableLen;             /* entries of a curve table */
    float speed;                /* of the sparks; thousands */
    float sphereScale;
    int32_t maxDelay;           /* frames before a shell bursts, at most */
    int32_t cols, rings;
    float unused24;
    float rangeY;               /* how far from the middle they burst: up and down, */
    float rangeXZ;              /* and across */
    int32_t frozen;             /* a replay is held */
    int32_t visible;
    float unused44, unused48;
    float lowest;
    float bigChance;            /* that a shell is 1.3 times the size */
    float fadeRate;
    int32_t useTable;           /* the curves are read from the tables */
    float unused80;
    int32_t unused84;
    float unused88;
    int32_t infoIndex;          /* always 0: which shell's texture, see Fireworks.texture */
    uint8_t *table[4];
    GfxColor glow;              /* the sum of the shells' colours, which lights the smoke */
    FireworkCurveFn curve[4];
} FireworkSetup;

typedef struct Fireworks {
    CInfo *texture;             /* of a spark */
    FireworkShell shell[FIREWORK_SHELLS];
    GfxVtx vtx[4];              /* a spark's quad */
    FireworkSetup cfg;
} Fireworks;

/* A curve through four points (the original finds them by the names of its curve functions). */
typedef Curve BurstCurve;           /* race/CurveTable.h, which also has the table itself */

extern Fireworks g_effectMgr;

void FireworksSetup(Fireworks *m, CourseModel *model);  /* model: the event's; its texture is used */
void FreeCurveTables(Fireworks *m, void *owner);        /* also under the name FireworksFree */
void MakeCurveTables(Fireworks *m);
float CurveValueAt(Fireworks *m, int32_t i, float x);
const BurstCurve *ResponseCurveAddress(Fireworks *m, int32_t i);
void SetSparkQuadCorners(Fireworks *m, float v);
void WriteSparkRenderState(Fireworks *m, GfxList *l);
void ReadyShell(Fireworks *m, FireworkShell *b);
void WriteShellColour(Fireworks *m, FireworkShell *b, GfxList *l);
void FireworksDraw(Fireworks *m, GfxList *l, CView *view, float x, float y, float z);

#endif
