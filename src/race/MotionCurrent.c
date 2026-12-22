/* The current motion record's id (retail 0x0cb688 to 0x0cb694): one word in .bss at 0x251dbc
   that the map manager sets before it loads each motion pack of a course. */

extern int g_currentMotionId;

/* @implements 0x0cb688 us SetCurrentMotionId
   WHAT IT DOES: Stores the motion record id in the current motion word at 0x251dbc. */
void SetCurrentMotionId(int id)
{
    g_currentMotionId = id;
}
