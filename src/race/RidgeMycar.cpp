/* The player's car (retail 0x0bfae4 to 0x0c078c, "RRP::CRidgeMycar"). It derives from the
   race car (constructed and destroyed in another object file) and adds the player's own per
   frame steps: the boost gauge state machine, the frame time scaling, the tilt and spin of
   the car's body record, the controller's force feedback bits and the camera vectors. */

#include <string.h>

struct Vec4 {
    float x, y, z, w;
    void Clear() { x = w = z = y = 0.0f; }
};

union Angle {
    float a;
};

struct Vec3 {
    float x, y, z;
};

extern "C" {
extern "C" void _ZN3Car9CRidgeCarC2Ev(void *car);
void RidgeCarBaseDestructor(void *car);
void Vec3ScaleSelf(Vec4 *v, float len);
void WrapAngleSplitTurn(float *a);
void Vec3SetTransformedPointMat43pWrap(Vec4 *out, void *m, Vec4 *v);
void CarBuildFrameBlock(void *list, void *car);
void f_0b1ccc(void *a, void *b, Vec3 *out);
void f_0fe8a4(void *car);
void CarWheelsSetLoad(void *wheels, Vec4 weight, float scale);
void f_0bdbdc(void *car);
void f_0b73b4(void *car, int a);
void f_0b7ff4(void *car);
void RidgeCarApplySpec(void *car, void *spec);
void Vec3TransformM100(Vec4 *out, void *m, Vec4 *v);
float Atan2Poly(float x, float z);
extern "C" void _ZN5Mat3411SetIdentityEv(void *m);
extern "C" void _ZN5Mat3411RotatePlaneE5Angleii(void *m, Angle a, int axis, int b);
void Vec3TransformBankE100(Vec4 *out, void *m, Vec4 *v);
float CosPolyHalfTurn(float a);
}

extern char g_carEventList[];

/* The race car base (another object file). */
struct CRidgeCar {
    CRidgeCar() { _ZN3Car9CRidgeCarC2Ev(this); }
    ~CRidgeCar() { RidgeCarBaseDestructor(this); }
};

/* The car's spec record. */
struct Spec {
    char p0[4];
    float m4;
    float m8;
    float m12;
    char p16[12];
    char m28[4];
};

/* The input record (input). */
struct Pad {
    char p0[3108];
    int m3108;
    int m3112;
    int m3116;
    int m3120;
    int m3124;
};

struct SpecRef {
    int m0;
    char p4[44];
    Spec *m48;
    void Set(Spec *s) { m48 = s; }
};

/* The car's physics record (+5792, 1888 bytes). */
struct Phys {
    float x, y, z;         /* 0 */
    char p12[8];
    float heading;         /* 20: the car's heading (CRidgeComcar's phys.cur.heading) */
    char p24[40];
    Vec4 m64[4];           /* 64 */
    Vec4 m128[4];          /* 128 */
    Vec4 m192;             /* 192 */
    char p208[16];
    Vec4 m224;             /* 224 */
    char p240[144];
    Vec4 m384;             /* 384 */
    char p400[224];
    char m624[144];        /* 624 */
    char m768[212];        /* 768: the body matrix */
    float groundHeight;            /* 980 */
    char p984[76];
    float m1060;           /* 1060 */
    char p1064[32];
    float speed;           /* 1096 */
    char p1100[20];
    Vec4 m1120;            /* 1120 */
    float m1136;           /* 1136 */
    int m1140;             /* 1140 */
    char p1144[156];
    SpecRef m1300;         /* 1300 */
    char p1352[536];
};

/* The global body record (g_bodyRecord). */
struct Body {
    char p0[64];
    Vec4 m64;
    char p80[224];
    char m304[200];
    float m504;
    float m508;
    float m512;
    float m516;
    float m520;
};
extern Body *g_bodyRecord;

struct Bits {
    unsigned b0 : 8;
    unsigned b8 : 3;
    unsigned b11 : 3;
    unsigned b14 : 1;
    unsigned b15 : 1;
    unsigned b16 : 1;
    unsigned rest : 15;
};

