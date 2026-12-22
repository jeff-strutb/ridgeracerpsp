/* SlotResetChain.h: the body record: one global block of working values that the steps of a car's
 * physics hand to one another. It is cleared at the start of each car's step, so it holds nothing from
 * one car to the next.
 */
#ifndef RACE_SLOTRESETCHAIN_H
#define RACE_SLOTRESETCHAIN_H

#include "rr/rr_math.h"
#include "rr/rr_types.h"

/* A rotation with a position row. */
typedef struct Placement {
    Mat34 rot;
    Vec4 pos;
} Placement;
RR_SIZE32(Placement, 0x40);

/* Where the suspension update works. */
typedef struct WheelWork {
    uint8_t unk_0[48];
    Vec4 normal;
    uint8_t unk_40[64];
    Vec4 point;                 /* the wheel's mount in the course's axes */
    uint8_t unk_90[28];
    int32_t surface;
    Vec4 corner[4];             /* where the wheels meet the road */
    Vec4 across03;              /* the two diagonals */
    Vec4 across12;
} WheelWork;
RR_SIZE32(WheelWork, 0x110);
RR_OFF32(WheelWork, surface, 0xac);

/* A contact with a wall. */
typedef struct BodyContact {
    Vec4 pos;
    uint8_t unk_10[24];
    int32_t section;
    float lateral;
    uint8_t unk_30[16];
    Vec4 edge0, edge0Up;        /* the wall's two ends at ground height, and raised */
    Vec4 edge1, edge1Up;
    Vec4 side0, side1;
    Placement place;
    uint8_t unk_e0[32];
    Vec4 turn;                  /* x pitch, y yaw */
    Mat34 rot;
    uint8_t unk_140[48];
    Vec4 velocity;
} BodyContact;
RR_SIZE32(BodyContact, 0x180);
RR_OFF32(BodyContact, edge0, 0x40);
RR_OFF32(BodyContact, place, 0xa0);
RR_OFF32(BodyContact, rot, 0x110);

/* Each step uses the same places for values of its own: the names in one union are one place, and a
   later step may find there what an earlier one left. */
typedef struct BodyRecord {
    Vec4 sum;
    union { Vec4 step, down; };         /* down: the weight's direction */
    Vec4 local;
    union { Vec4 up, tmp; };
    union { Vec4 move, sideForce, push; };
    uint8_t unk_50[32];
    Vec4 normal;                        /* the road's normal in the car's axes */
    uint8_t unk_80[48];
    Vec4 turn;
    uint8_t unk_c0[112];
    union { Mat34 slideMat, attitude, slipMatrix, turnMatrix; };
    uint8_t unk_160[144];
    union {
        struct {                        /* RidgeCarCalcMotion, RidgeCarUpdateCoursePosition */
            float drag;                 /* the ground speed at first */
            float dragSpeed;
        };
        struct {                        /* CarWheelsSetLoad */
            float frontSpan;            /* |z of wheel 0 + z of wheel 1| */
            float rearSpan;
            float span02;               /* |x of wheel 0 + x of wheel 2| */
            float span13;
            float frontWeight;          /* each axle's share of the weight */
            float rearWeight;
            float weight0;              /* each side's */
            float weight1;
            float wheelWeight[4];       /* each wheel's, 0 off the ground */
        };
        struct {                        /* the suspension */
            float mountSpeed;
            float normalYZ;
        };
        struct {                        /* the tyres' force (UpdateBodyRecord, UpdateBodyTurn) */
            float unread1f0, unread1f4;
            union { float slipShare, turnSize; };
            union { float sideForceSize, pushSize; };
            float driveForceSize;
            float excessForce;
            float slipAngleAbs;
        };
    };
    uint8_t unk_220[16];
    float yzLength;                     /* the length of a direction's y and z */
    uint8_t unk_234[12];
    WheelWork work;
    uint8_t unk_350[208];
    BodyContact contact;
    uint8_t unk_5a0[192];
} BodyRecord;
RR_SIZE32(BodyRecord, 0x660);
RR_OFF32(BodyRecord, move, 0x40);
RR_OFF32(BodyRecord, normal, 0x70);
RR_OFF32(BodyRecord, turn, 0xb0);
RR_OFF32(BodyRecord, slideMat, 0x130);
RR_OFF32(BodyRecord, drag, 0x1f0);
RR_OFF32(BodyRecord, slipAngleAbs, 0x208);
RR_OFF32(BodyRecord, wheelWeight, 0x210);
RR_OFF32(BodyRecord, yzLength, 0x230);
RR_OFF32(BodyRecord, work, 0x240);
RR_OFF32(BodyRecord, contact, 0x420);

typedef struct BodyRecordStorage {
    BodyRecord rec;
    BodyContact unusedContact;
} BodyRecordStorage;
RR_SIZE32(BodyRecordStorage, 0x7e0);

extern BodyRecordStorage g_bodyRecordStorage;
extern BodyRecord *g_bodyRecord;            /* &g_bodyRecordStorage.rec once a race is set up */

/* The record's constructors do nothing. */
void BodyRecordConstruct(BodyRecordStorage *p);
void BodyRecordConstructBase(BodyRecord *p);
void BodyRecordPartConstruct(void *p);
void BodyContactConstruct(BodyContact *p);

#endif
