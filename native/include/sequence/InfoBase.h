/* InfoBase.h: what is known of the race while it runs, and the base of the objects that keep it up to
 * date (one class per kind of race). The display, the speech, the cameras and the cars read it. */
#ifndef SEQUENCE_INFOBASE_H
#define SEQUENCE_INFOBASE_H

#include "rr/rr_types.h"
#include "system/DataBase.h"            /* DbRow */

typedef struct CRidgeCar CRidgeCar;         /* race/RidgeCarBase.h */
typedef struct CCarJobCtrlPSP CCarJobCtrlPSP;       /* race/CarJobCtrl.h */
typedef struct CPlayerInputProxy CPlayerInputProxy; /* race/PlayerInputProxy.h */

/* The race's times count thirds of a millisecond: a frame, always one tick of 1/60 s, is 50. */

enum { RACE_CARS = 13, RACE_LAPS = 99, LAP_SECTORS = 3 };

/* Every sector time of the race. The decomp calls the record RaceLaps, as it does a function
   (sequence/RaceSetup.h). */
typedef struct RaceLapTimes {
    int32_t sectorTimes[RACE_LAPS][LAP_SECTORS];    /* the player's race time at each sector's end */
    int32_t bestTimes[RACE_LAPS][LAP_SECTORS];      /* the first car's there */
    int32_t sector;                                 /* where the player is */
    int32_t leaderSector;                           /* where the first car is */
    int32_t lap;
    int32_t leaderLap;
    float sectorEnd[LAP_SECTORS];                   /* where on the course each sector ends */
    int32_t sectorCount;
    int32_t carSectorTimes[RACE_CARS][RACE_LAPS][LAP_SECTORS];
    int32_t carSector[RACE_CARS];
    int32_t carLap[RACE_CARS];
    CRidgeCar *cars[RACE_CARS];                 /* whose times these are */
    int32_t targetTimes[3][LAP_SECTORS];            /* the record's, per lap */
} RaceLapTimes;
RR_SIZE32(RaceLapTimes, 0x467c);
RR_OFF32(RaceLapTimes, bestTimes, 0x4a4);
RR_OFF32(RaceLapTimes, sector, 0x948);
RR_OFF32(RaceLapTimes, carSectorTimes, 0x968);
RR_OFF32(RaceLapTimes, carSector, 0x45bc);
RR_OFF32(RaceLapTimes, targetTimes, 0x4658);

/* RaceInfo.phase */
enum {
    RACE_COUNTDOWN = 0,
    RACE_LAPS_LEFT = 1,         /* on any lap but the last */
    RACE_FINAL_LAP = 2,
    RACE_FINISHED = 3,          /* the player is over the line */
    RACE_RESULT = 4,
    RACE_STARTED = 5,           /* the countdown has just ended */
    RACE_TURNED_BACK = 7        /* time attack: the car went back past the line */
};

typedef struct RaceInfo {
    DbRow sequence;             /* the row of the race table */
    DbRow course;
    int32_t sequenceNumber;     /* the kind of race: 3 is the wireless battle, 2 time attack */
    int32_t replay;             /* RaceSetup.replay */
    int32_t recordTime;
    int32_t recordLapTime;
    int32_t timeLeft;
    int32_t laps;
    int32_t unk_28;             /* only cleared */
    float coursePos;            /* always 0; the replay's TV cameras read it */
    int32_t clock;              /* the race's time; below 0 in the countdown */
    int32_t clockBase;
    int32_t phase;              /* RACE_* */
    int32_t cars;
    int32_t timeTrial;
    int32_t qualifyPlace;       /* the place that wins the race of a tour */
    int32_t rubberBandLevel;
    int32_t ghostTime;
    int32_t newGhost;
    int32_t showGhost;
    int32_t customTourMinutes;
    int32_t customTourRace;
    DbRow car;                  /* the player's, in the car table */
    int32_t playerFinishKind;
    int32_t lap;
    int32_t position;           /* the player's place */
    int32_t lapClock;
    int32_t lastLapTime;
    int32_t bestLapTime;
    int32_t bestLap;
    int32_t raceTime;
    int32_t finishTime;
    /* The player's car as CInfoBase_CopyCarState last copied it. */
    float speed;
    float courseDistance;       /* how far round the lap */
    float courseSide;           /* how far from the middle of the road */
    float rpm;
    float redZone;              /* where the rev counter's red zone begins */
    float topRevs;
    int32_t gear;
    float copyOf1808;           /* two values of the car's meters that are always 0 */
    float copyOf1812;
    float boostPressure;
    float boostGauge[3];        /* the three nitro tanks */
    int32_t wrongWay;
    CRidgeCar *playerCar;
    RaceLapTimes *lapTimes;
    CRidgeCar **sortedCars; /* the controller's lists: in the order of the race, */
    CRidgeCar **allCars;    /* and as they were made */
    CRidgeCar **standing;   /* the ranking's own list */
    int32_t carCount;
    CRidgeCar *cameraShot;  /* the car the replay camera shows */
} RaceInfo;
RR_SIZE32(RaceInfo, 0xe0);
RR_OFF32(RaceInfo, clock, 0x30);
RR_OFF32(RaceInfo, ghostTime, 0x4c);
RR_OFF32(RaceInfo, car, 0x60);
RR_OFF32(RaceInfo, raceTime, 0x84);
RR_OFF32(RaceInfo, speed, 0x8c);
RR_OFF32(RaceInfo, gear, 0xa4);
RR_OFF32(RaceInfo, playerCar, 0xc4);
RR_OFF32(RaceInfo, cameraShot, 0xdc);

