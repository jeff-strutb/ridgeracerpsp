/* The player's car (retail 0x0bfae4 to 0x0c078c, "RRP::CRidgeMycar"). It derives from the
   race car (constructed and destroyed in another object file) and adds the player's own per
   frame steps: the boost gauge state machine, the frame time scaling, the tilt and spin of
   the car's body record, the control word read from the input record and the camera vectors. */

#include <string.h>

struct Vec4 {
    float x, y, z, w;
    void Clear() { x = w = z = y = 0.0f; }
};

/* A vector on a 16-byte boundary whose parts are an array: the first part's store (made off the
   record) stays ahead of the others' (made off the vector). */
enum { VX, VY, VZ, VW };
struct V4f {
    float v[4];
    void Set(float x, float y, float z, float w)
    {
        v[VX] = x;
        v[VY] = y;
        v[VZ] = z;
        v[VW] = w;
    }
} __attribute__((aligned(16)));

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
void FindNearestCourseWall(void *a, void *b, Vec3 *out);
void CarDriveStep(void *car);
void CarWheelsSetLoad(void *wheels, Vec4 weight, float scale);
void CarWheelsCalcSlip(void *car);
void RidgeCarCalcMotion(void *car, int a);
void RidgeCarIntegrate(void *car);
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
    float sideGrip;
    float slipLimit;
    float driveGrip;
    char p16[12];
    char param[4];
};

/* The input record (input). */
struct Pad {
    char p0[3108];
    int gas;
    int brake;
    int handle;
    int shift;
    int sideBrake;
};

struct SpecRef {
    int mode;
    char p4[44];
    union {             /* read and written in order with the floats round it */
        Spec *spec;
        float f48;
    };
    void Set(Spec *s) { *(Spec *volatile *)&spec = s; }
};

/* The car's physics record (+5792, 1888 bytes). */
struct Phys {
    float x, y, z;         /* 0 */
    char p12[8];
    float heading;         /* 20: the car's heading (CRidgeComcar's phys.cur.heading) */
    char p24[40];
    Vec4 wheelLocal[4];    /* 64 */
    Vec4 wheelWorld[4];          /* 128 */
    Vec4 worldVel;             /* 192 */
    char p208[16];
    Vec4 localVel;             /* 224 */
    char p240[144];
    Vec4 weight;             /* 384 */
    char p400[224];
    char matGround[144];        /* 624 */
    char bodyMat[212];        /* 768: the body matrix */
    float groundHeight;            /* 980 */
    char p984[76];
    float mass;           /* 1060 */
    char p1064[32];
    float speed;           /* 1096 */
    char p1100[20];
    V4f tyreForce;             /* 1120 */
    float slipAngle;           /* 1136 */
    int sliding;             /* 1140 */
    char p1144[156];
    SpecRef drive;         /* 1300 */
    char p1352[536];
};

/* The global body record (g_bodyRecord). */
struct Body {
    char p0[64];
    V4f sideForce;
    char p80[224];
    char slipMatrix[200];
    float slipShare;
    float sideForceSize;
    float driveForceSize;
    float excessForce;
    float slipAngleAbs;
};
extern Body *g_bodyRecord;

struct Bits {
    unsigned b0 : 8;
    unsigned gas : 3;
    unsigned brake : 3;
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
    virtual void Start();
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
    virtual void Stop();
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
    void RidgeMycarReadInput();
    void RidgeMycarNothing();
    void BoostGaugeStep();
    void StepBoostAndTimeScale();
    void UpdateBodyRecord();
    void ClearBodyAndStepSubsystems();
    void PlayerFrameStep();
    void RidgeMycarLoadSpec(Spec *s);

    char p4[140];
    char pos[1620];       /* 144 */
    Vec3 wallOffset;            /* 1764 */
    char p1776[112];
    int drawFlag;             /* 1888 */
    char p1892[236];
    float directionX;           /* 2128 */
    float directionZ;
    float heading;
    char p2140[616];
    char courseWalls[3036];      /* 2756 */
    Phys phys;             /* 5792 */
    char p7680[8];
    Spec *spec;           /* 7688 */
    Bits controls;            /* 7692 */
    char p7696[84];
    float boostStart;           /* 7780 */
    char p7784[4];
    float boostMax;           /* 7788 */
    char p7792[48];
    float followGrip;           /* 7840 */
    char p7844[112];
    float effectScale;           /* 7956 */
    char p7960[104];
    char wheels[1848];      /* 8064 */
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

/* @implements 0x0bfc04 us _ZN3RRP11CRidgeMycar5StartEv
   WHAT IT DOES: Nothing for the player's car. */
void CRidgeMycar::Start()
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

/* @implements 0x0bfc40 us _ZN3RRP11CRidgeMycar4StopEv
   WHAT IT DOES: Nothing for the player's car. */
void CRidgeMycar::Stop()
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
        Vec3SetTransformedPointMat43pWrap(&t, p->bodyMat, &p->wheelLocal[i]);
        *(Vec3 *)&p->wheelWorld[i] = *(Vec3 *)&t;
        p->wheelWorld[i].w = 1.0f;
        p->wheelWorld[i].y = -p->wheelWorld[i].y;
        p->wheelWorld[i].z = -p->wheelWorld[i].z;
        Vec3ScaleSelf(&p->wheelWorld[i], 1000.0f);
    }
    CarBuildFrameBlock(g_carEventList, this);
    FindNearestCourseWall(courseWalls, pos, (Vec3 *)&t);
    wallOffset.x = t.x;
    wallOffset.y = t.y;
    wallOffset.z = t.z;
    return drawFlag;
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

