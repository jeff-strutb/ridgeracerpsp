/* CarInitBlock.h: the car's wheels with their suspension, and its steering limits. Lengths are metres,
 * in the car's own axes (y and z negated against the course's).
 */
#ifndef RACE_CARINITBLOCK_H
#define RACE_CARINITBLOCK_H

#include "race/CarSpec.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct Suspension {
    Vec4 mount;                 /* the top of the travel, in the car's axes */
    float maxTravel;
    float springRate;
    float bumpRate;             /* damping while the travel grows */
    float reboundRate;          /* and while it shrinks */
    float invMass;
    float travel;               /* up is positive */
    float prevTravel;
    float travelRateStep;       /* the change of travelRate since the last frame */
    float travelRate;           /* the travel's change per second */
    float damping;              /* the damper's force */
    float accel;
    float speed;
    float clearance;            /* the mount's height over the road, less the wheel's radius */
    float gap;                  /* clearance plus the travel lost this frame */
    float mountStep;            /* how far the body moves the mount this frame */
    float force;                /* spring and damper together */
    float spring;               /* the spring's force */
    float sinkStep;
    float sink;                 /* how far the road is above the mount, negative */
    float unread5c;
} Suspension;
RR_SIZE32(Suspension, 0x60);
RR_OFF32(Suspension, clearance, 0x40);

typedef struct CarWheel {
    Vec4 pos;                   /* mount, turned by the body's angles */
    Vec4 mount;                 /* the wheel's position in the car */
    Vec4 turned;
    Euler rot;                  /* x: how far the wheel has rolled; y: the steering angle */
    Euler rotB;
    Vec4 load;                  /* the wheel's share of the car's weight, its sign flipped */
    Vec4 loadLocal;             /* load through the wheel's matrix and back, with x and z cleared */
    Vec4 loadContact;           /* loadLocal while the wheel touches, else zero */
    int32_t contact;            /* the wheel is on the road */
    int32_t surface;            /* the kind of ground under it, 0 the road */
    float radius;
    int32_t unread8c;
    Vec4 normal;                /* the road's normal in the car's axes */
    Euler tilt;                 /* the road's pitch and roll against the car */
    Vec4 unread_b0[3];
    Mat34 frame;                /* the turn by tilt */
    Suspension susp;
} CarWheel;
RR_SIZE32(CarWheel, 0x170);
RR_OFF32(CarWheel, load, 0x50);
RR_OFF32(CarWheel, contact, 0x80);
RR_OFF32(CarWheel, tilt, 0xa0);
RR_OFF32(CarWheel, frame, 0xe0);
RR_OFF32(CarWheel, susp, 0x110);

/* The four wheels: 0 and 1 the front pair, 2 and 3 the rear one. */
typedef struct CarWheels {
    CarWheel wheel[4];
    int32_t drive;              /* CAR_DRIVE_* bits */
    int32_t driveState;         /* cleared, not read */
    float steer;                /* the steering angle shown */
    Euler rot;                  /* the body's lean from the weight: x pitch, z roll */
    uint8_t unk_5dc[4];
} CarWheels;
RR_SIZE32(CarWheels, 0x5e0);
RR_OFF32(CarWheels, drive, 0x5c0);
RR_OFF32(CarWheels, rot, 0x5cc);

/* The steering's limits at the current speed. Left angles are positive, right ones negative; a "step"
   is how far the travel angle may move in a frame. */
typedef struct CarLimits {
    float speedStep;
    float slowShare;            /* 1 standing to 0 at the tuning's speed limit */
    float leftGain;             /* the limits at full stick */
    float rightGain;
    float leftLimit;            /* the limits at the stick's present size */
    float rightLimit;
    float straightAngle;
    float unread1c;
    float leftStep;
    float rightStep;
    float unread28;
    float used;                 /* the travel angle as a share of the limit */
    float unread30;
    CarSteerTuning *tuning;
} CarLimits;
RR_SIZE32(CarLimits, 0x38);
RR_OFF32(CarLimits, tuning, 0x34);

void CarWheel_Init(CarWheel *self);         /* every angle zero */
void CarWheels_Init(CarWheels *self);       /* 0x0bc714, 0x0bc7cc */
void CarWheels_Reset(CarWheels *self);
void CarWheelsDestruct(CarWheels *self);    /* 0x0bc884, 0x0bc88c: nothing */
void CarWheelsNothing(void);
/* A frame of rolling and steering. gate: the driven axle rolls at speed, not at forward; slip: the slip
   angle; lateral: the travel angle; dir: which way the car goes. */
void CarBlockApplySteering(CarWheels *w, float forward, float speed, float gate, float slip, float speed2,
                           float lateral, float dir);
/* Leans the body by the weight vector and shares the weight out to the wheels on the ground. */
void CarWheelsSetLoad(CarWheels *w, Vec4 weight, float scale);

void CarLimitsConstruct(CarLimits *self);   /* 0x0bd1bc, 0x0bd1c4: nothing */
void CarLimitsDestruct(CarLimits *self);    /* 0x0bd1cc, 0x0bd1d4: nothing */
void CarBlockClearUnit(CarLimits *self);    /* clears everything but the tuning */
float BlendLimit(float x, const CarLimits *self);       /* x at speed, 1 standing, times speedStep */
void CarLimitsUpdate(CarLimits *self, float speed, float sideShare);

#endif
