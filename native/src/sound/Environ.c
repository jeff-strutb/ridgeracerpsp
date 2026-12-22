/* The sound that surrounds a course: one tone of the course's bank, playing all through the race. */
#include <stdlib.h>

#include "sound/Environ.h"

CEnviron g_environ;

/* @from 0x096e18 0x096e84
   Makes the voice and an empty bank. */
void CEnviron_Init(CEnviron *self)
{
    CVoice_Init(&self->player);
    self->bank = malloc(sizeof *self->bank);
    CEnvBank_Init(self->bank);
    CEnvBank_Clear(self->bank);
}

/* @from 0x096ef0 0x096f2c
   Frees the bank. */
void CEnviron_Fini(CEnviron *self)
{
    if (self->bank) {
        free(self->bank);
        self->bank = 0;
    }
}

/* @from 0x096f70
   Starts the bank's first tone. Returns -1 on an error. */
int CEnviron_Start(CEnviron *self)
{
    return CVoice_KeyOnHandle(&self->player, self->bank->bankHandle, 0);
}

/* @from 0x096fdc
   Stops it, and with it every other voice. */
void CEnviron_Stop(CEnviron *self)
{
    CVoiceMgr_KeyOffAll();
}
