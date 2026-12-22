/* Which Motion file of a course is being set up. */
#include "race/MotionCurrent.h"

int32_t g_currentMotionId;

/* @from 0x0cb688 */
void SetCurrentMotionId(int id)
{
    g_currentMotionId = id;
}
