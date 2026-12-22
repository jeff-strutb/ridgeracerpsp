/* PromptText.c: the pad's buttons in the game's texts, as what the player really presses. The texts name them by
 * the PSP's names, in every language: "PRESS START BUTTON", "Touche SELECT", "R-Taste", or a sign. */
#include "system/PromptText.h"

#include "rr/rr_os.h"

enum { FONTS = 2 };

/* The words, and whether one needs a word for "button" beside it to mean the button. */
static const struct { const char *name; uint32_t button; int beside; } kWord[] = {
    { "START", OS_PAD_START, 0 }, { "SELECT", OS_PAD_SELECT, 1 }, { "L", OS_PAD_L, 1 }, { "R", OS_PAD_R, 1 },
};
static const struct { uint16_t code; uint32_t button; } kSign[] = {
    { 0x25cb, OS_PAD_CIRCLE }, { 0x2573, OS_PAD_CROSS }, { 0x25b3, OS_PAD_TRIANGLE }, { 0x25a1, OS_PAD_SQUARE },
};
/* What stands behind the name, and before it. */
static const char *const kAfter[] = { " button", " BUTTON", "-Taste", "-TASTE" };
static const char *const kBefore[] = { "ouche ", "OUCHE ", "ot\xF3n ", "OT\xD3N ", "asto ", "ASTO " };      /* Latin-1 */

/* The glyph numbers of the characters 32 to 255 in the fonts of the file in use, 0: none. */
static struct {
    const DiscMessageFile *file;
    int16_t glyph[FONTS][256];
    int16_t sign[FONTS][RR_COUNT(kSign)];
} s_code;

static void read_fonts(const CMessageText *m)
{
    memset(&s_code, 0, sizeof s_code);
    s_code.file = m->hdr;
    for (int f = 0; f < m->nfont && f < FONTS; f++)
        for (int i = m->fontEnt[f].map16Num - 1; i >= 0; i--) {
            const DiscMsgMap *e = &m->font[f].map16[i];

            if (e->glyph < 1 || m->font[f].glyphs[e->glyph - 1].y0 >= 1000)
                continue;
            if (e->code < 256)
                s_code.glyph[f][e->code] = (int16_t)e->glyph;
            for (int k = 0; k < RR_COUNT(kSign); k++)
                if (e->code == kSign[k].code)
                    s_code.sign[f][k] = (int16_t)e->glyph;
        }
}

/* 1: the codes at s spell the text */
static int spells(const int16_t *s, const char *text, const int16_t *glyph)
{
    for (; *text; text++, s++)
        if (*s <= 0 || *s != glyph[(uint8_t)*text])
            return 0;
    return 1;
}

static int is_letter(int code, const int16_t *glyph)
{
    for (int c = 'A'; code > 0 && c < 256; c++)
        if (((c | 32) >= 'a' && (c | 32) <= 'z') || c >= 0xc0)
            if (glyph[c] == code)
                return 1;
    return 0;
}

/* The length of the word for "button" behind the name that ends at s; -1: one stands before it; 0: none does. */
static int button_word(const int16_t *text, const int16_t *name, const int16_t *s, const int16_t *glyph)
{
    for (int i = 0; i < RR_COUNT(kAfter); i++)
        if (spells(s, kAfter[i], glyph))
            return (int)strlen(kAfter[i]);
    for (int i = 0; i < RR_COUNT(kBefore); i++) {
        int n = (int)strlen(kBefore[i]);

        if (name - text >= n && spells(name - n, kBefore[i], glyph))
            return -1;
    }
    return 0;
}

/* The button named at s, and how many codes its name has. */
static uint32_t button_at(const int16_t *text, const int16_t *s, int font, int *len)
{
    const int16_t *glyph = s_code.glyph[font];

    *len = 1;
    for (int i = 0; i < RR_COUNT(kSign); i++)
        if (*s == s_code.sign[font][i])
            return kSign[i].button;
    if (s > text && is_letter(s[-1], glyph))
        return 0;
    for (int i = 0; i < RR_COUNT(kWord); i++) {
        int n = (int)strlen(kWord[i].name);

        if (spells(s, kWord[i].name, glyph) && !is_letter(s[n], glyph)
            && (!kWord[i].beside || button_word(text, s, s + n, glyph))) {
            *len = n;
            return kWord[i].button;
        }
    }
    return 0;
}

/* The name the player knows the button by, in the font's glyphs and in capitals; 0: the font cannot write it. */
static int write_name(int16_t *out, int cap, uint32_t button, int font)
{
    const uint8_t *p = (const uint8_t *)os_pad_prompt(button);
    int n = 0;

    if (p[0] == 0xee && p[1] == 0x80 && p[2] < 0x84) {                /* one of the signs */
        static const uint8_t place[4] = { 1, 0, 3, 2 };                /* cross, circle, square, triangle */
        int16_t g = s_code.sign[font][place[p[2] & 3]];

        out[0] = g;
        return g != 0;
    }
    if (!strcmp((const char *)p, "+"))
        p = (const uint8_t *)"PLUS";
    else if (!strcmp((const char *)p, "-"))
        p = (const uint8_t *)"MINUS";
    for (; *p && n < cap; p++) {
        int c = *p >= 'a' && *p <= 'z' ? *p - 32 : *p;

        if (!s_code.glyph[font][c])
            return 0;
        out[n++] = s_code.glyph[font][c];
    }
    return n;
}

const int16_t *PromptText(const CMessageText *m, const int16_t *s, PromptRoom *room)
{
    const int cap = RR_COUNT(room->code);
    const int16_t *text, *p;
    int16_t *out = &room->code[room->used];
    int font = s ? s[0] : -1, n = 0, found = 0;

    if (!s || !m->hdr || font < 0 || font >= FONTS || font >= m->nfont)
        return s;
    if (s_code.file != m->hdr)
        read_fonts(m);
    if (room->used + 1 >= cap)
        return s;
    out[n++] = (int16_t)font;
    text = s + 1;
    for (p = text; *p;) {
        uint32_t button;
        int len, got;

        if (room->used + n + 24 >= cap)
            return s;                   /* no room: as it is on the disc */
        if (*p < -199) {                /* another message: its number is no text */
            memcpy(&out[n], p, 3 * sizeof *p);
            n += 3;
            p += 3;
            continue;
        }
        button = *p > 0 ? button_at(text, p, font, &len) : 0;
        got = button ? write_name(&out[n], 16, button, font) : 0;
        if (!got) {
            out[n++] = *p++;
            continue;
        }
        found = 1;
        n += got;
        p += len;
        if (os_pad_prompt_is_key(button))       /* a keyboard has keys; the other languages have one word for both */
            for (int i = 0; i < 2; i++)
                if (spells(p, kAfter[i], s_code.glyph[font])) {
                    const char *key = i ? " KEY" : " key";

                    for (; *key; key++)
                        out[n++] = s_code.glyph[font][(uint8_t)*key];
                    p += strlen(kAfter[i]);
                    break;
                }
    }
    if (!found)
        return s;
    out[n++] = 0;
    room->used += n;
    return out;
}