namespace RRP {

class CRidgeMycar : public CRidgeCar {
public:
    CRidgeMycar();
    virtual ~CRidgeMycar();
    virtual void f_0bfc04();
    virtual void RidgeMycarStep();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void f_0bfc40();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual int RidgeMycarBuildDirections();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();

    void BuildDirectionVector();
    int MapInputTo127(int v, int lo, int hi);
    void f_0bfe38();
    void f_0bff90();
    void BoostGaugeStep();
    void StepBoostAndTimeScale();
    void UpdateBodyRecord();
    void ClearBodyAndStepSubsystems();
    void PlayerFrameStep();
    void RidgeMycarLoadSpec(Spec *s);

    char p4[140];
    char m144[1620];       /* 144 */
    Vec3 m1764;            /* 1764 */
    char p1776[112];
    int m1888;             /* 1888 */
    char p1892[236];
    float directionX;           /* 2128 */
    float directionZ;
    float heading;
    char p2140[616];
    char m2756[3036];      /* 2756 */
    Phys phys;             /* 5792 */
    char p7680[8];
    Spec *m7688;           /* 7688 */
    Bits m7692;            /* 7692 */
    char p7696[84];
    float boostStart;           /* 7780 */
    char p7784[4];
    float boostMax;           /* 7788 */
    char p7792[48];
    float m7840;           /* 7840 */
    char p7844[112];
    float effectScale;           /* 7956 */
    char p7960[104];
    char m8064[1848];      /* 8064 */
    int replayState;             /* 9912 */
    char p9916[4];
    float timeScaleBase;           /* 9920 */
    char p9924[4];
    float timeScale;           /* 9928 */
    float timeScaleInv;
    float stepTime;
    float stepRate;
    float stepTimeInv;
    char p9948[88];
    float boostLevel;          /* 10036 */
    float boostFactor;
    int boostState;            /* boost state */
    float boostCharge;
    int boostCount;
    float boostHold;
    float boostHoldStep;
    float boostFallStep;
    float boostFallScale;
    char p10072[4];
    float boostRiseStep;
    char p10080[4];
    float boostFallGain;
    char p10088[28];
    Pad *input;           /* 10116 */
    char p10120[8];
    Vec4 eyeOffset;           /* 10128 */
};

}

using namespace RRP;

/* @implements 0x0bfae4 us _ZN3RRP11CRidgeMycarC2Ev
   WHAT IT DOES: Builds the race car, then clears the input record pointer and the extra
   vector (base object constructor). */
/* @implements 0x0bfb30 us _ZN3RRP11CRidgeMycarC1Ev
   WHAT IT DOES: The same (complete object constructor). */
CRidgeMycar::CRidgeMycar()
{
    input = 0;
    eyeOffset.Clear();
}

/* @implements 0x0bfb7c us _ZN3RRP11CRidgeMycarD2Ev
   WHAT IT DOES: Destroys the race car (base object destructor). */
/* @implements 0x0bfba4 us _ZN3RRP11CRidgeMycarD1Ev
   WHAT IT DOES: The same (complete object destructor). */
/* @implements 0x0bfbcc us _ZN3RRP11CRidgeMycarD0Ev
   WHAT IT DOES: The same, then frees the car (deleting destructor). */
CRidgeMycar::~CRidgeMycar()
{
}

/* @implements 0x0bfc04 us f_0bfc04
   WHAT IT DOES: Nothing for the player's car. */
void CRidgeMycar::f_0bfc04()
{
}

/* @implements 0x0bfc0c us RidgeMycarStep
   WHAT IT DOES: The per frame move: runs the player's steps, then the car's virtual step at
   slot 20. */
void CRidgeMycar::RidgeMycarStep()
{
    PlayerFrameStep();
    v20();
}

/* @implements 0x0bfc40 us f_0bfc40
   WHAT IT DOES: Nothing for the player's car. */
void CRidgeMycar::f_0bfc40()
{
}

