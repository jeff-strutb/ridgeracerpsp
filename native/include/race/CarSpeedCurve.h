/* CarSpeedCurve.h: the car's engine and gearbox. The engine record holds the gear, the clutch and
 * the engine's speed; its specification holds the torque curve, the gear ratios and the shift points.
 */
#ifndef RACE_CARSPEEDCURVE_H
#define RACE_CARSPEEDCURVE_H

#include "rr/rr_types.h"

/* An engine's specification, part of a car's parameters (race/CarSpec.h). */
typedef struct EngineSpec {
    int32_t unread0;
    float torque[20];           /* every 500 rpm */
    float ratio[8];             /* per gear */
    float finalRatio;
    int32_t gears;
    float maxRpm;
    float idleRpm;
    float tachScale;
    float inertia;
    float drag;
    float upRpm[7];             /* per gear, where the next one is taken */
    float downRpm;
    float brakeG;               /* the brakes' strength */
} EngineSpec;
RR_SIZE32(EngineSpec, 0xb4);
RR_OFF32(EngineSpec, finalRatio, 0x74);
RR_OFF32(EngineSpec, upRpm, 0x90);

/* What the gearbox is doing. */
enum { GEAR_IN = 0, GEAR_UP = 1, GEAR_DOWN = 2, GEAR_SYNC = 3 };

typedef struct CarEngine {
    EngineSpec *spec;
    int32_t manual;             /* TRANSMISSION_* */
    int32_t shift;              /* GEAR_* */
    int32_t shiftTime;          /* frames */
    int32_t gear;
    float clutch;               /* 0 open, 1 closed */
    float grip;
    float gas;
    float gasInput;
    float pedal;
    float rpm;
    float tach;
    float omega;                /* radians a second */
    float alpha;                /* its change */
    float torque;
    float curveTorque;
    float dragTorque;
    float driveTorque;
    float force;
    float wheelForce;
    float axleSpeed;            /* the engine's speed at the wheel */
    int32_t unread54;
    float wheelSpeed;
    int32_t unread5c;
    float wheelAccel;
    float spinTime;             /* how long the wheels spin at the start, and what is left of it */
    float spinLeft;
    float slip;                 /* how fast the wheel gains on the axle */
    int32_t unread70[2];
    float brakeInput;
    float brake;
    float brakeForce;
    int32_t mode;               /* the car's replayState: CAR_HELD lets the engine run free */
    float driveRadius;          /* the driven wheels' radius */
    float scale;                /* stretches the torque curve and the rev limit */
    float boostPressure;        /* the turbo gauge */
    float boostPressureVel;
    float boostTorqueSpan;
    float throttleHeld;         /* frames, up to 7 */
    float boostPressureMax;
    int32_t backfire;           /* set for the frame of a backfire */
    int32_t backfireCount;
    float backfireLevel;
    float backfireLast;
} CarEngine;
RR_SIZE32(CarEngine, 0xb4);
RR_OFF32(CarEngine, clutch, 0x14);
RR_OFF32(CarEngine, wheelSpeed, 0x58);
RR_OFF32(CarEngine, mode, 0x84);
RR_OFF32(CarEngine, backfireLast, 0xb0);

enum { TRANSMISSION_AUTOMATIC = 0, TRANSMISSION_MANUAL = 1 };

void ComcarEngineStepGear(CarEngine *e, int up, int down, int state);  /* a computer car's gearbox */
/* The player's: up and down are the shift buttons, state the number of wheels on the road. */
void CarEngineStepGear(CarEngine *e, int up, int down, int state);
float CarEngineTorqueAt(const CarEngine *e, float rpm);
/* The engine for a frame. drive: the driven wheels are on the road; slip: the slip angle. */
void CarEngineStep(CarEngine *e, int drive, float slip, float speed);
/* Counts up the backfires of a lifted throttle; last is the engine's speed a frame ago. */
void CarEngineStepBackfire(CarEngine *e, float last);
void CarEngineStepTurboPressure(CarEngine *e, int gas);     /* gas: 0 to 7 */
void CarSpeedCurveFollow(CarEngine *e, float speed, float gas); /* the engine follows a speed given */
/* Gives the engine its specification; returns the least of its turbo span (0x0bb40c). */
float CarSpeedCurveSetTable(CarEngine *e, EngineSpec *spec);

#endif
