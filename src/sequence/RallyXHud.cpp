/* The Rally-X mini game's score and text drawing (retail 0x0e7c4c to 0x0e821c): the glyph
   sprites of the 2D helpers at 0x0e79c8 on, drawn from the font texture. A glyph code is a
   byte: its low five bits pick the column and bits 5 and up the row of the font sheet.
   Escape codes in the message text set the colour, the pen position, the skip and the
   special glyphs; the score, the fuel gauge and the round digits are drawn by the number
   routines. */

extern "C" {
void AppendSpriteColour(unsigned int color);
void AppendTextureEnable(int on);
void SetSpriteSize(int w, int h);
void DrawSprite(int x, int y, int u, int v);
void DrawFlagPoints(int x, int y, int n, int flag);
int DrawGlyphMessage(const unsigned char *text, int len, int flag);
extern short g_rallyXIconU[7]; /* the texture places of the message icons, codes 64 to 70 */
extern short g_rallyXIconV[7];
void DrawFlagIcon(int x, int y, int n, int flag);
void DrawGlyphText(int x, int y, const char *text, int n, unsigned int color);
void DrawGlyphNumber(int x, int y, int value, unsigned int color);
}

extern "C" {

/* @implements 0x0e7c4c us DrawGlyphText
   WHAT IT DOES: Draws n glyph sprites of a text in one colour, 8 units apart from x on the
   same row y. Each glyph's texture place comes from its byte: the low five bits give its
   column (8 units each) and the rest its row from the sheet's base at 232. */
void DrawGlyphText(int x, int y, const char *text, int n, unsigned int color)
{
    AppendSpriteColour(color);
    AppendTextureEnable(1);
    SetSpriteSize(8, 8);
    for (int i = 0; i < n; i++) {
        unsigned char c = text[i];
        DrawSprite(x, y, (c & 0x1f) * 8, (c >> 5) * 8 + 232);
        x += 8;
    }
}

/* @implements 0x0e7cf4 us DrawGlyphNumber
   WHAT IT DOES: Draws a non-negative number in one colour as its digits, least significant
   first, right to left from x (each digit 8 units wide), at least one digit.
   HOW: the quotient is stored into the loop variable before the draw call, so its copy is the
   last insn before the call and fills the call's delay slot; the loop branch then takes a copy
   of the loop's first insn (mult) in its slot (188 bytes).
   WAITS: no
   entry: a0 x, a1 y, a2 value, a3 color; exit: none */
void DrawGlyphNumber(int x, int y, int value, unsigned int color)
{
    AppendSpriteColour(color);
    AppendTextureEnable(1);
    SetSpriteSize(8, 8);
    do {
        x -= 8;
        int r = value % 10;
        value = value / 10;
        DrawSprite(x, y, r * 8 + 128, 232);
    } while (value != 0);
}

/* Whether a message goes on: neither its end mark nor its count is reached. */
static inline bool HasGlyph(const unsigned char *text, bool done)
{
    bool open = *text != '>';

    return open & !done;
}

/* @draft 0x0e7db0 us DrawGlyphMessage
   WHAT IT DOES: Draws up to len glyphs of a message: '<' takes a colour from its three
   following bytes, '=' the pen position from two, '?' drops its following byte's count from
   len, '>' ends the text; codes 64 to 70 are the 24 x 24 icons (the first one drawn as the
   devil car when flag is set), 71 to 75 the 12 unit wide glyphs, the rest font glyphs.
   Returns 1 once len glyphs are drawn, 0 when the text ended first.
   HOW: whether the count is used up is a flag, worked out before the loop and again only in the
   arms that change the count. The loop's test is a value set ahead of the loop and at its end:
   the end mark's test and the inverted flag joined with and.
   WAITS: no
   entry: a0 text, a1 len, a2 flag; exit: v0 1 when the count was reached
   REMAINING DIFFERENCE: 604 against 612 bytes: retail inverts the flag (xori) at each of the two
   tests; here the inversion is moved to where the flag is set (partial redundancy elimination), so
   s0 holds the inverted flag. With && or the test in line both tests become branches. */
int DrawGlyphMessage(const unsigned char *text, int len, int flag)
{
    int penX = 0, penY = 0;
    bool done = len <= 0;

    AppendTextureEnable(1);
    SetSpriteSize(8, 8);
    for (bool more = HasGlyph(text, done); more; more = HasGlyph(text, done)) {
        if (*text == '<') {
            AppendSpriteColour((text[3] << 16) | (text[2] << 8) | text[1] | 0xff000000u);
            text += 3;
        } else if (*text == '=') {
            penX = text[1];
            penY = text[2];
            text += 2;
        } else if (*text == '?') {
            len -= text[1];
            text++;
            done = len <= 0;
        } else if (*text >= 64 && *text <= 70) {
            int k = *text - 64;

            SetSpriteSize(24, 24);
            if (flag && text[0] == 65)
                DrawSprite(penX, penY, 0, 168);
            else
                DrawSprite(penX, penY, g_rallyXIconU[k], g_rallyXIconV[k]);
            text++;
            SetSpriteSize(8, 8);
            continue;
        } else if (*text >= 71 && *text <= 75) {
            int k = *text - 71;

            SetSpriteSize(12, 8);
            DrawSprite(penX, penY, k * 12, 248);
            SetSpriteSize(8, 8);
            len--;
            penX += 12;
            done = len <= 0;
        } else {
            DrawSprite(penX, penY, (*text & 0x1f) * 8, (*text >> 5) * 8 + 232);
            len--;
            penX += 8;
            done = len <= 0;
        }
        text++;
    }
    int r = 0;
    if (len <= 0 || *text != '>')
        r = 1;
    return r;
}

/* @implements 0x0e8014 us DrawFlagPoints
   WHAT IT DOES: Draws the points a flag gave in the small digits: n followed by "00", or
   "1000" from the tenth flag on, with the double mark beside it when flag is set. */
void DrawFlagPoints(int x, int y, int n, int flag)
{
    if (n < 10) {
        y += 10;
        if (flag) {
            SetSpriteSize(10, 7);
            DrawSprite(x + 15, y, 116, 249);
        } else {
            x += 5;
        }
        SetSpriteSize(5, 7);
        DrawSprite(x, y, n * 5 + 66, 249);
        x += 5;
        DrawSprite(x, y, 66, 249);
        x += 5;
        DrawSprite(x, y, 66, 249);
    } else {
        y += 5;
        if (flag) {
            SetSpriteSize(10, 7);
            DrawSprite(x + 15, y + 7, 116, 249);
        }
        SetSpriteSize(5, 7);
        DrawSprite(x, y, 71, 249);
        x += 5;
        DrawSprite(x, y, 66, 249);
        x += 5;
        DrawSprite(x, y, 66, 249);
        x += 5;
        DrawSprite(x, y, 66, 249);
    }
}

/* @implements 0x0e814c us DrawFlagIcon
   WHAT IT DOES: Draws the status icon for a count: an icon from the first three texture
   places for counts 1 to 3, otherwise the count's box (DrawFlagPoints with the count less 3)
   followed by a 24-unit frame. */
void DrawFlagIcon(int x, int y, int n, int flag)
{
    AppendSpriteColour(0xffffffffu);
    AppendTextureEnable(1);
    SetSpriteSize(24, 24);
    if (n == 1) {
        DrawSprite(x, y, 0, 144);
    } else if (n == 2) {
        DrawSprite(x, y, 24, 144);
    } else if (n == 3) {
        DrawSprite(x, y, 48, 144);
    } else {
        DrawFlagPoints(x, y, n - 3, flag);
        SetSpriteSize(24, 24);
    }
}

}