/* @implements 0x0bfe38 us RidgeMycarReadInput
   WHAT IT DOES: Packs the input record into the control word: the steering byte, the gas and
   brake levels (7 when pressed), the two shift bits and (except while replayed) the nitro bit.
   HOW: both levels are shifted in place before the first test; the nitro bit is written in the
   first arm of the replay test and cleared in the second, which gives the mask's register. */
void CRidgeMycar::RidgeMycarReadInput()
{
    Pad *pad = input;
    int gasInput = pad->gas;
    int brakeInput = pad->brake;
    int shift = pad->shift;
    int nitro = pad->sideBrake;
    int steer = MapInputTo127(pad->handle, 64, 200);
    int gas = MapInputTo127(gasInput, 0, 100);
    int brake = MapInputTo127(brakeInput, 0, 100);
    gas >>= 4;
    brake >>= 4;
    int up = shift == 1;
    int down = shift == -1;
    if (gas)
        gas = 7;
    if (brake)
        brake = 7;
    controls.b0 = steer;
    controls.gas = gas;
    controls.brake = brake;
    controls.b14 = up;
    controls.b15 = down;
    if (replayState != 2)
        controls.b16 = nitro;
    else
        controls.b16 = 0;
}

/* @implements 0x0bff90 us RidgeMycarNothing
   WHAT IT DOES: Nothing. */
void CRidgeMycar::RidgeMycarNothing()
{
}

/* @implements 0x0bff98 us BoostGaugeStep
   WHAT IT DOES: The boost gauge state machine (0 idle, 1 rising, 2 holding, 3 falling) and
   the resulting speed factor, capped at 2.
   HOW: the step of the hold time is written in both the rising and the holding case: the
   compiler joins the two after registers are given out, so the flag counts one more use and the
   zero of the hold time stays in the factor's register. */
