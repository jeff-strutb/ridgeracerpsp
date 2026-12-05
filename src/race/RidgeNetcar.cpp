/* The network opponent's car (retail 0x0c19e4 to 0x0c2908, "RRP::CRidgeNetcar"). It derives
   from the computer driven car (constructed and destroyed in another object file) but is
   moved by the packets received from the other machine: most driving steps are empty, the
   boost gauge is started by the received boost level, and the received position and
   orientation are copied into the car. */

#include <string.h>

union Angle {
    float a;
};

/* Euler angles, each passed by value in an integer register. */
struct AVec {
    Angle x, y, z, w;
    void Set(Angle a, Angle b, Angle c)
    {
        x = a;
        y = b;
        z = c;
        w.a = 0.0f;
    }
};

struct Vec3 {
    float x, y, z;
};

struct Vec4 {
    float x, y, z, w;
    float Len2() { return x * x + y * y + z * z; }
    Vec4 Plus(const Vec3 &o) const
    {
        Vec4 r;
        r.x = x + o.x;
        r.y = y + o.y;
        r.z = z + o.z;
        r.w = 1.0f;
        return r;
    }
};

extern "C" {
extern "C" void _ZN3RRP12CRidgeComcarC2Ev(void *car);
extern "C" void _ZN3RRP12CRidgeComcarD2Ev(void *car);
void RidgeCarCalcCourseZones(void *car);
void QuatToEulerDup(struct AVec *out, void *m, int axis);
void Vec3ScaleSelf(struct Vec4 *v, float len);
void Vec3AddSelf(struct Vec4 *v, void *m);
void Vec3SubInl(struct Vec4 *out, struct Vec4 *a, struct Vec4 *b);
void WrapAngleSplitTurn(union Angle *a);
void f_09b394(union Angle a, float *x, float *y);
float Vec3LengthInl(struct Vec4 *v);
float Atan2Poly(float x, float z);
void f_0bc3e0(void *f, float a, float b);
void CarBlockApplySteering(void *o, float a, float b, float c, float d, float e, float g, float h);
void f_0c2908(void *car, void *bits);
void Vec3SetTransformedPointMat43pWrap(struct Vec4 *out, struct Mat43p *m, struct Vec4 *v);
void QuatToMat34(struct Mat34 *m, const struct Quat *q);
extern "C" void _ZN6Mat43pC1Ef(void *m, float s);
float sqrtf(float);
}

struct Quat {
    float v[4];
};

/* The padded-row 3x3 matrix. */
struct Mat34 {
    float m[3][4];
};

/* A 3x3 rotation in its first three rows and a translation in the fourth. */
struct Mat43p {
    float m[4][4];
    Mat43p() {}
    Mat43p(float s) { _ZN6Mat43pC1Ef(this, s); }
};

struct Mat44 {
    float m[4][4];
};

/* The computer car base (src/race/RidgeComcar.cpp). */
struct CRidgeComcarBase {
    CRidgeComcarBase() { _ZN3RRP12CRidgeComcarC2Ev(this); }
    ~CRidgeComcarBase() { _ZN3RRP12CRidgeComcarD2Ev(this); }
};

/* The car's physics record (+5792, 1888 bytes). */
struct Phys {
    Vec4 m0;               /* 0: position */
    AVec m16;              /* 16: orientation */
    Vec4 m32;              /* 32: previous position */
    AVec m48;              /* 48: previous orientation */
    char p64[128];
    Vec4 m192;             /* 192: velocity per second */
    char p208[16];
    Vec4 m224;             /* 224: velocity */
    char p240[736];
    char m976[120];        /* 976 */
    float speed;           /* 1096: speed */
    char p1100[8];
    float m1108;
    char p1112[24];
    float m1136;
    char p1140[748];
};

/* The course follower (+7816). */
struct Follow {
    char p0[16];
    int m16;
    float m20;
    char p24[20];
    float m44;
};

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

