/* MessageText.h: CMessageText: the messages of a language, and laying them out in lines of glyphs.
 *
 * The message file stays as the disc has it (DiscMessageFile in system/DiscFiles.h). */
#ifndef SYSTEM_MESSAGETEXT_H
#define SYSTEM_MESSAGETEXT_H

#include "rr/rr_types.h"
#include "system/DiscFiles.h"

/* A font's tables in the file. */
typedef struct MsgFont {
    const DiscMsgGlyph *glyphs;
    const DiscMsgMap *map16;            /* 16-bit character codes to glyph */
    const DiscMsgMap *map8;             /* Shift-JIS to glyph */
} MsgFont;
RR_SIZE32(MsgFont, 0xc);

typedef struct CMessageText {
    int32_t nmsg;
    int32_t nfont;
    const DiscMessageFile *hdr;         /* NULL: none attached */
    const DiscMsgFont *fontEnt;
    MsgFont font[32];
    const DiscMsgId *ids;
    const int16_t *strs;
    int32_t wrapLimit;                  /* a space past this x ends the line; 100000 at first */
    int16_t arg[8][32];                 /* the arguments: glyphs ending with 0, or -1, -1 and the
                                           number of another message */
} CMessageText;
RR_SIZE32(CMessageText, 0x39c);
RR_OFF32(CMessageText, ids, 0x190);
RR_OFF32(CMessageText, wrapLimit, 0x198);

/* One glyph in its place. SwgGlyph (swg/SwgPlayer.h) is the same record. */
typedef struct MsgGlyph {
    int16_t x, y;                       /* y is always 0 */
    int16_t texel[6];                   /* its rectangle in the font (x0, y0, x1, y1), its code, and in a text's
                                           first glyph the buttons it names (PromptTextNamed) */
} MsgGlyph;
RR_SIZE32(MsgGlyph, 0x10);
typedef struct MsgLine {
    int32_t n;
    MsgGlyph g[400];
} MsgLine;
RR_SIZE32(MsgLine, 0x1904);
typedef struct MsgLayout {
    int32_t nlines;
    MsgLine line[];
} MsgLayout;

/* In a message, the codes that are not glyphs. */
enum { MSG_NEWLINE = -2, MSG_CENTRE = -3, MSG_NONE = -4, MSG_RIGHT = -5, MSG_ARG = -100 /* .. -199 */ };

extern const int16_t g_emptyMessage[18] RR_DATA(0x1d3a3c);   /* the text for a number that has none */

void CMessageText_Init(CMessageText *self);
void CMessageText_Fini(CMessageText *self);
CMessageText *CMessageText_New(void);           /* on the heap */
void CMessageText_Delete(CMessageText *m);
int  AttachMessageFile(CMessageText *m, const DiscMessageFile *h);      /* 0 */
void MessageTextDetach(CMessageText *m);
void SetMessageArgId(CMessageText *m, int slot, int id);
void SetMessageArgAscii(CMessageText *m, int slot, const char *s, int unused);
void SetMessageArgSjis(CMessageText *m, int slot, const uint8_t *s, int font);
void SetMessageArgText(CMessageText *m, int slot, const uint16_t *s, int font);
/* The message's font, or -1: there is no such message. */
int  LayOutMessage(CMessageText *m, int id, MsgLayout *out, int width);
int  GetMessageFont(CMessageText *m, int id);
void CentreGlyphs(CMessageText *m, MsgGlyph *g, int n, int dx);
void MoveGlyphs(CMessageText *m, MsgGlyph *g, int n, int dx);
const int16_t *FindMessageText(CMessageText *m, int id);
int  HasMessage(CMessageText *m, int id);

#endif