void CRidgeMycar::BoostGaugeStep()
{
    Phys *p = &phys;
    float add = 0.0f;
    int done = 0;

    switch (boostState) {
    case 0:
        if (controls.b16) {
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
        if (controls.b16 && 100.0f <= boostCharge) {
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

/* @implements 0x0c0270 us UpdateBodyRecord
   WHAT IT DOES: Updates the global body record from the car: the heading of the velocity
   seen in the body frame gives the side slip angle (folded into 0..pi/2); below the spec's
   slip limit the lateral force grows with it, above it is the full grip; the force is scaled
   by the frame time, the slip direction and (below 10) the speed. The car's lateral force
   vector is then rotated into the slip frame, capped by the grip, softened past the spec's
   second limit, and rotated back into the world.
   HOW: the force vectors are arrays of four on a 16-byte boundary (V4f). */
void CRidgeMycar::UpdateBodyRecord()
{
    Phys *p = &phys;
    Body *b = g_bodyRecord;
    Spec *spec = p->drive.spec;
    V4f *up = &b->sideForce;
    V4f t;

    up->Set(0.0f, 0.0f, 0.0f, 0.0f);
    p->tyreForce.Set(0.0f, 0.0f, 0.0f, 0.0f);
    Vec3TransformM100((Vec4 *)&t, p->bodyMat, &p->worldVel);
    p->localVel = *(Vec4 *)&t;
    float r = -Atan2Poly(phys.localVel.x, phys.localVel.z);
    p->slipAngle = r;
    b->slipShare = r;
    if (r < 0.0f)
        b->slipShare = -r;
    if (1.5707964f <= b->slipShare)
        b->slipShare = 3.1415927f - b->slipShare;
    b->slipAngleAbs = b->slipShare;
    float lim = spec->slipLimit * 3.1415927f / 180.0f;
    if (b->slipShare < lim) {
        b->slipShare = b->slipShare / lim;
        p->sliding = 0;
        b->sideForceSize = p->mass * 9.8f * b->slipShare * spec->sideGrip;
    } else {
        p->sliding = 1;
        b->sideForceSize = p->mass * 9.8f * spec->sideGrip;
    }
    b->sideForceSize = b->sideForceSize * timeScale;
    if (p->slipAngle < 0.0f)
        b->sideForceSize = -b->sideForceSize;
    if (p->speed < 10.0f)
        b->sideForceSize = b->sideForceSize * (p->speed * 0.1f);
    up->v[VY] = 0.0f;
    up->v[VZ] = 0.0f;
    up->v[VW] = 0.0f;
    b->sideForce.v[VX] = b->sideForceSize;
    _ZN5Mat3411SetIdentityEv(b->slipMatrix);
    Angle a;
    a.a = p->slipAngle;
    WrapAngleSplitTurn(&a.a);
    _ZN5Mat3411RotatePlaneE5Angleii(b->slipMatrix, a, 2, 0);
    Vec3TransformBankE100((Vec4 *)&t, b->slipMatrix, (Vec4 *)up);
    p->tyreForce = t;
    float half = 0.5f;
    float z = p->tyreForce.v[VZ];
    if (z < 0.0f)
        z = -z;
    b->driveForceSize = z;
    b->driveForceSize = b->driveForceSize < p->mass * 9.8f ? b->driveForceSize : p->mass * 9.8f;
    if (p->mass * 9.8f * spec->driveGrip < b->driveForceSize) {
        b->slipAngleAbs = b->slipAngleAbs + b->slipAngleAbs;
        float c = CosPolyHalfTurn(b->slipAngleAbs);
        b->slipAngleAbs = c * c;
        b->excessForce = (b->driveForceSize - p->mass * 9.8f * spec->driveGrip) * b->slipAngleAbs;
        b->driveForceSize = b->excessForce + p->mass * 9.8f * spec->driveGrip;
        if (0.0f < p->tyreForce.v[VZ])
            p->tyreForce.v[VZ] = b->driveForceSize * half;
        else
            p->tyreForce.v[VZ] = -b->driveForceSize * half;
    }
    _ZN5Mat3411SetIdentityEv(b->slipMatrix);
    Angle a2;
    a2.a = -p->slipAngle;
    WrapAngleSplitTurn(&a2.a);
    _ZN5Mat3411RotatePlaneE5Angleii(b->slipMatrix, a2, 2, 0);
    Vec3TransformBankE100((Vec4 *)&t, b->slipMatrix, (Vec4 *)&p->tyreForce);
    p->tyreForce = t;
    Vec3TransformM100((Vec4 *)&t, p->matGround, (Vec4 *)&p->tyreForce);
    p->tyreForce = t;
}

/* @implements 0x0c063c us ClearBodyAndStepSubsystems
   WHAT IT DOES: Clears the global body record, then sets the wheel loads, works out the
   wheels' slip and the body record, and runs the motion and its integration. */
void CRidgeMycar::ClearBodyAndStepSubsystems()
{
    Phys *p = &phys;
    memset(g_bodyRecord, 0, 1632);
    CarWheelsSetLoad(wheels, p->weight, p->mass);
    CarWheelsCalcSlip(this);
    UpdateBodyRecord();
    RidgeCarCalcMotion(this, 0);
    RidgeCarIntegrate(this);
}

/* @implements 0x0c06d4 us PlayerFrameStep
   WHAT IT DOES: The player's frame: time scale, the race step when racing, the body update
   and the direction vector. */
void CRidgeMycar::PlayerFrameStep()
{
    StepBoostAndTimeScale();
    if (replayState >= 0)
        CarDriveStep(this);
    ClearBodyAndStepSubsystems();
    BuildDirectionVector();
}

/* @draft 0x0c071c us RidgeMycarLoadSpec
   WHAT IT DOES: Clears the physics record, loads the spec, and keeps the spec pointer.
   HOW: the volatile store of the spec pointer is a device, not the real source: it only keeps
   retail's two steps, this+7092 and then offset 48, which the compiler otherwise joins.
   DIFFERS (16 of 28 words, same size): this has 6 uses and the spec 4, so this takes s0 here. In
   retail the spec has s0, so it was used more often there; those uses are not found. A plain store
   through Set or a pointer to the drive is always joined to 7140 of this. */
void CRidgeMycar::RidgeMycarLoadSpec(Spec *s)
{
    Phys *p = &phys;
    memset(p, 0, sizeof(Phys));
    RidgeCarApplySpec(this, s->param);
    phys.drive.Set(s);
    spec = s;
    p->drive.mode = 0;
    followGrip = 1.0f;
}

typedef char check_phys[sizeof(Phys) == 1888 ? 1 : -1];
#define OFS(m) ((unsigned)&((CRidgeMycar *)0)->m)
typedef char check_a[OFS(phys) == 5792 && OFS(spec) == 7688 && OFS(replayState) == 9912 && OFS(boostLevel) == 10036 && OFS(input) == 10116 && OFS(eyeOffset) == 10128 && OFS(wheels) == 8064 && OFS(effectScale) == 7956 && OFS(drawFlag) == 1888 && OFS(directionX) == 2128 ? 1 : -1];
