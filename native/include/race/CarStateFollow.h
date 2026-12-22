/* CarStateFollow.h: the shown state of another console's car following the state received. */
#ifndef RACE_CARSTATEFOLLOW_H
#define RACE_CARSTATEFOLLOW_H

#include "race/NetRacePacket.h"

void CarState_StepTowardsState(CarState *self, const CarState *received);
void CarState_UpdateFollowRate(CarState *self, const CarState *received);

#endif
