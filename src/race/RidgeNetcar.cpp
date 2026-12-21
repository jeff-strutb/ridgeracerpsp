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

/* An angle kept wrapped into range. */
struct WrappedAngle {
    Angle v;
    WrappedAngle() { v.a = 0.0f; }
    WrappedAngle(float x)
    {
        v.a = x;
        Wrap();
    }
    void Wrap();
};

/* A wheel's three angles (steering, spin, roll). */
struct WheelAngles {
    WrappedAngle a[3];
    long pad;
    void Set(WrappedAngle x, WrappedAngle y, WrappedAngle z)
    {
        a[0] = x;
        a[1] = y;
        a[2] = z;
        pad = 0;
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
struct Vec4 *Vec3ScaleSelf(struct Vec4 *v, float len);
void Vec3AddSelf(struct Vec4 *v, void *m);
void Vec3SubInl(struct Vec4 *out, struct Vec4 *a, struct Vec4 *b);
union Angle *WrapAngleSplitTurn(union Angle *a);
void Rotate2D(union Angle a, float *x, float *y);
float Vec3LengthInl(struct Vec4 *v);
float Atan2Poly(float x, float z);
void CarSpeedCurveFollow(void *f, float a, float b);
void CarBlockApplySteering(void *o, float a, float b, float c, float d, float e, float g, float h);
void NetcarLeanStep(void *car, void *bits);
void Vec3SetTransformedPointMat43pWrap(struct Vec4 *out, struct Mat43p *m, struct Vec4 *v);
void QuatToMat34(struct Mat34 *m, const struct Quat *q);
extern "C" void _ZN6Mat43pC1Ef(void *m, float s);
float sqrtf(float);
}

inline void WrappedAngle::Wrap() { WrapAngleSplitTurn(&v); }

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
    Vec4 worldVel;             /* 192: velocity per second */
    char p208[16];
    Vec4 localVel;             /* 224: velocity */
    char p240[736];
    char m976[120];        /* 976 */
    float speed;           /* 1096: speed */
    char p1100[8];
    float lean;
    char p1112[24];
    float slipAngle;
    char p1140[748];
};

/* The course follower (+7816). */
struct Follow {
    char p0[16];
    int gear;
    float driveGate;       /* 20: positive when the driven wheels turn with the speed */
    char p24[20];
    float rpm;
};

