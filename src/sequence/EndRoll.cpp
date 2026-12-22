/* The staff roll object file (retail 0x088b58 to 0x089438). The wireless result screen creates
   it: it reads the "EndRoll" script from the sequence package and scrolls its lines up the
   menu layer, one text line ("STR" or the centred "STRC") per script line, until the script's
   "END". */

#include <string.h>

void BeginCallList();
void EndCallList();

extern "C" {
void Printf(char *buf, int size, const char *fmt, ...);
}
extern char g_logBuffer[];

/* The sequence manager (its own object file). */
struct CSequence {
    char *FindNamedData(const char *name) __asm__("FindNamedData");
};
extern CSequence g_sequence;

/* The menu layer the roll draws into (its own object file). */
struct CMenuLayer {
    void SetText(int slot, int font, int c);
    int DrawText(int x, int y, int text, int pri, float r, float g, float b, float a);
    int DrawTextScaled(int x, int y, int text, int pri, float sx, float sy, float r, float g, float b,
                       float a);
};

class CEndRoll {
public:
    int Start(CMenuLayer *menu);
    int Stop();
    int StepEndRoll();
    void DrawFrame();
    void DrawFontLineShadowed(int font, int x, int y);
    void DrawTextEntryShadowed(int text, int x, int y, int size);
    void DrawFontLineScaled(int font, int x, int y, int size);
    void DrawTextEntryScaled(int text, int x, int y, int size);
    int ScrollAndDraw();

    CMenuLayer *menu;
    bool done;
    char *script;
    int time;
    int speed;
    int pos;
    int y;
    int count;
};

/* @implements 0x088b58 us _ZN8CEndRoll5StartEP10CMenuLayer
   WHAT IT DOES: Starts the roll on a menu layer: clears the state and, given a layer, finds
   the "EndRoll" script in the sequence package. Returns 1 when started. */
int CEndRoll::Start(CMenuLayer *m)
{
    int r = 0;
    done = 0;
    script = 0;
    time = 0;
    speed = 0;
    pos = 0;
    y = 0;
    count = 0;
    menu = m;
    if (m) {
        script = g_sequence.FindNamedData("EndRoll");
        r = 1;
    }
    return r;
}

/* @implements 0x088bc8 us _ZN8CEndRoll4StopEv
   WHAT IT DOES: Forgets the script. */
int CEndRoll::Stop()
{
    script = 0;
    return 1;
}

/* @implements 0x088bd4 us StepEndRoll
   WHAT IT DOES: Nothing (returns 1). */
int CEndRoll::StepEndRoll()
{
    return 1;
}

/* @implements 0x088bdc us _ZN8CEndRoll9DrawFrameEv
   WHAT IT DOES: Draws one frame of the roll, noting when the script has ended. */
void CEndRoll::DrawFrame()
{
    BeginCallList();
    if (ScrollAndDraw())
        done = 1;
    EndCallList();
}

/* @implements 0x088c1c us _ZN8CEndRoll20DrawFontLineShadowedEiii
   WHAT IT DOES: Draws a text line in the given font with a dark shadow one pixel down and
   right, then counts one more line drawn. */
void CEndRoll::DrawFontLineShadowed(int font, int x, int y)
{
    CMenuLayer *m = menu;
    m->SetText(0, font, 0);
    m->DrawText(x + 1, y + 1, 0x2dcab0, count + 480, 0.1f, 0.1f, 0.1f, 1.0f);
    m->DrawText(x, y, 0x2dcab0, count + 480, 1.0f, 1.0f, 1.0f, 1.0f);
    count++;
}

/* @implements 0x088cf4 us _ZN8CEndRoll21DrawTextEntryShadowedEiiii
   WHAT IT DOES: Draws a text entry with a dark shadow one pixel down and right. */
void CEndRoll::DrawTextEntryShadowed(int text, int x, int y, int size)
{
    CMenuLayer *m = menu;
    m->DrawText(x + 1, y + 1, text, count + 480, 0.1f, 0.1f, 0.1f, 1.0f);
    m->DrawText(x, y, text, count + 480, 1.0f, 1.0f, 1.0f, 1.0f);
}

