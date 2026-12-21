/* The computer driven car (retail 0x0c078c to 0x0c19e4, "RRP::CRidgeComcar"). It derives
   from the race car (constructed and destroyed in another object file) and drives itself:
   two setups (from a car table row or from a spec record), the per frame move split into
   virtual steps that are skipped while the car is replayed (mode 2), the boost gauge, the
   frame time scale, and the course following step that places the car on the course line. */

#include <string.h>

union Angle {
    float a;
};

struct Vec4 {
    float x, y, z, w;
};

extern "C" {
extern "C" void _ZN3Car9CRidgeCarC2Ev(void *car);
void RidgeCarBaseDestructor(void *car);
void Vec3ScaleSelf(Vec4 *v, float len);
Angle *WrapAngleSplitTurn(Angle *a);
void RidgeCarApplySpec(void *car, void *param);
void CarWheelsSetLoad(void *wheels, Vec4 weight, float mass);
void CarWheelsCalcSlip(void *car);
void RidgeCarCalcMotion(void *car, int hold);
void RidgeCarIntegrate(void *car);
float RandomStepFloat(void *o);
void Vec3SubInl(Vec4 *out, Vec4 *a, Vec4 *b);
float Vec3LengthInl(Vec4 *v);
}

struct Mat34 {
    float m[3][4];
    Mat34 &SetIdentity() __asm__("_ZN5Mat3411SetIdentityEv");
    Mat34 &RotatePlane(Angle a, int i, int j) __asm__("_ZN5Mat3411RotatePlaneE5Angleii");
};

struct Mat43p {
    float m[4][4];
    Mat43p &SetIdentity() __asm__("_ZN6Mat43p11SetIdentityEv");
};

/* A course line point: the lateral offset and the heading (65536 to a turn). */
struct CourseLine {
    float f;
    short h;
    short pad;
};

/* A position and its Euler angles. */
struct Pose {
    Vec4 pos;
    float rx;
    float heading;
    float rz;
    float rw;
};

extern void *g_bodyRecord;
extern int g_comcarCatchUp;
extern int g_playerCar;

/* The course collision areas of the map manager. */
struct CourseAreas {
    char p0[8];
    volatile int sections; /* the number of road sections; read again at every use */
    float GetPointHeading(int i) __asm__("_ZN11CourseAreas15GetPointHeadingEi");
    float WrapDistance(float d) __asm__("_ZN11CourseAreas12WrapDistanceEf");
    void GetRoadPosition(float side, float d, float *px, float *py, float *pz)
        __asm__("_ZN11CourseAreas15GetRoadPositionEPfS0_S0_ff");
    int Count() { return sections; }
};
struct MapMgr {
    CourseAreas *Areas() { return &areas; }
    char m0[12240];
    CourseAreas areas;
};
extern MapMgr g_mapManager;

/* The race car base (another object file). */
struct CRidgeCar {
    CRidgeCar() { _ZN3Car9CRidgeCarC2Ev(this); }
    ~CRidgeCar() { RidgeCarBaseDestructor(this); }
};

/* The car's parameter block (360 bytes), as loaded by RidgeCarApplySpec. */
struct CarParam {
    int m[90];
};

/* A row of the computer car table (396 bytes). */
struct CarRow {
    int m0;
    CarParam param;
    char p364[28];
    float m392;
};

/* A spec record. */
struct Spec {
    char p0[28];
    CarParam param;
};

/* The car's own copy of its parameter block. */
struct ParamCopy {
    CarParam param;
    char p360[36];
};

