/* CamTV.h: CCamTV, the TV camera of the replay: a list of shots per lap, each with its place, its
 * zoom, moves and turns. Also the Replay file, which holds the shots and the replay's other cameras. */
#ifndef RACE_CAMTV_H
#define RACE_CAMTV_H

#include "race/CamBurial.h"
#include "race/CamProto.h"
#include "race/CamScenery.h"
#include "race/CamSway.h"
#include "race/CamTable.h"
#include "race/CarPhysics.h"

/* ---- a shot. Times are the race clock's; lengths of moves are in frames. ---- */
typedef struct TVLook {         /* the blend of the aim from one object to another */
    int32_t on;
    int32_t mode;
    float start;
    float fov;
    float a, b;
    float startAngle;
} TVLook;
RR_SIZE32(TVLook, 0x1c);
typedef struct TVZoom {
    int32_t frames;             /* to the value; negative: none */
    int32_t blend;              /* frames to blend the aim back */
    float value;
    float start;
} TVZoom;
RR_SIZE32(TVZoom, 0x10);
typedef struct TVMove {
    int32_t cruise, accel, decel;
    float start;
    float target;
    int32_t keep;
} TVMove;
RR_SIZE32(TVMove, 0x18);
typedef struct TVGlide {        /* the camera glides to another place */
    int32_t cruise, accel, decel;
    float start;
    int32_t retarget;           /* the place is worked out on the course first */
    Vec3 tgt;
    int32_t keep;
} TVGlide;
RR_SIZE32(TVGlide, 0x24);
typedef struct TVTurn {
    int32_t cruise, accel, decel;
    float start;
    float dist;
    float a0, a1;
    float b0, b1;
    int32_t up;
} TVTurn;
RR_SIZE32(TVTurn, 0x28);

typedef struct TVShot {
    uint8_t unk_0[4];
    char name[4];               /* "tvc1"...: not read */
    int32_t fixed;              /* 1: pos is a distance and a place across, put on the course first */
    Vec3 pos;
    Ramp fovRamp;               /* the lens, by the distance of the car */
    Ramp ramp;                  /* how far the aim looks ahead of the car, by its distance */
    TVLook look;
    TVZoom zoom;
    TVMove move;
    TVGlide glide;
    TVTurn turn;
    float sway[3];
    float shake[4];
    float ang[3];
    float lookHeight;
    float fixedCoursePos;
    int32_t lookFrom;           /* what it aims at: its own place, the car, or lookPoint */
    Vec3 lookPoint;
    float fovOffset;
    int32_t keepLevel;
    float lensParam;
    int32_t viewValue276;
    uint8_t unk_118[4];
    int32_t cameraValue284;
    float dist0, dist1;         /* the distances along the course where the shot stands and ends, worked
                                   out by the replay's start; dist0 goes to the view */
    uint8_t unk_128[8];
    int32_t cameraValue304;
    uint8_t unk_134[4];
} TVShot;
RR_SIZE32(TVShot, 0x138);
RR_OFF32(TVShot, ramp, 0x28);
RR_OFF32(TVShot, zoom, 0x54);
RR_OFF32(TVShot, glide, 0x7c);
RR_OFF32(TVShot, sway, 0xc8);
RR_OFF32(TVShot, lookPoint, 0xfc);
RR_OFF32(TVShot, dist0, 0x120);

/* ---- the Replay file ---- */
typedef struct ReplayEvent {
    float time;                 /* from when; negative ends the list */
    int32_t mode;               /* the camera: ReplayCameraSet.cam, and flags from bit 16 on */
    int32_t sub;                /* which of its places or shots */
} ReplayEvent;
RR_SIZE32(ReplayEvent, 0xc);
typedef struct ReplayTrackRef {
    float time;                 /* from when; negative ends the list */
    TVShot *shot;               /* NULL in the last one */
} ReplayTrackRef;
RR_SIZE32(ReplayTrackRef, 0x8);
struct ReplayFile {
    int32_t length0;            /* frames of the opening */
    ReplayEvent *opening;
    int32_t raceEnd;
    ReplayEvent *events2;       /* a second list, NULL in every file of the game */
    int32_t length;
    BurialPoint *spots;
    SceneryPoint *zones;
    struct {
        ReplayEvent *events;
        ReplayTrackRef *track;  /* the TV camera's shots */
    } lap[7];                   /* 0 before the race, 1..6 */
    int32_t nSpots, nZones, nShots;
    TVShot *shots;              /* all of them */
};

