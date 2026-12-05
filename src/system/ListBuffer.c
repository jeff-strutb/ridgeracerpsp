/* The list buffer object file (retail 0x022bc0 to 0x022c30), plain C: the alignment of list
   chunks, and the switch to the other display list buffer at the start of a frame. */

/* The two display list buffers, the size of each, which one is being filled, the open chunk,
   and the low end of the frame's data taken from the back (owned by the graphics system). */
extern void *g_displayLists[2];
extern unsigned int g_displayListSize;
extern int g_displayListIndex;
extern unsigned int *g_openChunk;
extern char *g_frameDataLow;

/* @implements 0x022bc0 us ChunkLinkAddress
   WHAT IT DOES: returns where a chunk starting at or after the given address puts its link
   word, so that the commands after the link are 64 byte aligned. */
unsigned int *ChunkLinkAddress(void *p)
{
    return (unsigned int *)((((unsigned int)p + 67) >> 6 << 6) - 4);
}

/* @implements 0x022bd4 us SwapDisplayList
   WHAT IT DOES: switches to the other display list buffer: its back end becomes the low end of
   the frame's data, and its first chunk becomes the open chunk. */
void SwapDisplayList(void)
{
    int i = g_displayListIndex ^ 1;
    char *buf = g_displayLists[i];

    g_frameDataLow = buf + g_displayListSize;
    g_displayListIndex = i;
    g_openChunk = ChunkLinkAddress(buf);
}
