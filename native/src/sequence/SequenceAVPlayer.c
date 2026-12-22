/* The sequence that plays a movie. */
#include "sequence/SequenceAVPlayer.h"

#include <stdlib.h>

#include "race/Race2DBase.h"
#include "sound/Bgm.h"
#include "sound/StreamManager.h"

enum { TICK = 50, FADE = 3000, FADE_WAIT = 9000 };

/* The slots of the table, which take the base. */
static void Fini(CSequenceBase *self) { CSequenceAVPlayer_Fini((CSequenceAVPlayer *)self); }
static void Delete(CSequenceBase *self) { CSequenceAVPlayer_Delete((CSequenceAVPlayer *)self); }
static int  Step(CSequenceBase *self) { return CSequenceAVPlayer_Step((CSequenceAVPlayer *)self); }
static void End(CSequenceBase *self) { CSequenceAVPlayer_End((CSequenceAVPlayer *)self); }

const CSequenceBaseVtbl g_CSequenceAVPlayerVtbl = {
    .Fini = Fini,
    .Delete = Delete,
    .Start = CSequenceBase_Start,
    .Step = Step,
    .End = End,
};

/* @from 0x041a74 0x041aa4 */
void CSequenceAVPlayer_Init(CSequenceAVPlayer *self) { CSequenceStandard_Init(&self->base, &g_CSequenceAVPlayerVtbl); }

/* @from 0x041ad4 0x041afc */
void CSequenceAVPlayer_Fini(CSequenceAVPlayer *self) { CSequenceStandard_Fini(&self->base); }

/* @from 0x041b24 */
void CSequenceAVPlayer_Delete(CSequenceAVPlayer *self)
{
    CSequenceAVPlayer_Fini(self);
    free(self);
}

/* @from 0x041b5c
   The original returns nothing of use. */
int CSequenceAVPlayer_StartMovie(CSequenceAVPlayer *self)
{
    self->base.state = 1;
    self->fade = -FADE_WAIT;
    self->base.finished = 0;
    CBgm_SetupCourse(&g_bgm, (DbRow){ NULL, 0 });
    SelectOverlay(2);
    g_currentOverlay->vt->Begin(g_currentOverlay, 0, 0);
    CRace2DBase_FadeFromBlack(g_currentOverlay, FADE);
    return 0;
}

/* @from 0x041bd4 */
int CSequenceAVPlayer_Step(CSequenceAVPlayer *self) { return g_avPlayerStates[self->base.state].run(&self->base); }

/* @from 0x041c4c */
void CSequenceAVPlayer_End(CSequenceAVPlayer *self) { g_currentOverlay->vt->End(g_currentOverlay); }

/* @from 0x041c78
   The end may be asked for after three seconds; it takes three more. */
int CSequenceAVPlayer_StatePlay(CSequenceBase *base)
{
    CSequenceAVPlayer *self = (CSequenceAVPlayer *)base;

    if (self->fade)
        self->fade += TICK;
    if (CSequenceBase_IsFinished(base) && self->fade == 0) {
        self->fade = TICK;
        CRace2DBase_FadeToBlack(g_currentOverlay, FADE);
    }
    CStreamManager_UpdateBgm(&g_streamManager);
    g_currentOverlay->vt->Step(g_currentOverlay);
    g_currentOverlay->vt->Draw(g_currentOverlay);
    if (self->fade >= FADE_WAIT)
        base->state = 0;
    return 0;
}
