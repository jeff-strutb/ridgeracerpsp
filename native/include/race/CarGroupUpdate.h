/* CarGroupUpdate.h: a race's cars stepped as a group: one slot over all of them, then the next. A computer
 * car away from the player is moved along its line without physics (CCarBufferPSP.hidden is set): that goes
 * by the cars' places, never by what the view shows.
 */
#ifndef RACE_CARGROUPUPDATE_H
#define RACE_CARGROUPUPDATE_H

#include "race/RidgeComcar.h"
#include "race/RidgeMycar.h"
#include "rr/rr_types.h"

extern int32_t g_carMovedFrames[8];             /* ticks left in which the car counts as moving */
extern int32_t g_remoteStatesReceived;

/* c: an array of n computer cars (or of the other cars of a wireless race). */
void StepGroupedCars(int n, CRidgeComcar *c);
void LevelGroupedCars(int n, CRidgeMycar *player, CRidgeComcar *c);     /* sets hidden */
int StepAndLevelCarGroup(int n, CRidgeMycar *player, CRidgeComcar *c);  /* how many have physics */
void StepCarGroupPhysics(int n, CRidgeCar **cars);
void FinishCarGroupStep(int n, CRidgeCar **cars);
/* Lets the cars settle on their wheels before the race: 20 steps. list1: every car. */
void SettleCarGroup(int n1, CRidgeCar **list1, int n2, CRidgeMycar *arr2, int n3, CRidgeComcar *arr3);
/* send 0: takes the newest states received and moves the cars after them; 1: takes the cars' states. */
void SyncRemoteCars(int n, CRidgeComcar *cars, int send);

#endif
