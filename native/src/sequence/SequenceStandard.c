/* The states every kind of race shares, and how a race is built and taken down. */
#include "sequence/SequenceStandard.h"

#include <stdlib.h>
#include <string.h>

#include "race/CarJobCtrl.h"
#include "race/PadRumble.h"
#include "race/Race2DBase.h"
#include "race/RaceEffects.h"
#include "race/ReplayControl.h"
#include "rr/rr_gfx.h"
#include "sequence/RaceCommon.h"
#include "sequence/SequenceTimer.h"
#include "sound/Bgm.h"
#include "sound/DjEvent.h"
#include "sound/RaceSound.h"
#include "sound/RadioInterface.h"
#include "sound/StreamManager.h"
#include "system/MainLoopJob.h"

enum { FADE = 3000 };                   /* what the 2D picture is faded with */

void CSequenceStandard_Init(CSequenceStandard *self, const CSequenceBaseVtbl *vt)
{
    CSequenceBase_Init(self);
    self->vt = vt;
}

/* @from 0x039db8 */
void CSequenceStandard_Fini(CSequenceStandard *self) { CSequenceBase_Fini(self); }

/* @from 0x039d80 */
void CSequenceStandard_Delete(CSequenceStandard *self)
{
    CSequenceStandard_Fini(self);
    free(self);
}

/* ---- a tick ---- */

static bool Paused(void) { return g_mainLoopJob->pauseMenuOpen || g_mainLoopJob->paused; }

static void StepSpeech(void)
{
    if (Paused())
        CRadioInterface_StopSpeech(&g_radioInterface);
    else
        CRadioInterface_Update(&g_radioInterface);
}

/* The picture of the tick: the race seen by the player with the mirror in it, then the 2D display over
   it. A race that has just ended is not drawn again. */
static void Draw(CSequenceStandard *self)
{
    if (g_mainLoopJob->catchUp || self->state == 0)
        return;
    DrawRaceView(0, &self->views[0], &self->views[1], self->carCtrl,
                 &CCarJobCtrlPSP_GetMyCar(self->carCtrl, 0)->base);
    gfx_object(gfx_frame(), NULL, 0);
    DrawRaceOverlay();
}

/* @from 0x039de0
   The race, from the grid to the result, and its replay. The controls are read before the cars move, the
   information looks at the cars after they have. Behind the result the cars and the camera stand still. */
int CSequenceStandard_RaceState(CSequenceStandard *self)
{
    CInfoRace *info = self->info;
    const CInfoBaseVtbl *vt = info->base.vt;
    int result = 0;

    if (self->mode != 2)
        CSequenceBase_StopEnvironSound(self);
    info->started = 0;
    self->views[0].cameraCut = 0;
    self->views[1].cameraCut = 0;
    if (!Paused() && info->resultPulse == 0)
        vt->StepInputProxy(&info->base);
    if (!Paused() && info->resultPulse == 0)
        CCarJobCtrlPSP_Step(self->carCtrl);
    if (!Paused()) {
        result = vt->Step(&info->base);
        StepPadRumble();
    }
    ResetRaceCounterDup();
    if (info->resultPulse < 2)
        PlayReplay(self->camera);
    if (!Paused())
        StepViews(0, &self->views[0], &self->views[1], info->resultPulse);
    int fadeOut = info->fadeOut;
    info->fadeOut = 0;
    if (fadeOut) {
        CRace2DBase_FadeToBlack(g_currentOverlay, FADE);
        g_raceSound.fade = 0.99f;
    }
    StepSpeech();
    CStreamManager_UpdateBgm(&g_streamManager);
    CRaceSound_Update(&g_raceSound, info->resultPulse);
    if (!Paused())
        vt->Update(&info->base);
    CDjEvent_Step(self->djEvent);
    if (result) {
        self->result = result;
        self->state = 0;
    }
    Draw(self);
    return 0;
}

/* @from 0x03a06c
   The course is shown before the race, until its scenery has been seen or the player skips it. */
int CSequenceStandard_CountdownState(CSequenceStandard *self)
{
    CSequenceBase_StartEnvironSound(self);
    self->views[0].cameraCut = 0;
    self->views[1].cameraCut = 0;
    ResetRaceCounterDup();
    int over = StepOpeningScenery(self->camera);
    StepViews(0, &self->views[0], &self->views[1], 0);
    StepSpeech();
    CStreamManager_UpdateBgm(&g_streamManager);
    CDjEvent_StepBeforeRace(self->djEvent);
    if (over) {
        self->state++;
        if (over == 2)
            CRadioInterface_StopBeforeStart(&g_radioInterface);
    }
    Draw(self);
    return 0;
}

