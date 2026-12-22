/* Copies of a whole car. */
#include "race/CarCopy.h"

/* @from 0x03d528 */
void CCarBufferPSP_InitCopy(CCarBufferPSP *self, const CCarBufferPSP *src)
{
    *self = *src;
    self->vt = &g_CCarBufferPSPVtbl;
}

/* @from 0x03cf94 */
void CRidgeCar_InitCopy(CRidgeCar *self, const CRidgeCar *src)
{
    *self = *src;
    self->base.vt = &g_CRidgeCarVtbl.base;
}
