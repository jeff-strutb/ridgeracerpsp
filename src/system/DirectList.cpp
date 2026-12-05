/* A small object file (retail 0x022b78 to 0x022bc0): opening and finishing a direct display
   list outside the frame's own list buffers. */

extern "C" {
void GuStart(int cid, void *list, int size);
void GuFinish(void);
}

/* The two display list buffers and the size of each (owned by the graphics system). */
extern void *g_displayLists[2];
extern unsigned int g_displayListSize;

/* @implements 0x022b78 us _Z15BeginDirectListv
   WHAT IT DOES: opens a direct display list. It passes the address of the table of the two
   list buffers, not a buffer itself, as the list memory. */
void BeginDirectList(void)
{
    GuStart(0, g_displayLists, g_displayListSize);
}

/* @implements 0x022ba4 us _Z13EndDirectListv
   WHAT IT DOES: finishes the display list being built. */
void EndDirectList(void)
{
    GuFinish();
}
