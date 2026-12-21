/* The car wheel effects object file (retail 0x100ef8 to 0x101998): the effects a race car
   throws from its wheels and exhaust as it drives. Tyre smoke puffs from the rear wheels on
   surfaces that smoke (or dust from the alternating rear wheel on surfaces that throw it),
   skid marks from the wheels that slide, exhaust puffs while the car revs on the grid, and
   the nitro and backfire flames by the car's boost state. The first bytes of the race car
   hold this file's per car state. */

struct Matrix;
void LoadTransform(const Matrix *);

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct Matrix {
    Vec4 r[4];
};

/* The car's tyre state: its direction of travel, each wheel's skid mark width and the
   surface type under each wheel. */
struct Tyres {
    char m0[64];
    float dir[3];
    char m76[212];
    float skidWidth[4];
    char m304[192];
    int surface[4];
};

/* A direction passed by value, its fourth word a plain zero. */
struct Dir {
    float x, y, z;
    int w;
};

extern "C" {
Vec4 *Vec3TransformPoint(Vec4 *d, const Vec4 *a);
float Vec3Dot(const Vec4 *a, const Vec4 *b);
}


/* A colour as a particle holds it. */
struct Colour {
    unsigned char r, g, b;
};

/* A smoke particle as the effects return it: its colour and alpha. */
struct Particle {
    char m0[4];
    Colour col;
    char m7[3];
    unsigned char a;
};

class CParticles {
public:
    void EmitSmoke(const Vec4 *pos, unsigned int color)
        __asm__("_ZN10CParticles9EmitSmokeEPK4Vec4i");
};

struct CarFxMgr;
extern "C" {
void CarEffectsThrowSparks(CarFxMgr *m, int i, float t);
void CarEffectsBackfire(CarFxMgr *m, int i);
void CarEffectsNitroOn(CarFxMgr *m, int i);
void CarEffectsSetNitroSize(CarFxMgr *m, int i, float s);
void CarEffectsNitroOff(CarFxMgr *m, int i);
}

/* The race effects: smoke particles first, the car flame effects at +44. */
class CRaceEffects {
public:
    Particle *f_031d90(int type, const Vec4 *pos, const Vec4 *vel);
    int f_031dac(int car, int wheel, const Vec4 *pos, Dir dir, float a, float b);
    void f_031dfc(int car, int wheel);

    CParticles *Particles() { return (CParticles *)m0; }
    CarFxMgr *fx() { return (CarFxMgr *)m44; }
    char m0[44];
    char m44[1];
};
extern CRaceEffects g_raceEffects;

/* What a surface throws up, one record per surface type: smoke, skid marks, nitro flames,
   dust. */
struct Surface {
    unsigned char smoke, skid, flame, dust;
};
extern Surface g_surfaceEffects[];

/* The tuning: the speed below which nothing is thrown, the slide above which the rear wheels
   smoke, the distance between smoke puffs and between dust puffs, the distance between
   exhaust puffs on the grid, and the slide above which a wheel leaves a skid mark. */
extern float g_wheelEffectMinSpeed;
extern float g_smokeMinSlide;
extern float g_smokePuffDistance;
extern float g_dustPuffDistance;
extern float g_exhaustPuffDistance;
extern float g_skidMinSlide;

/* The course light colour that tints the smoke, and where the course keeps it. */
struct Col3 {
    int r, g, b;
};
struct MapMgr {
    char p0[12824];
    Col3 smoke;
};
extern MapMgr g_mapManager;
extern Col3 g_smokeTint;

/* The parts of a race car this file reads and keeps. */
struct RaceCar {
    int m0;
    float slide[4];
    char puff[4];
    float dist[4];
    char m40;
    char m41[3];
    float dustDist;
    char dustWheel;
    char m49[3];
    float exhaustDist;
    unsigned char flameOn;
    unsigned char flameWait;
    char skid[4];
    short skidWait[4];
    char m70[10];
    int id;
    char m84[44];
    int onGrid;
    char m132[28];
    Vec4 vel;
    char m176[16];
    float speed;
    char m196[124];
    Vec4 wheel[4];
    char m384[192];
    Matrix mtx;
    char m640[1152];
    float boost;
    char m1796[268];
    float grip[4];
    float load[4];
    char m2096[12];
    int boostState;
    char m2112[8];
    int m2120;
    int flags;
    Tyres tyres;
};

/* Copies the smoke colour. */
static __inline__ void Copy(Col3 *d, const Col3 *s)
{
    *d = *s;
}

/* The nitro flames by the car's boost state: on for states 1 and 2, sized by the boost for
   state 3, off otherwise. */
