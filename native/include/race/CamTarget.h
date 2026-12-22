/* CamTarget.h: CCamTarget, what the replay shows. */
#ifndef RACE_CAMTARGET_H
#define RACE_CAMTARGET_H

#include "rr/rr_types.h"

typedef struct CCamTarget {
    int32_t clearedAtStart;
    uint32_t flags;             /* one bit per view that is drawn; all on at start */
    int32_t startView;          /* the camera to begin with */
} CCamTarget;
RR_SIZE32(CCamTarget, 0xc);

extern CCamTarget g_replayDisplay;

void CCamTarget_Init(CCamTarget *self);

#endif