struct Bits {
    unsigned steer : 8;
    unsigned brake : 3;
    unsigned throttle : 3;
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
    virtual void Start();
    virtual void Step();
    virtual void UpdateWheels();
    virtual void UpdateOrientation();
    virtual void UpdateCoursePosition();
    virtual void ApplySteering();
    virtual void UpdateLimits();
    virtual void UpdateBodyMatrix();
    virtual void UpdateCourseZones();
    virtual void UpdateHeading();
    virtual void v12();
    virtual void Stop();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void PlaceWheels();
    virtual void PublishState();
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
    virtual void FrameSteps();
    virtual void TimeScaleStep();
    virtual void ApplyReceivedState();
    virtual void SweepStep();
    virtual void RoadBendStep();
    virtual void PedalStep();
    virtual void FollowerStep();
    virtual void SteeringStep();
    virtual void WheelLoadStep();
    virtual void WheelSlipStep();
    virtual void BodyRecordStep();
    virtual void MotionStep();
    virtual void IntegrateStep();
    virtual void DirectionStep();
    virtual void MoveAlongCourse();
    virtual void TrackCourse();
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
        r.x = p.x + bodyOffset.x;
        r.y = p.y + bodyOffset.y;
        r.z = p.z + bodyOffset.z;
        r.w = 1.0f;
    }

    char p4[140];
    Vec4 pos;             /* 144: position */
    char p160[32];
    float speedPerFrame;            /* 192 */
    char p196[12];
    char rot[16];         /* 208: orientation quaternion */
    char p224[32];
    Vec4 wheelBasePos[4];          /* 256: wheel offsets */
    Vec4 wheelPos[4];          /* 320: wheel positions */
    AVec frontAngles;             /* 384: front wheel angles */
    AVec rearAngles;             /* 400 */
    Angle wheel2Steer;
    char p420[12];
    Angle wheel3Steer;
    char p436[12];
    Vec4 wheelHeightKept[4];          /* 448 */
    char p512[4];
    Angle wheel0Spin;
    char p520[12];
    Angle wheel1Spin;
    char p536[40];
    Mat44 bodyMat44;            /* 576: body matrix */
    char p640[512];
    Mat43p bodyMat;          /* 1152: body matrix (4x3) */
    char p1216[512];
    float flameLevel;           /* 1728 */
    float flameLevelLow;
    float shake;
    float shakeOn;
    float receivedBrake;           /* 1744: received brake */
    float receivedThrottle;           /* 1748: received throttle */
    int gear;
    float rpm;
    char p1760[16];
    float slip0;
    float slip1;
    float slip2;
    float slip3;
    float boostShare;
    char p1796[40];
    float receivedBoost;           /* 1836: received boost level */
    char p1840[160];
    Vec4 prevWheelPos[4];         /* 2000: previous wheel positions */
    char p2064[40];
    int skidState;             /* 2104 */
    int shownBoostState;
    char p2112[4];
    float wheelTurn;
    char p2120[8];
    float directionX;           /* 2128 */
    float directionZ;
    float heading;
    char p2140[52];
    Vec4 up;            /* 2192: up vector */
    char p2208[3584];
    Phys phys;             /* 5792 */
    char p7680[12];
    Bits input;            /* 7692: input bits */
    char p7696[84];
    float boostStart;           /* 7780 */
    char p7784[4];
    float boostMax;           /* 7788 */
    char p7792[24];
    Follow follow;          /* 7816 */
    char p7864[92];
    float effectScale;           /* 7956 */
    char p7960[104];
    char wheels[48];        /* 8064: the engine sound */
    float steer0;           /* 8112: wheel 0 steering */
    char p8116[364];
    float steer1;           /* 8480: wheel 1 steering */
    char p8484[364];
    float steer2;           /* 8848 */
    char p8852[364];
    float steer3;           /* 9216 */
    char p9220[324];
    float spinAngle;           /* 9544 */
    char p9548[180];
    Vec3 bodyOffset;            /* 9728: body offset */
    char p9740[4];
    float frontHeight;           /* 9744: front ride height */
    float rearHeight;           /* 9748: rear ride height */
    char p9752[16];
    float wheelSpin;           /* 9768 */
    float keptRpm;
    int keptGear;
    char p9780[132];
    int replayState;             /* 9912: 2 while replayed */
    char p9916[12];
    float timeScale;           /* 9928 */
    float timeScaleInv;
    float stepTime;
    float stepRate;
    float stepTimeInv;
    char p9948[76];
    float rearRadius;          /* 10024 */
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
    float slipRatio;          /* 10092 */
    float flameFade;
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

/* @implements 0x0c1acc us _ZN3RRP12CRidgeNetcar5StartEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::Start()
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

/* @implements 0x0c1afc us _ZN3RRP12CRidgeNetcar12UpdateLimitsEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::UpdateLimits()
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

/* @implements 0x0c1b30 us _ZN3RRP12CRidgeNetcar4StopEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::Stop()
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

/* @implements 0x0c1b80 us _ZN3RRP12CRidgeNetcar12PublishStateEv
   WHAT IT DOES: The network car's published state: copies the received course position, sets the
   boost glow (from the boost factor, at most 1), the per frame forward speed and the speed
   gauge, the brake lights (lit in mode 1), the gear shown (unless replayed), fades the
   exhaust flame in while the throttle bits are set and the car is above 41.7 and out
   otherwise, and drives the engine shake from the throttle level. */
