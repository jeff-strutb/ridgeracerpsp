/* What the replay shows. */
#include "race/CamTarget.h"

CCamTarget g_replayDisplay;

/* @from 0x0828e4 0x0828f8 0x08290c 0x082950
   Every view on, and no camera chosen to begin with. */
void CCamTarget_Init(CCamTarget *self)
{
    self->flags = 0xffffffffu;
    self->clearedAtStart = 0;
    self->startView = 0;
}
