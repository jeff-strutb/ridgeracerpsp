/* SpeedUnit.h: whether speeds are shown in miles, and the course numbers of the menus. */
#ifndef RACE_SPEEDUNIT_H
#define RACE_SPEEDUNIT_H

#include "rr/rr_types.h"

extern int8_t g_speedUnitMph;

void SetSpeedUnitMph(int mph);
int GetSpeedUnitMph(void);
int ConvertSpeed(int kmh);              /* to the unit chosen */
int MenuTrackToCourse(uint32_t i);

#endif