extern RaceInfo *g_raceInfo;            /* what everybody reads; NULL outside a race */
extern RaceInfo *g_raceInfoOwner;       /* the same record, as its writers use it */

/* What is kept of a race once it is over. */
typedef struct RaceResult {
    int32_t finalPhase;         /* RaceInfo.phase at the end */
    int32_t count;              /* cars */
    DbRow car[14];              /* the car table's rows of the cars, by place */
    int32_t time[14];           /* the finishing time of each place; -1 did not finish */
    float lap[3];               /* the average speed of each lap, km/h */
    int32_t me;                 /* the player's place */
    int32_t best[3];            /* the time of each lap */
    int32_t rec[3][LAP_SECTORS];
} RaceResult;
RR_SIZE32(RaceResult, 0xf0);
RR_OFF32(RaceResult, car, 0x8);
RR_OFF32(RaceResult, time, 0x78);
RR_OFF32(RaceResult, me, 0xbc);
RR_OFF32(RaceResult, rec, 0xcc);

extern RaceResult g_raceResult;
void RaceResult_Init(RaceResult *self);

/* What a race information object is made from: the sequence's view of the race setup. */
typedef struct InfoSetup {
    DbRow sequence;
    int32_t seed;
    int32_t laps;
    int32_t replay;
    int32_t endFrame;
    CCarJobCtrlPSP *cars;
    CPlayerInputProxy *playerInput;
    CPlayerInputProxy *ghostInput;
    int32_t unused36;
    int32_t ghostTime;
    int32_t recordTime;
    int32_t recordLapTime;
    int32_t replayLength;       /* in frames */
    int32_t targetTimes[3][LAP_SECTORS];
    int32_t mirrored;
    int32_t showGhost;
    int32_t customTourMinutes;
    int32_t customTourRace;
} InfoSetup;
RR_SIZE32(InfoSetup, 0x6c);
RR_OFF32(InfoSetup, cars, 0x18);
RR_OFF32(InfoSetup, targetTimes, 0x38);
RR_OFF32(InfoSetup, mirrored, 0x5c);

/* ---- the base class ---- */
typedef struct CInfoBase CInfoBase;

typedef struct CInfoBaseVtbl {
    void (*Fini)(CInfoBase *self);
    void (*Delete)(CInfoBase *self);
    int  (*Step)(CInfoBase *self);              /* a frame; returns whether the race is over */
    void (*Update)(CInfoBase *self);
    void (*Finish)(CInfoBase *self);            /* keeps the result */
    void (*StepInputProxy)(CInfoBase *self);    /* records or plays the frame's input */
} CInfoBaseVtbl;
RR_SIZE32(CInfoBaseVtbl, 0x18);

struct CInfoBase {
    const CInfoBaseVtbl *vt;
    DbRow sequence;
    int32_t sequenceNumber;
    int32_t frameCount;
    uint32_t seed;
};
RR_SIZE32(CInfoBase, 0x18);

/* What the three kinds of race information have in common after the base. */
typedef struct CInfoRace {
    CInfoBase base;
    int32_t replay;
    int32_t finishFrame;
    int32_t ghost;              /* time attack only */
    int32_t raceRunning;
    int32_t startEvent;         /* taken by TakeStartEvent */
    int32_t startEventFrame;
    int32_t fadeOut;
    int32_t unused52;
    int32_t unused56;
    int32_t fadeOutFrame;
    int32_t unused64;
    int32_t unused68;
    int32_t resultPulse;        /* 1 for the frame the result appears, then 2 */
    int32_t started;
    CPlayerInputProxy *playerInput;
    CPlayerInputProxy *ghostInput;
    int32_t state;              /* index in the class's table of handlers */
    CRidgeCar *car;         /* the player's */
} CInfoRace;
RR_SIZE32(CInfoRace, 0x60);
RR_OFF32(CInfoRace, raceRunning, 0x24);
RR_OFF32(CInfoRace, fadeOut, 0x30);
RR_OFF32(CInfoRace, resultPulse, 0x48);
RR_OFF32(CInfoRace, car, 0x5c);

extern const CInfoBaseVtbl g_CInfoBaseVtbl;

void CInfoBase_Init(CInfoBase *self);
void CInfoBase_Fini(CInfoBase *self);
void CInfoBase_Delete(CInfoBase *self);
int  CInfoBase_Step(CInfoBase *self);           /* the defaults: 1, and nothing */
void CInfoBase_Update(CInfoBase *self);
void CInfoBase_Finish(CInfoBase *self);
void CInfoBase_StepInputProxy(CInfoBase *self);
void CInfoBase_ClearLapOffset(CInfoBase *self);          /* g_lapOffset, race/CheckRanking.h */
/* A random time from 3 to 5 seconds. */
int  CInfoBase_RandomTime(CInfoBase *self);
/* These work on the shared records and take no object. */
void CInfoBase_CreateInfo(void);
void CInfoBase_DeleteInfo(void);
void CInfoBase_ClearInfo(void);
void CInfoBase_ClearLapBlock(void);
void CInfoBase_ResetInfo(void);                 /* for a new race */
void CInfoBase_ClearResult(void);
void CInfoBase_CopyCarState(void);

extern int32_t g_racePhase;             /* the state machines' own count of the race's phases */

/* Makes the race result (the original's static constructor); call it once before
   the main loop starts. */
void InfoBase_InitStatics(void);

#endif