/* @from 0x03a19c
   No kind of race has this state in its table. */
int CSequenceStandard_ReplayState(CSequenceStandard *self)
{
    CInfoRace *info = self->info;

    self->views[0].cameraCut = 0;
    self->views[1].cameraCut = 0;
    int done = info->base.vt->Step(&info->base);
    ResetRaceCounterDup();
    PlayReplay(self->camera);
    StepViews(0, &self->views[0], &self->views[1], 0);
    StepSpeech();
    CStreamManager_UpdateBgm(&g_streamManager);
    CRaceSound_Update(&g_raceSound, 0);
    if (!Paused())
        info->base.vt->Update(&info->base);
    if (done) {
        self->state = 0;
    } else {
        self->result = 0;
        self->state++;
    }
    Draw(self);
    return 0;
}

/* ---- the race's life ---- */

static uint32_t NextSeed(CSequenceStandard *self) { return self->seed = self->seed * 0x19660du + 0x3c6ef35fu; }

static DbRow CourseOfRace(const CSequenceStandard *self)
{
    return DbFindRow(&g_courseDataBase, CDataBase_Get(&g_raceDataBase, "CourseNumber", self->sequence.name, 0, 0), 0);
}

static void SetView(RaceView *v, int lens, int value656)
{
    v->lens = lens;
    v->clearedAtStart656 = value656;
}

void CSequenceStandard_StartRace(CSequenceStandard *self, const RaceSetup *setup, int state,
                                 CInfoRace *(*makeInfo)(InfoSetup *s))
{
    CSequenceBase_Initialize(self, setup);
    self->state = state;
    g_sequenceCourse = CourseOfRace(self);
    CCarJobCtrlPSP *cars = self->carCtrl;
    CarSetup carSetup = { self->sequence.name, g_sequenceCourse.name };
    CCarJobCtrlPSP_Setup(cars, &carSetup, (int)NextSeed(self), &setup->cars);

    InfoSetup s = {
        .sequence = DbFindRow(&g_raceDataBase, self->sequence.name, 0),
        .seed = (int32_t)NextSeed(self),
        .laps = setup->laps,
        .replay = self->mode,
        .endFrame = setup->endFrame,
        .cars = cars,
        .playerInput = setup->playerInput,
        .ghostInput = setup->ghostInput,
        .ghostTime = setup->ghostTime,
        .recordTime = setup->recordTime,
        .recordLapTime = setup->recordLapTime,
        .replayLength = FindRecordedReplay(self->camera),
        .mirrored = setup->mirrored,
        .showGhost = setup->showGhost,
        .customTourMinutes = setup->customTourMinutes,
        .customTourRace = setup->customTourRace,
    };
    memcpy(s.targetTimes, setup->recordSplits, sizeof s.targetTimes);
    self->info = makeInfo(&s);

    int count = cars->myCarCount + cars->otherCarCount;
    SetView(&self->views[0], 1, 0);
    SetView(&self->views[1], 0, 3);
    InitReplay(self->camera, &self->views[0], &self->views[1], &CCarJobCtrlPSP_GetMyCar(cars, 0)->base,
               cars->sortedCars, count, self->mode != 0, 0, 0, 0, NULL);
    CRaceSound_Start(&g_raceSound, self->sequence.name, count, cars->sortedCars, &self->views[0], 0);
    DbRow course = CourseOfRace(self);
    CRadioInterface_SetupCourse(&g_radioInterface, course.name);
    CBgm_SetupCourse(&g_bgm, course);
    CDjEvent_CreateParts(self->djEvent);
    CRaceEffects_Start(&g_raceEffects, count);
    BeginRaceSequence(cars, setup->mirrored, self->camera);
    SelectOverlay(self->mode == 2 ? 2 : self->mode == 1);
    g_currentOverlay->vt->Begin(g_currentOverlay, setup->mirrored, 0);
    CRace2DBase_FadeFromBlack(g_currentOverlay, FADE);
}

void CSequenceStandard_EndRace(CSequenceStandard *self)
{
    EndRaceSequence();
    CRaceEffects_Stop(&g_raceEffects);
    CRadioInterface_Reset(&g_radioInterface);
    CRaceSound_StopEngines(&g_raceSound);
    CDjEvent_DestroyParts(self->djEvent);
    g_currentOverlay->vt->End(g_currentOverlay);
    self->info->base.vt->Finish(&self->info->base);
    ResetReplay(self->camera);
    CCarJobCtrlPSP_Shutdown(self->carCtrl);
    CSequenceBase_End(self);
}
