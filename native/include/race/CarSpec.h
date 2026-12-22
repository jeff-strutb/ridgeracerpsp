/* CarSpec.h: what a car is made with: its parameter file and the records inside it. */
#ifndef RACE_CARSPEC_H
#define RACE_CARSPEC_H

#include "race/CarSpeedCurve.h"
#include "rr/rr_types.h"

/* How the car steers when it grips. */
typedef struct CarSteerTuning {
    int32_t unread0;
    float speedLimit;           /* km/h in the file, m/s once unitsConverted is set */
    float limit;
    float divisor;
    float responseTime;
    float sideGrip;
    float sideGain;
    int32_t unitsConverted;
} CarSteerTuning;
RR_SIZE32(CarSteerTuning, 0x20);

/* The nitro of a car of kind 2; the others get the same numbers for all (RidgeCarPlaceAtStart). */
typedef struct NitroTune {
    int32_t unread0;
    float startLevel;           /* the boost level when it starts */
    int32_t riseFrames;
    float peakLevel;
    int32_t holdFrames;
    float startCharge;
    float chargeRate;
    float highSpeed;            /* km/h in the file, m/s in the car */
    float lowSpeed;
    float gripFloor;
} NitroTune;
RR_SIZE32(NitroTune, 0x28);

/* The car's sizes, in the game's units (1000 to a metre). */
typedef struct CarDims {
    int32_t unread0;
    float length;
    float width;
    float height;
    float centreHeight;
    float frontRide;
    float rearRide;
    float frontTrackExtra;
    float rearTrackExtra;
    float frontShare;
    float frontValueA;
    float frontValueB;
    float chaseEyeRaise;
    float chaseEyeBack;
    float frontTravel;
    float rearTravel;
    float frontLift;
    float rearLift;
    float frontRadiusExtra;
    float rearRadiusExtra;
} CarDims;
RR_SIZE32(CarDims, 0x50);
RR_OFF32(CarDims, chaseEyeRaise, 0x30);

/* The driven axles. The physics takes bit 0 for the rear axle, as here; CarBlockApplySteering, which
   turns the wheels one sees, takes the values the other way round. */
enum { CAR_DRIVE_REAR = 1, CAR_DRIVE_FRONT = 2 };

/* The parameters of any car, the player's or the computer's. */
typedef struct CarParam {
    int32_t unread0;
    int32_t drive;              /* CAR_DRIVE_* bits */
    float pullBack;             /* how a slide pulls the nose back */
    float mass;
    float extraTravel;          /* added to the wheels' travel */
    float bump, rebound;        /* the dampers */
    EngineSpec engine;
    CarSteerTuning steer;
    NitroTune nitro;
    CarDims dims;
} CarParam;
RR_SIZE32(CarParam, 0x168);
RR_OFF32(CarParam, engine, 0x1c);
RR_OFF32(CarParam, steer, 0xd0);
RR_OFF32(CarParam, nitro, 0xf0);
RR_OFF32(CarParam, dims, 0x118);

/* A car's parameter file ("dyn" of the car's package). */
typedef struct CarSpec {
    int32_t kind;               /* 2: the car has its own nitro tuning */
    float sideGrip;
    float slipLimit;            /* degrees: the slide at which the tyres give their all */
    float driveGrip;
    float turnRate;
    float turnShare;            /* the part of a slide's turn that depends on the angle */
    float counterRate;
    CarParam param;
} CarSpec;
RR_SIZE32(CarSpec, 0x184);
RR_OFF32(CarSpec, param, 0x1c);

/* A computer car's own copy of its parameters. */
typedef struct ComcarParam {
    CarParam param;
    uint8_t unk_168[28];
    float gripTime;             /* extra drive for a time after the start */
    float gripForce;
} ComcarParam;
RR_SIZE32(ComcarParam, 0x18c);
RR_OFF32(ComcarParam, gripTime, 0x184);

/* A row of a table of computer cars. No such table is left in the game, and nothing calls
   CRidgeComcar_SetupFromTable, the only reader. Its param is read as a ComcarParam, so that
   ComcarParam.gripForce falls on the next row's first word. */
typedef struct CarRow {
    int32_t unread0;
    CarParam param;
    uint8_t unk_16c[28];
    float gripTime;
} CarRow;
RR_SIZE32(CarRow, 0x18c);
RR_OFF32(CarRow, gripTime, 0x188);

#endif