class CRidgeNetcar : public CRidgeComcarBase {
public:
    CRidgeNetcar();
    virtual ~CRidgeNetcar();
    virtual void f_0c1acc();
    virtual void Step();
    virtual void UpdateWheels();
    virtual void UpdateOrientation();
    virtual void UpdateCoursePosition();
    virtual void ApplySteering();
    virtual void f_0c1afc();
    virtual void UpdateBodyMatrix();
    virtual void UpdateCourseZones();
    virtual void UpdateHeading();
    virtual void v12();
    virtual void f_0c1b30();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void PlaceWheels();
    virtual void BodyStep();
    virtual void v21();
    virtual void UpdateDirection();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void f_0c21b0();
    virtual void TimeScaleStep();
    virtual void ApplyReceivedState();
    virtual void f_0c2824();
    virtual void f_0c282c();
    virtual void f_0c2834();
    virtual void f_0c283c();
    virtual void f_0c2844();
    virtual void f_0c284c();
    virtual void f_0c2854();
    virtual void f_0c285c();
    virtual void f_0c2864();
    virtual void f_0c286c();
    virtual void f_0c2874();
    virtual void f_0c2898();
    virtual void f_0c28e4();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void BoostGaugeStep();
    virtual void StepBoostAndTimeScale();
    virtual void Frame();

    void Offset(Vec4 &r, const Vec4 &p)
    {
        r.x = p.x + m9728.x;
        r.y = p.y + m9728.y;
        r.z = p.z + m9728.z;
        r.w = 1.0f;
    }

    char p4[140];
    Vec4 pos;             /* 144: position */
    char p160[32];
    float m192;            /* 192 */
    char p196[12];
    char rot[16];         /* 208: orientation quaternion */
    char p224[32];
    Vec4 m256[4];          /* 256: wheel offsets */
    Vec4 m320[4];          /* 320: wheel positions */
    AVec m384;             /* 384: front wheel angles */
    AVec m400;             /* 400 */
    Angle m416;
    char p420[12];
    Angle m432;
    char p436[12];
    Vec4 m448[4];          /* 448 */
    char p512[4];
    Angle m516;
    char p520[12];
    Angle m532;
    char p536[40];
    Mat44 m576;            /* 576: body matrix */
    char p640[512];
    Mat43p m1152;          /* 1152: body matrix (4x3) */
    char p1216[512];
    float m1728;           /* 1728 */
    float m1732;
    float m1736;
    float m1740;
    float m1744;           /* 1744: received brake */
    float m1748;           /* 1748: received throttle */
    int m1752;
    float m1756;
    char p1760[16];
    float m1776;
    float m1780;
    float m1784;
    float m1788;
    float m1792;
    char p1796[40];
    float m1836;           /* 1836: received boost level */
    char p1840[160];
    Vec4 m2000[4];         /* 2000: previous wheel positions */
    char p2064[40];
    int m2104;             /* 2104 */
    int m2108;
    char p2112[4];
    float m2116;
    char p2120[8];
    float directionX;           /* 2128 */
    float directionZ;
    float heading;
    char p2140[52];
    Vec4 m2192;            /* 2192: up vector */
    char p2208[3584];
    Phys phys;             /* 5792 */
    char p7680[12];
    Bits m7692;            /* 7692: input bits */
    char p7696[84];
    float boostStart;           /* 7780 */
    char p7784[4];
    float boostMax;           /* 7788 */
    char p7792[24];
    Follow m7816;          /* 7816 */
    char p7864[92];
    float effectScale;           /* 7956 */
    char p7960[104];
    char m8064[48];        /* 8064: the engine sound */
    float m8112;           /* 8112: wheel 0 steering */
    char p8116[364];
    float m8480;           /* 8480: wheel 1 steering */
    char p8484[364];
    float m8848;           /* 8848 */
    char p8852[364];
    float m9216;           /* 9216 */
    char p9220[324];
    float m9544;           /* 9544 */
    char p9548[180];
    Vec3 m9728;            /* 9728: body offset */
    char p9740[4];
    float m9744;           /* 9744: front ride height */
    float m9748;           /* 9748: rear ride height */
    char p9752[16];
    float m9768;           /* 9768 */
    float m9772;
    int m9776;
    char p9780[132];
    int replayState;             /* 9912: 2 while replayed */
    char p9916[12];
    float timeScale;           /* 9928 */
    float timeScaleInv;
    float stepTime;
    float stepRate;
    float stepTimeInv;
    char p9948[76];
    float m10024;          /* 10024 */
    char p10028[8];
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
    char p10088[4];
    float m10092;          /* 10092 */
    float m10096;
};

}

using namespace RRP;

/* @implements 0x0c19e4 us _ZN3RRP12CRidgeNetcarC2Ev
   WHAT IT DOES: Builds the computer car (base object constructor). */
