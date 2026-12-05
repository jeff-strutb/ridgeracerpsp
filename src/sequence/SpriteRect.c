/* The 2D sprite rectangle emitter and the sprite counter (retail 0x0e7bc8 to 0x0e7c4c). A
   rectangle is two display list words, appended through the list cursor g_spriteListCursor: the
   corner at (x + 96, y + 10) and the opposite corner at (x + w + 96, y + h + 10), each packed
   as 10-bit fields above the position with a command tag. The counter g_spriteCounter cycles
   through 0 to 31; the test reports whether it has reached 16. */

extern unsigned int *g_spriteListCursor;  /* the display list cursor */
extern int g_spriteCounter;            /* the sprite counter */

/* @implements 0x0e7bc8 us AppendRect
   WHAT IT DOES: Appends the two display list words of a rectangle at (x, y) of size w by h:
   the first corner at (x + 96, y + 10), then the opposite corner, each with its command tag
   (0xd4000000 and 0xd5000000). The cursor advances by two words. */
void AppendRect(int x, int y, int w, int h)
{
    unsigned int *q = g_spriteListCursor;

    q[0] = ((x + 96) | ((y + 10) << 10)) | 0xd4000000;
    q++;
    g_spriteListCursor = q + 1;
    *q = ((x + w + 96) | ((y + h + 10) << 10)) | 0xd5000000;
}

/* @implements 0x0e7c20 us StepSpriteCounter
   WHAT IT DOES: Steps the sprite counter on one (modulo 32) and returns the new value. */
int StepSpriteCounter(void)
{
    g_spriteCounter = (g_spriteCounter + 1) & 0x1f;
    return g_spriteCounter;
}

/* @implements 0x0e7c38 us SpriteCounterHigh
   WHAT IT DOES: Returns 1 when the sprite counter is 16 or more, 0 when it is below 16. */
int SpriteCounterHigh(void)
{
    return !(g_spriteCounter < 16);
}
