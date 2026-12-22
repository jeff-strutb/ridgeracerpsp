/* CarJobCtrl.h: CCarJobCtrlPSP, the cars of a race: it makes them, steps them each tick, and keeps their
 * order.
 */
#ifndef RACE_CARJOBCTRL_H
#define RACE_CARJOBCTRL_H

#include "race/RidgeComcar.h"
#include "race/RidgeMycar.h"
#include "rr/rr_types.h"
#include "sequence/RaceSetup.h"         /* CarList */

/* The rows of the race's tables. */
typedef struct CarSetup {
    const char *mode;           /* in the race table */
    const char *course;         /* in the course table */
} CarSetup;
RR_SIZE32(CarSetup, 0x8);

typedef struct CCarJobCtrlPSP {
    const char *raceMode;
    const char *raceCourse;
    int32_t stepFlags;          /* 0: not set up; 2: the cars hit each other and are ranked */
    int32_t myCarCount;         /* 2 with a ghost */
    int32_t otherCarCount;
    CRidgeMycar *myCars;
    CRidgeComcar *otherCars;    /* in a wireless race CRidgeNetcar, the same record */
    CRidgeCar **allCars;        /* the player's first */
    CRidgeCar **sortedCars;     /* in the order of the race */
    int32_t startSeed;
    int32_t raceSeed;
    int32_t stepTime;           /* how long a step took */
    int32_t carEach;            /* CCar_Each of the race table */
} CCarJobCtrlPSP;
RR_SIZE32(CCarJobCtrlPSP, 0x34);

extern int32_t g_stateSendTick;         /* the player's state is sent every third tick */

/* The constructor (0x03a2fc, 0x03a31c); the class's own Init (0x03a51c) is Setup. */
void CCarJobCtrlPSP_Init(CCarJobCtrlPSP *self);
void CCarJobCtrlPSP_Fini(CCarJobCtrlPSP *self);
void CCarJobCtrlPSP_Setup(CCarJobCtrlPSP *self, const CarSetup *s, int seed, const CarList *l);
void CCarJobCtrlPSP_Step(CCarJobCtrlPSP *self);
void CCarJobCtrlPSP_Shutdown(CCarJobCtrlPSP *self);
CRidgeMycar *CCarJobCtrlPSP_GetMyCar(CCarJobCtrlPSP *self, int i);
CRidgeComcar *CCarJobCtrlPSP_GetOtherCar(CCarJobCtrlPSP *self, int i);
CRidgeCar *CCarJobCtrlPSP_GetCarBySlot(CCarJobCtrlPSP *self, int i);
int CCarJobCtrlPSP_GetSlotOfMyCar(CCarJobCtrlPSP *self, int n);
void CCarJobCtrlPSP_Clear(CCarJobCtrlPSP *self);
void CCarJobCtrlPSP_BuildCars(CCarJobCtrlPSP *self, const CarList *l, int rival);
void CCarJobCtrlPSP_FreeCars(CCarJobCtrlPSP *self);
void CCarJobCtrlPSP_SortCars(CCarJobCtrlPSP *self);
void CCarJobCtrlPSP_BuildCarModels(CCarJobCtrlPSP *self);
void CCarJobCtrlPSP_BuildCircuitCars(CCarJobCtrlPSP *self, const CarList *l);
void CCarJobCtrlPSP_BuildTimeAttackCars(CCarJobCtrlPSP *self, const CarList *l);
void CCarJobCtrlPSP_BuildNetRaceCars(CCarJobCtrlPSP *self, const CarList *l);

#endif
