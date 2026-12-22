/* The speed unit setting (retail 0x06b6fc to 0x06b7b4): a flag choosing miles per hour over
   kilometres per hour, the conversion of a speed into the chosen unit, and a small table
   lookup kept beside them. */

/* Nonzero when speeds are shown in miles per hour. */
extern signed char g_speedUnitMph;

/* @implements 0x06b6fc us SetSpeedUnitMph
   WHAT IT DOES: Sets the speed unit flag (nonzero for miles per hour). */
void SetSpeedUnitMph(int mph)
{
    g_speedUnitMph = mph;
}

/* @implements 0x06b708 us GetSpeedUnitMph
   WHAT IT DOES: Returns the speed unit flag. */
int GetSpeedUnitMph(void)
{
    return g_speedUnitMph;
}

/* @implements 0x06b714 us ConvertSpeed
   WHAT IT DOES: Converts a speed in kilometres per hour into the chosen unit: divided by
   1.609344 (and truncated) when miles per hour are selected, unchanged otherwise. */
int ConvertSpeed(int kmh)
{
    if (g_speedUnitMph)
        return (int)((float)kmh / 1.609344f);
    return kmh;
}

/* @implements 0x06b748 us MenuTrackToCourse
   WHAT IT DOES: Maps an index 0 to 8 to a fixed code (0, 1, 3, 9, 5, 7, 11, 255, 0); any other
   index gives 0. */
int MenuTrackToCourse(unsigned int i)
{
    switch (i) {
    case 1:
        return 1;
    default:
    case 0:
        return 0;
    case 2:
        return 3;
    case 3:
        return 9;
    case 4:
        return 5;
    case 5:
        return 7;
    case 6:
        return 11;
    case 7:
        return 255;
    case 8:
        return 0;
    }
}
