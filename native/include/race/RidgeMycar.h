/* RidgeMycar.h: CRidgeMycar, the car the player drives. A ghost in a time attack is one too: its
 * controls come from a recording.
 */
#ifndef RACE_RIDGEMYCAR_H
#define RACE_RIDGEMYCAR_H

#include "race/RidgeCarBase.h"

/* Its input record is CRidgeCar.inputProxy. */
typedef struct CRidgeMycar {
    CRidgeCar base;
    Vec4 eyeOffset;             /* how far the driver's eye is moved by the car's motion */
} CRidgeMycar;
RR_SIZE32(CRidgeMycar, 0x27a0);
RR_OFF32(CRidgeMycar, eyeOffset, 0x2790);

extern const CRidgeCarVtbl g_CRidgeMycarVtbl;

void CRidgeMycar_Init(CRidgeMycar *self);
void CRidgeMycar_Fini(CRidgeMycar *self);
void CRidgeMycar_Delete(CRidgeMycar *self);
void CRidgeMycar_Start(CRidgeMycar *self);                  /* nothing */
void CRidgeMycar_Step(CRidgeMycar *self);
void CRidgeMycar_Stop(CRidgeMycar *self);                   /* nothing */
int CRidgeMycar_BuildDirections(CRidgeMycar *self);

void CRidgeMycar_BuildDirectionVector(CRidgeMycar *self);
int CRidgeMycar_MapInputTo127(CRidgeMycar *self, int v, int lo, int hi);
void CRidgeMycar_ReadInput(CRidgeMycar *self);              /* from inputProxy to input */
void CRidgeMycar_Nothing(CRidgeMycar *self);
void CRidgeMycar_BoostGaugeStep(CRidgeMycar *self);
void CRidgeMycar_StepBoostAndTimeScale(CRidgeMycar *self);
void CRidgeMycar_UpdateBodyRecord(CRidgeMycar *self);       /* the tyres' force */
void CRidgeMycar_ClearBodyAndStepSubsystems(CRidgeMycar *self);
void CRidgeMycar_PlayerFrameStep(CRidgeMycar *self);
void CRidgeMycar_LoadSpec(CRidgeMycar *self, CarSpec *s);

#endif
