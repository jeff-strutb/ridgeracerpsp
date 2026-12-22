/* InfoLaps.h: what the three kinds of race information do alike: the setup, the laps, the clocks, the
 * end. The original has it three times over, in InfoRaceNormalCircuit.cpp, InfoTimeAttack.cpp and
 * InfoRaceNet.cpp; here it is once, in InfoBase.c, and those three keep what is their own. */
#ifndef SEQUENCE_INFOLAPS_H
#define SEQUENCE_INFOLAPS_H

#include "race/CheckRanking.h"
#include "sequence/InfoBase.h"

/* InfoLaps.lapKind: what the player's car did this tick */
enum {
    LAP_NONE = 0,
    LAP_LINE = 1,               /* crossed the line into a new lap */
    LAP_LAST = 2                /* crossed it at the end of the race */
};

/* CInfoRace.state, in every kind of race */
enum {
    INFO_COUNTDOWN = 0,
    INFO_TO_LINE = 1,           /* from the grid to the line */
    INFO_LAPS = 2,
    INFO_FINISHED = 3,
    INFO_TIME_UP = 4,           /* no time left during the laps, */
    INFO_TIME_UP_TO_LINE = 5,   /* or before the line */
    INFO_RESULT = 6
};

/* A car's finishRecorded */
enum { FINISH_NONE = 0, FINISH_DONE = 1, FINISH_NOT_STARTED = 2, FINISH_TIME_UP = 3, FINISH_TURNED_BACK = 5 };

typedef struct InfoLaps {
    int32_t endFrame;           /* the frame a race or replay ends at; -1 not known yet */
    int32_t finishWait;         /* ticks from the time's end to the result */
    int32_t lapKind;
    CCheckRanking director;     /* the order of the race, and who the camera shows */
} InfoLaps;
RR_SIZE32(InfoLaps, 0x30);
RR_OFF32(InfoLaps, director, 0xc);

/* ---- the setup, in this order ---- */
/* The race's row and number, the frames of a replay, the two input records; nothing has happened yet. */
void InfoLaps_SetupObject(CInfoRace *self, InfoLaps *laps, const InfoSetup *s);
/* The race's rows, records and clock: the countdown ends clockBase after the opening. */
void InfoLaps_SetupRecord(CInfoRace *self, const InfoSetup *s, int clockBase);
/* The player's car, the lap counters and the course's sectors. */
void InfoLaps_SetupPlayer(CInfoRace *self, const InfoSetup *s);
/* The times to beat at each sector's end. */
void InfoLaps_SetupTargets(const InfoSetup *s);
/* The cars and their order. single: only the player's second car, the ghost, is ranked with it. */
void InfoLaps_SetupRanking(InfoLaps *laps, const InfoSetup *s, int single);
/* The other cars whose sector times are kept. */
void InfoLaps_SetupOtherCars(const InfoSetup *s);

/* ---- a tick ---- */
/* The frame's end: counts it, and raises what is due; answer is the state's. */
int  InfoLaps_EndFrame(CInfoRace *self, InfoLaps *laps, int answer);
/* The clock runs in the countdown; the race starts when it reaches 0. */
void InfoLaps_StepCountdown(CInfoRace *self);
/* Out of time: state is one of the two INFO_TIME_UP. */
void InfoLaps_TimeUp(CInfoRace *self, InfoLaps *laps, int state);
/* Two seconds more, the picture going black after one. */
void InfoLaps_ScheduleEnd(CInfoRace *self, InfoLaps *laps);
/* That, once the DJ has had his say or eight seconds are over; not in a replay, and once only. */
void InfoLaps_ScheduleEndAfterSpeech(CInfoRace *self, InfoLaps *laps);
/* The race is over and the result comes up. */
void InfoLaps_ShowResult(CInfoRace *self, InfoLaps *laps);
/* The player's finish, and the clock: how every state ends. */
void InfoLaps_StepClock(CInfoRace *self);
/* The laps: the order, the player's laps and sectors, the other cars' sectors. timeAttack: the sector
   times count from the line and not from the start. */
void InfoLaps_StepLaps(CInfoRace *self, InfoLaps *laps, bool timeAttack);
/* From the grid to the line: the same, with the lap clock starting at the line. */
void InfoLaps_StepToLine(CInfoRace *self, InfoLaps *laps, bool timeAttack);
/* The time left; at most hold (0: no limit) once the first car is home. */
void InfoLaps_StepTimeLeft(InfoLaps *laps, int hold);

/* ---- the end ---- */
/* The race's result: the phase, the lap times and speeds. fromLine: the first lap's time is counted
   from when the car crossed the line. */
void InfoLaps_KeepResult(CInfoRace *self, bool fromLine);
/* The player's sector times when they are a new record, counted from start. */
void InfoLaps_KeepSectors(int start);

#endif
