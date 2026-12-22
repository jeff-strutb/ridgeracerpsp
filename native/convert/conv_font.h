/* conv_font.h: letters drawn anew in high resolution (conv_font.c). Build time only. */
#ifndef RR_CONV_FONT_H
#define RR_CONV_FONT_H

#include <stdint.h>

enum { FONT_SCALE_SHIFT = 3, FONT_SCALE = 1 << FONT_SCALE_SHIFT };   /* new pixels to one of the disc's */

/* What a face's strokes are like. */
typedef struct FontFace {
    float weight;               /* the width of a stroke, in the disc's pixels */
    float round;                /* the radius of a round corner, before the fitting */
    float curve;                /* how full a round corner is: 0.55 a circle's, more is squarer */
    int wide;                   /* takes the drawings of the wide font */
    int loose;                  /* the weight is only a guess */
} FontFace;

/* A letter of a picture: its character and its rectangle, x1 and y1 past the end. */
typedef struct FontCell {
    int code;
    int x0, y0, x1, y1;
} FontCell;

/* Draws the n letters of a picture of w x h coverages (0..1) into out, FONT_SCALE times as large both ways
   in place of what is there. What has no drawing is enlarged smoothly instead. Returns how many had none.
   worst, unless NULL, gets the largest root mean square difference from the disc's pixels of a letter. */
int font_draw(const FontFace *face, const float *cover, int w, int h, const FontCell *cell, int n,
              uint8_t *out, float *worst);

/* Draws a text of one line that a picture of w x h coverages has within a rectangle (left, top, right, bottom).
   The letters are found in the picture: the text (UTF-8) says which they are, in order. Adds to out. Returns 0,
   and has drawn nothing, when the letters found cannot be told apart. */
int font_draw_text(const FontFace *face, const float *cover, int w, int h, const int rect[4], const char *text,
                   uint8_t *out, float *worst);

/* Lets go of what was drawn so far: both keep it, for the same picture often comes again. */
void font_forget(void);

#endif
