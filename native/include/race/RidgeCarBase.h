/* RidgeCarBase.h: CRidgeCar, a car that is driven: its controls, engine, tyres, suspension and nitro,
 * and the physics step they share. The hierarchy is in race/CarBuffer.h.
 */
#ifndef RACE_RIDGECARBASE_H
#define RACE_RIDGECARBASE_H

#include "race/CarBuffer.h"
#include "race/CarInitBlock.h"
#include "race/CarSpec.h"
#include "race/CarSpeedCurve.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CRidgeCar CRidgeCar;
typedef struct CPlayerInputProxy CPlayerInputProxy;     /* race/PlayerInputProxy.h */

/* The car's controls for a frame. */
typedef union DriveBits {
    uint32_t word;
    struct {
        int32_t steer : 8;      /* -127 to 127, left negative */
        uint32_t gas : 3;       /* 0 to 7 */
        uint32_t brake : 3;
        uint32_t shiftUp : 1;
        uint32_t shiftDown : 1;
        uint32_t nitro : 1;
        uint32_t rest : 15;
    };
} DriveBits;
RR_SIZE32(DriveBits, 0x4);
enum { DRIVE_GAS_FULL = 0x700, DRIVE_NITRO = 0x10000 };     /* in word */

/* A point of the computer cars' line (the course's ComCarLine file, one a course point). */
typedef struct CourseLine {
    float lateral;              /* metres */
    int16_t heading;            /* 65536 to a turn */
    int16_t unread6;
} CourseLine;
RR_SIZE32(CourseLine, 0x8);

enum { NITRO_LIMITED = 0, NITRO_ENDLESS = 1 };              /* CRidgeCar.nitroSupply */
/* CRidgeCar.replayState. Below zero the controls are cleared. */
enum { CAR_DRIVEN = 0, CAR_STATE_1 = 1, CAR_HELD = 2 };     /* held: at the start, or moved by a recording */

typedef struct CRidgeCarVtbl {
    CCarBufferPSPVtbl base;
    void (*PlaceWheels)(CRidgeCar *self);
    void (*PublishState)(CRidgeCar *self);
    void (*LocateOnCourse)(CRidgeCar *self);
} CRidgeCarVtbl;
RR_SIZE32(CRidgeCarVtbl, 0x58);

struct CRidgeCar {
    CCarBufferPSP base;
    int32_t unread1e00;
    int32_t unread1e04;
    CarSpec *spec;
    DriveBits input;
    CarDims dims;               /* the spec's; from frontTravel on in metres, the travels negated */
    NitroTune nitro;
    CarEngine engine;
    CarLimits limits;
    uint8_t unk_1f74[12];
    CarWheels wheels;
    int32_t unread2560;
    float startDist;            /* the place on the grid: along the course, and to the side */
    float startSide;
    int32_t startIndex;

    /* The course's zones. JumpPoint of the course table: course points between which gripFactor is set. */
    int32_t jumpPointCount;
    int32_t jumpPoint;          /* the one the car is in */
    int32_t zoneStart[4];
    int32_t zoneEnd[4];
    float zoneValue[4];
    int32_t steerPointCount;    /* SteerPoint: where the steering is scaled */
    int32_t steerStart[2];
    int32_t steerEnd[2];
    float steerRatio[2];
    float steerScale;
    int32_t headLightPointCount;    /* HeadLightPoint: 255 always on */
    int32_t headLightStart[2];
    int32_t headLightEnd[2];
    int32_t lampDelay;

    /* From the car table. */
    int32_t driftType;
    int32_t grade;
    int32_t nitroFreq;          /* a computer car's nitros left */
    int32_t nitroTrigger;       /* what builds one up: 0 following, 1 beside, 2 ahead of the player */
    float boostTime;            /* a computer car's dash after the start */
    float boostFactor;
    int32_t paceOn;
    float corneringLossRatio;

