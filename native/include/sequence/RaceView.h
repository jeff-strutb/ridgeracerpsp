/* RaceView.h: the view a race is seen through: CView, and what the driving and replay cameras keep
 * with it. The race has two of them, the player's and the mirror's (CSequenceBase_CreateViews); the
 * viewer of a new car (race/RcoViewer.h) begins with one. A camera's CView * points at one of these. */
#ifndef SEQUENCE_RACEVIEW_H
#define SEQUENCE_RACEVIEW_H

#include "rr/rr_types.h"
#include "rr/rr_math.h"
#include "system/CameraView.h"

typedef struct RaceView {
    CView base;                 /* set ownFrame for the mirror's */
    uint8_t unk_220[24];
    int32_t clearedAtReset568;
    int32_t lapsDone;           /* the followed car's */
    uint8_t unk_240[32];
    float angleX, angleY, angleZ;       /* the angles looked along; for some cameras the point looked at */
    uint8_t unk_26c[36];
    int32_t clearedAtStart656;
    int32_t cameraMode;         /* the camera's kind; -1 none */
    int32_t cameraCut;          /* the camera jumped: the sound gives the listener no speed; whoever sets
                                   it on the player's view calls gfx_cut too */
    int32_t lens;               /* 0 the view from the car; SetLensSetting */
    int32_t firstPerson;
    int32_t clearedByLens676;
    uint8_t unk_2a8[8];
    Vec4 eyeKept;               /* the eye as the camera last left it */
    float coursePos;            /* where on the course the eye is */
    float fov;
    float lensParam;            /* the values from here on are the lens setting's (race/CamTable.h) */
    int32_t keepLevel;
    int32_t lensValue720;
    int32_t lensValue724;
    float lensValue728;
    int32_t lensValue732;
    float lensValue736;
    int32_t shotValue740;
    float followDistance;
    uint8_t unk_2ec[4];
} RaceView;
RR_SIZE32(RaceView, 0x2f0);
RR_OFF32(RaceView, lapsDone, 0x23c);
RR_OFF32(RaceView, angleX, 0x260);
RR_OFF32(RaceView, cameraMode, 0x294);
RR_OFF32(RaceView, firstPerson, 0x2a0);
RR_OFF32(RaceView, eyeKept, 0x2b0);
RR_OFF32(RaceView, coursePos, 0x2c0);
RR_OFF32(RaceView, keepLevel, 0x2cc);
RR_OFF32(RaceView, followDistance, 0x2e8);

#endif
