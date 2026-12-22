/* CarDriveStep.h: what the driver's controls do to a car: gas, brakes, steering, and the slide. */
#ifndef RACE_CARDRIVESTEP_H
#define RACE_CARDRIVESTEP_H

#include "race/RidgeCarBase.h"

void CarDriveStep(CRidgeCar *car);              /* all of a tick's steps */
void CarGasStep(CRidgeCar *car, const DriveBits *bits);
void CarBrakeStep(CRidgeCar *car, const DriveBits *bits);
void CarSteerStep(CRidgeCar *car, const DriveBits *bits);
void CarGripDriveStep(CRidgeCar *car);
void CarSlideDriveStep(CRidgeCar *car, const DriveBits *bits);
void CarSetTurnCorrection(CRidgeCar *car);
void CarCalcSideShare(CRidgeCar *car);
void CarWheelSpinStep(CRidgeCar *car);          /* the wheel spin at the start */
/* The angle from the car's way to the road k points ahead. */
float CarAngleToRoadAhead(CRidgeCar *car, int k);

#endif
