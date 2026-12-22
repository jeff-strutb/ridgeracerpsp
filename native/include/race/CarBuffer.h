/* CarBuffer.h: CCarBufferPSP, the root of every car in a race. It holds what the rest of the game
 * reads of a car (its place, its wheels, its gauges, its hits, its model) and the parts the physics
 * works in. The cars that drive are built on it:
 *
 *   CCarBufferPSP            this file
 *     CRidgeCar              race/RidgeCarBase.h   a car that is driven
 *       CRidgeMycar          race/RidgeMycar.h     by the player (or a ghost's recording)
 *       CRidgeComcar         race/RidgeComcar.h    by the computer
 *         CRidgeNetcar       race/RidgeNetcar.h    by another console
 *
 * Positions here are in the course's units (1000 to a metre), with y up; "world" values.
 */
#ifndef RACE_CARBUFFER_H
#define RACE_CARBUFFER_H

#include "race/CarDyn.h"
#include "race/CarModel.h"
#include "race/CarPalette.h"
#include "race/CarPhysics.h"
#include "race/CarSpec.h"
#include "race/TrackGeometry.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"
#include "system/DataBase.h"

typedef struct CCarBufferPSP CCarBufferPSP;

/* What kind of car it is. An odd number: its place comes from a recording or another race. */
enum {
    CAR_PLAYER = 1,
    CAR_COMPUTER = 2,
    CAR_NET_PLAYER = 0x1001,    /* the player's own car in a wireless race */
    CAR_NET_OTHER = 0x2002,     /* another console's */
    CAR_PANEL = 0x4001,         /* the stand-in shown where a car is won */
    CAR_GHOST = 0x8001
};

/* A frame of a race runs the slots over all cars, one slot after another (race/CarGroupUpdate.h). */
typedef struct CCarBufferPSPVtbl {
    void (*Fini)(CCarBufferPSP *self);
    void (*Delete)(CCarBufferPSP *self);
    void (*Start)(CCarBufferPSP *self);
    void (*Step)(CCarBufferPSP *self);
    void (*UpdateWheels)(CCarBufferPSP *self);
    void (*UpdateOrientation)(CCarBufferPSP *self);
    void (*UpdateCoursePosition)(CCarBufferPSP *self);
    void (*ApplySteering)(CCarBufferPSP *self);
    void (*UpdateLimits)(CCarBufferPSP *self);
    void (*UpdateBodyMatrix)(CCarBufferPSP *self);
    void (*UpdateCourseZones)(CCarBufferPSP *self);
    void (*UpdateHeading)(CCarBufferPSP *self);
    void (*PlaceWheelsUnlessType1)(CCarBufferPSP *self);
    void (*Stop)(CCarBufferPSP *self);
    void (*EmptyCarSlot14)(CCarBufferPSP *self);
    int (*GetHitFlag)(CCarBufferPSP *self);
    void (*Move)(CCarBufferPSP *self);
    int (*BuildDirections)(CCarBufferPSP *self);
    void (*TrackPeakSpeed)(CCarBufferPSP *self);
} CCarBufferPSPVtbl;
RR_SIZE32(CCarBufferPSPVtbl, 0x4c);
RR_OFF32(CCarBufferPSPVtbl, Move, 0x40);

struct CCarBufferPSP {
    const CCarBufferPSPVtbl *vt;

    /* What race/CarWheelEffects.h remembers. */
    float slide[4];             /* per wheel: how hard it slides */
    uint8_t puff[4];
    float dist[4];              /* driven since the wheel's last smoke puff */
    uint8_t clearedWithSmoke28;
    float dustDist;
    uint8_t dustWheel;
    float exhaustDist;
    uint8_t flameOn, flameWait;
    uint8_t skid[4];
    int16_t skidWait[4];
    float unread48;

    int32_t active;             /* the car takes part */
    int32_t carType;            /* CAR_* */
    int32_t ownCar;             /* the player's car, by number (0 for others) */
    int32_t randomValue;        /* seeds the car's own random numbers */
    DbRow name;                 /* its row in the car table, and its number */
    int32_t linkId;             /* the net member who drives it, -1 none */
    uint8_t linkAddress[6];     /* that member's address */
    char playerName[14];
    int32_t finishRecorded;     /* its finish is in the ranking */
    int32_t hidden;             /* on the grid before the start: not drawn, not hit */
    uint8_t unk_84[12];

