/* Pad.h: the pad reader: buttons, stick and key repeat, once a frame. */
#ifndef SYSTEM_PAD_H
#define SYSTEM_PAD_H

#include "rr/rr_types.h"

/* The buttons, with the console's bits. */
enum {
    PAD_SELECT = 0x1, PAD_START = 0x8, PAD_UP = 0x10, PAD_RIGHT = 0x20, PAD_DOWN = 0x40, PAD_LEFT = 0x80,
    PAD_L = 0x100, PAD_R = 0x200, PAD_TRIANGLE = 0x1000, PAD_CIRCLE = 0x2000, PAD_CROSS = 0x4000,
    PAD_SQUARE = 0x8000, PAD_HOME = 0x10000, PAD_HOLD = 0x20000
};

typedef struct CPad {
    uint32_t buttons;
    uint32_t prev;                      /* the frame before */
    uint32_t pressed;                   /* newly */
    uint32_t repeat;                    /* newly, or by key repeat */
    int32_t repeatDelay, repeatRate;    /* frames */
    int32_t count[14];                  /* per button, until its next repeat */
    int32_t x, y;                       /* the stick, centred: -128..127 */
} CPad;
RR_SIZE32(CPad, 0x58);
RR_OFF32(CPad, count, 0x18);

extern CPad g_padReader;

void CPad_InitPad(CPad *self, int repeatDelay, int repeatRate);
void CPad_StepRepeat(CPad *self, int i, uint32_t bit);
void CPad_ReadPad(CPad *self);          /* from platform/host's pad */

/* The debug text screen's settings; nothing is printed. */
typedef struct CDebugText {
    int32_t unk_0, unk_4, unk_8;
    int32_t colour;                     /* -1 */
} CDebugText;
RR_SIZE32(CDebugText, 0x10);
extern CDebugText g_debugText;
void CDebugText_Init(CDebugText *self);

#endif