/* @implements 0x088db0 us _ZN8CEndRoll18DrawFontLineScaledEiiii
   WHAT IT DOES: Draws a text line in the given font, scaled by size, with a dark shadow one
   pixel down and right, then counts one more line drawn. */
void CEndRoll::DrawFontLineScaled(int font, int x, int y, int size)
{
    float s = (float)size * 0.014f;
    CMenuLayer *m = menu;
    m->SetText(0, font, 0);
    m->DrawTextScaled(x + 1, y + 1, 0x2dcab0, count + 480, s, s, 0.1f, 0.1f, 0.1f, 1.0f);
    m->DrawTextScaled(x, y, 0x2dcab0, count + 480, s, s, 1.0f, 1.0f, 1.0f, 1.0f);
    count++;
}

/* @implements 0x088eb4 us _ZN8CEndRoll19DrawTextEntryScaledEiiii
   WHAT IT DOES: Draws a text entry scaled by size, with a dark shadow one pixel down and
   right. */
void CEndRoll::DrawTextEntryScaled(int text, int x, int y, int size)
{
    float s = (float)size * 0.014f;
    CMenuLayer *m = menu;
    m->DrawTextScaled(x + 1, y + 1, text, count + 480, s, s, 0.1f, 0.1f, 0.1f, 1.0f);
    m->DrawTextScaled(x, y, text, count + 480, s, s, 1.0f, 1.0f, 1.0f, 1.0f);
}

/* @implements 0x088f9c us _ZN8CEndRoll13ScrollAndDrawEv
   WHAT IT DOES: Advances the roll by its speed and draws the script lines now on screen. Each
   line starts with a command word: "SPEED n" sets the scroll speed, "STR x dy size text" and
   "STRC x dy size text" draw a text entry (STRC centred) dy below the previous line, "TEX"
   lines only move down, "END" ends the roll. Lines scrolled off the top are consumed for good.
   Returns 1 at the end of the script (or on an unknown command), 0 otherwise. */
int CEndRoll::ScrollAndDraw()
{
    char work[80];
    char *buf = work;
    time += speed;
    char *p = script;
    p += pos;
    int yy = y;
    while (*p) {
        memset(buf, 0, 80);
        int i = 0;
        while (*p != ' ') {
            buf[i] = *p;
            p++;
            i++;
        }
        p++;
        if (yy - time / 10 >= 273)
            return 0;
        if (strcmp("SPEED", buf) == 0) {
            speed = 0;
            while (*p != '\n')
                speed = speed * 10 + *p++ - '0';
            p++;
        } else {
            int strc = strcmp("STRC", buf);
            if (strc == 0 || strcmp("STR", buf) == 0) {
                int x = 0;
                while (*p != ' ')
                    x = x * 10 + *p++ - '0';
                p++;
                int dy = 0;
                while (*p != ' ')
                    dy = dy * 10 + *p++ - '0';
                p++;
                yy += dy;
                if (yy - time / 10 >= -19) {
                    int size = 0;
                    while (*p != ' ')
                        size = size * 10 + *p++ - '0';
                    p++;
                    int text = 0;
                    while (*p != '\n')
                        text = text * 10 + *p++ - '0';
                    p++;
                    if (text) {
                        if (strc == 0) {
                            x += 2400;
                            DrawTextEntryScaled(text, x / 10, yy - time / 10, size);
                        }
                        else
                            DrawTextEntryShadowed(text, x / 10, yy - time / 10, size);
                    }
                } else {
                    while (*p++ != '\n')
                        ;
                    y = yy;
                    pos = p - script;
                }
            } else if (strcmp("TEX", buf) == 0) {
                while (*p != ' ')
                    p++;
                p++;
                int dy = 0;
                while (*p != ' ')
                    dy = dy * 10 + *p++ - '0';
                p++;
                yy += dy;
                while (*p != ' ')
                    p++;
                p++;
                while (*p != ' ')
                    p++;
                p++;
                while (*p != '\n')
                    p++;
                p++;
            } else if (strcmp("END", buf) == 0) {
                Printf(g_logBuffer, 0x200000, "END\n");
                return 1;
            } else {
                Printf(g_logBuffer, 0x200000, "ERROR:%s\n", buf);
                return 1;
            }
        }
    }
    return 0;
}