/* @implements 0x0c1a14 us _ZN3RRP12CRidgeNetcarC1Ev
   WHAT IT DOES: The same (complete object constructor). */
CRidgeNetcar::CRidgeNetcar()
{
}

/* @implements 0x0c1a44 us _ZN3RRP12CRidgeNetcarD2Ev
   WHAT IT DOES: Destroys the computer car (base object destructor). */
/* @implements 0x0c1a6c us _ZN3RRP12CRidgeNetcarD1Ev
   WHAT IT DOES: The same (complete object destructor). */
/* @implements 0x0c1a94 us _ZN3RRP12CRidgeNetcarD0Ev
   WHAT IT DOES: The same, then frees the car (deleting destructor). */
CRidgeNetcar::~CRidgeNetcar()
{
}

/* @implements 0x0c1acc us f_0c1acc
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c1acc()
{
}

/* @implements 0x0c1ad4 us _ZN3RRP12CRidgeNetcar4StepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::Step()
{
}

/* @implements 0x0c1adc us _ZN3RRP12CRidgeNetcar12UpdateWheelsEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::UpdateWheels()
{
}

/* @implements 0x0c1ae4 us _ZN3RRP12CRidgeNetcar17UpdateOrientationEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::UpdateOrientation()
{
}

/* @implements 0x0c1aec us _ZN3RRP12CRidgeNetcar20UpdateCoursePositionEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::UpdateCoursePosition()
{
}

/* @implements 0x0c1af4 us _ZN3RRP12CRidgeNetcar13ApplySteeringEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::ApplySteering()
{
}

/* @implements 0x0c1afc us f_0c1afc
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c1afc()
{
}

/* @implements 0x0c1b04 us _ZN3RRP12CRidgeNetcar16UpdateBodyMatrixEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::UpdateBodyMatrix()
{
}

/* @implements 0x0c1b0c us _ZN3RRP12CRidgeNetcar17UpdateCourseZonesEv
   WHAT IT DOES: Runs the race car's step RidgeCarCalcCourseZones. */
void CRidgeNetcar::UpdateCourseZones()
{
    RidgeCarCalcCourseZones(this);
}

/* @implements 0x0c1b28 us _ZN3RRP12CRidgeNetcar13UpdateHeadingEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::UpdateHeading()
{
}

/* @implements 0x0c1b30 us f_0c1b30
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c1b30()
{
}

/* @implements 0x0c1b38 us _ZN3RRP12CRidgeNetcar15UpdateDirectionEv
   WHAT IT DOES: Stores the car's position (x, z) and the heading read from its orientation
   matrix. */
void CRidgeNetcar::UpdateDirection()
{
    AVec r;
    QuatToEulerDup(&r, rot, 0);
    directionX = pos.x;
    directionZ = pos.z;
    heading = r.y.a;
}

/* @implements 0x0c1b80 us _ZN3RRP12CRidgeNetcar8BodyStepEv
   WHAT IT DOES: The network car's body step: copies the received course position, sets the
   boost glow (from the boost factor, at most 1), the per frame forward speed and the speed
   gauge, the brake lights (lit in mode 1), the gear shown (unless replayed), fades the
   exhaust flame in while the throttle bits are set and the car is above 41.7 and out
   otherwise, and drives the engine shake from the throttle level. */
void CRidgeNetcar::BodyStep()
{
    Phys *p = &phys;
    Follow *f = &m7816;

    m9768 = m9544;
    m9772 = f->m44;
    m1756 = f->m44;
    m9776 = f->m16 + 1;
    m1752 = f->m16 + 1;
    m1792 = (boostLevel - 1.0f) * boostFallGain;
    m1792 = m1792 < 1.0f ? m1792 : 1.0f;
    m2116 = p->m224.z * stepTime / m10024;
    m192 = p->speed * 16.66667f;
    if (m2104 == 1)
        m10092 = 1.0f;
    else
        m10092 = 0.0f;
    m1784 = m1788 = m1776 = m1780 = m10092;
    if (replayState != 2)
        m2108 = boostState;
    float v = sqrtf(p->m224.Len2());
    if (m7692.b11 == 0 || v < 41.6667f) {
        float t = m10096 - 0.1f;
        m10096 = 0.0f < t ? t : 0.0f;
    } else {
        float t = m10096 + 0.1f;
        m10096 = t < 1.0f ? t : 1.0f;
    }
    m1728 = m10096 * 0.9f;
    m1732 = m10096 * 0.35f;
    if ((float)m7692.b11 == 0.0f) {
        m1740 = 0.0f;
        m1736 -= m1736 * 0.13f + 0.06f;
        m1736 = 0.0f < m1736 ? m1736 : 0.0f;
    } else {
        m1740 = 1.0f;
        m1736 += 0.21f;
        m1736 = m1736 < 1.0f ? m1736 : 1.0f;
    }
}