void CRidgeNetcar::PublishState()
{
    Phys *p = &phys;
    Follow *f = &follow;

    wheelSpin = spinAngle;
    keptRpm = f->rpm;
    rpm = f->rpm;
    keptGear = f->gear + 1;
    gear = f->gear + 1;
    boostShare = (boostLevel - 1.0f) * boostFallGain;
    boostShare = boostShare < 1.0f ? boostShare : 1.0f;
    wheelTurn = p->localVel.z * stepTime / rearRadius;
    speedPerFrame = p->speed * 16.66667f;
    if (skidState == 1)
        slipRatio = 1.0f;
    else
        slipRatio = 0.0f;
    slip2 = slip3 = slip0 = slip1 = slipRatio;
    if (replayState != 2)
        shownBoostState = boostState;
    float v = sqrtf(p->localVel.Len2());
    if (input.throttle == 0 || v < 41.6667f) {
        float t = flameFade - 0.1f;
        flameFade = 0.0f < t ? t : 0.0f;
    } else {
        float t = flameFade + 0.1f;
        flameFade = t < 1.0f ? t : 1.0f;
    }
    flameLevel = flameFade * 0.9f;
    flameLevelLow = flameFade * 0.35f;
    if ((float)input.throttle == 0.0f) {
        shakeOn = 0.0f;
        shake -= shake * 0.13f + 0.06f;
        shake = 0.0f < shake ? shake : 0.0f;
    } else {
        shakeOn = 1.0f;
        shake += 0.21f;
        shake = shake < 1.0f ? shake : 1.0f;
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
   HOW: written as the race car's own step (0x0b9644): the matrix, the point and the rotation
   are declared first, so their stack slots come before the angles'.
   Remaining difference (12 of 215 words, same size and registers): schedule in the two offset
   additions: retail loads the point's x before the offset's x and y, and in the wheel loop adds
   x and stores w later (as in 0x0b9644). */
void CRidgeNetcar::PlaceWheels()
{
    Mat43p mat;
    Vec4 v;
    Mat34 t;
    WheelAngles *fr = (WheelAngles *)&frontAngles;
    WheelAngles *rr = (WheelAngles *)&rearAngles;
    wheelHeightKept[0].y = wheelBasePos[0].y;
    wheelHeightKept[1].y = wheelBasePos[1].y;
    wheelHeightKept[2].y = wheelBasePos[2].y;
    wheelHeightKept[3].y = wheelBasePos[3].y;
    WrappedAngle sf(-steer0);
    fr->Set(sf, WrappedAngle(wheelSpin), WrappedAngle(0.0f));
    WrappedAngle sr(-steer1);
    rr->Set(sr, WrappedAngle(wheelSpin), WrappedAngle(0.0f));
    *(WrappedAngle *)&wheel2Steer = WrappedAngle(-steer2);
    *(WrappedAngle *)&wheel3Steer = WrappedAngle(-steer3);
    *(WrappedAngle *)&wheel0Spin = WrappedAngle(wheelSpin);
    *(WrappedAngle *)&wheel1Spin = WrappedAngle(wheelSpin);
    _ZN6Mat43pC1Ef(&mat, 1.0f);
    Offset(v, pos);
    *(Vec4 *)mat.m[3] = v;
    QuatToMat34(&t, (Quat *)rot);
    *(Mat34 *)mat.m = t;
    bodyMat = mat;
    Matrix43To44(&bodyMat44, &mat);
    for (int i = 0; i < 4; i++) {
        prevWheelPos[i] = wheelPos[i];
        Offset(v, wheelBasePos[i]);
        wheelPos[i] = v;
        wheelPos[i].y = wheelPos[i].y - (i < 2 ? frontHeight : rearHeight);
        Vec3SetTransformedPointMat43pWrap(&v, &mat, &wheelPos[i]);
        wheelPos[i] = v;
    }
}

/* @implements 0x0c21b0 us _ZN3RRP12CRidgeNetcar10FrameStepsEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::FrameSteps()
{
}

/* @draft 0x0c21b8 us _ZN3RRP12CRidgeNetcar14BoostGaugeStepEv
   WHAT IT DOES: The boost gauge state machine (0 idle, 1 rising, 2 holding, 3 falling),
   started by a received boost level above 0.01 (which it consumes). Sets the speed factor,
   capped at 2.
   DIFFERS (8 of 136 words): retail keeps the physics record in a3 (reused for the constant 3)
   and the done flag in a1 (here a1 and t0), and stores the hold time's zero floor from f4 (here
   sw zero). The falling factor's multiplies match: the intermediate product is add itself.
   Cycle 2026-11-16 (-da dumps) on the sw zero: GCSE cprop replaces add (pseudo 183) with
   0.0 in all three stores of it inside the switch (insns 53 and 195, receivedBoost; 134, boostHold);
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
        if (0.01f < receivedBoost) {
            boostLevel = boostStart;
            boostState = 1;
            receivedBoost = add;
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
        if (0.01f < receivedBoost) {
            boostState = 1;
            receivedBoost = add;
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
    FrameSteps();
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
   HOW: Vec3ScaleSelf and WrapAngleSplitTurn return their argument, so the words read right after
   them go to v1 first.
   DIFFERS (2 of 207 words): retail loads the yaw argument one instruction before the address of
   the velocity's x, here after it. */
void CRidgeNetcar::ApplyReceivedState()
{
    Phys *p = &phys;
    Follow *f = &follow;

    if (receivedBrake == 0.0f)
        input.brake = 0;
    else
        input.brake = 7;
    if (receivedThrottle == 0.0f)
        input.throttle = 0;
    else
        input.throttle = 7;
    p->m0 = pos;
    Vec3ScaleSelf(&p->m0, 0.001f);
    p->m0.y = -p->m0.y;
    p->m0.z = -p->m0.z;
    p->m0.w = 1.0f;
    Vec3AddSelf(&p->m0, p->m976);
    Vec4 t;
    Vec3SubInl(&t, &p->m0, &p->m32);
    p->worldVel = t;
    Vec3ScaleSelf(&p->worldVel, 60.0f);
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
    Rotate2D(r.z, &t.x, &t.y);
    Rotate2D(r.x, &t.y, &t.z);
    Rotate2D(r.y, &t.z, &t.x);
    up = t;
    p->speed = Vec3LengthInl(&p->worldVel);
    p->localVel = p->worldVel;
    Rotate2D(r.y, &p->localVel.z, &p->localVel.x);
    p->slipAngle = -Atan2Poly(p->localVel.x, p->localVel.z);
    CarSpeedCurveFollow(f, p->speed, p->localVel.z);
    Angle b;
    b.a = p->m16.y.a - p->m48.y.a;
    WrapAngleSplitTurn(&b);
    input.steer = 0;
    if (b.a < -0.005f)
        input.steer = 127;
    else if (0.005f < b.a)
        input.steer = -127;
    p->m48 = p->m16;
    NetcarLeanStep(this, &input);
    CarBlockApplySteering(wheels, p->localVel.z, p->speed, f->driveGate, p->slipAngle, p->speed, p->lean, p->localVel.z);
}

/* @implements 0x0c2824 us _ZN3RRP12CRidgeNetcar9SweepStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::SweepStep()
{
}

/* @implements 0x0c282c us _ZN3RRP12CRidgeNetcar12RoadBendStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::RoadBendStep()
{
}

/* @implements 0x0c2834 us _ZN3RRP12CRidgeNetcar9PedalStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::PedalStep()
{
}

/* @implements 0x0c283c us _ZN3RRP12CRidgeNetcar12FollowerStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::FollowerStep()
{
}

/* @implements 0x0c2844 us _ZN3RRP12CRidgeNetcar12SteeringStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::SteeringStep()
{
}

/* @implements 0x0c284c us _ZN3RRP12CRidgeNetcar13WheelLoadStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::WheelLoadStep()
{
}

/* @implements 0x0c2854 us _ZN3RRP12CRidgeNetcar13WheelSlipStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::WheelSlipStep()
{
}

/* @implements 0x0c285c us _ZN3RRP12CRidgeNetcar14BodyRecordStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::BodyRecordStep()
{
}

/* @implements 0x0c2864 us _ZN3RRP12CRidgeNetcar10MotionStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::MotionStep()
{
}

/* @implements 0x0c286c us _ZN3RRP12CRidgeNetcar13IntegrateStepEv
   WHAT IT DOES: Nothing for a network car. */
void CRidgeNetcar::IntegrateStep()
{
}

/* @implements 0x0c2874 us _ZN3RRP12CRidgeNetcar13DirectionStepEv
   WHAT IT DOES: The direction vector (slot 22). */
void CRidgeNetcar::DirectionStep()
{
    UpdateDirection();
}

/* @implements 0x0c2898 us _ZN3RRP12CRidgeNetcar15MoveAlongCourseEv
   WHAT IT DOES: The time scale, the state apply and an empty step (slots 39 to 41). */
void CRidgeNetcar::MoveAlongCourse()
{
    TimeScaleStep();
    ApplyReceivedState();
    SweepStep();
}

/* @implements 0x0c28e4 us _ZN3RRP12CRidgeNetcar11TrackCourseEv
   WHAT IT DOES: The direction vector (slot 22). */
void CRidgeNetcar::TrackCourse()
{
    UpdateDirection();
}

typedef char check_phys[sizeof(Phys) == 1888 ? 1 : -1];
#define OFS(m) ((unsigned)&((CRidgeNetcar *)0)->m)
typedef char check_a[OFS(phys) == 5792 && OFS(receivedBoost) == 1836 && OFS(directionX) == 2128 && OFS(input) == 7692 && OFS(effectScale) == 7956 && OFS(timeScale) == 9928 && OFS(boostLevel) == 10036 && OFS(boostFallGain) == 10084 && OFS(rot) == 208 && OFS(receivedBoost) == 1836 && OFS(skidState) == 2104 && OFS(follow) == 7816 && OFS(spinAngle) == 9544 && OFS(replayState) == 9912 && OFS(rearRadius) == 10024 && OFS(flameFade) == 10096 && OFS(boostShare) == 1792 && OFS(up) == 2192 && OFS(wheels) == 8064 && OFS(receivedBrake) == 1744 && OFS(bodyMat) == 1152 && OFS(prevWheelPos) == 2000 && OFS(steer3) == 9216 && OFS(bodyOffset) == 9728 && OFS(wheel1Spin) == 532 ? 1 : -1];
