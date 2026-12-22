/* The controller: for every one of its 24 inputs whether it is held, newly pressed or repeating,
   and how strongly (0 to 255). The stick's four directions are the inputs 14 to 17. */
#include <stdlib.h>
#include "system/Controller.h"
#include "system/Pad.h"

int8_t g_portTable[4];
int8_t g_controllerOpenValue;
char g_controllerOpenBytes[2];

const CControllerVtbl g_CControllerVtbl = {
    CController_Open, CController_Fini, CController_Delete, CController_Update
};

void CController_Init(CController *self)
{
    self->vt = &g_CControllerVtbl;
}

/* @from 0x042578
   Nothing to release. */
void CController_Fini(CController *self)
{
    self->vt = &g_CControllerVtbl;
}

/* @from 0x042588 */
void CController_Delete(CController *self)
{
    CController_Fini(self);
    free(self);
}

static void ClearInputs(CController *self)
{
    self->hold = 0;
    self->last = 0;
    self->trig = 0;
    self->repeat = 0;
}

/* @from 0x041d34
   Opens the controller on a port with a repeat delay and rate, with every input at rest. */
void CController_Open(CController *self, int port, uint8_t delay, uint8_t rate)
{
    int i;

    self->port = (int8_t)port;
    g_portTable[self->port] = (int8_t)port;
    g_controllerOpenBytes[0] = 0;
    g_controllerOpenBytes[1] = 0;
    self->rate = rate;
    ClearInputs(self);
    self->delay = delay;
    for (i = 0; i < CONTROLLER_INPUTS; i++) {
        self->level[i] = 0;
        self->timer[i] = self->delay;
    }
    self->mode = 3;
    g_controllerOpenValue = -1;
    self->setOnOpen100 = 1;
}

/* @from 0x041dc4
   Restarts every input's repeat at the delay. */
void CController_ResetRepeatTimers(CController *self)
{
    int i;

    for (i = 0; i < CONTROLLER_INPUTS; i++)
        self->timer[i] = self->delay;
}

/* @from 0x041de8
   Restarts one input's repeat at the delay. */
void CController_ResetRepeatTimer(CController *self, int i)
{
    self->timer[i] = self->delay;
}

/* @from 0x041df8
   The mode a port is read in: always 0, the pad. */
int8_t GetPortReadMode(int8_t port, int8_t mode)
{
    (void)port; (void)mode;
    return 0;
}

/* @from 0x041e00
   Whether START or TRIANGLE was pressed this tick. */
bool StartOrTrianglePressed(void)
{
    return (g_padReader.pressed & (PAD_START | PAD_TRIANGLE)) != 0;
}

/* @from 0x041e2c
   Whether CROSS was pressed this tick. */
int CrossPressed(void)
{
    return (g_padReader.pressed & PAD_CROSS) != 0;
}

/* @from 0x041e40
   Always 0. */
int ControllerReturnZero(void)
{
    return 0;
}

/* @from 0x041e48
   Once a tick: picks the port's read mode, clears the state when it changes, and reads the pad in
   mode 0; in any other mode every input is at rest. */
void CController_Update(CController *self)
{
    int8_t old = self->mode;
    int i;

    self->mode = GetPortReadMode(g_portTable[self->port], old);
    if (self->mode != old) {
        ClearInputs(self);
        for (i = 0; i < CONTROLLER_INPUTS; i++)
            self->level[i] = 0;
    }
    if (self->mode == 0) {
        CController_ReadPad(self);
    } else {
        ClearInputs(self);
        for (i = 0; i < CONTROLLER_INPUTS; i++) {
            self->timer[i] = self->delay;
            self->level[i] = 0;
        }
    }
}

/* The pad's buttons as the controller's inputs. */
static int32_t InputsOf(uint32_t buttons)
{
    static const struct { uint32_t button; int32_t input; } map[14] = {
        { PAD_UP, 0x4 }, { PAD_DOWN, 0x10 }, { PAD_LEFT, 0x20 }, { PAD_RIGHT, 0x8 },
        { PAD_START, 0x2 }, { PAD_SELECT, 0x1 }, { PAD_CROSS, 0x1000 }, { PAD_CIRCLE, 0x800 },
        { PAD_SQUARE, 0x2000 }, { PAD_TRIANGLE, 0x400 }, { PAD_L, 0x100 }, { PAD_R, 0x200 },
        { PAD_HOME, 0x400000 }, { PAD_HOLD, 0x800000 }
    };
    int32_t r = 0;
    int i;

    for (i = 0; i < RR_COUNT(map); i++)
        if (buttons & map[i].button)
            r |= map[i].input;
    return r;
}

/* @from 0x041f18
   Reads the pad: the held and the pressed buttons, then every input's level and repeat, the stick's
   four directions from its doubled axes. What is newly pressed also repeats. */
void CController_ReadPad(CController *self)
{
    int x = g_padReader.x * 2;
    int y = g_padReader.y * 2;
    int i;

    self->last = self->hold;
    self->repeat = 0;
    self->hold = InputsOf(g_padReader.buttons);
    self->trig = InputsOf(g_padReader.pressed);
    for (i = 0; i < 14; i++)
        CController_UpdateDigitalInput(self, 1 << i, i, 0);
    CController_UpdateAnalogInput(self, 0x4000, 14, x, -1, 0);
    CController_UpdateAnalogInput(self, 0x8000, 15, x, 1, 0);
    CController_UpdateAnalogInput(self, 0x10000, 16, y, -1, 0);
    CController_UpdateAnalogInput(self, 0x20000, 17, y, 1, 0);
    for (i = 18; i < CONTROLLER_INPUTS; i++)
        CController_UpdateDigitalInput(self, 1 << i, i, 0);
    self->repeat |= self->trig;
}

/* @from 0x042438
   Always 1. */
int ControllerReturnOne(void)
{
    return 1;
}

/* Counts an input's repeat down; when it runs out the input repeats. */
void CController_Repeat(CController *self, int mask, int i)
{
    if (--self->timer[i] == 0) {
        self->timer[i] = self->rate;
        self->repeat |= mask;
    }
}

/* @from 0x042440
   A button: stores its level and, while it is held, counts its repeat down; let go, the count
   restarts at the delay. */
void CController_UpdateDigitalInput(CController *self, int mask, int i, int16_t v)
{
    self->level[i] = v;
    if (self->hold & mask)
        CController_Repeat(self, mask, i);
    else
        self->timer[i] = self->delay;
}

/* @from 0x0424a4
   One direction of a stick's axis: a value the other way gives level 0. Past 128 the level is
   boosted, and the input counts as held (pressed if it was not held the tick before) and repeats. */
void CController_UpdateAnalogInput(CController *self, int mask, int i, int v, int dir, int boost)
{
    if (v >= 0 ? dir < 0 : dir >= 0) {
        self->level[i] = 0;
        return;
    }
    if (v < 0)
        v = -v;
    if (boost != 0 && v > 128)
        v += boost;
    if (v >= 256)
        v = 255;
    self->level[i] = (int16_t)v;
    if (v > 128) {
        self->hold |= mask;
        if (!(self->last & mask))
            self->trig |= mask;
        CController_Repeat(self, mask, i);
    } else {
        self->timer[i] = self->delay;
    }
}
