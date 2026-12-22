/* ReplayControl.h: CCamCtrl, the cameras of a race: the opening, the two views while driving, and the replay,
 * whose Replay file says which camera shows what from when. The decomp calls it Replay; the name here is
 * the game's own (its log says "CCamCtrl").
 *
 * A camera that takes over sets RaceView.cameraCut and announces the jump with gfx_cut. The clocks step
 * once a tick, whatever the display does.
 */
#ifndef RACE_REPLAYCONTROL_H
#define RACE_REPLAYCONTROL_H

#include "race/CamSet.h"
#include "race/CamShake.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_types.h"
#include "sequence/RaceView.h"

typedef struct CCamCtrl CCamCtrl;

typedef struct ReplayHandler {
    void (*run)(CCamCtrl *self);
    int32_t adjust;                     /* always 0 */
} ReplayHandler;

typedef struct ReplayModes {
    CCamTV *tvCam;                      /* cam[4] */
    CCamProto *chaseCam;                /* cam[1] */
    ReplayHandler handler[2][3];        /* by kind and state; [2] is not set */
} ReplayModes;
RR_SIZE32(ReplayModes, 0x38);

struct CCamCtrl {
    ReplayCameraSet cameras;
    CamParam param;                     /* what the cameras are given */
    const ReplayFile *info;
    uint8_t unk_c3c[4];
    CCamShake *shakePtr;                /* &shake */
    int32_t mode;                       /* the camera asked for: the index in cameras.cam, */
    int32_t curMode;                    /* and the one in use */
    int32_t kind;                       /* 0 a race in progress, 1 a finished race */
    CCamProto *curCam;
    int32_t curSub;
    int32_t sub;                        /* ReplayEvent.sub */
    int32_t viewChoice;
    int32_t cameraChanged;
    int32_t list;                       /* the event list in use, ReplayFile.lap */
    int32_t clock;                      /* 5 a tick, as openingClock */
    float bestDistance;
    int32_t bestLap;
    int32_t state;
    const ReplayEvent *ev;
    int32_t openingClock;
    int32_t openingLength;
    int32_t otherDisplaySet;            /* which bit of g_replayDisplay.flags keeps the view */
    int32_t cameraPlaced;
    int32_t viewSettled;
    int32_t caughtUp;
    int32_t clearedAtStart3220;
    int32_t pointCamDone;
    int32_t fellBehind;
    int32_t clearedAtStart3232;
    int32_t clearedAtStart3236;
    int32_t clearedAtStart3240;
    int32_t clearedAtStart3244;
    ReplayModes modes;
    CCamShake shake;
    RaceView *drawView;
    RaceView *drawView2;
    int32_t clearedAtStart3360;
    uint8_t unk_d24[12];
};
RR_SIZE32(CCamCtrl, 0xd30);
RR_OFF32(CCamCtrl, param, 0xc20);
RR_OFF32(CCamCtrl, info, 0xc38);
RR_OFF32(CCamCtrl, clock, 0xc68);
RR_OFF32(CCamCtrl, openingClock, 0xc7c);
RR_OFF32(CCamCtrl, modes, 0xcb0);
RR_OFF32(CCamCtrl, shake, 0xce8);
RR_OFF32(CCamCtrl, clearedAtStart3360, 0xd20);

extern float g_tvClock;                 /* what the TV camera's shots are chosen by: the clock, */
extern int32_t g_tvLap;                 /* and ReplayFile.lap; 7 and 8 the opening */

/* Lengths in ticks. */
int FindRecordedReplay(CCamCtrl *r);
int GetOpeningFrame(CCamCtrl *r);

/* r's cameras must have been made (ReplayCameraSet_Init). info NULL: the race's own Replay file. */
void InitReplay(CCamCtrl *r, RaceView *view, RaceView *view2, CRidgeCar *car, CRidgeCar **cars, int carCount,
                int kind, int unused, int state, int otherSet, const ReplayFile *info);
void ResetReplay(CCamCtrl *r);
int StepOpeningScenery(CCamCtrl *r);            /* 0 while it runs, 1 at its end, 2 skipped */
void PlayReplay(CCamCtrl *r);                   /* a tick */
void CCamCtrl_PlayFrameState0(CCamCtrl *self);  /* the handlers */
void CCamCtrl_PlayFrame(CCamCtrl *self);
void CCamCtrl_PlayEventFrame(CCamCtrl *self);
void CCamCtrl_PlayFinishedFrame(CCamCtrl *self);

void ToggleReplayView(CCamCtrl *r);             /* the camera button */
void StepReplayOverlay(CCamCtrl *r);
void SwitchReplayCamera(CCamCtrl *r);
void AdvanceReplayClock(CCamCtrl *r);
void TrackReplayProgress(CCamCtrl *r);
void UpdatePointCamera(CCamCtrl *r);
void SwitchEventCamera(CCamCtrl *r);
void EndReplayFrame(CCamCtrl *r);
/* Work out where on the course the places and shots of a file are, and keep it in the file. */
void PlaceEventCameras(CCamCtrl *r, ReplayEvent *ev, BurialPoint *spots, SceneryPoint *zones);
void PlaceCameraTracks(CCamCtrl *r, ReplayTrackRef *list);
void ReplayListChosen(CCamCtrl *r);             /* this and the next four do nothing */
void ReplayNothing1(CCamCtrl *r);
void ReplayNothing2(CCamCtrl *r);
void ReplayNothing3(CCamCtrl *r);
void ReplayNothing4(CCamCtrl *r);

#endif
