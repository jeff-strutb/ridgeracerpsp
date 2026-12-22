/* The race itself: makes and frees its cars, views, camera and information. */
#include "sequence/SequenceBase.h"

#include <stdlib.h>

#include "race/CarJobCtrl.h"
#include "race/MapManager.h"
#include "race/ReplayControl.h"
#include "rr/rr_gfx.h"
#include "sequence/SequenceRaceNet.h"
#include "sequence/SequenceRaceNormalCircuit.h"
#include "sequence/SequenceTimeAttack.h"
#include "sequence/SequenceTimer.h"
#include "sound/DjEvent.h"
#include "sound/Environ.h"

/* CSequenceBase.sent */
enum { ENVIRON_STARTED = 1, ENVIRON_STOPPED = 2, ENVIRON_STOPPED_AGAIN = 4 };

DbRow g_sequenceCourse;

const CSequenceBaseVtbl g_CSequenceBaseVtbl = {
    .Fini = CSequenceBase_Fini,
    .Delete = CSequenceBase_Delete,
    .Start = CSequenceBase_Start,
    .Step = CSequenceBase_Step,
    .End = CSequenceBase_End,
};

/* @from 0x038bd0 0x038c00 */
void CSequenceBase_Init(CSequenceBase *self)
{
    *self = (CSequenceBase){ .vt = &g_CSequenceBaseVtbl };
}

/* The camera, the information, the views, the cars, in this order. */
static void FreeParts(CSequenceBase *self)
{
    free(self->camera);
    if (self->info)
        self->info->base.vt->Delete(&self->info->base);
    free(self->views);
    if (self->carCtrl) {
        CCarJobCtrlPSP_Fini(self->carCtrl);
        free(self->carCtrl);
    }
    self->camera = NULL;
    self->info = NULL;
    self->views = NULL;
    self->carCtrl = NULL;
}

/* @from 0x038c30 0x038d64 */
void CSequenceBase_Fini(CSequenceBase *self) { FreeParts(self); }

/* @from 0x038e98 */
void CSequenceBase_Delete(CSequenceBase *self)
{
    CSequenceBase_Fini(self);
    free(self);
}

/* @from 0x038fd4 */
void CSequenceBase_Start(CSequenceBase *self, RaceSetup *setup) {}

/* @from 0x038fdc */
int CSequenceBase_Step(CSequenceBase *self) { return 1; }

/* @from 0x038fe4 */
void CSequenceBase_End(CSequenceBase *self)
{
    self->finishFrame = self->info->finishFrame;
    self->ghostTime = g_raceInfoOwner->ghostTime;
    self->newGhost = g_raceInfoOwner->newGhost;
    FreeParts(self);
}

/* @from 0x03913c
   A replay keeps the result of the race it shows. */
void CSequenceBase_Initialize(CSequenceBase *self, const RaceSetup *setup)
{
    gfx_cut();
    self->sequence = DbFindRow(&g_raceDataBase, setup->sequence.name, 0);
    self->sequenceNumber =
        *(const uint8_t *)CDataBase_Get(&g_raceDataBase, "SequenceNumber", self->sequence.name, 0, 0);
    self->seed = (uint32_t)setup->seed;
    self->mode = setup->replay;
    CInfoBase_ResetInfo();
    if (self->mode == 0)
        CInfoBase_ClearResult();
    CSequenceBase_CreateCarCtrl(self);
    CSequenceBase_CreateViews(self);
    CSequenceBase_CreateCamera(self);
    CSequenceBase_AttachDjEvent(self);
    self->finished = 0;
    self->sent = 0;
    ResetRaceCounter();
    MapManager_RequestShadeRefresh(&g_mapManager);
}

/* @from 0x03924c */
void CSequenceBase_AttachDjEvent(CSequenceBase *self) { self->djEvent = &g_djEvent; }

/* @from 0x03925c */
void CSequenceBase_CreateCarCtrl(CSequenceBase *self)
{
    self->carCtrl = calloc(1, sizeof *self->carCtrl);
    CCarJobCtrlPSP_Init(self->carCtrl);
}

/* A lens of 60 degrees for the original's screen. */
static void InitView(CView *v)
{
    v->widthSign = 1;
    v->halfFov = 60.0f * 3.14159f / 180.0f * 0.5f;
    v->scale = 1.0f / TanRational(v->halfFov);
    v->aspect = 480.0f / 272.0f;
    v->zNear = 300.0f;
    v->zFar = 3000000.0f;
    v->w = 480;
    v->h = 272;
    v->halfW = 240.0f;
    v->halfH = 136.0f;
    v->x = 2048;
    v->y = 2048;
    v->clipHalfWidth = 1400.0f;
    v->clipHalfHeight = 1400.0f;
    v->openX = 1.0f;
    v->openY = 1.0f;
}

/* @from 0x0392b0
   The player's view fills the window; the mirror's keeps the shape of its frame. */
void CSequenceBase_CreateViews(CSequenceBase *self)
{
    self->views = calloc(2, sizeof *self->views);
    InitView(&self->views[0].base);
    InitView(&self->views[1].base);
    self->views[1].base.ownFrame = 1;
}

/* @from 0x039480 */
void CSequenceBase_CreateCamera(CSequenceBase *self)
{
    self->camera = calloc(1, sizeof *self->camera);
    ReplayCameraSet_Init(&self->camera->cameras);
}

/* @from 0x039588 */
int CSequenceBase_GetResult(CSequenceBase *self) { return self->result ? self->result : 1; }

/* @from 0x03959c */
int CSequenceBase_IsFinished(CSequenceBase *self) { return self->finished != 0; }

/* Whether what a bit stands for is still to be done; notes that it is. */
static bool Once(CSequenceBase *self, int bit)
{
    if (self->mode != 0 || (self->sent & bit))
        return false;
    self->sent |= bit;
    return true;
}

/* @from 0x0395b4 */
void CSequenceBase_StartEnvironSound(CSequenceBase *self)
{
    if (Once(self, ENVIRON_STARTED))
        CEnviron_Start(&g_environ);
}

/* @from 0x039608 */
void CSequenceBase_StopEnvironSound(CSequenceBase *self)
{
    if (Once(self, ENVIRON_STOPPED))
        CEnviron_Stop(&g_environ);
}

/* @from 0x03965c */
void CSequenceBase_StopEnvironSoundAgain(CSequenceBase *self)
{
    if (Once(self, ENVIRON_STOPPED_AGAIN))
        CEnviron_Stop(&g_environ);
}

/* @from 0x0396b0 */
CSequenceBase *CSequenceBase_CreateSequence(uint32_t kind)
{
    CSequenceBase *s;

    if (kind < 1 || kind > 5)
        return NULL;
    s = calloc(1, sizeof *s);
    if (kind == 2)
        CSequenceTimeAttack_Init(s);
    else if (kind == 3)
        CSequenceRaceNet_Init(s);
    else
        CSequenceRaceNormalCircuit_Init(s);
    return s;
}
