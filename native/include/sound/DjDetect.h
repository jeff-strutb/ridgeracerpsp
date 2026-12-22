/* DjDetect.h: what happens in the race that the DJ may talk about (src/sound/DjDetect.cpp). */
#ifndef RR_SOUND_DJDETECT_H
#define RR_SOUND_DJDETECT_H

#include "rr/rr_types.h"

typedef struct CRidgeCar CRidgeCar;             /* race/RidgeCarBase.h */

enum { DJ_EVENTS = 82 };          /* their numbers: DjDetect.c, where each is raised */

/* A corner of the course in one lap. */
typedef struct CCornerRecord {
    float   start;              /* metres along the course */
    float   end;
    int32_t limitTime;          /* the time to beat, milliseconds */
    bool    cornering;          /* what the DJ may praise there */
    bool    drift;
    int32_t enterTime;
    int32_t exitTime;
} CCornerRecord;
RR_SIZE32(CCornerRecord, 0x18);

typedef struct CCorneringJudge {
    int32_t nState;             /* 0 before the corner, 1 inside it, 2 past it */
    int32_t corner;             /* the corner in turn */
    int32_t reserved;
    int32_t hits;               /* in this corner */
    int32_t cornerCount;
    CCornerRecord **record;     /* [lap][corner] */
} CCorneringJudge;
RR_SIZE32(CCorneringJudge, 0x18);

void CCorneringJudge_Init(CCorneringJudge *self);
void CCorneringJudge_Fini(CCorneringJudge *self);
void CCorneringJudge_Load(CCorneringJudge *self);
void CCorneringJudge_Free(CCorneringJudge *self);
int CCorneringJudge_Process(CCorneringJudge *self);
int CCorneringJudge_CountHits(CCorneringJudge *self);
/* A corner just driven well: 1 cornering, 2 drift, 3 either, 4 neither; else 0. */
int CCorneringJudge_Judge(CCorneringJudge *self);

/* The cars around the player when his place changed. */
extern const CRidgeCar *const g_djNoBattle;
typedef struct DjBattle {
    int32_t frame;              /* 0: a free record */
    const CRidgeCar *ahead;     /* NULL nobody; g_djNoBattle in a free record */
    const CRidgeCar *behind;
} DjBattle;

typedef struct CDjDetect {
    CCorneringJudge *cornering;
    int32_t *count;             /* how often each event was raised */
    int32_t *flag;              /* the events raised this frame */
    int32_t startCalls;
    int32_t frames;
    int32_t runFrames;          /* frames since the start, */
    int32_t raceFrames;         /* and without the last lap */
    int32_t lastLap;
    float   lastDistance;
    int32_t lastPosition;
    float   lastBoost[32];      /* per car */
    int32_t boosting[32];       /* its boost was noticed */
    float   gauge[3];
    int32_t fullGauges;
    float   lastHeading;
    float   turned;             /* the angle turned one way so far */
    int32_t turnFrames;
    int32_t reserved;
    DjBattle battle[3];
    int32_t behindFrames;
    int32_t overtake;           /* 1 passed a car, -1 was passed, 0 none pending */
    int32_t overtakeFrames;
    int32_t aheadFrames;
    int32_t flagFrames;         /* going the wrong way */
    int32_t idleFrames;
    int32_t slowFrames;
    int32_t newLap;
    int32_t lastBestLap;
    bool    finished;
} CDjDetect;
RR_SIZE32(CDjDetect, 0x194);
RR_OFF32(CDjDetect, lastBoost, 0x28);
RR_OFF32(CDjDetect, gauge, 0x128);
RR_OFF32(CDjDetect, battle, 0x148);
RR_OFF32(CDjDetect, behindFrames, 0x16c);
RR_OFF32(CDjDetect, finished, 0x190);

void CDjDetect_InitObject(CDjDetect *self);     /* the constructor */
void CDjDetect_Fini(CDjDetect *self);
void CDjDetect_Init(CDjDetect *self);
void CDjDetect_Free(CDjDetect *self);
void CDjDetect_RaiseEvent(CDjDetect *self, int n);
void CDjDetect_RaiseEventOnce(CDjDetect *self, int n);
void CDjDetect_ClearFlags(CDjDetect *self);
void CDjDetect_ClearCounts(CDjDetect *self);
int32_t *CDjDetect_GetFlags(CDjDetect *self);
int CDjDetect_CountCars(CDjDetect *self);
CRidgeCar *CDjDetect_PlayerCar(CDjDetect *self);
CRidgeCar *CDjDetect_MarkedCar(CDjDetect *self);
CRidgeCar *CDjDetect_CarAhead(CDjDetect *self);         /* NULL for the first */
CRidgeCar *CDjDetect_CarBehind(CDjDetect *self);        /* NULL for the last */
CRidgeCar *CDjDetect_NearestCar(CDjDetect *self);
int CDjDetect_IsSequence1(CDjDetect *self);
int CDjDetect_IsSequence2(CDjDetect *self);
int CDjDetect_IsSequence3(CDjDetect *self);
int CDjDetect_IsSequence4(CDjDetect *self);
int CDjDetect_IsSequence5(CDjDetect *self);
int CDjDetect_IsPhase0(CDjDetect *self);
int CDjDetect_IsPhase5(CDjDetect *self);
int CDjDetect_IsPhase1(CDjDetect *self);
int CDjDetect_IsPhase2(CDjDetect *self);
float CDjDetect_CourseLength(CDjDetect *self);
void CDjDetect_NoteNewLap(CDjDetect *self);
void CDjDetect_SaveLast(CDjDetect *self);
void CDjDetect_Step(CDjDetect *self);
void CDjDetect_StepReplay(CDjDetect *self);
void CDjDetect_StepBeforeRace(CDjDetect *self);
void CDjDetect_CheckStart(CDjDetect *self);
void CDjDetect_CheckLap(CDjDetect *self);
void CDjDetect_CheckFinish(CDjDetect *self);
void CDjDetect_CheckPlayer(CDjDetect *self);
void CDjDetect_CheckRivals(CDjDetect *self);
void CDjDetect_CheckTimes(CDjDetect *self);
void CDjDetect_CheckCorner(CDjDetect *self);
int CDjDetect_WatchCarBehind(CDjDetect *self);
int CDjDetect_WatchCarAhead(CDjDetect *self);
int CDjDetect_WatchOvertake(CDjDetect *self);
int CDjDetect_WatchBattle(CDjDetect *self);
int CDjDetect_CarHitLevel(CDjDetect *self);
int CDjDetect_WallHitLevel(CDjDetect *self);
int CDjDetect_HasNewBestLap(CDjDetect *self);
int CDjDetect_WatchBoosts(CDjDetect *self);
int CDjDetect_CountFullGauges(CDjDetect *self);
int CDjDetect_WatchSpin(CDjDetect *self);
int CDjDetect_JumpSize(CDjDetect *self);
void CDjDetect_RequestEvent78(CDjDetect *self);         /* the wrong way (DjSound.cpp) */

#endif
