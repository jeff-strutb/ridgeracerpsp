/* The information of a wireless race: as against the computer's cars, with one clock for all consoles and
 * everybody's result told to everybody. */
#include "sequence/InfoRaceNet.h"

#include <float.h>
#include <stdlib.h>

#include "race/CarJobCtrl.h"
#include "race/MapManager.h"
#include "race/NetRacePacket.h"
#include "race/PlayerInputProxy.h"
#include "rr/rr_math.h"
#include "rr/rr_os.h"
#include "system/AdhocControl.h"
#include "system/GamePacketProc.h"
#include "system/NetSession.h"

enum {
    TICK = 50,
    TIME_AFTER_FIRST = 10 * 3000,       /* ten seconds once the first car is home */
    START_DELAY = 2 * 3000,             /* from the last console's being ready to the start */
    NO_TIME = -2,                       /* NetEntry.time and gap: not over the line yet */
    NOT_FINISHED = -1,
    /* NetEntry.status and NetRecord.sessionStatus */
    NET_RACE_ENDED = 3,
    NET_LOADED = 5,
    NET_CLOCK_SET = 7,                  /* the clocks agree: the start time is given */
    NET_RACE_DONE = 8
};

/* CNetSession.mode */
static bool IsHost(void) { return g_netSession.mode == 0; }
static NetEntry *Me(void) { return &g_netSession.ent[0]; }

uint32_t g_raceNetLastFrameTime;
int32_t g_raceNetTimingRequestTick;
int32_t g_raceNetHostRepeatTick;

/* The slots of the table, which take the base. */
static void Fini(CInfoBase *self) { CInfoRaceNet_Fini((CInfoRaceNet *)self); }
static void Delete(CInfoBase *self) { CInfoRaceNet_Delete((CInfoRaceNet *)self); }
static int  Step(CInfoBase *self) { return CInfoRaceNet_Step((CInfoRaceNet *)self); }
static void Finish(CInfoBase *self) { CInfoRaceNet_Finish((CInfoRaceNet *)self); }
static void StepInputProxy(CInfoBase *self) { CInfoRaceNet_StepInputProxy((CInfoRaceNet *)self); }

const CInfoBaseVtbl g_CInfoRaceNetVtbl = {
    .Fini = Fini,
    .Delete = Delete,
    .Step = Step,
    .Update = CInfoBase_Update,
    .Finish = Finish,
    .StepInputProxy = StepInputProxy,
};

