/* A sound index check (retail 0x10bd3c to 0x10bd70): the index is the second argument, a
   signed 16 bit value. Below 84 it is returned as it is; from 84 up both arguments are passed
   on to the fallback that returns -1 (SoundUnavailable in the NU Sound C API). */

int SoundUnavailable(int a, int idx);

/* @implements 0x10bd3c us RadioConditionNumber
   WHAT IT DOES: Returns the 16 bit index in the second argument when it is below 84; otherwise
   passes the first argument and the index on to the fallback SoundUnavailable and returns its result. */
int RadioConditionNumber(int a, short idx)
{
    if (idx < 84)
        return idx;
    return SoundUnavailable(a, idx);
}
