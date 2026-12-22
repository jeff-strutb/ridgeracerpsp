/* CamSet.h: ReplayCameraSet, every camera of the replay in one record: the start of the camera
 * controller of race/ReplayControl.h. */
#ifndef RACE_CAMSET_H
#define RACE_CAMSET_H

#include "race/CamBurial.h"
#include "race/CamCarCheck.h"
#include "race/CamDammy.h"
#include "race/CamEye1.h"
#include "race/CamEye3.h"
#include "race/CamOnBoard.h"
#include "race/CamScenery.h"
#include "race/CamTV.h"
#include "race/CamTable.h"
#include "race/CamTarget.h"

typedef struct ReplayCameraSet {
    CCamEye1 eye1;
    CCamEye3 eye3;
    CCamDammy dammy1184;
    CCamDammy dammy1212;
    CCamCarCheck carCheck;
    CCamBurial burial;
    CCamOnBoard onBoard;
    CCamTV tv;
    CCamScenery scenery;
    CCamProto *cam[11];         /* the cameras by number (ReplayEvent.mode) */
} ReplayCameraSet;
RR_SIZE32(ReplayCameraSet, 0xc20);
RR_OFF32(ReplayCameraSet, eye3, 0x40);
RR_OFF32(ReplayCameraSet, burial, 0x510);
RR_OFF32(ReplayCameraSet, tv, 0x720);
RR_OFF32(ReplayCameraSet, cam, 0xbf4);

void ReplayCameraSet_Init(ReplayCameraSet *self);

/* Fills the cameras' tables of lenses, mounts, speeds and ramps, and the replay's display choice (the
   original's static constructors of the Cam*.cpp files); call it once before the main loop starts. */
void RaceCameras_InitStatics(void);

#endif
