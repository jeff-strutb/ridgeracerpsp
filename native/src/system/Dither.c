/* Dither.c: the choice of the frame's dither pattern, and the debug print, which was compiled out. The
 * original alternates two patterns of the 16-bit screen so that they average out; a picture of 8 bits a
 * channel needs none, so the writers only stand where the game calls them. */
#include "system/Dither.h"

int32_t g_ditherFrame;
int32_t g_ditherSecondPair;
int32_t g_ditherFixed;

/* @from 0x02db68 */
void DebugPrint(void *buf, int size, int x, int y, int color, const char *fmt, ...)
{
    (void)buf;
    (void)size;
    (void)x;
    (void)y;
    (void)color;
    (void)fmt;
}

/* @from 0x02db7c */
void SetDitherSecondPair(int on)
{
    g_ditherSecondPair = on;
}

/* @from 0x02db88 */
void SetDitherFixed(int on)
{
    g_ditherFixed = on;
}

/* @from 0x02db94 */
void CountDitherFrame(void)
{
    g_ditherFrame++;
}

/* @from 0x02dba8 */
void WriteDither(GfxList *l)
{
    (void)l;
}

/* @from 0x02dcc8 */
void WriteDither2(GfxList *l)
{
    (void)l;
}

/* @from 0x02dde8 */
void WriteDitherCourse(GfxList *l)
{
    (void)l;
}

/* @from 0x02df08 */
void WriteDitherAlternating(GfxList *l)
{
    (void)l;
}
