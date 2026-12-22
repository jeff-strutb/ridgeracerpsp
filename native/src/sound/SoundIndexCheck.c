/* The check of a condition's number. */
#include "sound/RadioData.h"

/* @from 0x10bd3c
   Returns the number when it is below 84, else -1. */
int RadioConditionNumber(int unused, int16_t idx)
{
    if (idx < 84)
        return idx;
    return SoundUnavailable();
}
