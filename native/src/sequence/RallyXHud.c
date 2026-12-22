/* The letters, numbers and icons of the Rally-X game. A glyph's low five bits are its column in the texture's
 * font, the rest its row. */
#include "sequence/RallyXHud.h"

#include "sequence/SpriteQuad.h"

static void DrawGlyph(int x, int y, int c)
{
    DrawSpriteQuad(x, y, (c & 31) * 8, (c >> 5) * 8 + 232);
}

/* @from 0x0e7c4c */
void DrawGlyphText(int x, int y, const char *text, int n, uint32_t colour)
{
    AppendSpriteColour(colour);
    AppendTextureEnable(1);
    SetSpriteSize(8, 8);
    for (int i = 0; i < n; i++)
        DrawGlyph(x + i * 8, y, (uint8_t)text[i]);
}

/* @from 0x0e7cf4 */
void DrawGlyphNumber(int x, int y, int value, uint32_t colour)
{
    AppendSpriteColour(colour);
    AppendTextureEnable(1);
    SetSpriteSize(8, 8);
    do {
        x -= 8;
        DrawSpriteQuad(x, y, value % 10 * 8 + 128, 232);
        value /= 10;
    } while (value != 0);
}

/* @from 0x0e7db0
   Codes 64 to 70 are the icons of 24 x 24, which take no time, 71 to 75 the wide glyphs. */
int DrawGlyphMessage(const uint8_t *text, int len, int devil)
{
    int x = 0, y = 0;

    AppendTextureEnable(1);
    SetSpriteSize(8, 8);
    while (*text != '>' && len > 0) {
        int c = *text;

        if (c == '<') {
            AppendSpriteColour(0xff000000u | (uint32_t)text[3] << 16 | (uint32_t)text[2] << 8 | text[1]);
            text += 3;
        } else if (c == '=') {
            x = text[1];
            y = text[2];
            text += 2;
        } else if (c == '?') {
            len -= text[1];
            text++;
        } else if (c >= 64 && c <= 70) {
            SetSpriteSize(24, 24);
            if (devil && c == 65)
                DrawSpriteQuad(x, y, 0, 168);
            else
                DrawSpriteQuad(x, y, g_rallyXIconU[c - 64], g_rallyXIconV[c - 64]);
            SetSpriteSize(8, 8);
        } else if (c >= 71 && c <= 75) {
            SetSpriteSize(12, 8);
            DrawSpriteQuad(x, y, (c - 71) * 12, 248);
            SetSpriteSize(8, 8);
            len--;
            x += 12;
        } else {
            DrawGlyph(x, y, c);
            len--;
            x += 8;
        }
        text++;
    }
    return len <= 0 || *text != '>';
}

/* A small digit. */
static void DrawSmallDigit(int x, int y, int n)
{
    DrawSpriteQuad(x, y, n * 5 + 66, 249);
}

/* @from 0x0e8014
   n followed by two noughts, from the tenth flag on 1000. */
void DrawFlagPoints(int x, int y, int n, int twice)
{
    if (n < 10) {
        y += 10;
        if (twice) {
            SetSpriteSize(10, 7);
            DrawSpriteQuad(x + 15, y, 116, 249);
        } else {
            x += 5;
        }
        SetSpriteSize(5, 7);
        DrawSmallDigit(x, y, n);
        DrawSmallDigit(x + 5, y, 0);
        DrawSmallDigit(x + 10, y, 0);
    } else {
        y += 5;
        if (twice) {
            SetSpriteSize(10, 7);
            DrawSpriteQuad(x + 15, y + 7, 116, 249);
        }
        SetSpriteSize(5, 7);
        DrawSmallDigit(x, y, 1);
        DrawSmallDigit(x + 5, y, 0);
        DrawSmallDigit(x + 10, y, 0);
        DrawSmallDigit(x + 15, y, 0);
    }
}

/* @from 0x0e814c */
void DrawFlagIcon(int x, int y, int n, int twice)
{
    AppendSpriteColour(0xffffffffu);
    AppendTextureEnable(1);
    SetSpriteSize(24, 24);
    if (n >= 1 && n <= 3) {
        DrawSpriteQuad(x, y, (n - 1) * 24, 144);
    } else {
        DrawFlagPoints(x, y, n - 3, twice);
        SetSpriteSize(24, 24);
    }
}
