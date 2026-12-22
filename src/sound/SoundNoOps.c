/* Five tiny functions of the sound layer (retail 0x10bd14 to 0x10bd3c): four empty
   stubs that return at once and one that returns -1. They sit between the radio script
   tables and the NU Sound C API and are hooks with no work to do: the no-op slots that
   a table of callbacks points at when a feature is not present. */

/* @implements 0x10bd14 us SoundEmptyHook
   WHAT IT DOES: Empty stub; returns at once. */
void SoundEmptyHook(void)
{
}

/* @implements 0x10bd1c us RadioCondInit
   WHAT IT DOES: Empty stub; returns at once. */
void RadioCondInit(void)
{
}

/* @implements 0x10bd24 us SoundEmptyHook2
   WHAT IT DOES: Empty stub; returns at once. */
void SoundEmptyHook2(void)
{
}

/* @implements 0x10bd2c us RadioCondTerm
   WHAT IT DOES: Empty stub; returns at once. */
void RadioCondTerm(void)
{
}

/* @implements 0x10bd34 us RadioCondRemapFileNumber
   WHAT IT DOES: Returns -1 (no value). */
int RadioCondRemapFileNumber(void)
{
    return -1;
}
