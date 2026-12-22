/* Every camera of the replay, built in one record and put in a table by its number. */
#include "race/CamSet.h"

#include "race/CarPhysics.h"

/* @from 0x081dcc 0x08206c */
void ReplayCameraSet_Init(ReplayCameraSet *self)
{
    memset(self, 0, sizeof *self);
    self->eye1.base.vt = &CCamEye1_vtbl;
    self->eye3.base.vt = &CCamEye3_vtbl;
    CarPhysConstruct(&self->eye3.motion);
    self->dammy1184.base.vt = &CCamDammy_vtbl;
    self->dammy1212.base.vt = &CCamDammy_vtbl;
    self->carCheck.base.vt = &CCamCarCheck_vtbl;
    self->carCheck.dist = 5000.0f;
    self->carCheck.yaw = 0.0f;
    self->carCheck.pitch = g_degToRad * 45.0f;
    self->carCheck.lens = g_degToRad * 48.0f;
    self->carCheck.spin = 1;
    self->carCheck.spinRate = 0.005f;
    self->carCheck.setAtStart = 1;
    self->burial.base.vt = &CCamBurial_vtbl;
    self->onBoard.base.vt = &CCamOnBoard_vtbl;
    CCamTV_Init(&self->tv);
    self->scenery.base.vt = &CCamScenery_vtbl;

    self->cam[0] = &self->eye1.base;
    self->cam[1] = &self->eye3.base;
    self->cam[2] = &self->burial.base;
    self->cam[3] = &self->onBoard.base;
    self->cam[4] = &self->tv.base;
    self->cam[5] = &self->scenery.base;
    self->cam[6] = &self->dammy1212.base;
    self->cam[7] = &self->carCheck.base;
    self->cam[8] = &self->dammy1184.base;
}

/* @from 0x08230c
   All its angles at 0. */
void CCamTV_Init(CCamTV *self)
{
    memset(self, 0, sizeof *self);
    self->base.vt = &CCamTV_vtbl;
}

void RaceCameras_InitStatics(void)
{
    CamTable_InitStatics();
    CamBurial_InitStatics();
    CamOnBoard_InitStatics();
    CamTV_InitStatics();
    CCamTarget_Init(&g_replayDisplay);
}