/* @implements 0x0c1e00 us Matrix43To44
   WHAT IT DOES: Expands a 4x3 matrix into a 4x4 one (last column 0, 0, 0, 1). */
extern "C" void Matrix43To44(Mat44 *d, const Mat43p *s)
{
    int i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 3; j++)
            d->m[i][j] = s->m[i][j];
    d->m[2][3] = d->m[1][3] = d->m[0][3] = 0.0f;
    d->m[3][3] = 1.0f;
}

/* @draft 0x0c1e54 us _ZN3RRP12CRidgeNetcar11PlaceWheelsEv
   WHAT IT DOES: Places the body and the wheels from the received state: copies the wheel
   heights, sets the front and rear wheel angles (steering, spin), builds the body matrix
   from the orientation quaternion and the offset position, keeps it in both the 4x3 and the
   4x4 form, then moves each wheel to its offset position (less the front or rear ride
   height) transformed by the body matrix, keeping the previous positions.
   DIFFERS: retail holds the first angle's address (sp+128, also the end of the rotation
   copy) in s4 and so uses one more saved register; the rest follows with a one-instruction
   shift. */
void CRidgeNetcar::PlaceWheels()
{
    AVec *fr = &m384;
    AVec *rr = &m400;
    m448[0].y = m256[0].y;
    m448[1].y = m256[1].y;
    m448[2].y = m256[2].y;
    m448[3].y = m256[3].y;
    Angle a0;
    a0.a = -m8112;
    WrapAngleSplitTurn(&a0);
    Angle a1;
    a1.a = m9768;
    WrapAngleSplitTurn(&a1);
    Angle a2;
    a2.a = 0.0f;
    WrapAngleSplitTurn(&a2);
    fr->Set(a0, a1, a2);
    Angle b0;
    b0.a = -m8480;
    WrapAngleSplitTurn(&b0);
    Angle b1;
    b1.a = m9768;
    WrapAngleSplitTurn(&b1);
    Angle b2;
    b2.a = 0.0f;
    WrapAngleSplitTurn(&b2);
    rr->Set(b0, b1, b2);
    Angle c;
    c.a = -m8848;
    WrapAngleSplitTurn(&c);
    m416 = c;
    Angle d;
    d.a = -m9216;
    WrapAngleSplitTurn(&d);
    m432 = d;
    Angle e;
    e.a = m9768;
    WrapAngleSplitTurn(&e);
    m516 = e;
    Angle g;
    g.a = m9768;
    WrapAngleSplitTurn(&g);
    m532 = g;
    Mat43p mat(1.0f);
    Vec4 v;
    Offset(v, pos);
    *(Vec4 *)mat.m[3] = v;
    Mat34 t;
    QuatToMat34(&t, (Quat *)rot);
    *(Mat34 *)mat.m = t;
    m1152 = mat;
    Matrix43To44(&m576, &mat);
    int i;
    for (i = 0; i < 4; i++) {
        m2000[i] = m320[i];
        Offset(v, m256[i]);
        m320[i] = v;
        if (i < 2)
            m320[i].y = m320[i].y - m9744;
        else
            m320[i].y = m320[i].y - m9748;
        Vec3SetTransformedPointMat43pWrap(&v, &mat, &m320[i]);
        m320[i] = v;
    }
}

