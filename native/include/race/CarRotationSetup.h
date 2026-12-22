/* CarRotationSetup.h: a car's three rotation angles (radians) and the directions they stand for. */
#ifndef RACE_CARROTATIONSETUP_H
#define RACE_CARROTATIONSETUP_H

#include "rr/rr_math.h"

void CarRotationToAxes(Vec4 *forward, Vec4 *up, Vec4 rot);
void CarRotationFromAxes(Vec4 forward, Vec4 up, Vec4 *rot);
void CarRotationTurn(Vec4 rot, Vec4 *out, Vec4 turn);   /* turn: about the car's own axes */

#endif
