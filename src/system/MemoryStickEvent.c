/* The memory stick insertion flag (retail 0x00600c to 0x006040): the callback the memory stick
   driver calls on insert or eject, and the two accessors the save code uses to see whether a
   card was inserted since it last looked. */

extern unsigned char g_stickInserted;

/* @implements 0x00600c us ClearStickInserted
   WHAT IT DOES: Forgets that a memory stick was inserted. */
void ClearStickInserted(void)
{
    g_stickInserted = 0;
}

/* @implements 0x006018 us WasStickInserted
   WHAT IT DOES: Returns whether a memory stick has been inserted since the flag was last
   cleared. */
unsigned char WasStickInserted(void)
{
    return g_stickInserted;
}

/* @implements 0x006024 us MemoryStickCallback
   WHAT IT DOES: The memory stick driver's callback: on an insertion event (1) it records that
   a card was inserted. It always reports success. */
int MemoryStickCallback(int count, int event, void *common)
{
    if (event == 1)
        g_stickInserted = event;
    return 0;
}
