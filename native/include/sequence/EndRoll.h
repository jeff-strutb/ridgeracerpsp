/* EndRoll.h: the staff roll, drawn from the script "EndRoll" over the result menu. Its lines come in at
 * the window's lower edge and leave at the upper one (rr_view()), not at those of 480 by 272; the
 * draw functions leave the list's anchor to the caller. */
#ifndef SEQUENCE_ENDROLL_H
#define SEQUENCE_ENDROLL_H

#include "rr/rr_types.h"

typedef struct CMenuLayer CMenuLayer;   /* sequence/MenuMovie.h */

typedef struct CEndRoll {
    CMenuLayer *menu;           /* whose text the roll draws with */
    uint8_t done;               /* the script has ended */
    const char *script;
    int32_t time;               /* tenths of a game pixel rolled */
    int32_t speed;              /* added to time each tick */
    int32_t pos;                /* how far the roll has come */
    int32_t y;                  /* where the next line goes */
    int32_t count;              /* lines drawn this frame */
} CEndRoll;
RR_SIZE32(CEndRoll, 0x20);

/* Finds the script; returns 1, or 0 without a menu. */
int  CEndRoll_Start(CEndRoll *self, CMenuLayer *menu);
int  CEndRoll_Stop(CEndRoll *self);
int  CEndRoll_StepEndRoll(CEndRoll *self);      /* 1: nothing to do */
void CEndRoll_DrawFrame(CEndRoll *self);
/* Moves the roll on and draws the lines on screen; returns whether the script has ended. */
int  CEndRoll_ScrollAndDraw(CEndRoll *self);
/* A line of its own text, or an entry of the message list, with a dark shadow a pixel down and right.
   The Font ones count the line. */
void CEndRoll_DrawFontLineShadowed(CEndRoll *self, const char *text, int x, int y);
void CEndRoll_DrawTextEntryShadowed(CEndRoll *self, int text, int x, int y, int size);
void CEndRoll_DrawFontLineScaled(CEndRoll *self, const char *text, int x, int y, int size);
void CEndRoll_DrawTextEntryScaled(CEndRoll *self, int text, int x, int y, int size);

#endif