/* The car's physics record (+5792, 1888 bytes). */
struct Phys {
    Pose cur;              /* 0 */
    Pose prev;             /* 32 */
    char p64[128];
    Vec4 worldVel;             /* 192: velocity per second */
    char p208[16];
    Vec4 localVel;             /* 224: velocity */
    char p240[96];
    Vec4 prevLocalVel;             /* 336: previous velocity */
    Vec4 prevWorldVel;             /* 352: previous velocity per second */
    char p368[16];
    Vec4 weight;             /* 384 */
    char p400[28];
    int section;              /* 428: section */
    int prevSection;              /* 432: previous section */
    int sectionChanged;              /* 436: section changed */
    float m440;
    float m444;
    float m448;
    int m452;
    float m456;            /* 456 */
    char p460[12];
    int courseDistance;              /* 472: distance in 1/100 */
    float m476;
    int m480;
    int m484;
    int m488;
    int totalDistance;              /* 492: total distance */
    int m496;
    char p500[268];
    Mat43p bodyMat;           /* 768: body matrix */
    char p832[148];
    float groundHeight;            /* 980: ground height */
    char p984[76];
    float mass;           /* 1060 */
    char p1064[32];
    float speed;           /* 1096: speed */
    float m1100;           /* 1100 */
    char p1104[168];
    char random[616];       /* 1272 */
};

/* The driving record (+7092). */
struct Drive {
    int m0;
    int m4;
    char p8[8];
    float m16;
    float m20;
    char p24[4];
    float m28;
    char p32[48];
    float m80;
    char p84[40];
    float m124;            /* heading */
    int m128;
    char p132[16];
    float m148;
    float m152;
    CarParam *paramInUse;        /* the parameter block in use */
    ParamCopy paramCopy;        /* 160 */
    char p556[20];
    float m576;
};

struct Lane {
    char p0[128];
    float m128;
};

/* The course follower (+7816). */
struct Follow {
    Lane *m0;
    char p4[20];
    float m24;
};

/* Clears the shared computer car counter on construction. */
struct ComCount {
    ComCount() { g_comcarCatchUp = 0; }
};

namespace RRP {

class CRidgeComcar : public CRidgeCar, public ComCount {
public:
    CRidgeComcar();
    virtual ~CRidgeComcar();
    virtual void Start();
    virtual void Step();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void Stop();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void PublishState();
    virtual void v21();
    virtual void UpdateDirection();
    virtual void UpdateBodyRecord();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void UpdateRoadState();
    virtual void UpdateSweep();
    virtual void MeasureRoadBend();
    virtual void UpdatePedals();
    virtual void UpdateFollower();
    virtual void UpdateSteering();
    virtual void FrameSteps();
    virtual void TimeScaleStep();
    virtual void RoadStateStep();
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
    virtual void MoveAlongCourse(float a, float b, float c);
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
    virtual void UpdateHeadingWave();
    virtual void HoldBrake();
    virtual void v65();
    virtual void BoostGaugeStep();
    virtual void StepBoostAndTimeScale();
    virtual void Frame();

    /* The direction record: x and z of the direction vector and the heading. */
    void SetDir(float h, float x, float z)
    {
        directionX = x;
        directionZ = z;
        heading = h;
    }
    void SetupFromTable(int i, CarRow *tab);
    void SetupFromSpec(Spec *s);
    void LoadSpec(Spec *s);

    char p4[2124];
    float directionX;           /* 2128 */
    float directionZ;
    float heading;
    float courseHeight;
    float courseDist;           /* 2144: distance along the course */
    float courseSide;
    char p2152[104];
    float prevCourseDist;           /* 2256: previous distance */
    float prevCourseHeight;
    char p2264[3528];
    Phys phys;             /* 5792 */
    char p7680[8];
    Spec *spec;           /* 7688 */
    unsigned input;        /* 7692: input bits */
    char p7696[84];
    float boostStart;           /* 7780 */
    char p7784[4];
    float boostMax;           /* 7788 */
    char p7792[24];
    Follow follow;          /* 7816 */
    char p7844[112];
    float effectScale;           /* 7956 */
    char p7960[104];
    char wheels[1508];      /* 8064 */
    float startDist;           /* 9572 */
    char p9576[336];
    int replayState;             /* 9912: 2 while replayed */
    char p9916[4];
    float timeScaleBase;           /* 9920 */
    float timeScaleCar;
    float timeScale;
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
    CourseLine *courseLine;    /* 10116: the course line */
    int m10120;
    int m10124;
    int m10128;
    int m10132;
    int m10136;
    int m10140;
};

}

using namespace RRP;

/* @draft 0x0c078c us _ZN3RRP12CRidgeComcarC2Ev
   WHAT IT DOES: Builds the race car, clears the two shared counters, and starts with no
   target (-1) and one lap (base object constructor).
   DIFFERS: scheduling only: retail clears g_comcarCatchUp before forming the vtable address and
   stores 10140 before 10136; every statement order, a clearing base class and volatile
   globals were tried. */
