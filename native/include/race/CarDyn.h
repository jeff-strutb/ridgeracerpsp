/* CarDyn.h: CCarDyn, the moving body of a race car: its position, speeds and forces, its place on the
 * course, and the record its driver works with. Units are metres and seconds; y and z are negated
 * against the course's axes.
 */
#ifndef RACE_CARDYN_H
#define RACE_CARDYN_H

#include "race/CarSpec.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CCarDyn CCarDyn;

enum { CARDRIVE_GRIP = 0, CARDRIVE_SLIDE = 1 };             /* CarDrive.sliding */
enum { LATERAL_LINE_SHARE = 0, LATERAL_ROOM_SHARE = 1 };    /* CarDrive.mode of a computer car */

/* What drives the car. The player's part and the computer's lie on top of each other.
   A computer car keeps to a line: its lateral position is a share of the way from the course's racing
   line to the road's edge ("line share"), or of the room between the middle and the edge ("room share"),
   -1 to 1. */
typedef struct CarDrive {
    int32_t mode;               /* the player's: 0; a computer car's: LATERAL_* */
    int32_t sliding;            /* CARDRIVE_* (a computer car: always 1) */
    union {
        struct {
            uint8_t unk_8[28];
            int32_t slideArmed;
            uint8_t unk_28[8];
            const CarSpec *tuning;
        } my;
        struct {
            float lineShareTarget;
            float lineShare;
            float roomShareTarget;
            float roomShare;
            float moveTime;             /* what is left of the sideways move */
            float idleTime;             /* until the next random target */
            float moveLength;
            float moveRate;
            int32_t moving;
            int32_t holding;
            uint8_t unk_30[8];
            float closingTime;          /* until the car ahead is reached */
            float nearLateral[2];
            int32_t nearCount;
            float roomLeft, roomRight;
            float setAtSetup50;         /* 2 */
            uint8_t unk_54[4];
            float lookAhead;
            float bendNeg, bendPos;     /* the road's bends ahead, to either side */
            float bendTotal;
            float bendPeak;
            uint8_t unk_6c[4];
            float steerTarget;
            float bendRate;
            float headingStep;
            float heading;
            int32_t wobbling;
            int32_t wobbleIndex;
            float wobbleTime;
            float wobblePeriod;
            float wobbleSize;
            float wobble;
            float gripTime;
            const ComcarParam *paramInUse;  /* &paramCopy, or a CarRow's param */
            ComcarParam paramCopy;
            int32_t sideMode;
            int32_t positiveSide;
            uint8_t unk_234[12];
            float startRpm;
            uint8_t unk_244[8];
        } com;
    };
} CarDrive;
RR_SIZE32(CarDrive, 0x24c);
RR_OFF32(CarDrive, my.slideArmed, 0x24);
RR_OFF32(CarDrive, my.tuning, 0x30);
RR_OFF32(CarDrive, com.closingTime, 0x38);
RR_OFF32(CarDrive, com.steerTarget, 0x70);
RR_OFF32(CarDrive, com.paramInUse, 0x9c);
RR_OFF32(CarDrive, com.paramCopy, 0xa0);
RR_OFF32(CarDrive, com.sideMode, 0x22c);
RR_OFF32(CarDrive, com.startRpm, 0x240);

