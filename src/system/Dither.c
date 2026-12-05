/* The debug print and dither object file (retail 0x02db68 to 0x02dfb4). The debug text print
   is compiled out in retail (an empty function). A frame counter and two flags choose the
   GE dither matrix written into display lists: a fixed matrix, or one of two matrices
   alternating every frame so the dither pattern averages out over time. */

extern int g_ditherFrame;
extern int g_ditherSecondPair;
extern int g_ditherFixed;

/* @implements 0x02db68 us DebugPrint
   WHAT IT DOES: Prints formatted debug text at a screen position in a colour. Compiled out in
   retail: it does nothing.
   HOW: flag and frame counter globals select which dither matrix words are written to the display list
   WAITS: no
   entry: void *buf, int size, int x, int y, int color, const char *fmt, ...; exit: none */
void DebugPrint(void *buf, int size, int x, int y, int color, const char *fmt, ...)
{
}

/* @implements 0x02db7c us SetDitherSecondPair
   WHAT IT DOES: Sets the flag that selects the second pair of frame alternating dither matrices.
   HOW: flag and frame counter globals select which dither matrix words are written to the display list
   WAITS: no
   entry: int on; exit: none */
void SetDitherSecondPair(int on)
{
    g_ditherSecondPair = on;
}

/* @implements 0x02db88 us SetDitherFixed
   WHAT IT DOES: Sets the flag that forces the fixed dither matrix.
   HOW: flag and frame counter globals select which dither matrix words are written to the display list
   WAITS: no
   entry: int on; exit: none */
void SetDitherFixed(int on)
{
    g_ditherFixed = on;
}

/* @implements 0x02db94 us CountDitherFrame
   WHAT IT DOES: Counts one frame (the counter's low bit picks the dither matrix).
   HOW: flag and frame counter globals select which dither matrix words are written to the display list
   WAITS: no
   entry: void; exit: none */
void CountDitherFrame(void)
{
    g_ditherFrame++;
}

/* Writes the four GE dither matrix commands (DTH0 to DTH3), one row each, and returns the new
   end of the list. */
static __inline__ unsigned int *Dither(unsigned int *p, int r0, int r1, int r2, int r3)
{
    p[0] = 0xe2000000 | r0;
    p[1] = 0xe3000000 | r1;
    p[2] = 0xe4000000 | r2;
    p[3] = 0xe5000000 | r3;
    return p + 4;
}

/* @implements 0x02dba8 us WriteDither
   WHAT IT DOES: Writes the dither matrix for this frame into the display list and returns the
   new end of the list: the fixed matrix when forced, otherwise one of two pairs of matrices,
   alternating with the frame counter.
   HOW: flag and frame counter globals select which dither matrix words are written to the display list
   WAITS: no
   entry: unsigned int *p; exit: returns unsigned int */
unsigned int *WriteDither(unsigned int *p)
{
    if (g_ditherFixed)
        return Dither(p, 0x5140, 0x3726, 0x4051, 0x2637);
    if (!g_ditherSecondPair) {
        if (g_ditherFrame & 1)
            return Dither(p, 0x0e0e, 0xe0e0, 0x0e0e, 0xe0e0);
        return Dither(p, 0xc1c1, 0x1c1c, 0xc1c1, 0x1c1c);
    }
    if (g_ditherFrame & 1)
        return Dither(p, 0x4242, 0x2424, 0x4242, 0x2424);
    return Dither(p, 0x0505, 0x5050, 0x0505, 0x5050);
}

/* @implements 0x02dcc8 us WriteDither2
   WHAT IT DOES: Like WriteDither, with a second set of dither matrices.
   HOW: flag and frame counter globals select which dither matrix words are written to the display list
   WAITS: no
   entry: unsigned int *p; exit: returns unsigned int */
unsigned int *WriteDither2(unsigned int *p)
{
    if (g_ditherFixed)
        return Dither(p, 0xbfc0, 0xd9ea, 0xc0bf, 0xead9);
    if (!g_ditherSecondPair) {
        if (g_ditherFrame & 1)
            return Dither(p, 0x0202, 0x2020, 0x0202, 0x2020);
        return Dither(p, 0x4f4f, 0xf4f4, 0x4f4f, 0xf4f4);
    }
    if (g_ditherFrame & 1)
        return Dither(p, 0xcece, 0xecec, 0xcece, 0xecec);
    return Dither(p, 0x0b0b, 0xb0b0, 0x0b0b, 0xb0b0);
}

/* @implements 0x02dde8 us WriteDitherCourse
   WHAT IT DOES: The same as WriteDither (a separate copy used by the course drawing).
   HOW: flag and frame counter globals select which dither matrix words are written to the display list
   WAITS: no
   entry: unsigned int *p; exit: returns unsigned int */
unsigned int *WriteDitherCourse(unsigned int *p)
{
    if (g_ditherFixed)
        return Dither(p, 0x5140, 0x3726, 0x4051, 0x2637);
    if (!g_ditherSecondPair) {
        if (g_ditherFrame & 1)
            return Dither(p, 0x0e0e, 0xe0e0, 0x0e0e, 0xe0e0);
        return Dither(p, 0xc1c1, 0x1c1c, 0xc1c1, 0x1c1c);
    }
    if (g_ditherFrame & 1)
        return Dither(p, 0x4242, 0x2424, 0x4242, 0x2424);
    return Dither(p, 0x0505, 0x5050, 0x0505, 0x5050);
}

/* @implements 0x02df08 us WriteDitherAlternating
   WHAT IT DOES: Writes the fixed dither matrix when forced, otherwise one of the two matrices
   alternating with the frame counter (the pair WriteDither uses when its first flag is set).
   Returns the new end of the list.
   HOW: flag and frame counter globals select which dither matrix words are written to the display list
   WAITS: no
   entry: unsigned int *p; exit: returns unsigned int */
unsigned int *WriteDitherAlternating(unsigned int *p)
{
    if (g_ditherFixed)
        return Dither(p, 0x5140, 0x3726, 0x4051, 0x2637);
    if (g_ditherFrame & 1)
        return Dither(p, 0x4242, 0x2424, 0x4242, 0x2424);
    return Dither(p, 0x0505, 0x5050, 0x0505, 0x5050);
}