/* @draft 0x0c07e0 us _ZN3RRP12CRidgeComcarC1Ev
   WHAT IT DOES: The same (complete object constructor).
   DIFFERS: as the base object constructor. */
CRidgeComcar::CRidgeComcar()
{
    m10140 = 1;
    m10136 = -1;
    m10120 = 0;
    g_playerCar = 0;
}

/* @implements 0x0c0834 us _ZN3RRP12CRidgeComcarD2Ev
   WHAT IT DOES: Destroys the race car (base object destructor). */
/* @implements 0x0c085c us _ZN3RRP12CRidgeComcarD1Ev
   WHAT IT DOES: The same (complete object destructor). */
/* @implements 0x0c0884 us _ZN3RRP12CRidgeComcarD0Ev
   WHAT IT DOES: The same, then frees the car (deleting destructor). */
CRidgeComcar::~CRidgeComcar()
{
}

/* @implements 0x0c08bc us _ZN3RRP12CRidgeComcar5StartEv
   WHAT IT DOES: Nothing for a computer car. */
void CRidgeComcar::Start()
{
}

/* @implements 0x0c08c4 us _ZN3RRP12CRidgeComcar4StepEv
   WHAT IT DOES: The per frame move: the computer car's frame (slot 68), then the car's
   virtual step at slot 20. */
void CRidgeComcar::Step()
{
    Frame();
    PublishState();
}

/* @implements 0x0c0900 us _ZN3RRP12CRidgeComcar4StopEv
   WHAT IT DOES: Nothing for a computer car. */
void CRidgeComcar::Stop()
{
}

/* @implements 0x0c0908 us _ZN3RRP12CRidgeComcar15UpdateDirectionEv
   WHAT IT DOES: Builds the car's direction vector from its position (y relative to the
   ground height), scales it to length 1000, and stores it with the heading. */
void CRidgeComcar::UpdateDirection()
{
    Vec4 v;
    v.x = phys.cur.pos.x;
    v.y = -(phys.cur.pos.y - phys.groundHeight);
    v.z = -phys.cur.pos.z;
    v.w = 1.0f;
    Vec3ScaleSelf(&v, 1000.0f);
    SetDir(phys.cur.heading, v.x, v.z);
}

/* @draft 0x0c0984 us _ZN3RRP12CRidgeComcar14SetupFromTableEiP6CarRow
   WHAT IT DOES: Sets the car up from row i of a car table: clears the physics record, loads
   the row's parameters, keeps them, takes the start heading from the direction vector,
   computes the heading a quarter turn on (wrapped into -pi..pi), and starts the driving
   record (gear, speeds, lane offset) and the course follower.
   DIFFERS: scheduling only: retail loads the heading word into v1 and stores it after the
   quarter-turn constant's load, and interleaves the ra/s5 restores with the last stores.
   2026-11-16 diagnosis (no edit): sched1 leaves lui LC4 / lw word / lwc1 LC4 / addiu a0 / sw
   word, which is exactly retail's order with word = v1; but lreg (update_equiv_regs) then moves
   the set-once, used-once pseudos 201 (lw of a) and 205/207 (the 1.5707964 load) down to their
   uses (insns 266, 265/264), so their lives no longer overlap and both get v0. Retail's pseudos
   were not moved; what blocks the move there is not yet known (not the source order). The
   epilogue interleave (lw ra/s5 between sw 10124/10128) is a separate sched2 tie, not studied. */