/* @implements 0x0bfc48 us BuildDirectionVector
   WHAT IT DOES: Builds the car's direction vector from its position (y relative to the
   ground height), scales it to length 1000, wraps the heading into range and stores the
   direction's x and z and the heading.
   HOW: the wrapped heading is an Angle (a union, as in UpdateBodyRecord): its stack slot is
   then an in-struct reference that the stores through this block, so update_equiv_regs does
   not move its load down to its store; with a plain float it does, and the heading takes $f0
   and its load lands after the x store (sched2 cannot lift it back above a store).
   WAITS: no
   entry: this; exit: directionX, directionZ, heading */
void CRidgeMycar::BuildDirectionVector()
{
    Vec4 v;
    v.x = phys.x;
    v.y = -(phys.y - phys.groundHeight);
    v.z = -phys.z;
    v.w = 1.0f;
    Vec3ScaleSelf(&v, 1000.0f);
    Angle a;
    a.a = phys.heading;
    WrapAngleSplitTurn(&a.a);
    directionX = v.x;
    directionZ = v.z;
    heading = a.a;
}

/* @implements 0x0bfcd4 us RidgeMycarBuildDirections
   WHAT IT DOES: Transforms the four wheel points by the body matrix (y and z flipped, w 1,
   scaled to length 1000), registers the car with the draw list, and reads back its
   position vector; returns the draw flag. */
int CRidgeMycar::RidgeMycarBuildDirections()
{
    Phys *p = &phys;
    int i;
    Vec4 t;
    for (i = 0; i < 4; i++) {
        Vec3SetTransformedPointMat43pWrap(&t, p->m768, &p->m64[i]);
        *(Vec3 *)&p->m128[i] = *(Vec3 *)&t;
        p->m128[i].w = 1.0f;
        p->m128[i].y = -p->m128[i].y;
        p->m128[i].z = -p->m128[i].z;
        Vec3ScaleSelf(&p->m128[i], 1000.0f);
    }
    CarBuildFrameBlock(g_carEventList, this);
    f_0b1ccc(m2756, m144, (Vec3 *)&t);
    m1764.x = t.x;
    m1764.y = t.y;
    m1764.z = t.z;
    return m1888;
}

/* @implements 0x0bfdd0 us MapInputTo127
   WHAT IT DOES: Maps a signed input between lo and hi (mirrored for negative input) onto
   0..127. */
int CRidgeMycar::MapInputTo127(int v, int lo, int hi)
{
    if (v >= 0) {
        if (v < lo)
            v = lo;
        if (v > hi)
            v = hi;
        v -= lo;
        if (v < 0)
            v = lo;
    } else {
        if (v > -lo)
            v = -lo;
        if (v < -hi)
            v = -hi;
        v += lo;
        if (v > 0)
            v = -lo;
    }
    if (lo < hi)
        v = v * 127 / (hi - lo);
    return v;
}

/* @draft 0x0bfe38 us f_0bfe38
   WHAT IT DOES: Packs the force feedback bits from the input record: strength, two levels,
   direction flags and (except in mode 2) the vibration bit.
   DIFFERS: retail keeps the first level unshifted in s2 across the third call (move in the
   call slot, sra after it, +1 instruction) and computes d == -1 before d == 1; this build
   shifts in the call slot.
   2026-12-05 (w79), from the sched1 dump: `l1 >>= 4` sets l1, which is live across the third
   call, and sched1 lets a set of a pseudo that already crosses a call move across it (the
   anti dependence on last_function_call is only added for pseudos that cross none), so the
   shift is lifted into the call's delay slot. Shifting into a fresh variable (`int h1 = l1 >>
   4;`) keeps retail's `move s2,v0` before the call and `sra s2,s2,4` after it, but then the
   same spelling for l2 lets combine merge l2's copy from v0 into the shift (retail keeps
   `move a0,v0`; the in-place `l2 >>= 4` keeps it). Both levels through one inline helper
   (`FeedbackLevel(int v)`) loses l2's move as well and changes the s4/s5 assignment. So
   retail's source treats the two levels differently, or differs elsewhere; not found. */
