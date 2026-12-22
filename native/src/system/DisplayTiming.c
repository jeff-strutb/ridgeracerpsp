/* The display timing settings: the frame layout the main loop's display object starts with. */
#include "system/MainLoopJob.h"

/* @from 0x0992fc 0x099328 0x001554
   Sets the default settings. */
void DisplayTimingSettings_Init(DisplayTimingSettings *self)
{
    self->settings[1] = 248;
    self->settings[2] = 4;
    self->settings[3] = 480;
    self->settings[5] = 128;
    self->settings[12] = 5;
}

/* The whole object: the settings, and no reset value yet. */
void CDisplayTiming_Init(CDisplayTiming *self)
{
    DisplayTimingSettings_Init(&self->base);
    self->resetValue60 = -1;
}

/* @from 0x099354
   Does nothing: the setting it takes is not used. */
void CDisplayTiming_DisplayTimingSetStub(CDisplayTiming *self, int a, int b)
{
    (void)self; (void)a; (void)b;
}

/* @from 0x09935c
   Does nothing. */
void CDisplayTiming_DisplayTimingEmptyHook(CDisplayTiming *self)
{
    (void)self;
}

/* @from 0x099364
   Does nothing. */
void CDisplayTiming_DisplayTimingSecondEmptyHook(CDisplayTiming *self)
{
    (void)self;
}
