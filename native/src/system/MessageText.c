/* MessageText.c: the messages of a language: finding one by its number, filling its arguments in, and laying
 * it out in lines of placed glyphs. Texts are strings of a font's glyph codes, ending with 0. */
#include <stdio.h>
#include <stdlib.h>
#include "system/MessageText.h"
#include "system/PromptText.h"

/* @from 0x07d74c 0x07d754 */
void CMessageText_Init(CMessageText *self)
{
    self->hdr = NULL;
}

/* @from 0x07d75c 0x07d764 */
void CMessageText_Fini(CMessageText *self)
{
    (void)self;
}

CMessageText *CMessageText_New(void)
{
    CMessageText *m = calloc(1, sizeof *m);

    if (!m)
        abort();
    CMessageText_Init(m);
    return m;
}

void CMessageText_Delete(CMessageText *m)
{
    if (m)
        CMessageText_Fini(m);
    free(m);
}

/* @from 0x07d76c
   The arguments read "ARG 0" to "ARG 7" until they are set. */
int AttachMessageFile(CMessageText *m, const DiscMessageFile *h)
{
    const uint8_t *file = (const uint8_t *)h;

    m->hdr = h;
    m->nfont = h->nfont;
    m->nmsg = h->nmsg;
    m->fontEnt = h->font;
    for (int i = 0; i < m->nfont && i < RR_COUNT(m->font); i++) {
        m->font[i].glyphs = (const DiscMsgGlyph *)(file + m->fontEnt[i].glyphs);
        m->font[i].map16 = (const DiscMsgMap *)(file + m->fontEnt[i].map16);
        m->font[i].map8 = (const DiscMsgMap *)(file + m->fontEnt[i].map8);
    }
    m->ids = (const DiscMsgId *)(file + h->ids);
    m->strs = (const int16_t *)(m->ids + m->nmsg);
    for (int i = 0; i < RR_COUNT(m->arg); i++) {
        char buf[32];

        snprintf(buf, sizeof buf, "ARG %d", i);
        SetMessageArgAscii(m, i, buf, 0);
    }
    m->wrapLimit = 100000;
    return 0;
}

/* @from 0x07d878 */
void MessageTextDetach(CMessageText *m)
{
    m->hdr = NULL;
}

/* @from 0x07d880 */
void SetMessageArgId(CMessageText *m, int slot, int id)
{
    m->arg[slot][1] = m->arg[slot][0] = -1;
    memcpy(&m->arg[slot][2], &id, sizeof(int32_t));
}

/* An argument being written. One of more than 31 glyphs goes on into the next slots, as in the original,
   but never past the last. */
typedef struct ArgWriter {
    int16_t *d, *end;
} ArgWriter;

static ArgWriter begin_arg(CMessageText *m, int slot)
{
    return (ArgWriter){ m->arg[slot], &m->arg[RR_COUNT(m->arg) - 1][RR_COUNT(m->arg[0]) - 1] };
}

static void put_code(ArgWriter *w, int code)
{
    if (w->d < w->end)
        *w->d++ = (int16_t)code;
}

/* @from 0x07d89c
   In the small font's codes: capitals from 2, small letters from 28, digits from 54, 127 the full stop, 1 a
   space for anything else. */
void SetMessageArgAscii(CMessageText *m, int slot, const char *s, int unused)
{
    ArgWriter w = begin_arg(m, slot);

    (void)unused;
    for (; *s; s++) {
        uint8_t c = (uint8_t)*s;

        if ((uint8_t)(c - 'A') < 26)
            put_code(&w, c - 'A' + 2);
        else if ((uint8_t)(c - 'a') < 26)
            put_code(&w, c - 'a' + 28);
        else if ((uint8_t)(c - '0') < 10)
            put_code(&w, c - '0' + 54);
        else
            put_code(&w, c == '.' ? 127 : 1);
    }
    *w.d = 0;
}

/* The glyph of a character code, or -1: the font does not have it. */
static int find_glyph(const DiscMsgMap *map, int n, int code)
{
    for (int i = 0; i < n; i++)
        if (map[i].code == code)
            return map[i].glyph;
    return -1;
}

/* @from 0x07d948
   Shift-JIS: the lead bytes take the next byte with them, as the upper half of the code. What the font does
   not have is left out. */
void SetMessageArgSjis(CMessageText *m, int slot, const uint8_t *s, int font)
{
    ArgWriter w;

    if (!m->hdr)
        return;
    w = begin_arg(m, slot);
    while (*s) {
        int code = *s++, glyph;

        if (((code >= 0x81 && code <= 0x9f) || (code >= 0xe0 && code <= 0xef)) && *s)
            code |= *s++ << 8;
        glyph = find_glyph(m->font[font].map8, m->fontEnt[font].map8Num, code);
        if (glyph >= 0)
            put_code(&w, glyph);
    }
    *w.d = 0;
}

/* @from 0x07da28
   16-bit characters. The original compares them as signed numbers with unsigned ones, so those from 0x8000 on
   are never found. */