    Vec4 bodyOffset;
    float frontHeight, rearHeight;
    float wheelHeight[4];
    float wheelSpin;
    float keptRpm;              /* while the car is held */
    int32_t keptGear;
    uint8_t unk_2634[12];
    Mat34 setAtRaceSetup2640;
    Mat34 setAtRaceSetup2670;
    float invMass;
    float steerRate;            /* 1 / the steering's response time */
    float groundDrop;
    float gripFactor;
    int32_t setByCall26b0;
    int32_t wrongWayFrames;
    int32_t replayState;        /* CAR_HELD and so on */
    int32_t lastReplayState;

    /* The rubber band: the car's own time runs faster or slower than the race's. */
    float timeScaleBase;
    float speedFactor;
    float timeScale;
    float timeScaleInv;
    float stepTime;             /* seconds, scaled; stepRate is 1 over it */
    float stepRate;
    float stepTimeInv;          /* the time left for the drawn car */
    float rubberBandEase;
    Vec4 frameVel;              /* the speeds as the race sees them */
    Vec4 frameAccel;
    Vec4 frameAngVel;
    Vec4 frameAngAccel;

    float wheelbase;
    float frontRadius;
    float rearRadius;
    float frontTrack;
    float rearTrack;

    /* The nitro. */
    float boostLevel;           /* 1 none; the speed's factor while it burns */
    float nitroFactor;
    int32_t nitroState;
    float boostCharge;          /* 100 a bottle, 300 at most */
    int32_t boostSlot;          /* the bottle in use */
    float boostHold;
    float boostHoldStep;
    float boostFallStep;
    float boostFallScale;
    int32_t clearedAtRaceSetup2758;
    float boostRiseStep;
    float gripSpeedGain;
    float boostFallGain;
    int32_t nitroSupply;        /* NITRO_* */

    float slipRatio;            /* 0 to 1 */
    float brakeHeat;
    float clearedAtRaceSetup2774;
    float jumpScore;
    float airTime;
    float peakHitSpeed;

    /* The original's derived classes start in the space that is left here; in C it belongs to the base. */
    union {
        CPlayerInputProxy *inputProxy;  /* CRidgeMycar: where its controls come from */
        const CourseLine *courseLine;   /* CRidgeComcar */
    };
    int32_t clearedAtStart2788;         /* CRidgeComcar */
    float pace;                         /* CRidgeComcar: builds up to its next nitro, at 18000 */
};
RR_SIZE32(CRidgeCar, 0x2790);
RR_OFF32(CRidgeCar, spec, 0x1e08);
RR_OFF32(CRidgeCar, dims, 0x1e10);
RR_OFF32(CRidgeCar, nitro, 0x1e60);
RR_OFF32(CRidgeCar, engine, 0x1e88);
RR_OFF32(CRidgeCar, limits, 0x1f3c);
RR_OFF32(CRidgeCar, wheels, 0x1f80);
RR_OFF32(CRidgeCar, startDist, 0x2564);
RR_OFF32(CRidgeCar, zoneStart, 0x2578);
RR_OFF32(CRidgeCar, headLightPointCount, 0x25c8);
RR_OFF32(CRidgeCar, corneringLossRatio, 0x25fc);
RR_OFF32(CRidgeCar, bodyOffset, 0x2600);
RR_OFF32(CRidgeCar, invMass, 0x26a0);
RR_OFF32(CRidgeCar, replayState, 0x26b8);
RR_OFF32(CRidgeCar, timeScale, 0x26c8);
RR_OFF32(CRidgeCar, frameVel, 0x26e0);
RR_OFF32(CRidgeCar, boostLevel, 0x2734);
RR_OFF32(CRidgeCar, nitroSupply, 0x2768);
RR_OFF32(CRidgeCar, peakHitSpeed, 0x2780);
RR_OFF32(CRidgeCar, inputProxy, 0x2784);
RR_OFF32(CRidgeCar, pace, 0x278c);

