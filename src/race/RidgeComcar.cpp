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

/* An angle wrapped when it is made from a value. */
struct WrappedAngle {
    Angle v;
    WrappedAngle(float x)
    {
        v.a = x;
        WrapAngleSplitTurn(&v);
    }
};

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
class CCar;
extern CCar *g_playerCar;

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
    char p0[12240];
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
    int unread0;
    CarParam param;
    char p364[28];
    float gripTime;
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
    float roadMetres;
    float sideMetres;
    float segmentShare;
    float clearedAtTrack452;
    float roomShare;            /* 456 */
    char p460[12];
    int courseDistance;              /* 472: distance in 1/100 */
    float roadMetresCopy;
    int courseHundredths;
    int distanceHundredths;
    int prevDistanceHundredths;
    int totalDistance;              /* 492: total distance */
    int odometerDistance;
    char p500[268];
    Mat43p bodyMat;           /* 768: body matrix */
    char p832[148];
    float groundHeight;            /* 980: ground height */
    char p984[76];
    float mass;           /* 1060 */
    char p1064[32];
    float speed;           /* 1096: speed */
    float courseRate;           /* 1100 */
    char p1104[168];
    char random[616];       /* 1272 */
};

/* The driving record (+7092). */
struct Drive {
    int mode;
    int computerDriven;
    char p8[8];
    float roomShareTarget;
    float roomShare;
    char p24[4];
    float idleTime;
    char p32[48];
    float setAtSetup80;
    char p84[40];
    float targetHeading;            /* heading */
    int headingWaveOn;     /* 128: the heading wave (slot 63) runs */
    char p132[16];
    float pendingSteer;
    float gripTime;
    CarParam *paramInUse;        /* the parameter block in use */
    ParamCopy paramCopy;        /* 160 */
    char p556[20];
    float startRpm;
};

struct Lane {
    char p0[128];
    float idleRpm;
};

/* The course follower (+7816). */
struct Follow {
    Lane *spec;
    char p4[20];
    float grip;
};

/* The second base: clears the shared catch-up flag before the vtable pointer is set. */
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
    int clearedAtStart10120;
    float pace;
    float catchUpTime;
    int catchUp;
    int lastStateTime;
    int waitingFirstState;
};

}

using namespace RRP;

/* @implements 0x0c078c us _ZN3RRP12CRidgeComcarC2Ev
   WHAT IT DOES: Builds the race car, clears the two shared counters, and starts with no
   target (-1) and one lap (base object constructor).
   HOW: a second base clears the flag before the vtable pointer is set; the player's car is a
   pointer, so its store does not wait for the car's own words. */
/* @implements 0x0c07e0 us _ZN3RRP12CRidgeComcarC1Ev
   WHAT IT DOES: The same (complete object constructor). */
CRidgeComcar::CRidgeComcar()
{
    g_playerCar = 0;
    clearedAtStart10120 = 0;
    lastStateTime = -1;
    waitingFirstState = 1;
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

/* @implements 0x0c0984 us _ZN3RRP12CRidgeComcar14SetupFromTableEiP6CarRow
   WHAT IT DOES: Sets the car up from row i of a car table: clears the physics record, loads
   the row's parameters, keeps them, takes the start heading from the direction vector,
   computes the heading a quarter turn on (wrapped into -pi..pi), and starts the driving
   record (gear, speeds, lane offset) and the course follower.
   HOW: the angles are made with a class that wraps the value; +10124 and +10128 are floats, so
   their clears stay behind the follower's 1.0. */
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
    d->gripTime = r->gripTime;
    d->setAtSetup80 = 2.0f;
    *(WrappedAngle *)&phys.cur.heading = WrappedAngle(heading);
    WrappedAngle across(phys.cur.heading + 1.5707964f);
    d->targetHeading = across.v.a;
    if (3.1415927f < across.v.a)
        d->targetHeading = across.v.a - 6.2831855f;
    else if (across.v.a < -3.1415927f)
        d->targetHeading = across.v.a + 6.2831855f;
    d->computerDriven = 1;
    d->mode = 1;
    d->roomShareTarget = d->roomShare = p->roomShare;
    d->idleTime = RandomStepFloat(p->random) * 3.0f + 5.0f;
    Lane *l = f->spec;
    float g = RandomStepFloat(p->random);
    g_comcarCatchUp = 0;
    d->startRpm = l->idleRpm + g * 3000.0f;
    f->grip = 1.0f;
    pace = 0.0f;
    catchUpTime = 0.0f;
    catchUp = 0;
}

/* @implements 0x0c0b3c us _ZN3RRP12CRidgeComcar13SetupFromSpecEP4Spec
   WHAT IT DOES: Sets the car up from a spec record: as the table setup, with the parameter
   block copied into the car, the start heading taken from the course areas at the car's
   start position, and the target and lap counters reset.
   HOW: ends as the table setup does: the lane and the random step are read first, the shared flag
   is cleared, and the car's own words are set last, 10140 at the end. */
