/* CarCopy.h: copies of a whole car. A wireless race steps a copy of the player's car ahead to see where it
 * will be when the state it sends arrives.
 */
#ifndef RACE_CARCOPY_H
#define RACE_CARCOPY_H

#include "race/RidgeCarBase.h"

/* Make self a copy of src, with the vtable of its own class. */
void CCarBufferPSP_InitCopy(CCarBufferPSP *self, const CCarBufferPSP *src);     /* 0x03d528 */
void CRidgeCar_InitCopy(CRidgeCar *self, const CRidgeCar *src);                 /* 0x03cf94 */

#endif