void CRidgeMycar::f_0bfe38()
{
    Pad *pad = input;
    int a = pad->m3108;
    int b = pad->m3112;
    int d = pad->m3120;
    int e = pad->m3124;
    int s = MapInputTo127(pad->m3116, 64, 200);
    int l1 = MapInputTo127(a, 0, 100);
    int l2 = MapInputTo127(b, 0, 100);
    l1 >>= 4;
    if (l1)
        l1 = 7;
    l2 >>= 4;
    if (l2)
        l2 = 7;
    m7692.b0 = s;
    m7692.b8 = l1;
    m7692.b11 = l2;
    m7692.b14 = d == 1;
    m7692.b15 = d == -1;
    if (replayState == 2)
        m7692.b16 = 0;
    else
        m7692.b16 = e;
}

/* @implements 0x0bff90 us f_0bff90
   WHAT IT DOES: Nothing. */
void CRidgeMycar::f_0bff90()
{
}

/* @draft 0x0bff98 us BoostGaugeStep
   WHAT IT DOES: The boost gauge state machine (0 idle, 1 rising, 2 holding, 3 falling) and
   the resulting speed factor, capped at 2.
   DIFFERS: one word: retail stores the hold time's zero floor from f4 (add's register); this
   build stores sw zero. (The falling factor's multiplies now match: the intermediate product
   is add itself, `add = ...; add *= boostFallScale;`, a global pseudo local-alloc cannot tie a
   temporary into, so both mul.s write f4.) If-chains and declaration orders do not fix the
   store.
   Deciding pass for the store: gcse's GLOBAL CONST-PROP replaces add with 0.0 in the case 2
   store (the -dG dump says so); retail's store keeps the register, so in retail add's zero
   set was not an available constant set at case 2 (cprop only records a reg = const set whose
   reg is not set again later in the same block).
   Cycle 2026-11-16 (-dGt dumps, Mycar): gcse makes exactly one const prop, insn 149 (the case
   2 store). cse2 cannot undo it in any switch form: label 123 (case 2) has 2 uses (dispatch
   jump 242, case 1's skip 106) and cse_basic_block only runs past a label whose remaining
   uses are 0, while follow-jumps needs a 1-use label after a barrier. Retail's c.le.s/swc1
   both read f4, the register add holds live across the switch, so retail's store read add's
   pseudo after gcse: either no gcse cprop in this TU (flags) or a non-const set of add on a
   path into case 2, which retail's code has no room for. Volatile boostHold is ruled out
   (retail compares the subtracted value without a reload). No source change made; the
   -fno-gcse hypothesis needs a whole-TU check and an owner decision. Whole-file check (2026-11-16): scoring with -fno-gcse loses exact functions
   (Mycar 14 -> 13/19, Netcar 36 -> 34/39, Comcar unchanged), so "gcse did not run" is ruled
   out for these files. */
void CRidgeMycar::BoostGaugeStep()
{
    Phys *p = &phys;
    float add = 0.0f;
    int done = 0;

    switch (boostState) {
    case 0:
        if (m7692.b16) {
            if (100.0f <= boostCharge) {
                boostLevel = boostStart;
                boostCharge -= 100.0f;
                boostState = 1;
                boostHold = 100.0f;
            }
        } else {
            boostLevel = 1.0f;
        }
        break;
    case 1:
        boostLevel += boostRiseStep;
        if (boostMax < boostLevel) {
            boostLevel = boostMax;
            boostState = 2;
        }
    case 2:
        boostHold -= boostHoldStep;
        if (boostHold <= add) {
            done = 1;
            boostHold = add;
        }
        break;
    case 3:
        boostLevel += boostFallStep;
        if (boostLevel < 1.0f) {
            boostLevel = 1.0f;
            boostState = 0;
        }
        if (m7692.b16 && 100.0f <= boostCharge) {
            boostCharge -= 100.0f;
            boostState = 1;
            boostHold = 100.0f;
        }
        break;
    }
    if (boostState == 1 || boostState == 2) {
        if (p->speed <= 55.6f)
            add = (55.6f - p->speed) / 55.6f;
    }
    if (boostState == 3) {
        add = (boostLevel - 1.0f) * boostFallGain;
        add *= boostFallScale;
    }
    if (done == 1) {
        boostFallStep = (1.0f - boostLevel) * 0.008333f;
        boostCount = (boostCount + 1) % 3;
        boostState = 3;
        boostFallScale = add;
    }
    boostFactor = boostLevel + add;
    boostFactor = boostFactor < 2.0f ? boostFactor : 2.0f;
}

