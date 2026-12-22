/* The pad reader: reads the buttons and the stick once a tick and derives the newly pressed buttons
   and, for fourteen of them, their key repeat (a first delay, then a rate). */
#include "rr/rr_os.h"
#include "system/Pad.h"

CDebugText g_debugText;
CPad g_padReader;

/* @from 0x0995d4 0x099570 0x0995b4
   Sets the colour's default. */
void CDebugText_Init(CDebugText *self)
{
    self->colour = 128;
}

/* @from 0x09936c
   Clears the state and sets the key repeat's first delay and rate; every button's count starts at
   the delay. */
void CPad_InitPad(CPad *self, int repeatDelay, int repeatRate)
{
    int i;

    self->repeatRate = repeatRate;
    self->buttons = 0;
    self->prev = 0;
    self->pressed = 0;
    self->repeat = 0;
    self->y = 0;
    self->x = 0;
    self->repeatDelay = repeatDelay;
    for (i = 0; i < RR_COUNT(self->count); i++)
        self->count[i] = repeatDelay;
}

/* @from 0x0993ac
   Key repeat of one button: while it is held its count runs down, and each time it runs out the
   button repeats and the count restarts at the rate. Letting go restarts it at the first delay. */
void CPad_StepRepeat(CPad *self, int i, uint32_t bit)
{
    if (self->buttons & bit) {
        if (--self->count[i] == 0) {
            self->count[i] = self->repeatRate;
            self->repeat |= bit;
        }
    } else {
        self->count[i] = self->repeatDelay;
    }
}

/* @from 0x0993fc
   Reads the pad: keeps the previous buttons, reads the new ones and the stick (centred, and still
   while hold or the home button is down), then finds the newly pressed and the repeating ones. */
void CPad_ReadPad(CPad *self)
{
    static const uint32_t bit[14] = {
        PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_CIRCLE, PAD_CROSS, PAD_TRIANGLE, PAD_SQUARE,
        PAD_L, PAD_R, PAD_SELECT, PAD_START, PAD_HOME, PAD_HOLD
    };
    OsPad d;
    int i;

    self->prev = self->buttons;
    os_pad_read(&d);
    self->buttons = d.buttons;
    if (self->buttons & (PAD_HOME | PAD_HOLD)) {
        self->y = 0;
        self->x = 0;
    } else {
        self->x = d.lx - 128;
        self->y = d.ly - 128;
    }
    self->pressed = self->buttons & ~self->prev;
    self->repeat = self->pressed;
    for (i = 0; i < RR_COUNT(bit); i++)
        CPad_StepRepeat(self, i, bit[i]);
}