    Vec4 pos;
    Vec4 vel;
    Vec4 accel;
    float speed;
    uint8_t unk_c4[12];
    Quat rot;
    Vec4 angAccel;
    Vec4 angVel;
    Vec4 wheelPos[4];           /* in the car: front left, front right, rear left, rear right */
    Vec4 wheelWorld[4];
    Euler wheelRot[4];
    Vec4 wheelBasePos[4];       /* a second set, for the shadow */
    Euler wheelBaseRot[4];
    Mat44 world[9];             /* 0: the car's matrix */
    Mat43p bodyMat[9];          /* 0: the same as a rotation and position */

    /* What is shown of the car. */
    float brakeDiscGlow;
    float brakeDiscGlowLow;
    float brakeGlow;
    float braking;
    float gas, brake;           /* the pedals, 0 to 1 */
    int32_t gear;
    float rpm;
    float clearedAtSetup6e0;
    float wallOffset[3];
    float slip[4];              /* the slip ratio, per wheel */
    float boostShare;           /* how much nitro is burning */
    int32_t jumpEvent;
    int32_t jumpIndex;
    int32_t startGrade;         /* wheel spin at the start: 0 none, 1 some, 2 full */
    float clearedAtReset710;
    float clearedAtReset714;
    int32_t meterGear;
    float meterRpm;
    float clearedAtReset720;
    int32_t wrongWay;
    float boostPressure;
    float boostGauge[3];        /* the three nitro bottles, 0 to 100 */
    uint8_t unk_738[8];

    /* Hits: with a wall, */
    Vec4 wallPush;
    Vec4 contactPush;
    int32_t hitKind;            /* 0 none, else what PushOutlineFromWalls returned */
    int32_t clearedAtSetup764;
    Angle wallHitAngle;
    float wallHitDamage;
    Vec4 wallDirection;
    Vec4 pushSum;               /* and with cars */
    Vec4 push;                  /* still to be moved by */
    int32_t carHit;
    int32_t clearedAtSetup7a4;
    Angle hitTurn;
    float hitStrength;
    int32_t clearedAtReset7b0;
    int32_t clearedAtReset7b4;
    int32_t clearedAtReset7b8;
    Angle clearedAtReset7bc;
    float clearedAtReset7c0;
    uint8_t unk_7c4[12];

    Vec4 prevWheelPos[4];
    float wheelSlip[4];         /* for the wheel effects: how far the wheel slips, */
    float wheelTravel[4];       /* and its suspension's travel */
    float rearBottomed;
    float groundClearance;
    int32_t skidState;          /* 1: the tyres squeal */
    int32_t boostState;         /* 0 off, 1 rising, 2 full, 3 falling */
    int32_t lamp;               /* the head lights are on */
    float wheelTurn;            /* how far the wheels turn in a frame, radians */
    int32_t shiftState;
    int32_t effectFlags;        /* bits 0 to 3 the surface effect type; see CarWheelEffects.c */

    CarPhys course;             /* where the car is on the course */
    CarHitData *hit;
    PlaneList hitState;         /* the walls near it */
    CModelHeader *mdl;          /* the car's files */
    PalFile *clut;
    CarSpec *dyn;
    uint8_t unk_bd8[8];
    CCarModel model;
    int32_t colour;             /* from the car list: the body's and the lights', 0xBBGGRR; -1 the car's own */
    int32_t light;
    uint8_t unk_1698[8];
    CCarDyn dynamics;
};
RR_SIZE32(CCarBufferPSP, 0x1e00);
RR_OFF32(CCarBufferPSP, active, 0x4c);
RR_OFF32(CCarBufferPSP, name, 0x5c);
RR_OFF32(CCarBufferPSP, playerName, 0x6e);
RR_OFF32(CCarBufferPSP, pos, 0x90);
RR_OFF32(CCarBufferPSP, rot, 0xd0);
RR_OFF32(CCarBufferPSP, wheelRot, 0x180);
RR_OFF32(CCarBufferPSP, world, 0x240);
RR_OFF32(CCarBufferPSP, bodyMat, 0x480);
RR_OFF32(CCarBufferPSP, brakeDiscGlow, 0x6c0);
RR_OFF32(CCarBufferPSP, boostShare, 0x700);
RR_OFF32(CCarBufferPSP, boostGauge, 0x72c);
RR_OFF32(CCarBufferPSP, wallPush, 0x740);
RR_OFF32(CCarBufferPSP, push, 0x790);
RR_OFF32(CCarBufferPSP, prevWheelPos, 0x7d0);
RR_OFF32(CCarBufferPSP, effectFlags, 0x84c);
RR_OFF32(CCarBufferPSP, course, 0x850);
RR_OFF32(CCarBufferPSP, hitState, 0xac4);
RR_OFF32(CCarBufferPSP, mdl, 0xbcc);
RR_OFF32(CCarBufferPSP, model, 0xbe0);
RR_OFF32(CCarBufferPSP, colour, 0x1690);
RR_OFF32(CCarBufferPSP, dynamics, 0x16a0);