/* @implements 0x0c21b0 us f_0c21b0
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c21b0()
{
}

/* @draft 0x0c21b8 us _ZN3RRP12CRidgeNetcar14BoostGaugeStepEv
   WHAT IT DOES: The boost gauge state machine (0 idle, 1 rising, 2 holding, 3 falling),
   started by a received boost level above 0.01 (which it consumes). Sets the speed factor,
   capped at 2.
   DIFFERS: retail keeps the physics record in a3 (reused for the constant 3) and the done
   flag in a1 (here a1 and t0), multiplies the falling factor straight into f4, and stores the
   hold time's zero floor from f4 (here sw zero).
   Cycle 2026-11-16 (-da dumps) on the sw zero: GCSE cprop replaces add (pseudo 183) with
   0.0 in all three stores of it inside the switch (insns 53 and 195, m1836; 134, boostHold);
   cse2 then turns 53 and 195 back into reg 183 because their blocks lie on a CSE path from
   the entry block where 183 = 0.0 is known, but not 134: case 2's block is also entered by
   case 1's fall-through, so CSE cannot follow into it. Retail keeps f4 there, so in retail
   either cprop did not reach 134 (add killed on some path into case 2) or cse2 knew 183 = 0
   in case 2's block. No source shape found that does either without changing other code;
   no change made.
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
void CRidgeNetcar::BoostGaugeStep()
{
    Phys *p = &phys;
    float add = 0.0f;
    int done = 0;

    switch (boostState) {
    case 0:
        if (0.01f < m1836) {
            boostLevel = boostStart;
            boostState = 1;
            m1836 = add;
            boostHold = 100.0f;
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
        if (0.01f < m1836) {
            boostState = 1;
            m1836 = add;
            boostHold = 100.0f;
        }
        break;
    }
    if (boostState == 1 || boostState == 2) {
        if (p->speed <= 55.6f)
            add = (55.6f - p->speed) / 55.6f;
    }
    if (boostState == 3)
        add = (boostLevel - 1.0f) * boostFallGain * boostFallScale;
    if (done == 1) {
        boostFallStep = (1.0f - boostLevel) * 0.008333f;
        boostCount = (boostCount + 1) % 3;
        boostState = 3;
        boostFallScale = add;
    }
    boostFactor = boostLevel + add;
    boostFactor = boostFactor < 2.0f ? boostFactor : 2.0f;
}

/* @implements 0x0c23d8 us _ZN3RRP12CRidgeNetcar21StepBoostAndTimeScaleEv
   WHAT IT DOES: Runs the boost step, then scales the frame time by the boost factor (capped
   at 3), sets its reciprocal and per-second forms and the effect scale (at least 1). */
void CRidgeNetcar::StepBoostAndTimeScale()
{
    BoostGaugeStep();
    timeScale = timeScale * boostFactor;
    float s = timeScale < 3.0f ? timeScale : 3.0f;
    timeScale = s;
    timeScaleInv = 1.0f / s;
    stepTime = s * 0.016666668f;
    stepRate = 1.0f / stepTime;
    stepTimeInv = timeScaleInv * 0.016666668f;
    if (1.0f < s)
        effectScale = s;
    else
        effectScale = 1.0f;
}

/* @implements 0x0c2478 us _ZN3RRP12CRidgeNetcar5FrameEv
   WHAT IT DOES: The network car's frame: time scale, the frame steps, the direction
   vector. */
void CRidgeNetcar::Frame()
{
    StepBoostAndTimeScale();
    f_0c21b0();
    UpdateDirection();
}

/* @implements 0x0c24c4 us _ZN3RRP12CRidgeNetcar13TimeScaleStepEv
   WHAT IT DOES: The time scale step. */
void CRidgeNetcar::TimeScaleStep()
{
    StepBoostAndTimeScale();
}

/* @draft 0x0c24e8 us _ZN3RRP12CRidgeNetcar18ApplyReceivedStateEv
   WHAT IT DOES: Applies the received state to the car: sets the brake and throttle input
   bits from the received levels, takes the received position (scaled by 1/1000, y and z
   flipped) and moves it into the body, derives the velocity from the previous position (per
   second), the orientation from the received matrix, the up vector, the speed and the
   heading, sets the steering input from the change of the yaw, keeps the previous
   orientation, runs the input step and feeds the engine sound.
   DIFFERS: two register/schedule details: retail loads the previous position's first two
   words into v1/v0 (here v0/v1), and loads the yaw argument before the first velocity word
   store. */
