/* A race of the wireless battle. */
#include "sequence/SequenceRaceNet.h"

#include <stdlib.h>

#include "sequence/InfoRaceNet.h"

const CSequenceBaseVtbl g_CSequenceRaceNetVtbl = {
    .Fini = CSequenceRaceNet_Fini,
    .Delete = CSequenceRaceNet_Delete,
    .Start = CSequenceRaceNet_Start,
    .Step = CSequenceRaceNet_Step,
    .End = CSequenceRaceNet_End,
};

/* @from 0x0414b4 0x0414e4 */
void CSequenceRaceNet_Init(CSequenceRaceNet *self) { CSequenceStandard_Init(self, &g_CSequenceRaceNetVtbl); }

/* @from 0x041514 0x04153c */
void CSequenceRaceNet_Fini(CSequenceRaceNet *self) { CSequenceStandard_Fini(self); }

/* @from 0x041564 */
void CSequenceRaceNet_Delete(CSequenceRaceNet *self)
{
    CSequenceRaceNet_Fini(self);
    free(self);
}

static CInfoRace *MakeInfo(InfoSetup *s)
{
    CInfoRaceNet *info = calloc(1, sizeof *info);

    CInfoRaceNet_Init(info);
    CInfoRaceNet_Setup(info, s);
    return &info->base;
}

/* @from 0x04159c
   Without the course's scenery. */
void CSequenceRaceNet_Start(CSequenceRaceNet *self, RaceSetup *setup)
{
    CSequenceStandard_StartRace(self, setup, 2, MakeInfo);
}

/* @from 0x041954
   A race given up goes to the idle state, which answers with the result. */
int CSequenceRaceNet_Step(CSequenceRaceNet *self)
{
    if (CSequenceBase_IsFinished(self))
        self->state = 0;
    return g_raceNetStates[self->state].run(self);
}

/* @from 0x0419e0 */
void CSequenceRaceNet_End(CSequenceRaceNet *self) { CSequenceStandard_EndRace(self); }