/* ---- the camera ---- */
typedef struct CCamTV {
    CCamProto base;
    const ReplayFile *shotData;
    TVShot *shot;
    CarPhys *car;               /* where the car followed is on the course */
    CamSway sway;               /* the shake, */
    CamSway sway2;              /* and the slow sway */
    int32_t frames;             /* since the shot began */
    uint8_t unk_1c4[12];
    Vec4 shotPos;
    Vec4 look;
    Euler aim;
    float fieldOfView;          /* see CamLens.fov */
    float coursePos;
    float lensParam;
    float viewValue524;
    float fullFov;
    float shotCoursePos;
    int32_t clearedAtSet536;
    int32_t shotValue540;
    int32_t lapsWrapped;
    int32_t cut;                /* the shot changed this frame */
    uint8_t unk_228[4];
    int32_t keepLevel;
    int32_t shotValue560;
    uint8_t unk_234[12];
    Vec4 lookDir;
    float lookShare;
    float zoomShare;
    float lensSaved;
    int32_t zoomFrame;
    int32_t blendFrame;
    int32_t lookBlend;
    int32_t lookHold;
    uint8_t unk_26c[4];
    Vec4 aimDir, aimTarget;
    float rampValue;
    float lookAheadScale;
    uint8_t unk_298[8];
    Vec4 glidePos;
    int32_t glideFrame;
    Angle turnAngleA, turnAngleB;
    int32_t turnFrame;
    float shakeMix;
    float shakeBase;
    float progress;             /* of the shot, 0..1 */
    float shakeFade;
    float shakeFromAim;
    int32_t moveFrame;
    float lookAngle;
    float savedLensParam;
    float period;               /* half a lap of the clock */
    int32_t timedMode;
    int32_t shotChanged;
    int32_t shotIndex;
    int32_t fixedMode;          /* 1, 2: the shots of g_tvFixedShots */
    uint8_t unk_2f4[12];
    Quat ownerFrame;
} CCamTV;
RR_SIZE32(CCamTV, 0x310);
RR_OFF32(CCamTV, sway2, 0xf4);
RR_OFF32(CCamTV, shotPos, 0x1d0);
RR_OFF32(CCamTV, lookDir, 0x240);
RR_OFF32(CCamTV, glidePos, 0x2a0);
RR_OFF32(CCamTV, ownerFrame, 0x300);

typedef struct LensStep {
    float key;
    float val;
} LensStep;
RR_SIZE32(LensStep, 0x8);

extern const CCamProtoVtbl CCamTV_vtbl;

extern const TVShot g_tvStartShot RR_DATA(0x1a73c0);            /* before the first lap */
extern TVShot g_tvFixedShots[2] RR_DATA(0x1d3aac);              /* fixedMode 1 and 2 */
extern const Ramp g_tvLookRamp RR_DATA(0x1d3a6c);
extern const LensStep g_lensSteps[6] RR_DATA(0x1d3a7c);
extern const float g_cameraHeight RR_DATA(0x1d3a64);
extern const float g_swayUnitToRadian RR_DATA(0x1d3a68);
extern Ramp g_tvRampFar, g_tvRampNear;                          /* set at start-up from g_degToRad */
extern float g_tvSpeedUnit;                                     /* at start-up from g_speedUnitFactor */
extern float g_tvClock;                                         /* the race's clock, */
extern int32_t g_tvLap;                                         /* and lap, for the choice of the shot */

/* Constants all cameras share. */
extern const float g_pi RR_DATA(0x1d5d90);
extern const float g_speedUnitFactor RR_DATA(0x1d5d94);         /* the car's speed to the game's units */
extern const float g_camTimeScale RR_DATA(0x1d5d98);
extern const float g_aimChangeScale RR_DATA(0x1d5d9c);
extern const float g_shotFrameStep RR_DATA(0x1d5da0);
extern const float g_degToRad RR_DATA(0x1d5da4);

void CamTV_InitStatics(void);
void CCamTV_Init(CCamTV *self);
void CCamTV_Fini(CCamTV *self);
void CCamTV_Delete(CCamTV *self);
void CCamTV_Set(CCamTV *self, const CamParam *cp);              /* a CamReplayParam */
void CCamTV_Reset(CCamTV *self);
void CCamTV_Start(CCamTV *self, int32_t *arg);
void CCamTV_ApplyToView(CCamTV *self);
void CCamTV_Step(CCamTV *self);
void CCamTV_Stop(CCamTV *self);
TVShot *CCamTV_SearchTVCameraData(CCamTV *self);    /* the shot to show now */
void CCamTV_ResetGlide(CCamTV *self);
void CCamTV_StepGlide(CCamTV *self);
void CCamTV_InitTurn(CCamTV *self);
void CCamTV_StepTurn(CCamTV *self);
void CCamTV_ResetSway(CCamTV *self);
void CCamTV_UpdateSway(CCamTV *self, Mat34 *out, float t, float ry, float rx);
void CCamTV_ResetShake(CCamTV *self);
void CCamTV_UpdateShake(CCamTV *self, Mat34 *out, float t, float ry, float rx, float lim);
void CCamTV_StepLookBlend(CCamTV *self);
void CCamTV_StepZoom(CCamTV *self);
void CCamTV_StepMove(CCamTV *self);
float CCamTV_StepTiming(CCamTV *self);
void CCamTV_PlaceFixedShot(CCamTV *self);
void CCamTV_ResetProgress(CCamTV *self);
void CCamTV_ResetLookAngle(CCamTV *self);
void CCamTV_Aim(CCamTV *self);
void CCamTV_AimChange(CCamTV *self);                /* how fast the aim moves, for the shake */
Vec4 CCamTV_LookAheadOffset(CCamTV *self);
void CCamTV_DebugDisplay(CCamTV *self);             /* nothing, as the next two */
void CCamTV_EndStepNothing1(CCamTV *self);
void CCamTV_EndStepNothing2(CCamTV *self);

#endif
