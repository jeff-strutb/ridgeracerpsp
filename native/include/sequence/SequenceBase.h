/* SequenceBase.h: the race itself: the object that owns a race's cars, views, camera and
 * information, and steps them. StartRaceRules (sequence/RaceSetup.h) makes one per race.
 *
 * A Step is one tick of 1/60 s, whatever the display's refresh rate; every count of frames in the
 * race is a count of ticks. */
#ifndef SEQUENCE_SEQUENCEBASE_H
#define SEQUENCE_SEQUENCEBASE_H

#include "rr/rr_types.h"
#include "system/DataBase.h"            /* DbRow */
#include "sequence/InfoBase.h"
#include "sequence/RaceSetup.h"
#include "sequence/RaceView.h"

typedef struct CCamCtrl CCamCtrl;                   /* race/ReplayControl.h */
typedef struct CDjEvent CDjEvent;                   /* sound/DjEvent.h */

typedef struct CSequenceBaseVtbl {
    void (*Fini)(CSequenceBase *self);
    void (*Delete)(CSequenceBase *self);
    void (*Start)(CSequenceBase *self, RaceSetup *setup);
    int  (*Step)(CSequenceBase *self);
    void (*End)(CSequenceBase *self);
} CSequenceBaseVtbl;
RR_SIZE32(CSequenceBaseVtbl, 0x14);

struct CSequenceBase {
    const CSequenceBaseVtbl *vt;
    DbRow sequence;             /* the row of the race table */
    int32_t sequenceNumber;
    uint32_t seed;
    int32_t mode;               /* RaceSetup.replay */
    int32_t finished;
    int32_t sent;               /* bit 1 the ambience was started, 2 stopped, 4 stopped again */
    CCarJobCtrlPSP *carCtrl;
    RaceView *views;               /* two: the player's and the mirror's */
    CInfoRace *info;
    int32_t unused44;
    CDjEvent *djEvent;
    CCamCtrl *camera;
    int32_t state;              /* index in the class's table of handlers; 0 idle */
    int32_t valueKeptAtEnd;
    int32_t finishFrame;
    int32_t result;
    int32_t ghostTime;
    int32_t newGhost;
};
RR_SIZE32(CSequenceBase, 0x50);
RR_OFF32(CSequenceBase, seed, 0x10);
RR_OFF32(CSequenceBase, carCtrl, 0x20);
RR_OFF32(CSequenceBase, camera, 0x34);
RR_OFF32(CSequenceBase, result, 0x44);

/* A state's handler. The tables of every kind of race hold the same handlers of the base and of
   CSequenceStandard; the classes add nothing to the base, and so are the base's own type here. */
typedef struct CSequenceHandler {
    int (*run)(CSequenceBase *self);
    int32_t adjust;             /* always 0 */
} CSequenceHandler;

extern const CSequenceBaseVtbl g_CSequenceBaseVtbl;

void CSequenceBase_Init(CSequenceBase *self);
void CSequenceBase_Fini(CSequenceBase *self);           /* takes the working objects down */
void CSequenceBase_Delete(CSequenceBase *self);
void CSequenceBase_Start(CSequenceBase *self, RaceSetup *setup);        /* nothing */
int  CSequenceBase_Step(CSequenceBase *self);                           /* 1 */
/* Keeps the result and takes the working objects down. */
void CSequenceBase_End(CSequenceBase *self);
/* What every Start begins with, and so where a race or its restart calls gfx_cut: the race's row and seed, a new race information record, the cars,
   the views and the camera. */
void CSequenceBase_Initialize(CSequenceBase *self, const RaceSetup *setup);
void CSequenceBase_AttachDjEvent(CSequenceBase *self);
void CSequenceBase_CreateCarCtrl(CSequenceBase *self);
void CSequenceBase_CreateViews(CSequenceBase *self);
void CSequenceBase_CreateCamera(CSequenceBase *self);
/* The result, 1 when none was set; also the handler of the idle state. */
int  CSequenceBase_GetResult(CSequenceBase *self);
int  CSequenceBase_IsFinished(CSequenceBase *self);
/* The course's ambience, in a race that is no replay; each works once. */
void CSequenceBase_StartEnvironSound(CSequenceBase *self);
void CSequenceBase_StopEnvironSound(CSequenceBase *self);
void CSequenceBase_StopEnvironSoundAgain(CSequenceBase *self);
/* Makes the sequence of a race's kind: 1, 4 and 5 against the computer, 2 time attack, 3 wireless;
   NULL for any other. */
CSequenceBase *CSequenceBase_CreateSequence(uint32_t kind);

extern DbRow g_sequenceCourse;          /* the course of the race being started */

#endif