void CRidgeComcar::SetupFromSpec(Spec *s)
{
    Phys *p = &phys;
    Follow *f = &follow;
    Drive *d = (Drive *)((char *)this + 7092);
    memset(p, 0, sizeof(Phys));
    RidgeCarApplySpec(this, &s->param);
    LoadSpec(s);
    d->gripTime = 0.0f;
    d->setAtSetup80 = 2.0f;
    spec = s;
    *(WrappedAngle *)&phys.cur.heading = WrappedAngle(g_mapManager.Areas()->GetPointHeading((int)startDist));
    WrappedAngle across(phys.cur.heading + 1.5707964f);
    d->targetHeading = across.v.a;
    if (3.1415927f < across.v.a)
        d->targetHeading = across.v.a - 6.2831855f;
    else if (across.v.a < -3.1415927f)
        d->targetHeading = across.v.a + 6.2831855f;
    d->roomShareTarget = d->roomShare = p->roomShare;
    d->computerDriven = 1;
    d->mode = 1;
    d->idleTime = RandomStepFloat(p->random) * 3.0f + 5.0f;
    Lane *l = f->spec;
    float g = RandomStepFloat(p->random);
    g_comcarCatchUp = 0;
    d->startRpm = l->idleRpm + g * 3000.0f;
    f->grip = 1.0f;
    pace = 0.0f;
    catchUpTime = 0.0f;
    catchUp = 0;
    lastStateTime = -1;
    waitingFirstState = 1;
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

/* @implements 0x0c0edc us _ZN3RRP12CRidgeComcar14BoostGaugeStepEv
   WHAT IT DOES: The boost gauge state machine (0 idle, 1 rising, 2 holding, 3 falling): the
   computer car boosts whenever its boost input is set. Sets the speed factor, capped at 2.
   HOW: the step of the hold time is written in both the rising and the holding case: the
   compiler joins the two after registers are given out, so the flag counts one more use and the
   zero of the hold time stays in the factor's register. */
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
        boostHold -= boostHoldStep;
        if (boostHold <= add) {
            done = 1;
            boostHold = add;
        }
        break;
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

/* @implements 0x0c145c us _ZN3RRP12CRidgeComcar15MoveAlongCourseEfff
   WHAT IT DOES: Moves the computer car along the course line (skipped while replayed): keeps
   the previous pose and velocities, advances the distance by a * (frame scale * b + c) and
   lets the course areas wrap it, looks up the course line point (lateral offset and heading)
   for the new section, places the car there (scaled by 1/1000, y and z flipped), sets its
   heading, velocity and course heading (a quarter turn on, wrapped into -pi..pi, plus the
   pending steer), rebuilds the body matrix from the angles and the position, and derives the
   per-second velocity and the speed.
   HOW: WrapAngleSplitTurn returns its argument, so v0 is taken right after the call and the
   heading word is loaded into v1 before the quarter turn constant. The course line is indexed
   directly (courseLine[sec]), not through an element pointer, which gives the offset-first addu. */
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
    d->targetHeading = k.a;
    if (3.1415927f < k.a)
        d->targetHeading = k.a - 6.2831855f;
    else if (k.a < -3.1415927f)
        d->targetHeading = k.a + 6.2831855f;
    d->targetHeading = d->targetHeading + d->pendingSteer;
    d->pendingSteer = 0.0f;
    d->headingWaveOn = 0;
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

/* @implements 0x0c1860 us _ZN3RRP12CRidgeComcar11TrackCourseEv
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
        int a = pos - p->odometerDistance;
        if (a < 0)
            a = -a;
        p->sectionChanged = 1;
        p->courseDistance = pos;
        if (a / 100 > 0) {
            p->totalDistance += a;
            if (p->totalDistance > 1999999999)
                p->totalDistance = 2000000000;
            p->odometerDistance = p->courseDistance;
        }
    }
    p->clearedAtTrack452 = 0.0f;
    p->roomShare = 0.0f;
    float share = courseDist - (float)(int)courseDist;
    p->prevDistanceHundredths = p->distanceHundredths;
    p->segmentShare = share;
    float metres = share * 1.024f;
    p->sideMetres = courseSide * 1.024f;
    p->roadMetres = metres;
    p->roadMetresCopy = metres;
    p->distanceHundredths = p->courseDistance + (int)(metres * 100.0f);
    p->courseHundredths = (int)(courseDist * 100.0f);
    p->courseRate = (courseDist - prevCourseDist) / 0.016666668f;
    UpdateDirection();
}

typedef char check_phys[sizeof(Phys) == 1888 ? 1 : -1];
typedef char check_drive[sizeof(Drive) == 580 ? 1 : -1];
#define OFS(m) ((unsigned)&((CRidgeComcar *)0)->m)
typedef char check_a[OFS(phys) == 5792 && OFS(spec) == 7688 && OFS(follow) == 7816 && OFS(startDist) == 9572 && OFS(replayState) == 9912 && OFS(boostLevel) == 10036 && OFS(courseLine) == 10116 && OFS(waitingFirstState) == 10140 && OFS(wheels) == 8064 && OFS(effectScale) == 7956 && OFS(directionX) == 2128 ? 1 : -1];