/* @implements 0x0c01e8 us StepBoostAndTimeScale
   WHAT IT DOES: Runs the boost step, then sets the frame time scale (the boost factor times
   the base scale, capped at 3) and its reciprocal and per-second forms. */
void CRidgeMycar::StepBoostAndTimeScale()
{
    BoostGaugeStep();
    timeScale = timeScaleBase * boostFactor;
    float s = timeScale < 3.0f ? timeScale : 3.0f;
    effectScale = s;
    timeScale = s;
    timeScaleInv = 1.0f / s;
    stepTime = s * 0.016666668f;
    stepRate = 1.0f / stepTime;
    stepTimeInv = timeScaleInv * 0.016666668f;
}

/* @draft 0x0c0270 us UpdateBodyRecord
   WHAT IT DOES: Updates the global body record from the car: the heading of the velocity
   seen in the body frame gives the side slip angle (folded into 0..pi/2); below the spec's
   slip limit the lateral force grows with it, above it is the full grip; the force is scaled
   by the frame time, the slip direction and (below 10) the speed. The car's lateral force
   vector is then rotated into the slip frame, capped by the grip, softened past the spec's
   second limit, and rotated back into the world.
   DIFFERS: only the opening stores: retail stores the zero x of the up vector first and loads
   the spec pointer before the stores; this build stores x after y, z and w and loads the spec
   pointer later. Store chains, separate stores and declaration orders do not change it. */
void CRidgeMycar::UpdateBodyRecord()
{
    Phys *p = &phys;
    Body *b = g_bodyRecord;
    Spec *spec = p->m1300.m48;
    Vec4 *up = &b->m64;
    Vec4 t;

    b->m64.x = up->w = up->z = up->y = 0.0f;
    p->m1120.Clear();
    Vec3TransformM100(&t, p->m768, &p->m192);
    p->m224 = t;
    float r = -Atan2Poly(phys.m224.x, phys.m224.z);
    p->m1136 = r;
    b->m504 = r;
    if (r < 0.0f)
        b->m504 = -r;
    if (1.5707964f <= b->m504)
        b->m504 = 3.1415927f - b->m504;
    b->m520 = b->m504;
    float lim = spec->m8 * 3.1415927f / 180.0f;
    if (b->m504 < lim) {
        b->m504 = b->m504 / lim;
        p->m1140 = 0;
        b->m508 = p->m1060 * 9.8f * b->m504 * spec->m4;
    } else {
        p->m1140 = 1;
        b->m508 = p->m1060 * 9.8f * spec->m4;
    }
    b->m508 = b->m508 * timeScale;
    if (p->m1136 < 0.0f)
        b->m508 = -b->m508;
    if (p->speed < 10.0f)
        b->m508 = b->m508 * (p->speed * 0.1f);
    up->y = 0.0f;
    up->z = 0.0f;
    up->w = 0.0f;
    b->m64.x = b->m508;
    _ZN5Mat3411SetIdentityEv(b->m304);
    Angle a;
    a.a = p->m1136;
    WrapAngleSplitTurn(&a.a);
    _ZN5Mat3411RotatePlaneE5Angleii(b->m304, a, 2, 0);
    Vec3TransformBankE100(&t, b->m304, up);
    p->m1120 = t;
    float half = 0.5f;
    float z = p->m1120.z;
    if (z < 0.0f)
        z = -z;
    b->m512 = z;
    b->m512 = b->m512 < p->m1060 * 9.8f ? b->m512 : p->m1060 * 9.8f;
    if (p->m1060 * 9.8f * spec->m12 < b->m512) {
        b->m520 = b->m520 + b->m520;
        float c = CosPolyHalfTurn(b->m520);
        b->m520 = c * c;
        b->m516 = (b->m512 - p->m1060 * 9.8f * spec->m12) * b->m520;
        b->m512 = b->m516 + p->m1060 * 9.8f * spec->m12;
        if (0.0f < p->m1120.z)
            p->m1120.z = b->m512 * half;
        else
            p->m1120.z = -b->m512 * half;
    }
    _ZN5Mat3411SetIdentityEv(b->m304);
    Angle a2;
    a2.a = -p->m1136;
    WrapAngleSplitTurn(&a2.a);
    _ZN5Mat3411RotatePlaneE5Angleii(b->m304, a2, 2, 0);
    Vec3TransformBankE100(&t, b->m304, &p->m1120);
    p->m1120 = t;
    Vec3TransformM100(&t, p->m624, &p->m1120);
    p->m1120 = t;
}

