/* Dither.h: the choice of the frame's dither pattern, and the debug print. */
#ifndef SYSTEM_DITHER_H
#define SYSTEM_DITHER_H

#include "rr/rr_gfx.h"

extern int32_t g_ditherFrame;           /* its low bit picks the pattern */
extern int32_t g_ditherSecondPair;
extern int32_t g_ditherFixed;

/* Prints nothing. */
void DebugPrint(void *buf, int size, int x, int y, int color, const char *fmt, ...)
    __attribute__((format(printf, 6, 7)));
void SetDitherSecondPair(int on);
void SetDitherFixed(int on);
void CountDitherFrame(void);
/* The renderer draws in 8 bits a channel, where the patterns make no difference: these only keep
   the game's calls in place. */
void WriteDither(GfxList *l);
void WriteDither2(GfxList *l);
void WriteDitherCourse(GfxList *l);
void WriteDitherAlternating(GfxList *l);

#endif
