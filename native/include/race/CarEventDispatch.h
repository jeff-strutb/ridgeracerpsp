/* CarEventDispatch.h: a car's movement of the tick against the walls around it. */
#ifndef RACE_CAREVENTDISPATCH_H
#define RACE_CAREVENTDISPATCH_H

#include "race/CarEventBlock.h"
#include "race/RidgeCarBase.h"
#include "race/SlotResetChain.h"
#include "rr/rr_math.h"

/* Fills the car's wall hit (wallPush to wallDirection), and g_bodyRecord with the wall's edges and normal. */
void CarBuildFrameBlock(CCarEventList *list, CRidgeCar *car);
/* Left over: its arguments are copies, so its result reaches nobody. */
void PlaceMatrixAlongDirection(CCarEventList *list, Vec4 dir, Vec4 pos, Placement place);

#endif