#define FLAMES(c, idx)                                    \
    do {                                                  \
        if ((c)->boostState == 1)                         \
            CarEffectsNitroOn(g_raceEffects.fx(), idx);                 \
        else if ((c)->boostState == 2)                    \
            CarEffectsNitroOn(g_raceEffects.fx(), idx);                 \
        else if ((c)->boostState == 3)                    \
            CarEffectsSetNitroSize(g_raceEffects.fx(), idx, (c)->boost);     \
        else                                              \
            CarEffectsNitroOff(g_raceEffects.fx(), idx);                 \
    } while (0)

void ResetSmokeState(RaceCar *c);
void PuffBoostExhaust(RaceCar *c, unsigned int col);
void RearWheelSmoke(RaceCar *c, unsigned int col);
void SkidMarks(RaceCar *c, int idx, int all);
void Flames(RaceCar *c, int idx);

/* @implements 0x100ef8 us _Z17ResetWheelEffectsP7RaceCar
   WHAT IT DOES: Resets a car's wheel effects for a race: the smoke state, no skid marks, the
   flames off, and takes the course's smoke colour. */
void ResetWheelEffects(RaceCar *c)
{
    MapMgr *mm;
    int i;

    ResetSmokeState(c);
    for (i = 0; i < 4; i++) {
        c->skid[i] = 0;
        c->skidWait[i] = 0;
    }
    c->dustWheel = 0;
    mm = &g_mapManager;
    Copy(&g_smokeTint, &mm->smoke);
    c->flameWait = c->flameOn = 0;
}

/* @implements 0x100f78 us _Z16StepWheelEffectsP7RaceCariji
   WHAT IT DOES: One frame of a car's wheel effects. A car with the id 0x8001 only shows
   its flames. A car still on the grid revs (exhaust puffs) and leaves
   skid marks; otherwise each wheel's slide is its grip times its load, then come the smoke,
   the exhaust, the skid marks and the flames.
   The test is written !onGrid with the loop first: with the loop as the else arm, the onGrid
   jump entered the loop at its top, so loop.c put the pointer/counter setup ahead of the
   branch, live alongside onGrid's v0 (pointer v1, counter a2). As the fall-through arm the
   setup comes after the branch, as in retail. */
void StepWheelEffects(RaceCar *c, int idx, unsigned int col, int all)
{
    if (c->id == 0x8001) {
        FLAMES(c, idx);
        return;
    }
    if (!c->onGrid) {
        for (int i = 0; i < 4; i++)
            c->slide[i] = c->grip[i] * c->load[i];
        RearWheelSmoke(c, col);
        PuffBoostExhaust(c, col);
        SkidMarks(c, idx, all);
        Flames(c, idx);
    } else {
        SkidMarks(c, idx, all);
        PuffBoostExhaust(c, col);
    }
}

/* @implements 0x1010ac us _Z15ResetSmokeStateP7RaceCar
   WHAT IT DOES: Resets the smoke state: no puff on either rear wheel, the distances since
   the last smoke, dust and exhaust puffs at zero. */
void ResetSmokeState(RaceCar *c)
{
    int i;

    for (i = 2; i < 4; i++) {
        c->puff[i] = -1;
        c->dist[i] = 0;
    }
    c->m40 = 0;
    c->exhaustDist = 0;
    c->dustDist = 0;
}

/* The exhaust puff's offset from the car's centre. */
static const Vec4 kExhaustOffset = { 0.0f, -200.0f, 2500.0f, 0.0f };

/* Every 4500 units driven, puffs exhaust smoke 2500 units ahead of and 200 below the car's
   centre, in the given colour slightly darkened. */
#define EXHAUST(c, col)                                                          \
    do {                                                                         \
        (c)->exhaustDist += (c)->speed;                                          \
        if (g_exhaustPuffDistance <= (c)->exhaustDist) {                                      \
            (c)->exhaustDist = 0;                                                \
            off = kExhaustOffset;                                                      \
            LoadTransform(&(c)->mtx);                                                 \
            Vec3TransformPoint(&p, &off);                                                  \
            r = (unsigned int)(((unsigned char *)&col)[0] * 255) >> 8;           \
            g = (unsigned int)(((unsigned char *)&col)[1] * 255) >> 8;           \
            b = (unsigned int)(((unsigned char *)&col)[2] * 255) >> 8;           \
            if (r > 255)                                                         \
                r = 255;                                                         \
            if (g > 255)                                                         \
                g = 255;                                                         \
            if (b > 255)                                                         \
                b = 255;                                                         \
            q = (unsigned char *)&t;                                             \
            q[0] = r;                                                            \
            q[1] = g;                                                            \
            q[2] = b;                                                            \
            g_raceEffects.Particles()->EmitSmoke(&p, t);                               \
        }                                                                        \
    } while (0)

