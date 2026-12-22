/* The empty hooks of the library: what the console version leaves out of the radio's code. */
#include "sound/RadioData.h"
#include "sound/SoundMath.h"

/* @from 0x10bd14 */
void SoundEmptyHook(void)
{
}

/* @from 0x10bd1c */
void RadioCondInit(void)
{
}

/* @from 0x10bd24 */
void SoundEmptyHook2(void)
{
}

/* @from 0x10bd2c */
void RadioCondTerm(void)
{
}

/* @from 0x10bd34
   Returns -1: no other number. */
int RadioCondRemapFileNumber(void)
{
    return -1;
}