/* @implements 0x0c063c us ClearBodyAndStepSubsystems
   WHAT IT DOES: Clears the global body record, then runs the sound, camera, body, effect
   and light steps. */
void CRidgeMycar::ClearBodyAndStepSubsystems()
{
    Phys *p = &phys;
    memset(g_bodyRecord, 0, 1632);
    CarWheelsSetLoad(m8064, p->m384, p->m1060);
    f_0bdbdc(this);
    UpdateBodyRecord();
    f_0b73b4(this, 0);
    f_0b7ff4(this);
}

/* @implements 0x0c06d4 us PlayerFrameStep
   WHAT IT DOES: The player's frame: time scale, the race step when racing, the body update
   and the direction vector. */
void CRidgeMycar::PlayerFrameStep()
{
    StepBoostAndTimeScale();
    if (replayState >= 0)
        f_0fe8a4(this);
    ClearBodyAndStepSubsystems();
    BuildDirectionVector();
}

/* @draft 0x0c071c us RidgeMycarLoadSpec
   WHAT IT DOES: Clears the physics record, loads the spec, and keeps the spec pointer.
   DIFFERS: retail keeps this in s1 and the spec in s0 (swapped here), and stores the spec
   pointer through this+7092 with offset 48 instead of folding it to 7140.
   2026-12-05 (w79): one block, so local-alloc decides: this (pseudo 181) 6 refs over 28
   insns, priority 4285, takes s0; the spec (182) 4 refs over 24, 3333, s1; phys 1250, s2.
   For retail's order the spec must outrank this: with these ref counts its life must end
   before about insn 18 (or this must count under 4 refs). An explicit
   `(SpecRef *)((char *)this + 7092)` pointer still folds to 7140 (combine merges the
   single-use add), so in retail that sum had a second user or came from code combine
   cannot see through; not yet found. */
void CRidgeMycar::RidgeMycarLoadSpec(Spec *s)
{
    Phys *p = &phys;
    memset(p, 0, sizeof(Phys));
    RidgeCarApplySpec(this, s->m28);
    phys.m1300.Set(s);
    m7688 = s;
    p->m1300.m0 = 0;
    m7840 = 1.0f;
}

typedef char check_phys[sizeof(Phys) == 1888 ? 1 : -1];
#define OFS(m) ((unsigned)&((CRidgeMycar *)0)->m)
typedef char check_a[OFS(phys) == 5792 && OFS(m7688) == 7688 && OFS(replayState) == 9912 && OFS(boostLevel) == 10036 && OFS(input) == 10116 && OFS(eyeOffset) == 10128 && OFS(m8064) == 8064 && OFS(effectScale) == 7956 && OFS(m1888) == 1888 && OFS(directionX) == 2128 ? 1 : -1];
