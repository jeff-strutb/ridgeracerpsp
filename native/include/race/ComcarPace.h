/* ComcarPace.h: how a computer's car builds up its nitro, and the first two words of a driven car's own
 * part (CRidgeCar.unread1e00), which were an object of their own.
 */
#ifndef RACE_COMCARPACE_H
#define RACE_COMCARPACE_H

#include "race/RidgeComcar.h"
#include "rr/rr_types.h"

void StepComcarPace(CRidgeComcar *car);         /* a slot of the car's vtable */

void CarDriveBlockConstructBase(void);          /* these four do nothing */
void CarDriveBlockConstruct(void);
void CarDriveBlockDestructBase(void);
void CarDriveBlockDestruct(void);
void CarDriveBlockSetWords(int32_t rec[2], int a, int b);

#endif