/* @from 0x0f088c */
int CompareInts(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

/* @from 0x0f089c 0x0f08f0 */
void CInfoRaceNet_Init(CInfoRaceNet *self)
{
    CInfoBase_Init(&self->base.base);
    CCheckRanking_Init(&self->laps.director);
    self->base.base.vt = &g_CInfoRaceNetVtbl;
}

/* @from 0x0f0944 0x0f099c */
void CInfoRaceNet_Fini(CInfoRaceNet *self)
{
    CCheckRanking_Fini(&self->laps.director);
    CInfoBase_Fini(&self->base.base);
}

/* @from 0x0f09f4 */
void CInfoRaceNet_Delete(CInfoRaceNet *self)
{
    CInfoRaceNet_Fini(self);
    free(self);
}

/* @from 0x0f0a54 */
void CInfoRaceNet_Setup(CInfoRaceNet *self, InfoSetup *s) { CInfoRaceNet_SetupRace(self, s); }

/* @from 0x0f0a70 */
int CInfoRaceNet_Step(CInfoRaceNet *self) { return CInfoRaceNet_RaceNetStep(self); }

/* @from 0x0f0a8c */
void CInfoRaceNet_Finish(CInfoRaceNet *self) { CInfoRaceNet_RaceNetFinish(self); }

/* @from 0x0f0aa8 */
void CInfoRaceNet_SetupRace(CInfoRaceNet *self, InfoSetup *s)
{
    CInfoRace *race = &self->base;
    RaceInfo *ri = g_raceInfoOwner;

    GamePacketProc_Clear(&g_gamePacketProc);
    for (int i = 0; i < NET_MEMBERS; i++) {
        g_netSession.ent[i].time = NO_TIME;
        g_netSession.ent[i].gap = NO_TIME;
        g_netSession.ent[i].distance = FLT_MIN;
    }
    InfoLaps_SetupObject(race, &self->laps, s);
    g_gamePacketProc.time = 0;
    self->clockSampleCount = 0;
    if (s->replay) {
        CPlayerInputProxy_Open(race->playerInput, INPUT_PLAY, s->mirrored);
    } else {
        CPlayerInputProxy_Open(race->playerInput, INPUT_RECORD, s->mirrored);
        CPlayerInputProxy_ResetChannels(race->ghostInput);
    }
    InfoLaps_SetupRecord(race, s, 0);
    ri->timeTrial = 0;
    ri->qualifyPlace = 0;
    ri->rubberBandLevel = g_netSession.self.raceSettings & 3;
    ri->showGhost = 0;
    ri->customTourMinutes = 0;
    ri->customTourRace = 0;
    InfoLaps_SetupPlayer(race, s);
    InfoLaps_SetupRanking(&self->laps, s, 0);
    ri->position = CCheckRanking_GetPlayerPlace(&self->laps.director);
    ri->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    self->firstStep = 1;
    InfoLaps_SetupOtherCars(s);
}

/* Takes the cars whose consoles have gone out of the race. */
static void DropLostCars(CInfoRaceNet *self)
{
    CRidgeCar **cars = g_raceInfoOwner->lapTimes->cars;

    for (int i = 0; i < RACE_CARS && cars[i]; i++) {
        CCarBufferPSP *car = &cars[i]->base;

        if (!CNetSession_FindMemberByMac(&g_netSession, car->linkAddress, 1) && car->active) {
            g_raceInfoOwner->cars--;
            CCheckRanking_SortFirstOrder(&self->laps.director, 0);
            car->active = 0;
        }
    }
}

/* The clock the consoles share goes by the system's, not by the ticks: whole ticks, rounded. */
static void StepSharedClock(CInfoRaceNet *self)
{
    uint32_t now = os_time_low() - 0x10000000u;

    if (self->firstStep) {
        g_gamePacketProc.time += TICK;
        self->firstStep = 0;
    } else {
        uint32_t passed = now - g_raceNetLastFrameTime;
        uint32_t ticks = passed / 16666;

        if (passed % 16666 >= 8334)
            ticks++;
        g_gamePacketProc.time += (int32_t)(ticks * TICK);
    }
    g_raceNetLastFrameTime = now;
}

/* Tells the others when this console knows everybody's result; when all do, the host ends the race. */
static void AgreeOnEnd(void)
{
    const NetEntry *m = g_netSession.ent;
    bool ok = true;

    if (g_netSession.self.sessionStatus == NET_RACE_DONE)
        return;
    for (int i = 0; i < NET_MEMBERS; i++)
        if (m[i].present && m[i].time == NO_TIME && m[i].gap == NO_TIME)
            ok = false;
    if (ok)
        Me()->status = NET_RACE_DONE;
    CNetSession_AnnounceMemberEntry(&g_netSession);
    if (!IsHost())
        return;
    for (int i = 0; i < NET_MEMBERS; i++)
        if (m[i].present && m[i].status != NET_RACE_DONE)
            return;
    g_netSession.self.sessionStatus = NET_RACE_DONE;
    CNetSession_AnnounceSessionRecord(&g_netSession);
}

/* @from 0x0f10bc
   A wireless race does not pause. 1 at the race's end, 2 when the session is over, 3 when the link broke. */
int CInfoRaceNet_RaceNetStep(CInfoRaceNet *self)
{
    CInfoRace *race = &self->base;

    if (race->resultPulse == 1)
        race->resultPulse = 2;
    int answer = g_raceNetInfoStates[race->state].run(self);
    int frame = ++race->base.frameCount;
    if (CAdhocControl_GetState(&g_adhocControl) != ADHOC_CONNECTED || !CNetSession_IsUp(&g_netSession))
        return CAdhocControl_GetState(&g_adhocControl) == ADHOC_FAILED_DISCONNECTED ? 3 : 2;
    if (!CNetSession_HasJoinedHost(&g_netSession) || !CNetSession_FindMemberByNumber(&g_netSession, 0) ||
        !CNetSession_FindMemberByMac(&g_netSession, race->car->base.linkAddress, 1))
        return 2;
    DropLostCars(self);
    StepSharedClock(self);
    if (self->laps.endFrame != -1)
        AgreeOnEnd();
    if (frame >= self->laps.endFrame && g_netSession.self.sessionStatus == NET_RACE_DONE)
        answer = 1;
    if (frame == race->startEventFrame)
        race->startEvent = 1;
    if (frame == race->fadeOutFrame)
        race->fadeOut = 1;
    return answer;
}

/* @from 0x0f1474
   The result, and the session is told that this console has left the race. */
void CInfoRaceNet_RaceNetFinish(CInfoRaceNet *self)
{
    CInfoRace *race = &self->base;

    if (!race->replay)
        CCheckRanking_WriteResult(&self->laps.director);
    CCheckRanking_FreeRecords(&self->laps.director);
    if (race->playerInput)
        CPlayerInputProxy_FinishRecording(race->playerInput);
    if (!race->replay) {
        InfoLaps_KeepResult(race, true);
        g_raceResult.me = g_raceInfoOwner->position;
    }
    GamePacketProc_Clear(&g_gamePacketProc);
    Me()->status = NET_RACE_ENDED;
    Me()->name[9] = 0;
    CNetSession_AnnounceMemberEntry(&g_netSession);
    if (IsHost()) {
        g_netSession.self.sessionStatus = NET_RACE_ENDED;
        CNetSession_AnnounceSessionRecord(&g_netSession);
    }
}

/* @from 0x0f1770 */
void CInfoRaceNet_StepInputProxy(CInfoRaceNet *self) { CPlayerInputProxy_Do(self->base.playerInput); }

/* ---- the states ---- */

/* Once every client's clock is set, the host names the time of the start. */
static void NameStartTime(void)
{
    for (int i = 1; i < NET_MEMBERS; i++)
        if (g_netSession.ent[i].present && g_netSession.ent[i].status != NET_CLOCK_SET)
            return;
    Me()->status = NET_CLOCK_SET;
    g_netSession.self.sessionStatus = NET_CLOCK_SET;
    g_netSession.self.startTime = g_gamePacketProc.time + START_DELAY;
    CNetSession_AnnounceSessionRecord(&g_netSession);
}

/* A client asks the host for its clock every sixteenth tick. An answer has the time it was asked at, the
   host's then and the time it came back; half the way's time is taken as gone by since. The middle one of
   three goes into the clock. */
static void SetClockByHost(CInfoRaceNet *self)
{
    int sent, host, back;

    if ((g_raceNetTimingRequestTick & 15) == 0 && g_netSession.self.sessionStatus == NET_LOADED)
        CNetRacePacket_SendTimingRequest(&g_netRacePacket, g_gamePacketProc.time);
    g_raceNetTimingRequestTick++;
    while (CNetRacePacket_TakeTimingReply(&g_netRacePacket, &sent, &host, &back) != -1 && host) {
        self->clockSamples[self->clockSampleCount++] =
            rr_f2i((float)host + (float)(back - sent) * 0.5f) - g_gamePacketProc.time;
        if (self->clockSampleCount >= 3) {
            qsort(self->clockSamples, 3, sizeof self->clockSamples[0], CompareInts);
            g_gamePacketProc.time += self->clockSamples[1];
            Me()->status = NET_CLOCK_SET;
            CNetSession_AnnounceMemberState(&g_netSession);
            break;
        }
    }
}

/* @from 0x0f178c
   The consoles agree on a clock and on the time of the start. Until then the host repeats that time every
   eighth tick; from then on the countdown runs, set right once by how late this tick is. */
int CInfoRaceNet_RaceNetCountdownState(CInfoRaceNet *self)
{
    CInfoBase_CopyCarState();
    if (g_netSession.self.sessionStatus != NET_CLOCK_SET) {
        self->startTimePending = 1;
        if (IsHost())
            NameStartTime();
        else if (Me()->status == NET_CLOCK_SET)
            CNetSession_AnnounceMemberState(&g_netSession);
        else
            SetClockByHost(self);
    } else if (g_gamePacketProc.time < g_netSession.self.startTime) {
        if (IsHost() && (++g_raceNetHostRepeatTick & 7) == 0)
            CNetSession_BroadcastSessionRecord(&g_netSession);
    } else {
        if (self->startTimePending) {
            g_raceInfoOwner->clock += g_gamePacketProc.time - g_netSession.self.startTime;
            self->startTimePending = 0;
        }
        InfoLaps_StepCountdown(&self->base);
    }
    g_raceInfoOwner->playerFinishKind = self->base.car->base.finishRecorded;
    return 0;
}

/* @from 0x0f1aa0
   From the grid to the line. */
int CInfoRaceNet_RaceNetRaceState(CInfoRaceNet *self)
{
    if (!self->base.replay)
        self->base.raceRunning = 1;
    CInfoRaceNet_RaceNetEarlyLapsStep(self);
    if (g_raceInfoOwner->timeLeft <= 0)
        InfoLaps_TimeUp(&self->base, &self->laps, INFO_TIME_UP_TO_LINE);
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x0f1b34
   The laps. */
int CInfoRaceNet_RaceNetFinalLapState(CInfoRaceNet *self)
{
    if (!self->base.replay)
        self->base.raceRunning = 1;
    CInfoRaceNet_RaceNetFinalLapsStep(self);
    if (g_raceInfoOwner->timeLeft <= 0 && self->laps.lapKind != LAP_LAST)
        InfoLaps_TimeUp(&self->base, &self->laps, INFO_TIME_UP);
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* Gives this console's result to the session, once, and announces the entry in every tick. */
static void TellResult(int time, int gap, float distance)
{
    NetEntry *me = Me();

    if (me->time == NO_TIME && me->gap == NO_TIME) {
        me->time = time;
        me->gap = gap;
        me->distance = distance;
        CNetSession_AnnounceMemberEntry(&g_netSession);
    }
    CNetSession_AnnounceMemberEntry(&g_netSession);
}

/* How far the player has come, in course points. */
static float Driven(void)
{
    return (float)(g_raceInfo->lap * g_courseAreas.n) + g_raceInfo->courseDistance;
}

/* @from 0x0f1bd8
   The player is home; the others drive on. */
int CInfoRaceNet_RaceNetResultState(CInfoRaceNet *self)
{
    TellResult(g_raceInfo->raceTime, g_raceInfo->finishTime, Driven());
    CCheckRanking_UpdateTimeAttack(&self->laps.director);
    g_raceInfoOwner->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    CInfoBase_CopyCarState();
    InfoLaps_StepClock(&self->base);
    self->laps.lapKind = LAP_NONE;
    InfoLaps_ScheduleEndAfterSpeech(&self->base, &self->laps);
    return 0;
}

/* @from 0x0f1d44 */
int CInfoRaceNet_RaceNetFinishAfterFinalLap(CInfoRaceNet *self)
{
    TellResult(NOT_FINISHED, NOT_FINISHED, Driven());
    CInfoRaceNet_RaceNetFinalLapsStep(self);
    if (--self->laps.finishWait <= 0 && self->laps.lapKind != LAP_LAST) {
        g_raceInfoOwner->phase = RACE_RESULT;
        InfoLaps_ShowResult(&self->base, &self->laps);
    }
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x0f1e64
   Before the line a lap is missing. */
int CInfoRaceNet_RaceNetFinishAfterRace(CInfoRaceNet *self)
{
    TellResult(NOT_FINISHED, NOT_FINISHED, (float)-g_courseAreas.n + g_raceInfo->courseDistance);
    CInfoRaceNet_RaceNetEarlyLapsStep(self);
    if (--self->laps.finishWait == 0 && self->laps.lapKind != LAP_LAST) {
        g_raceInfoOwner->phase = RACE_RESULT;
        InfoLaps_ShowResult(&self->base, &self->laps);
    }
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x0f1f78
   Behind the result nothing moves on. */
int CInfoRaceNet_RaceNetReplayState(CInfoRaceNet *self)
{
    g_raceInfoOwner->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    g_raceInfoOwner->playerFinishKind = self->base.car->base.finishRecorded;
    CInfoBase_CopyCarState();
    return 0;
}

/* @from 0x0f1fdc */
void CInfoRaceNet_RaceNetFinalLapsStep(CInfoRaceNet *self)
{
    InfoLaps_StepLaps(&self->base, &self->laps, false);
    g_raceInfoOwner->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    InfoLaps_StepTimeLeft(&self->laps, TIME_AFTER_FIRST);
}

/* @from 0x0f24ec */
void CInfoRaceNet_RaceNetEarlyLapsStep(CInfoRaceNet *self)
{
    InfoLaps_StepToLine(&self->base, &self->laps, false);
    g_raceInfoOwner->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    InfoLaps_StepTimeLeft(&self->laps, TIME_AFTER_FIRST);
}