extern const CRidgeCarVtbl g_CRidgeCarVtbl;

/* The slots of any driven car. */
static inline const CRidgeCarVtbl *CRidgeCar_Vt(const CRidgeCar *c) { return (const CRidgeCarVtbl *)c->base.vt; }

void CRidgeCar_Init(CRidgeCar *self);
void CRidgeCar_Fini(CRidgeCar *self);           /* 0x0b6904, 0x0b6990 */
void CRidgeCar_Delete(CRidgeCar *self);         /* 0x0b6a1c */

/* ---- the slots ---- */
void RidgeCarStart(CRidgeCar *c);
void RidgeCarStop(CRidgeCar *c);
void RidgeCarStep(CRidgeCar *c);                /* finds the car on the course */
void RidgeCarUpdateWheels(CRidgeCar *c);
void RidgeCarUpdateOrientation(CRidgeCar *c);
void RidgeCarUpdateCoursePosition(CRidgeCar *c);
void RidgeCarApplySteering(CRidgeCar *c);
void RidgeCarUpdateLimits(CRidgeCar *c);
void RidgeCarUpdateBodyMatrix(CRidgeCar *c);
void RidgeCarUpdateCourseZones(CRidgeCar *c);
void RidgeCarUpdateHeading(CRidgeCar *c);
void RidgeCarPlaceWheelsUnlessType1(CRidgeCar *c);      /* not while the car is hidden */
int RidgeCarGetHitFlag(CRidgeCar *c);
void RidgeCarMove(CRidgeCar *c);
int RidgeCarBuildDirections(CRidgeCar *c);
void RidgeCarTrackPeakSpeed(CRidgeCar *c);
void RidgeCarPlaceWheels(CRidgeCar *c);
void RidgeCarPublishState(CRidgeCar *c);        /* the physics' results to the fields the game reads */
void RidgeCarLocateOnCourse(CRidgeCar *c);

/* ---- the work behind them ---- */
void RidgeCarUpdateAll(CRidgeCar *c);
void RidgeCarCalcBodyMatrix(CRidgeCar *c);
void RidgeCarCalcOrientation(CRidgeCar *c);
void RidgeCarCalcMotion(CRidgeCar *c, int unused);      /* the forces of the step, */
void RidgeCarIntegrate(CRidgeCar *c);                   /* and what they move */
void RidgeCarBookkeeping(CRidgeCar *c);
void RidgeCarCalcHeading(CRidgeCar *c);
void RidgeCarCalcCourseZones(CRidgeCar *c);
void RidgeCarNothing(CRidgeCar *c);
void Matrix44CopyRotation(Mat44 *dst, const Mat44 *src);

/* ---- setting a car up ---- */
/* dist, side: the place on the grid (startDist, startSide); last: startIndex. */
void RidgeCarSetupRace(CRidgeCar *c, int type, int ownCar, DbRow name, int random, float dist, float side, int last);
void RidgeCarLoadPointLists(CRidgeCar *c, const char *course);  /* course: a row of the course table */
void RidgeCarLoadDriftValues(CRidgeCar *c);
void RidgeCarPlaceAtStart(CRidgeCar *c);       /* a jump: gfx_object_cut(&c->base.model) */
void RidgeCarSyncPhysicsRecord(CRidgeCar *c);
void RidgeCarApplySpec(CRidgeCar *c, CarParam *param);
void RidgeCarClearState(CarEngine *e);          /* empties an engine record; scale becomes 1 */
/* request 0: state is taken over. Otherwise state is a command: 0 hold the car, 2 let it go, 4 state 1. */
void RidgeCarSetReplayState(CRidgeCar *c, int state, int request);
void RidgeCarSetWord9904(CRidgeCar *c, int v);  /* setByCall26b0 */
void RidgeCarOpenDriveGate(CRidgeCar *c);

#endif
