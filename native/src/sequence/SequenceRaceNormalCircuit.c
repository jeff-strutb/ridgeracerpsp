/* A race against the computer's cars. */
#include "sequence/SequenceRaceNormalCircuit.h"

#include <stdlib.h>

#include "sequence/InfoRaceNormalCircuit.h"

const CSequenceBaseVtbl g_CSequenceRaceNormalCircuitVtbl = {
    .Fini = CSequenceRaceNormalCircuit_Fini,
    .Delete = CSequenceRaceNormalCircuit_Delete,
    .Start = CSequenceRaceNormalCircuit_Start,
    .Step = CSequenceRaceNormalCircuit_Step,
    .End = CSequenceRaceNormalCircuit_End,
};

/* @from 0x0397b4 0x0397e4 */
void CSequenceRaceNormalCircuit_Init(CSequenceRaceNormalCircuit *self) { CSequenceStandard_Init(self, &g_CSequenceRaceNormalCircuitVtbl); }

/* @from 0x039814 0x03983c */
void CSequenceRaceNormalCircuit_Fini(CSequenceRaceNormalCircuit *self) { CSequenceStandard_Fini(self); }

/* @from 0x039864 */
void CSequenceRaceNormalCircuit_Delete(CSequenceRaceNormalCircuit *self)
{
    CSequenceRaceNormalCircuit_Fini(self);
    free(self);
}

static CInfoRace *MakeInfo(InfoSetup *s)
{
    CInfoRaceNormalCircuit *info = calloc(1, sizeof *info);

    CInfoRaceNormalCircuit_Init(info);
    CInfoRaceNormalCircuit_SetupNormalCircuit(info, s);
    return &info->base;
}

/* @from 0x03989c
   A replay begins at once, a race with the course's scenery. */
void CSequenceRaceNormalCircuit_Start(CSequenceRaceNormalCircuit *self, RaceSetup *setup)
{
    CSequenceStandard_StartRace(self, setup, setup->replay ? 2 : 1, MakeInfo);
}

/* @from 0x039c60
   A race given up goes to the idle state, which answers with the result. */
int CSequenceRaceNormalCircuit_Step(CSequenceRaceNormalCircuit *self)
{
    if (CSequenceBase_IsFinished(self))
        self->state = 0;
    return g_circuitStates[self->state].run(self);
}

/* @from 0x039cec */
void CSequenceRaceNormalCircuit_End(CSequenceRaceNormalCircuit *self) { CSequenceStandard_EndRace(self); }