void CRidgeComcar::SetupFromTable(int i, CarRow *tab)
{
    Phys *p = &phys;
    Follow *f = &follow;
    Drive *d = (Drive *)((char *)this + 7092);
    memset(p, 0, sizeof(Phys));
    CarRow *r = &tab[i];
    CarParam *prm = &r->param;
    RidgeCarApplySpec(this, prm);
    d->paramInUse = prm;
    d->m152 = r->m392;
    d->m80 = 2.0f;
    Angle a;
    a.a = heading;
    WrapAngleSplitTurn(&a);
    *(Angle *)&phys.cur.heading = a;
    Angle b;
    b.a = phys.cur.heading + 1.5707964f;
    WrapAngleSplitTurn(&b);
    d->m124 = b.a;
    if (3.1415927f < b.a)
        d->m124 = b.a - 6.2831855f;
    else if (b.a < -3.1415927f)
        d->m124 = b.a + 6.2831855f;
    d->m4 = 1;
    d->m0 = 1;
    d->m16 = d->m20 = p->m456;
    d->m28 = RandomStepFloat(p->random) * 3.0f + 5.0f;
    Lane *l = f->m0;
    float g = RandomStepFloat(p->random);
    g_comcarCatchUp = 0;
    d->m576 = l->m128 + g * 3000.0f;
    f->m24 = 1.0f;
    m10124 = 0;
    m10128 = 0;
    m10132 = 0;
}

/* @draft 0x0c0b3c us _ZN3RRP12CRidgeComcar13SetupFromSpecEP4Spec
   WHAT IT DOES: Sets the car up from a spec record: as the table setup, with the parameter
   block copied into the car, the start heading taken from the course areas at the car's
   start position, and the target and lap counters reset.
   DIFFERS: register allocation: retail keeps the physics record in s2, reuses the spec's s0
   for the constant 1 and the lane in s1 (here s1, s2, s0), plus the heading copy schedule of
   0x0c0984. 2026-11-16 (23 -> 20 words): the counters are cleared 10124, 10128, 10132 in
   source (sched2 issues the last one first), giving retail's 10132, 10124, 10128. */
void CRidgeComcar::SetupFromSpec(Spec *s)
{
    Phys *p = &phys;
    Follow *f = &follow;
    Drive *d = (Drive *)((char *)this + 7092);
    memset(p, 0, sizeof(Phys));
    RidgeCarApplySpec(this, &s->param);
    LoadSpec(s);
    d->m152 = 0.0f;
    d->m80 = 2.0f;
    spec = s;
    Angle a;
    a.a = g_mapManager.Areas()->GetPointHeading((int)startDist);
    WrapAngleSplitTurn(&a);
    *(Angle *)&phys.cur.heading = a;
    Angle b;
    b.a = phys.cur.heading + 1.5707964f;
    WrapAngleSplitTurn(&b);
    d->m124 = b.a;
    if (3.1415927f < b.a)
        d->m124 = b.a - 6.2831855f;
    else if (b.a < -3.1415927f)
        d->m124 = b.a + 6.2831855f;
    d->m4 = 1;
    d->m0 = 1;
    d->m16 = d->m20 = p->m456;
    d->m28 = RandomStepFloat(p->random) * 3.0f + 5.0f;
    Lane *l = f->m0;
    float g = RandomStepFloat(p->random);
    g_comcarCatchUp = 0;
    m10140 = 1;
    d->m576 = l->m128 + g * 3000.0f;
    m10136 = -1;
    f->m24 = 1.0f;
    m10124 = 0;
    m10128 = 0;
    m10132 = 0;
}

/* @implements 0x0c0d00 us _ZN3RRP12CRidgeComcar8LoadSpecEP4Spec
   WHAT IT DOES: Copies the spec's parameter block into the car's own copy and uses it. */
void CRidgeComcar::LoadSpec(Spec *s)
{
    Drive *d = (Drive *)((char *)this + 7092);
    memset(&d->paramCopy, 0, sizeof(ParamCopy));
    d->paramCopy.param = s->param;
    d->paramInUse = &d->paramCopy.param;
}

/* @implements 0x0c0d98 us _ZN3RRP12CRidgeComcar10FrameStepsEv
   WHAT IT DOES: The computer car's frame steps: clears the global body record, runs the
   driving steps (only the brake hold and the follower step while replayed), then the wheel
   loads, the wheel slip, the body record, the motion and its integration. */
void CRidgeComcar::FrameSteps()
{
    Phys *p = &phys;
    memset(g_bodyRecord, 0, 1632);
    if (replayState != 2) {
        UpdateRoadState();
        UpdateSweep();
        MeasureRoadBend();
        UpdatePedals();
        UpdateFollower();
        UpdateSteering();
        UpdateHeadingWave();
    } else {
        HoldBrake();
        UpdateFollower();
    }
    CarWheelsSetLoad(wheels, p->weight, p->mass);
    CarWheelsCalcSlip(this);
    UpdateBodyRecord();
    RidgeCarCalcMotion(this, 0);
    RidgeCarIntegrate(this);
}