extern const CCarBufferPSPVtbl g_CCarBufferPSPVtbl;

void CCarBufferPSP_Init(CCarBufferPSP *self);
void CCarBufferPSP_Fini(CCarBufferPSP *self);
void CCarBufferPSP_Delete(CCarBufferPSP *self);

void CCarBufferPSP_GetPosition(const CCarBufferPSP *self, Vec3 *out);
/* The car's matrix, and wheel i's by the first and the second set of wheel values. */
Mat43p CCarBufferPSP_GetMatrix(const CCarBufferPSP *self);
void CCarBufferPSP_GetMatrixInto(const CCarBufferPSP *self, Mat43p *out);
void CCarBufferPSP_GetMatrix44(const CCarBufferPSP *self, Mat44 *out);
Mat43p CCarBufferPSP_GetWheelMatrix(const CCarBufferPSP *self, int i);
void CCarBufferPSP_GetWheelMatrixInto(const CCarBufferPSP *self, int i, Mat43p *out);
void CCarBufferPSP_GetWheelMatrix44(const CCarBufferPSP *self, int i, Mat44 *out);
Mat43p CCarBufferPSP_GetSecondWheelMatrix(const CCarBufferPSP *self, int i);
void CCarBufferPSP_GetSecondWheelMatrixInto(const CCarBufferPSP *self, int i, Mat43p *out);
void CCarBufferPSP_GetSecondWheelMatrix44(const CCarBufferPSP *self, int i, Mat44 *out);

void CCarBufferPSP_SetColourBytes(CCarBufferPSP *self, const uint8_t *address);     /* linkAddress */
void CCarBufferPSP_Reset(CCarBufferPSP *self);
void CCarBufferPSP_Setup(CCarBufferPSP *self, int type, int ownCar, DbRow name, int random, Quat rot, Vec4 pos);
void CCarBufferPSP_SetupHitState(CCarBufferPSP *self);
/* Loads the car's four files: package "<car>_M", or "<car>_S" for CAR_PANEL, which has no dyn. */
void CCarBufferPSP_LoadResources(CCarBufferPSP *self);
void CCarBufferPSP_BuildModel(CCarBufferPSP *self);
void CCarBufferPSP_ReleaseModel(CCarBufferPSP *self);

/* The slots here do nothing; the two that ask something return 0. */
void CCarBufferPSP_Start(CCarBufferPSP *self);
void CCarBufferPSP_Step(CCarBufferPSP *self);
void CCarBufferPSP_UpdateWheels(CCarBufferPSP *self);
void CCarBufferPSP_UpdateOrientation(CCarBufferPSP *self);
void CCarBufferPSP_UpdateCoursePosition(CCarBufferPSP *self);
void CCarBufferPSP_ApplySteering(CCarBufferPSP *self);
void CCarBufferPSP_UpdateLimits(CCarBufferPSP *self);
void CCarBufferPSP_UpdateBodyMatrix(CCarBufferPSP *self);
void CCarBufferPSP_UpdateCourseZones(CCarBufferPSP *self);
void CCarBufferPSP_UpdateHeading(CCarBufferPSP *self);
void CCarBufferPSP_PlaceWheelsUnlessType1(CCarBufferPSP *self);
void CCarBufferPSP_Stop(CCarBufferPSP *self);
void CCarBufferPSP_EmptyCarSlot14(CCarBufferPSP *self);
int CCarBufferPSP_GetHitFlag(CCarBufferPSP *self);
void CCarBufferPSP_Move(CCarBufferPSP *self);
int CCarBufferPSP_BuildDirections(CCarBufferPSP *self);
void CCarBufferPSP_TrackPeakSpeed(CCarBufferPSP *self);

#endif
