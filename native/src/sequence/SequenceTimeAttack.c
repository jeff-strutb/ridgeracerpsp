/* A time attack. */
#include "sequence/SequenceTimeAttack.h"

#include <stdlib.h>

#include "sequence/InfoTimeAttack.h"

const CSequenceBaseVtbl g_CSequenceTimeAttackVtbl = {
    .Fini = CSequenceTimeAttack_Fini,
    .Delete = CSequenceTimeAttack_Delete,
    .Start = CSequenceTimeAttack_Start,
    .Step = CSequenceTimeAttack_Step,
    .End = CSequenceTimeAttack_End,
};

/* @from 0x03dd70 0x03dda0 */
void CSequenceTimeAttack_Init(CSequenceTimeAttack *self) { CSequenceStandard_Init(self, &g_CSequenceTimeAttackVtbl); }

/* @from 0x03ddd0 0x03ddf8 */
void CSequenceTimeAttack_Fini(CSequenceTimeAttack *self) { CSequenceStandard_Fini(self); }

/* @from 0x03de20 */
void CSequenceTimeAttack_Delete(CSequenceTimeAttack *self)
{
    CSequenceTimeAttack_Fini(self);
    free(self);
}

static CInfoRace *MakeInfo(InfoSetup *s)
{
    CInfoTimeAttack *info = calloc(1, sizeof *info);

    CInfoTimeAttack_Init(info);
    CInfoTimeAttack_SetupTimeAttack(info, s);
    return &info->base;
}

/* @from 0x03de58
   A replay begins at once, a race with the course's scenery. */
void CSequenceTimeAttack_Start(CSequenceTimeAttack *self, RaceSetup *setup)
{
    CSequenceStandard_StartRace(self, setup, setup->replay ? 2 : 1, MakeInfo);
}

/* @from 0x03e224
   A race given up goes to the idle state, which answers with the result. */
int CSequenceTimeAttack_Step(CSequenceTimeAttack *self)
{
    if (CSequenceBase_IsFinished(self))
        self->state = 0;
    return g_timeAttackSequenceStates[self->state].run(self);
}

/* @from 0x03e2b0 */
void CSequenceTimeAttack_End(CSequenceTimeAttack *self) { CSequenceStandard_EndRace(self); }
