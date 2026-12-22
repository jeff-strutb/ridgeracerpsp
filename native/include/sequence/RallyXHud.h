/* RallyXHud.h: the letters, numbers and icons of the Rally-X game. */
#ifndef SEQUENCE_RALLYXHUD_H
#define SEQUENCE_RALLYXHUD_H

#include "rr/rr_types.h"

/* Where the seven icons of the messages (codes 64 to 70) lie in the texture. */
extern const int16_t g_rallyXIconU[7] RR_DATA(0x1d5564);
extern const int16_t g_rallyXIconV[7] RR_DATA(0x1d5574);

/* text holds the numbers of glyphs, not ASCII; colours are 0xAABBGGRR. */
void DrawGlyphText(int x, int y, const char *text, int n, uint32_t colour);
/* Right to left from x. */
void DrawGlyphNumber(int x, int y, int value, uint32_t colour);
/* The first len glyphs of a message: '<' and three bytes set the colour, '=' and two the place, '?'
   and one wait, '>' ends it. devil: the first icon is the devil's car. Returns 1 when the message is
   longer than len. */
int  DrawGlyphMessage(const uint8_t *text, int len, int devil);
/* What the n-th flag gave, 100 to 1000; twice: with the mark that doubles it. */
void DrawFlagPoints(int x, int y, int n, int twice);
/* What shows in place of a flag taken: an icon for 1 to 3, above that DrawFlagPoints of n - 3. */
void DrawFlagIcon(int x, int y, int n, int twice);

#endif