/* @draft 0x1010e4 us _Z16PuffBoostExhaustP7RaceCarj
   WHAT IT DOES: While the car is in state 1 with boost state 1 or 2, counts the distance
   driven and every 4500 units puffs exhaust smoke 2500 units ahead of and 200 below the
   car's centre, in the given colour slightly darkened.
   Remaining difference (10 words, scheduling): retail loads the offset constant's words in
   the order 0, 12, 8, 4 (stores 0, 12, 4, 8) with the distance clear after the address; here
   0, 12, 4, 8. */
void PuffBoostExhaust(RaceCar *c, unsigned int col)
{
    Vec4 p;
    Vec4 off;
    unsigned int t;
    unsigned char *q;
    unsigned int r, g, b;

    if (c->flags == 1) {
        if (c->boostState != 1) {
            if (c->boostState != 2)
                return;
        }
        EXHAUST(c, col);
    }
}

/* Sets a colour to another one (bytes or words) tinted by a third, each part up to 255. */
template <class T>
static inline void cwe01_Tint(unsigned char *d, const T *s, const unsigned char *tint)
{
    unsigned int r = (unsigned int)(s[0] * tint[0]) >> 8;
    unsigned int g = (unsigned int)(s[1] * tint[1]) >> 8;
    unsigned int b = (unsigned int)(s[2] * tint[2]) >> 8;

    if (r > 255)
        r = 255;
    if (g > 255)
        g = 255;
    if (b > 255)
        b = 255;
    d[0] = r;
    d[1] = g;
    d[2] = b;
}

/* The car's direction of travel, as the skid marks take it. */
static inline Dir cwe01_Heading(const RaceCar *c)
{
    Dir d = { c->tyres.dir[0], c->tyres.dir[1], c->tyres.dir[2], 0 };

    return d;
}

/* CarEffectsThrowSparks as Flames calls it: retail also leaves the mean load in the second
   float argument, which the function does not read. */
void cwe01_ThrowSparks(CarFxMgr *m, int i, float t, float load) __asm__("CarEffectsThrowSparks");

/* @draft 0x1011fc us _Z14RearWheelSmokeP7RaceCarj
   WHAT IT DOES: The rear wheels' smoke. On a smoking surface, while the car is fast enough
   and the wheel slides, a smoke puff in the course's smoke colour tinted by the given colour
   leaves the wheel every 3000 units. On a dusty surface, while the wheel has load, a dust puff
   leaves the two rear wheels in turn every 4000 units, fading in with speed (from 10 up over
   200 units).
   HOW: a wheel that may not smoke has its puff mark and distance reset, in one place for both
   kinds of surface; any other wheel adds the car's speed to its distance. Both kinds of puff
   go through one tint of the particle's colour, from the course's words or from its own bytes.
   WAITS: no
   entry: the car and the tint colour; exit: nothing
   Remaining difference (888 of 880 bytes): the -1 of the puff marks takes s8 here and the puff
   mark's address goes to the stack; retail keeps the address in s7 and builds the -1 at each use. */
void RearWheelSmoke(RaceCar *c, unsigned int col)
{
    const unsigned char *tint = (const unsigned char *)&col;
    const Tyres *t = &c->tyres;
    int i;

    for (i = 2; i < 4; i++) {
        const Surface *s = &g_surfaceEffects[t->surface[i]];

        if (s->smoke) {
            if (c->speed < g_wheelEffectMinSpeed || c->slide[i] < g_smokeMinSlide)
                goto idle;
            if (g_smokePuffDistance <= c->dist[i]) {
                c->puff[i] = 0;
                Particle *p = g_raceEffects.f_031d90(0, &c->wheel[i], &c->vel);
                cwe01_Tint(&p->col.r, &g_smokeTint.r, tint);
                if (c->puff[i])
                    p->a = 0x8f;
                else
                    p->a = 0xaf;
                c->dist[i] = 0;
            }
        } else if (s->dust) {
            if (c->load[i] == 0.0f)
                goto idle;
            if (g_dustPuffDistance <= c->dustDist) {
                c->puff[i] = 1;
                Particle *p = g_raceEffects.f_031d90(0, &c->wheel[2 + c->dustWheel], &c->vel);
                cwe01_Tint(&p->col.r, &p->col.r, tint);
                float f = (c->speed - 10.0f) / 200.0f;
                if (f < 0.0f)
                    f = 0.0f;
                else if (1.0f < f)
                    f = 1.0f;
                p->a = (int)(f * 255.0f);
                c->dustDist = 0;
                c->dustWheel = (c->dustWheel + 1) & 1;
            }
            c->dustDist += c->speed;
        }
        c->puff[i] = -1;
        c->dist[i] += c->speed;
        continue;
    idle:
        c->puff[i] = -1;
        c->dist[i] = 0;
    }
}

