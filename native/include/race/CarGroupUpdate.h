/* CarGroupUpdate.h: a race's cars stepped as a group: one slot over all of them, then the next. A computer
 * car away from the player is moved along its line without physics (CCarBufferPSP.hidden is set): that goes
 * by the cars' places, never by what the view shows.
 */
#ifndef RACE_CARGROUPUPDATE_H
#define RACE_CARGROUPUPDATE_H

#include "race/RidgeComcar.h"
#include "race/RidgeMycar.h"
#include "rr/rr_types.h"

/* c: an array of n computer cars. */
void StepGroupedCars(int n, CRidgeComcar *c);
void LevelGroupedCars(int n, CRidgeMycar *player, CRidgeComcar *c);     /* sets hidden */
int StepAndLevelCarGroup(int n, CRidgeMycar *player, CRidgeComcar *c);  /* how many have physics */
void StepCarGroupPhysics(int n, CRidgeCar **cars);
void FinishCarGroupStep(int n, CRidgeCar **cars);
/* Lets the cars settle on their wheels before the race: 20 steps. list1: every car. */
void SettleCarGroup(int n1, CRidgeCar **list1, int n2, CRidgeMycar *arr2, int n3, CRidgeComcar *arr3);

#endif
