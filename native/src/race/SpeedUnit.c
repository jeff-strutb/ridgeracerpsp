/* SpeedUnit.c: miles or kilometres for the speeds shown, and the course numbers of the menus. */
#include "race/SpeedUnit.h"

int8_t g_speedUnitMph;

/* @from 0x06b6fc */
void SetSpeedUnitMph(int mph) { g_speedUnitMph = (int8_t)mph; }

/* @from 0x06b708 */
int GetSpeedUnitMph(void) { return g_speedUnitMph; }

/* @from 0x06b714 */
int ConvertSpeed(int kmh)
{
    if (g_speedUnitMph)
        return rr_f2i((float)kmh / 1.609344f);
    return kmh;
}

/* @from 0x06b748
   255 is not a course: the menu has a text of its own for it. A number past the end counts as the first. */
int MenuTrackToCourse(uint32_t i)
{
    static const uint8_t course[9] = { 0, 1, 3, 9, 5, 7, 11, 255, 0 };
    return i < RR_COUNT(course) ? course[i] : 0;
}