/* @draft 0x10156c us _Z9SkidMarksP7RaceCarii
   WHAT IT DOES: The skid marks. Each wheel (only the rear ones unless all is set) that slides
   more than the skid threshold on a surface that marks, while the car is fast enough and off
   the grid, extends its skid mark along the car's direction, its width from the wheel and its
   strength from the slide; a wheel that stops sliding ends its mark and waits 255 frames
   before it may start a new one.
   HOW: reads the wheel's surface first, then counts its wait down. The direction is passed by
   value from a function that returns it, so the argument's copy lies below the value itself on
   the stack.
   WAITS: no
   entry: the car, its index, and whether the front wheels mark too; exit: nothing
   Remaining difference (19 of 132 words): the strength stays in f13 throughout in retail, here
   it starts in f1; the heading's zero word is stored before its copy's; the arm for a mark that
   could not be fed comes first in retail. */
void SkidMarks(RaceCar *c, int idx, int all)
{
    Tyres *t = &c->tyres;
    int i;

    for (i = 0; i < 4; i++) {
        int surface = t->surface[i];

        if (--c->skidWait[i] < 0)
            c->skidWait[i] = 0;
        float s = c->slide[i];
        if (g_skidMinSlide < s && g_wheelEffectMinSpeed < c->speed && !c->onGrid && g_surfaceEffects[surface].skid &&
            (all || i >= 2) && c->skidWait[i] == 0) {
            s = (s - g_skidMinSlide) / (1.0f - g_skidMinSlide) * 0.7f;
            if (g_raceEffects.f_031dac(idx, i, &c->wheel[i], cwe01_Heading(c), t->skidWidth[i], s)) {
                c->skid[i] = 1;
            } else {
                c->skid[i] = 0;
                c->skidWait[i] = 255;
            }
        } else {
            if (c->skid[i]) {
                g_raceEffects.f_031dfc(idx, i);
                c->skidWait[i] = 255;
            }
            c->skid[i] = 0;
        }
    }
}

/* The up direction. */
static const Vec4 D_1b0590 = { 0.0f, 1.0f, 0.0f, 0.0f };

/* @draft 0x10177c us _Z6FlamesP7RaceCari
   WHAT IT DOES: The flames. A car that has finished (and is not set to keep them) gets the
   finish flames; then the nitro flames by the boost state. When both rear wheels are on a
   surface that allows it, the car is fast and level and the mean load on the rear wheels is
   above 0.8, a burst of sparks of up to 50 frames is thrown once 60 quiet frames have passed,
   at the balance of the two loads; any other frame counts quiet frames.
   HOW: each test that fails goes to the quiet frame's count; the sum and the mean of the loads
   are set on the way.
   WAITS: no
   entry: the car and its index; exit: nothing
   Remaining difference (536 of 540 bytes): retail loads the 0.5 of the mean between the sum and
   its test against zero, here it is after the compare, which saves a nop; the zero and the rear
   load have f0 and f1 swapped. */
void Flames(RaceCar *c, int idx)
{
    const Matrix *m = &c->mtx;
    const Tyres *t;
    float left, sum, mean;

    if (c->m2120 && !(c->flags & 2))
        CarEffectsBackfire(g_raceEffects.fx(), idx);
    FLAMES(c, idx);
    t = &c->tyres;
    int leftSurface = t->surface[2];
    int rightSurface = t->surface[3];
    if (g_surfaceEffects[leftSurface].flame && g_surfaceEffects[rightSurface].flame) {
        if (c->load[3] < 0.8f && c->load[2] < 0.8f)
            goto quiet;
        if (c->speed < g_wheelEffectMinSpeed)
            goto quiet;
        if (Vec3Dot(&D_1b0590, &m->r[1]) < 0.998f)
            goto quiet;
        left = c->load[2];
        sum = c->load[3] + left;
        mean = sum * 0.5f;
        if (sum == 0.0f)
            goto quiet;
        if (0.8f < mean && c->flameOn < 50 && c->flameWait >= 60) {
            cwe01_ThrowSparks(g_raceEffects.fx(), idx, c->load[3] / sum, mean);
            c->flameOn++;
            return;
        }
    }
quiet:
    if (c->flameOn)
        c->flameWait = 0;
    c->flameOn = 0;
    if (c->flameWait < 60)
        c->flameWait++;
}
