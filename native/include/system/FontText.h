/* FontText.h: text in the race's bitmap font. */
#ifndef SYSTEM_FONTTEXT_H
#define SYSTEM_FONTTEXT_H

#include "rr/rr_types.h"
#include "system/TextureManager.h"      /* TexFile */

typedef struct Glyph {
    uint8_t page;                       /* the texture file it is in */
    uint8_t unk_1;
    uint16_t u, v;                      /* texels */
    uint16_t width, height;
} Glyph;
RR_SIZE32(Glyph, 0xa);
/* Digits, capitals and small letters first, then the symbols; 94, 127 and 163..168 are special. The
   glyph sets follow one another. */
enum { GLYPH_COUNT = 169 };
extern const Glyph g_glyphTable[GLYPH_COUNT] RR_DATA(0x1d33a0);

typedef struct TextStyle {
    TexFile **textures;                 /* one file per page; NULL: draws nothing */
    int32_t set;                        /* the glyph set: added to every glyph's number */
    float sx, sy;
} TextStyle;
RR_SIZE32(TextStyle, 0x10);

void ResetStyle(TextStyle *t);
void SetTextures(TextStyle *t, TexFile **v);
void SelectFirstGlyphSet(TextStyle *t);
int  StringToGlyphs(TextStyle *t, const char *s, Glyph *out);           /* how many */

/* Strings are ASCII, Kana ones also Shift-JIS half width katakana, Codes ones glyph numbers (at most
   n, ending at 0). */
int  GetAsciiWidth(TextStyle *t, const char *s);
int  GetKanaWidth(TextStyle *t, const char *s);
int  GetCodesWidth(TextStyle *t, uint32_t n, const char *s);

/* Text is placed by the gfx_anchor in effect. A text that changes from tick to tick is drawn after
   gfx_object(l, NULL, 0): it must not slide from one to the next. */
/* align: 2 ends the text at x, 3 centres it there. Colours are 0..1. They return 0 when there was
   nothing to draw. */
int  DrawKanaProportionalNoAlign(TextStyle *t, int x, int y, int align, const char *s,
                                 float r, float g, float b, float a);
int  DrawKanaPitchTightPunct(TextStyle *t, int x, int y, int pitch, float r, float g, float b, float a,
                             int align, const char *s);
int  DrawAsciiPitch(TextStyle *t, int x, int y, int pitch, float r, float g, float b, float a,
                    int align, const char *s);
int  DrawAsciiProportional(TextStyle *t, int x, int y, float r, float g, float b, float a,
                           int align, const char *s);
int  DrawKanaPitch(TextStyle *t, int x, int y, int pitch, float r, float g, float b, float a,
                   int align, const char *s);
int  DrawKanaProportional(TextStyle *t, int x, int y, float r, float g, float b, float a,
                          int align, const char *s);
int  DrawCodesPitch(TextStyle *t, int x, int y, int pitch, float r, float g, float b, float a,
                    int align, uint32_t n, const char *s);
int  DrawCodesProportional(TextStyle *t, int x, int y, float r, float g, float b, float a,
                           int align, uint32_t n, const char *s);
int  DrawTexturedRect(TextStyle *t, int x0, int y0, int z0, int u0, int v0,
                      int x1, int y1, int z1, int u1, int v1, TexFile *tex,
                      float r, float g, float b, float a);

#endif