void SetMessageArgText(CMessageText *m, int slot, const uint16_t *s, int font)
{
    ArgWriter w;

    if (!m->hdr)
        return;
    w = begin_arg(m, slot);
    for (; *s; s++) {
        int glyph = find_glyph(m->font[font].map16, m->fontEnt[font].map16Num, (int16_t)*s);

        if (glyph >= 0)
            put_code(&w, glyph);
    }
    *w.d = 0;
}

/* Moves a finished line to where it belongs in the width. */
static void align_line(CMessageText *m, MsgLine *line, int n, int spare, int centre, int right)
{
    if (centre)
        CentreGlyphs(m, line->g, n, spare);
    if (right)
        MoveGlyphs(m, line->g, n, spare);
    line->n = n;
}

/* @from 0x07dacc
   A message's first code is its font. Of the codes that are not glyphs, MSG_ARG - i puts argument i in, and one
   below -199 the message whose number is in the next two codes; the texts put in are followed through a
   stack of the places to come back to. A line ends at MSG_NEWLINE, or at the first space (1) once the pen
   has passed the limit. */
int LayOutMessage(CMessageText *m, int id, MsgLayout *out, int width)
{
    const int16_t *stack[16];
    int depth = 0, line = 0, n = 0, x = 0;
    int centre = 0, right = 0, wrap = 0, font;
    PromptRoom room;
    const int16_t *s;

    room.used = 0;
    PromptTextNamed();
    s = PromptText(m, FindMessageText(m, id), &room);
    if (!s)
        return -1;
    font = s[0];
    s++;
    if (PromptTextIsSign(id)) {
        static const int16_t blank[] = { 1, 0 };

        s = blank;
    }
    for (;; s++) {
        while (*s == 0 && depth > 0)
            s = stack[--depth];
        if (*s == 0)
            break;
        if (x >= m->wrapLimit)
            wrap = 1;
        if ((wrap && *s == 1) || *s == MSG_NEWLINE) {
            align_line(m, &out->line[line], n, width - x, centre, right);
            line++;
            n = 0;
            x = 0;
            wrap = 0;
        } else if (*s > 0) {
            const DiscMsgGlyph *e = &m->font[font].glyphs[*s - 1];

            if (n < RR_COUNT(out->line[line].g)) {
                MsgGlyph *g = &out->line[line].g[n++];

                g->x = (int16_t)x;
                g->y = 0;
                g->texel[0] = (int16_t)e->x0;
                g->texel[1] = (int16_t)e->y0;
                g->texel[2] = (int16_t)e->x1;
                g->texel[3] = (int16_t)e->y1;
                g->texel[4] = *s;
                g->texel[5] = 0;
            }
            x += e->x1 - e->x0;
        } else if (*s == MSG_CENTRE) {
            centre = 1;
            right = 0;
        } else if (*s == MSG_RIGHT) {
            centre = 0;
            right = 1;
        } else if (*s <= MSG_ARG && depth < RR_COUNT(stack)) {
            if (*s < -199) {
                stack[depth++] = s + 3;
                /* past the font, and, as in the original, past the text's first code too */
                s = PromptText(m, FindMessageText(m, (int32_t)((uint16_t)s[1] | (uint32_t)(uint16_t)s[2] << 16)),
                               &room) + 1;
            } else if (MSG_ARG - *s < RR_COUNT(m->arg)) {
                const int16_t *arg = m->arg[MSG_ARG - *s];

                stack[depth++] = s + 1;
                if (arg[0] < 0) {
                    int32_t other;

                    memcpy(&other, &arg[2], sizeof other);
                    s = PromptText(m, FindMessageText(m, other), &room);
                } else {
                    s = arg - 1;
                }
            }
        }
    }
    align_line(m, &out->line[line], n, width - x, centre, right);
    out->nlines = line + 1;
    if (out->line[0].n > 0)
        out->line[0].g[0].texel[5] = (int16_t)PromptTextNamed();       /* for who draws it: PromptTextDrawn */
    return font;
}

/* @from 0x07de74 */
int GetMessageFont(CMessageText *m, int id)
{
    const int16_t *p = FindMessageText(m, id);

    return p ? *p : -1;
}

/* @from 0x07dea0 */
void CentreGlyphs(CMessageText *m, MsgGlyph *g, int n, int dx)
{
    MoveGlyphs(m, g, n, dx / 2);
}

/* @from 0x07dec4 */
void MoveGlyphs(CMessageText *m, MsgGlyph *g, int n, int dx)
{
    (void)m;
    for (int i = 0; i < n; i++)
        g[i].x = (int16_t)(g[i].x + dx);
}

/* @from 0x07deec
   "ERROR NO MESSAGE" when there is none of that number. */
const int16_t *FindMessageText(CMessageText *m, int id)
{
    for (int i = 0; i < m->nmsg; i++)
        if (m->ids[i].id == id)
            return &m->strs[m->ids[i].off];
    return g_emptyMessage;
}

/* @from 0x07df34 */
int HasMessage(CMessageText *m, int id)
{
    for (int i = 0; i < m->nmsg; i++)
        if (m->ids[i].id == id)
            return 1;
    return 0;
}