void CRidgeNetcar::ApplyReceivedState()
{
    Phys *p = &phys;
    Follow *f = &m7816;

    if (m1744 == 0.0f)
        m7692.b8 = 0;
    else
        m7692.b8 = 7;
    if (m1748 == 0.0f)
        m7692.b11 = 0;
    else
        m7692.b11 = 7;
    p->m0 = pos;
    Vec3ScaleSelf(&p->m0, 0.001f);
    p->m0.y = -p->m0.y;
    p->m0.z = -p->m0.z;
    p->m0.w = 1.0f;
    Vec3AddSelf(&p->m0, p->m976);
    Vec4 t;
    Vec3SubInl(&t, &p->m0, &p->m32);
    p->m192 = t;
    Vec3ScaleSelf(&p->m192, 60.0f);
    p->m32 = p->m0;
    AVec r;
    QuatToEulerDup(&r, rot, 4);
    p->m16 = r;
    Angle a;
    a.a = -p->m16.x.a;
    WrapAngleSplitTurn(&a);
    p->m16.x = a;
    t.x = 0.0f;
    t.y = 1.0f;
    t.z = 0.0f;
    t.w = 1.0f;
    f_09b394(r.z, &t.x, &t.y);
    f_09b394(r.x, &t.y, &t.z);
    f_09b394(r.y, &t.z, &t.x);
    m2192 = t;
    p->speed = Vec3LengthInl(&p->m192);
    p->m224 = p->m192;
    f_09b394(r.y, &p->m224.z, &p->m224.x);
    p->m1136 = -Atan2Poly(p->m224.x, p->m224.z);
    f_0bc3e0(f, p->speed, p->m224.z);
    Angle b;
    b.a = p->m16.y.a - p->m48.y.a;
    WrapAngleSplitTurn(&b);
    m7692.b0 = 0;
    if (b.a < -0.005f)
        m7692.b0 = 127;
    else if (0.005f < b.a)
        m7692.b0 = -127;
    p->m48 = p->m16;
    f_0c2908(this, &m7692);
    CarBlockApplySteering(m8064, p->m224.z, p->speed, f->m20, p->m1136, p->speed, p->m1108, p->m224.z);
}

/* @implements 0x0c2824 us f_0c2824
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c2824()
{
}

/* @implements 0x0c282c us f_0c282c
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c282c()
{
}

/* @implements 0x0c2834 us f_0c2834
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c2834()
{
}

/* @implements 0x0c283c us f_0c283c
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c283c()
{
}

/* @implements 0x0c2844 us f_0c2844
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c2844()
{
}

/* @implements 0x0c284c us f_0c284c
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c284c()
{
}

/* @implements 0x0c2854 us f_0c2854
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c2854()
{
}

/* @implements 0x0c285c us f_0c285c
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c285c()
{
}

/* @implements 0x0c2864 us f_0c2864
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c2864()
{
}

/* @implements 0x0c286c us f_0c286c
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::f_0c286c()
{
}

/* @implements 0x0c2874 us f_0c2874
   WHAT IT DOES: The direction vector (slot 22). */
void CRidgeNetcar::f_0c2874()
{
    UpdateDirection();
}

/* @implements 0x0c2898 us f_0c2898
   WHAT IT DOES: The time scale, the state apply and an empty step (slots 39 to 41). */
void CRidgeNetcar::f_0c2898()
{
    TimeScaleStep();
    ApplyReceivedState();
    f_0c2824();
}

/* @implements 0x0c28e4 us f_0c28e4
   WHAT IT DOES: The direction vector (slot 22). */
void CRidgeNetcar::f_0c28e4()
{
    UpdateDirection();
}

typedef char check_phys[sizeof(Phys) == 1888 ? 1 : -1];
#define OFS(m) ((unsigned)&((CRidgeNetcar *)0)->m)
typedef char check_a[OFS(phys) == 5792 && OFS(m1836) == 1836 && OFS(directionX) == 2128 && OFS(m7692) == 7692 && OFS(effectScale) == 7956 && OFS(timeScale) == 9928 && OFS(boostLevel) == 10036 && OFS(boostFallGain) == 10084 && OFS(rot) == 208 && OFS(m1836) == 1836 && OFS(m2104) == 2104 && OFS(m7816) == 7816 && OFS(m9544) == 9544 && OFS(replayState) == 9912 && OFS(m10024) == 10024 && OFS(m10096) == 10096 && OFS(m1792) == 1792 && OFS(m2192) == 2192 && OFS(m8064) == 8064 && OFS(m1744) == 1744 && OFS(m1152) == 1152 && OFS(m2000) == 2000 && OFS(m9216) == 9216 && OFS(m9728) == 9728 && OFS(m532) == 532 ? 1 : -1];