/* @draft 0x0c0edc us _ZN3RRP12CRidgeComcar14BoostGaugeStepEv
   WHAT IT DOES: The boost gauge state machine (0 idle, 1 rising, 2 holding, 3 falling): the
   computer car boosts whenever its boost input is set. Sets the speed factor, capped at 2.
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
void CRidgeComcar::BoostGaugeStep()
{
    Phys *p = &phys;
    float add = 0.0f;
    int done = 0;

    switch (boostState) {
    case 0:
        if (input & 0x10000) {
            boostLevel = boostStart;
            boostState = 1;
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
        if (input & 0x10000) {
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

/* @implements 0x0c10e8 us _ZN3RRP12CRidgeComcar21StepBoostAndTimeScaleEv
   WHAT IT DOES: Runs the boost step, then sets the frame time scale (base scale times the
   car's own scale times the boost factor, capped at 3), its reciprocal and per-second forms,
   and the effect scale (at least 1). */
void CRidgeComcar::StepBoostAndTimeScale()
{
    BoostGaugeStep();
    timeScale = timeScaleBase * timeScaleCar * boostFactor;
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

/* @implements 0x0c1190 us _ZN3RRP12CRidgeComcar5FrameEv
   WHAT IT DOES: The computer car's frame: time scale, the frame steps, the direction
   vector. */
void CRidgeComcar::Frame()
{
    StepBoostAndTimeScale();
    FrameSteps();
    UpdateDirection();
}

/* @implements 0x0c11dc us _ZN3RRP12CRidgeComcar13TimeScaleStepEv
   WHAT IT DOES: Time scale, then clears the global body record. */
void CRidgeComcar::TimeScaleStep()
{
    void *b = g_bodyRecord;
    StepBoostAndTimeScale();
    memset(b, 0, 1632);
}

/* @implements 0x0c121c us _ZN3RRP12CRidgeComcar13RoadStateStepEv
   WHAT IT DOES: The road state update unless replayed. */
void CRidgeComcar::RoadStateStep()
{
    if (replayState != 2)
        UpdateRoadState();
}

/* @implements 0x0c1250 us _ZN3RRP12CRidgeComcar9SweepStepEv
   WHAT IT DOES: The sweep update unless replayed. */
void CRidgeComcar::SweepStep()
{
    if (replayState != 2)
        UpdateSweep();
}

/* @implements 0x0c1284 us _ZN3RRP12CRidgeComcar12RoadBendStepEv
   WHAT IT DOES: The measure of the bend ahead unless replayed. */
void CRidgeComcar::RoadBendStep()
{
    if (replayState != 2)
        MeasureRoadBend();
}

/* @implements 0x0c12b8 us _ZN3RRP12CRidgeComcar9PedalStepEv
   WHAT IT DOES: Holds the brake when replayed, otherwise sets the pedals. */
void CRidgeComcar::PedalStep()
{
    if (replayState == 2)
        HoldBrake();
    else
        UpdatePedals();
}

/* @implements 0x0c12f0 us _ZN3RRP12CRidgeComcar12FollowerStepEv
   WHAT IT DOES: The course follower's step. */
void CRidgeComcar::FollowerStep()
{
    UpdateFollower();
}

/* @implements 0x0c1314 us _ZN3RRP12CRidgeComcar12SteeringStepEv
   WHAT IT DOES: The steering update unless replayed. */
void CRidgeComcar::SteeringStep()
{
    if (replayState != 2)
        UpdateSteering();
}

/* @implements 0x0c1348 us _ZN3RRP12CRidgeComcar13WheelLoadStepEv
   WHAT IT DOES: The heading wave (slot 63) unless replayed, then the wheel loads. */
void CRidgeComcar::WheelLoadStep()
{
    Phys *p = &phys;
    if (replayState != 2)
        UpdateHeadingWave();
    CarWheelsSetLoad(wheels, p->weight, p->mass);
}

/* @implements 0x0c13c0 us _ZN3RRP12CRidgeComcar13WheelSlipStepEv
   WHAT IT DOES: The wheels' slip. */
void CRidgeComcar::WheelSlipStep()
{
    CarWheelsCalcSlip(this);
}

/* @implements 0x0c13dc us _ZN3RRP12CRidgeComcar14BodyRecordStepEv
   WHAT IT DOES: The body record update (slot 23). */
void CRidgeComcar::BodyRecordStep()
{
    UpdateBodyRecord();
}

/* @implements 0x0c1400 us _ZN3RRP12CRidgeComcar10MotionStepEv
   WHAT IT DOES: The motion step. */
void CRidgeComcar::MotionStep()
{
    RidgeCarCalcMotion(this, 0);
}

/* @implements 0x0c141c us _ZN3RRP12CRidgeComcar13IntegrateStepEv
   WHAT IT DOES: Integrates the motion. */
void CRidgeComcar::IntegrateStep()
{
    RidgeCarIntegrate(this);
}

/* @implements 0x0c1438 us _ZN3RRP12CRidgeComcar13DirectionStepEv
   WHAT IT DOES: The direction vector (slot 22). */
void CRidgeComcar::DirectionStep()
{
    UpdateDirection();
}

/* @draft 0x0c145c us _ZN3RRP12CRidgeComcar15MoveAlongCourseEfff
   WHAT IT DOES: Moves the computer car along the course line (skipped while replayed): keeps
   the previous pose and velocities, advances the distance by a * (frame scale * b + c) and
   lets the course areas wrap it, looks up the course line point (lateral offset and heading)
   for the new section, places the car there (scaled by 1/1000, y and z flipped), sets its
   heading, velocity and course heading (a quarter turn on, wrapped into -pi..pi, plus the
   pending steer), rebuilds the body matrix from the angles and the position, and derives the
   per-second velocity and the speed.
   DIFFERS: 2 words: retail loads the heading before the quarter turn constant (after the
   constant's lui); here the constant loads first. Reading the heading into a float local
   first gives the same code, so the insn order going into sched2 is not what decides it.
   (Indexing courseLine[sec] directly, not through an element pointer, gives retail's offset-first
   addu for the course line lookup.)
   sched2 trace (-fsched-verbose=4): the quarter turn constant is a reload-made pool load
   (insn 569, with its lui 570) after the heading load (290) in insn order; the heading load
   only has an anti dependence on the preceding call, so 290 is ready at the same cycle as
   570. 570 wins (higher priority, via 569), then at the next cycle 569 beats 290 although 290
   has the lower luid: both are class 3 against the lui, so 569 has the higher priority or
   more dependents (its f0 output dependence on the next call). Retail picks 290 there. No
   source lever identified from this; no change made. */
void CRidgeComcar::MoveAlongCourse(float a, float b, float c)
{
    CourseAreas *ar = g_mapManager.Areas();
    Phys *p = &phys;
    Vec4 v = {0.0f, 0.0f, 0.0f, 0.0f};

    if (replayState == 2)
        return;
    prevCourseDist = courseDist;
    prevCourseHeight = courseHeight;
    Drive *d = (Drive *)((char *)this + 7092);
    p->prev = p->cur;
    p->prevLocalVel = p->localVel;
    p->prevWorldVel = p->worldVel;
    float step = a * (timeScale * b + c);
    float dist = courseDist + step;
    dist = ar->WrapDistance(dist);
    int sec = (int)dist;
    float x = courseLine[sec].f;
    float h = (float)-courseLine[sec].h * 9.58738e-05f;
    p->prevSection = p->section;
    p->section = sec;
    heading = h;
    ar->GetRoadPosition(x, dist, &v.x, &v.y, &v.z);
    courseHeight = v.y;
    courseSide = x;
    courseDist = dist;
    v.y = -v.y;
    v.z = -v.z;
    v.w = 1.0f;
    Vec3ScaleSelf(&v, 0.001f);
    p->cur.pos = v;
    float hh = h;
    WrapAngleSplitTurn((Angle *)&hh);
    Vec4 *vel = &p->localVel;
    vel->x = 0.0f;
    *(Angle *)&phys.cur.heading = *(Angle *)&hh;
    vel->z = step;
    vel->w = 1.0f;
    vel->y = 0.0f;
    Vec3ScaleSelf(vel, 59.999996f);
    Angle k;
    k.a = phys.cur.heading + 1.5707964f;
    WrapAngleSplitTurn(&k);
    d->m124 = k.a;
    if (3.1415927f < k.a)
        d->m124 = k.a - 6.2831855f;
    else if (k.a < -3.1415927f)
        d->m124 = k.a + 6.2831855f;
    d->m124 = d->m124 + d->m148;
    d->m148 = 0.0f;
    d->m128 = 0;
    p->bodyMat.SetIdentity();
    Mat34 rot;
    rot.SetIdentity();
    Angle m;
    m.a = -p->cur.rz;
    WrapAngleSplitTurn(&m);
    rot.RotatePlane(m, 0, 1);
    Angle n;
    n.a = -p->cur.rx;
    WrapAngleSplitTurn(&n);
    rot.RotatePlane(n, 1, 2);
    Angle o;
    o.a = -p->cur.heading;
    WrapAngleSplitTurn(&o);
    rot.RotatePlane(o, 2, 0);
    *(Mat34 *)p->bodyMat.m = rot;
    Vec4 *tr = (Vec4 *)p->bodyMat.m[3];
    *tr = p->cur.pos;
    Vec4 t;
    Vec3SubInl(&t, &p->cur.pos, &p->prev.pos);
    p->worldVel = t;
    Vec3ScaleSelf(&p->worldVel, 60.0f);
    p->speed = Vec3LengthInl(&p->worldVel);
}

/* @draft 0x0c1860 us _ZN3RRP12CRidgeComcar11TrackCourseEv
   WHAT IT DOES: Tracks the car along the course: when the course section changed, adds the
   section step (102 per section, wrapped around the lap) to the distance and the absolute
   change to the total distance (capped at 2e9); then splits the position along the course
   into its fraction and scaled forms, keeps the previous scaled distance, sets the speed along
   the course per second, and runs the direction vector step.
   HOW: the section count is read as a volatile int: combine does not fold an address into a
   volatile load, so the areas' address keeps its own +12240 and the load its +8. */
void CRidgeComcar::TrackCourse()
{
    Phys *p = &phys;
    p->sectionChanged = 0;
    if (p->prevSection != p->section) {
        int n = g_mapManager.Areas()->Count();
        int d = p->section - p->prevSection;
        if (n >> 1 < d)
            d -= n;
        if (d < -(n >> 1))
            d += n;
        int pos = p->courseDistance + d * 102;
        int a = pos - p->m496;
        if (a < 0)
            a = -a;
        p->sectionChanged = 1;
        p->courseDistance = pos;
        if (a / 100 > 0) {
            p->totalDistance += a;
            if (p->totalDistance > 1999999999)
                p->totalDistance = 2000000000;
            p->m496 = p->courseDistance;
        }
    }
    p->m452 = 0;
    p->m456 = 0.0f;
    float f = courseDist - (int)courseDist;
    p->m488 = p->m484;
    p->m448 = f;
    p->m440 = f * 1.024f;
    p->m476 = p->m440;
    p->m444 = courseSide * 1.024f;
    p->m484 = p->courseDistance + (int)(p->m440 * 100.0f);
    p->m480 = (int)(courseDist * 100.0f);
    p->m1100 = (courseDist - prevCourseDist) / 0.016666668f;
    UpdateDirection();
}

typedef char check_phys[sizeof(Phys) == 1888 ? 1 : -1];
typedef char check_drive[sizeof(Drive) == 580 ? 1 : -1];
#define OFS(m) ((unsigned)&((CRidgeComcar *)0)->m)
typedef char check_a[OFS(phys) == 5792 && OFS(spec) == 7688 && OFS(follow) == 7816 && OFS(startDist) == 9572 && OFS(replayState) == 9912 && OFS(boostLevel) == 10036 && OFS(courseLine) == 10116 && OFS(m10140) == 10140 && OFS(wheels) == 8064 && OFS(effectScale) == 7956 && OFS(directionX) == 2128 ? 1 : -1];
