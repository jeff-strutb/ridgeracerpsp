/* CarEventBlock.h: CCarEventList, an object that holds nothing: the first argument of the functions in
 * race/CarEventDispatch.h.
 */
#ifndef RACE_CAREVENTBLOCK_H
#define RACE_CAREVENTBLOCK_H

#include "rr/rr_types.h"

typedef struct CCarEventList {
    uint8_t unk_0[4];           /* never read; its size is not known */
} CCarEventList;

extern CCarEventList g_carEventList;

void CCarEventList_Init(CCarEventList *self);   /* nothing, nor does Fini */
void CCarEventList_Fini(CCarEventList *self);

#endif
