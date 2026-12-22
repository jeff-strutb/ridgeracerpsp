/* The staff roll: lines of a script that come in at the window's lower edge and leave at the upper one. */
#include "swg/SwgPlayer.h"
#include "sequence/EndRoll.h"

#include <math.h>
#include <string.h>

#include "rr/rr_view.h"
#include "sequence/MenuBase.h"
#include "sequence/SequenceManager.h"
#include "system/Graphics.h"

enum {
    SCREEN_BOTTOM = 273,                /* where a line is due to come in on the original's screen, */
    LINE_HEIGHT = 19,                   /* and how far above the edge it has left */
    OWN_TEXT = 3001008,                 /* the message id of the text that SetText gave */
    LINE_WIDTH = 480
};

/* @from 0x088b58 */
int CEndRoll_Start(CEndRoll *self, CMenuLayer *menu)
{
    *self = (CEndRoll){ .menu = menu };
    if (!menu)
        return 0;
    self->script = CSequence_FindNamedData(&g_sequence, "EndRoll");
    return 1;
}

/* @from 0x088bc8 */
int CEndRoll_Stop(CEndRoll *self)
{
    self->script = NULL;
    return 1;
}

/* @from 0x088bd4 */
int CEndRoll_StepEndRoll(CEndRoll *self) { return 1; }

/* @from 0x088bdc */
void CEndRoll_DrawFrame(CEndRoll *self)
{
    BeginCallList();
    if (CEndRoll_ScrollAndDraw(self))
        self->done = 1;
    EndCallList();
}

/* ---- a line ---- */

static void DrawShadowed(CEndRoll *self, int text, int x, int y)
{
    int width = self->count + LINE_WIDTH;

    CMenuLayer_DrawText(self->menu, x + 1, y + 1, text, width, 0.1f, 0.1f, 0.1f, 1.0f);
    CMenuLayer_DrawText(self->menu, x, y, text, width, 1.0f, 1.0f, 1.0f, 1.0f);
}

static void DrawScaled(CEndRoll *self, int text, int x, int y, int size)
{
    int width = self->count + LINE_WIDTH;
    float s = (float)size * 0.014f;

    CMenuLayer_DrawTextScaled(self->menu, x + 1, y + 1, text, width, s, s, 0.1f, 0.1f, 0.1f, 1.0f);
    CMenuLayer_DrawTextScaled(self->menu, x, y, text, width, s, s, 1.0f, 1.0f, 1.0f, 1.0f);
}

/* @from 0x088c1c */
void CEndRoll_DrawFontLineShadowed(CEndRoll *self, const char *text, int x, int y)
{
    CMenuLayer_SetText(self->menu, 0, text, 0);
    DrawShadowed(self, OWN_TEXT, x, y);
    self->count++;
}

/* @from 0x088cf4 */
void CEndRoll_DrawTextEntryShadowed(CEndRoll *self, int text, int x, int y, int size)
{
    DrawShadowed(self, text, x, y);
}

/* @from 0x088db0 */
void CEndRoll_DrawFontLineScaled(CEndRoll *self, const char *text, int x, int y, int size)
{
    CMenuLayer_SetText(self->menu, 0, text, 0);
    DrawScaled(self, OWN_TEXT, x, y, size);
    self->count++;
}

/* @from 0x088eb4 */
void CEndRoll_DrawTextEntryScaled(CEndRoll *self, int text, int x, int y, int size)
{
    DrawScaled(self, text, x, y, size);
}

/* ---- the script ---- */

/* The next word, up to the character that ends it, which is skipped; word may be NULL. */
static const char *ReadWord(const char *p, char end, char *word, int size)
{
    int n = 0;

    for (; *p && *p != end; p++)
        if (word && n < size - 1)
            word[n++] = *p;
    if (word)
        word[n] = 0;
    return *p ? p + 1 : p;
}

static const char *ReadNumber(const char *p, char end, int *out)
{
    int v = 0;

    for (; *p && *p != end; p++)
        v = v * 10 + *p - '0';
    *out = v;
    return *p ? p + 1 : p;
}

/* @from 0x088f9c
   A line of the script is a command: "SPEED n" sets the roll's speed; "STR x dy size text" and
   "STRC x dy size text", dy under the line before, are a text of the message list, STRC from the middle
   of the screen; "TEX" only moves on; "END" ends the roll, as anything unknown does. Lines that have
   left at the top are not read again.

   A tall window shows lines before the original's screen would. They are only drawn sooner: the speed
   and the end still come when they are due there, so the roll takes as long in every window. */
int CEndRoll_ScrollAndDraw(CEndRoll *self)
{
    const RrView *view = rr_view();
    int bottom = (int)ceilf(view->y1) + 1;
    int top = (int)floorf(view->y0) - LINE_HEIGHT;
    int y = self->y;

    self->time += self->speed;
    int rolled = self->time / 10;
    if (!self->script)
        return 1;
    for (const char *p = self->script + self->pos; *p;) {
        char word[80];

        p = ReadWord(p, ' ', word, sizeof word);
        bool due = y - rolled < SCREEN_BOTTOM;
        if (!due && y - rolled >= bottom)
            return 0;
        if (strcmp(word, "SPEED") == 0) {
            int speed;

            p = ReadNumber(p, '\n', &speed);
            if (due)
                self->speed = speed;
        } else if (strcmp(word, "STR") == 0 || strcmp(word, "STRC") == 0) {
            bool centred = word[3] == 'C';
            int x, dy, size, text;

            p = ReadNumber(p, ' ', &x);
            p = ReadNumber(p, ' ', &dy);
            y += dy;
            if (y - rolled < top) {
                p = ReadWord(p, '\n', NULL, 0);
                self->y = y;
                self->pos = (int32_t)(p - self->script);
                continue;
            }
            p = ReadNumber(p, ' ', &size);
            p = ReadNumber(p, '\n', &text);
            /* The line's place in the script names it, and the tenths of a pixel count: it moves at every tick. */
            SwgNameDrawingAt(self, (int)(p - self->script), 0.0f, (float)(self->time % 10) * -0.1f);
            if (text && centred)
                CEndRoll_DrawTextEntryScaled(self, text, (x + 2400) / 10, y - rolled, size);
            else if (text)
                CEndRoll_DrawTextEntryShadowed(self, text, x / 10, y - rolled, size);
            SwgNameDrawing(NULL, 0);
        } else if (strcmp(word, "TEX") == 0) {
            int dy;

            p = ReadWord(p, ' ', NULL, 0);
            p = ReadNumber(p, ' ', &dy);
            y += dy;
            p = ReadWord(p, '\n', NULL, 0);
        } else {
            return due;
        }
    }
    return 0;
}