struct CCarDyn {
    Vec4 pos;
    Euler rot;                  /* pitch, heading, roll */
    Vec4 prevPos;
    Euler prevRot;
    Vec4 corner[4];             /* the collision corners in the car's axes, and placed */
    Vec4 cornerWorld[4];
    Vec4 vel;
    Vec4 accel;
    Vec4 localVel;              /* in the car's axes: z is forward */
    Vec4 force;                 /* per unit of mass, in the car's axes */
    Vec4 angVel;
    Vec4 angAccel;
    Vec4 torque;
    uint8_t unk_130[16];
    Vec4 prevMoveRate;
    Vec4 prevLocalVel;
    Vec4 prevVel;
    Vec4 loadAccel;             /* the acceleration that shifts the weight */
    Vec4 gravity;               /* the car's weight, in its own axes */
    Vec4 down;                  /* straight down in the car's axes */
    int32_t notPlayerCar;
    uint8_t unk_1a4[8];
    int32_t segment;            /* the course point under the car */
    int32_t prevSegment;
    int32_t segmentMoved;
    float roadMetres;           /* the place within the segment */
    float sideMetres;
    float segmentShare;         /* 0 to 1 within the segment */
    float cleared1c4;
    float roomShare;
    uint8_t unk_1cc[4];
    int32_t wrongWay;
    int16_t reversed;           /* the car faces against the course: it spun */
    int16_t collided;           /* it touched a wall */
    int32_t distance;           /* along the course from the start line, centimetres: 102 a segment */
    float roadMetresCopy;
    int32_t courseHundredths;
    int32_t distanceHundredths; /* distance and the place within the segment */
    int32_t prevDistanceHundredths;
    int32_t odometer;           /* centimetres driven, at most 2000000000 */
    int32_t odometerDistance;   /* the distance the odometer was last stepped at */
    uint8_t unk_1f4[24];
    float lift;
    Mat34 matA;                 /* the identity, as are matB and matC */
    Mat34 matBody;              /* the pitch and roll of the ground's normal */
    Mat34 matGround;            /* the turn by groundTilt, undone */
    Mat34 matB;
    Mat34 matC;
    Mat43p body;                /* the car's axes in the world, and its position */
    Euler groundTilt;           /* the ground's pitch (x) and roll (z) against the car */
    Vec4 extForce;              /* a push from outside, for one step; z also takes the engine's force */
    Vec4 groundVel;             /* localVel and angVel in the ground's plane */
    Vec4 groundAngVel;
    Vec4 groundNormal;
    float yawRate;              /* the turns the driver asks for: of the nose, */
    float slide;                /* and of the way the car goes */
    uint8_t unk_398[8];
    Vec4 roadNormal;            /* the normal of the plane under the wheels */
    Euler roadTilt;
    float bodyHeading;
    float turnAngle;            /* the car's heading against the road's */
    int16_t frontDown;          /* both wheels of the axle are on the ground */
    int16_t rearDown;
    int32_t drivenDown;         /* a driven axle is */
    Vec4 bodyOffset;            /* y: how high the body stands over the ground */
    float velHeading;
    float prevVelHeading;
    float slideLimit;
    uint8_t unk_3ec[12];
    int32_t sunkCount;          /* wheels past the end of their travel */
    int32_t wheelsDown;         /* wheels on the ground */
    float heightError;          /* the ground's height less the car's */
    uint8_t unk_404[8];
    int16_t jumpState;          /* 0 none, 1 jump point reached, 2 about to leave the ground, 3 in the air */
    int16_t jumpTimer;
    int32_t jumpSegment;
    uint8_t unk_414[16];
    float mass;
    uint8_t unk_428[8];
    float sideLimit;
    uint8_t unk_434[4];
    float gripLimit;
    uint8_t unk_43c[4];
    float sideShare;            /* the side force as a share of its limit, -1 to 1 */
    float speedKmh;
    float speed;
    float courseRate;           /* segments a second */
    CarParam *spec;
    float travelAngle;          /* the steering's part of the way the car goes */
    uint8_t unk_458[8];
    Vec4 tyreForce;
    float slipAngle;            /* between the nose and the way the car goes */
    int32_t turning;            /* the tyres push sideways */
    CCarDyn *ahead[7];          /* the cars ahead and behind, and how far (centimetres), nearest first */
    int32_t gapToAhead[7];
    CCarDyn *behind[7];
    int32_t gapToBehind[7];
    uint8_t unk_4e8[16];
    uint32_t random;            /* the state of the car's own random numbers */
    float inertiaX, inertiaY, inertiaZ;
    float ratioX, ratioY, ratioZ;
    CarDrive drive;
};
RR_SIZE32(CCarDyn, 0x760);
RR_OFF32(CCarDyn, vel, 0xc0);
RR_OFF32(CCarDyn, prevLocalVel, 0x150);
RR_OFF32(CCarDyn, down, 0x190);
RR_OFF32(CCarDyn, segment, 0x1ac);
RR_OFF32(CCarDyn, distance, 0x1d8);
RR_OFF32(CCarDyn, lift, 0x20c);
RR_OFF32(CCarDyn, matBody, 0x240);
RR_OFF32(CCarDyn, body, 0x300);
RR_OFF32(CCarDyn, groundTilt, 0x340);
RR_OFF32(CCarDyn, yawRate, 0x390);
RR_OFF32(CCarDyn, roadNormal, 0x3a0);
RR_OFF32(CCarDyn, bodyOffset, 0x3d0);
RR_OFF32(CCarDyn, sunkCount, 0x3f8);
RR_OFF32(CCarDyn, jumpState, 0x40c);
RR_OFF32(CCarDyn, mass, 0x424);
RR_OFF32(CCarDyn, speed, 0x448);
RR_OFF32(CCarDyn, slipAngle, 0x470);
RR_OFF32(CCarDyn, random, 0x4f8);
RR_OFF32(CCarDyn, drive, 0x514);

void CCarDyn_Init(CCarDyn *self);           /* 0x0edae0 (race/CarBuffer.c): the angles zero, the rest untouched */

#endif
