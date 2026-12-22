/* The eleven effects of the Rally-X game, played through the effect player. */
#include "sound/SeBank.h"

CSeBank g_seBank;

/* @from 0x0932c0 0x0932dc
   Constructs the bank by initialising it. */
void CSeBank_InitObject(CSeBank *self)
{
    CSeBank_Init(self);
}

/* @from 0x0932f8 0x093314
   Destroys the bank by shutting it down. */
void CSeBank_Fini(CSeBank *self)
{
    CSeBank_Reset(self);
}

/* @from 0x093330
   Returns the one global bank. */
CSeBank *CSeBank_GetInstance(void)
{
    return &g_seBank;
}

/* @from 0x09333c
   Shuts the global bank down: stops its player and enables every effect. */
void CSeBank_Shutdown(void)
{
    CSeBank_Reset(CSeBank_GetInstance());
}

/* @from 0x093360
   Attaches the sound player, marks the bank ready, enables all eleven effects
   and sets the volume to full. */
void CSeBank_Init(CSeBank *self)
{
    int i;
    self->player = GetSePlayer();
    self->bank = 1;
    for (i = 0; i < 11; i++)
        self->enabled[i] = 1;
    self->masterVolume = 1.0f;
}

/* @from 0x0933b8
   Stops the player and enables every effect again. */
void CSeBank_Reset(CSeBank *self)
{
    int i;
    CSeBank_StopAll(self);
    for (i = 0; i < 11; i++)
        self->enabled[i] = 1;
}

/* @from 0x0933f8
   Plays an effect if it is enabled, on its voice at the bank's volume; returns
   the player's result, or -1 for a disabled effect. */
int CSeBank_Play(CSeBank *self, int se)
{
    if (self->enabled[se]) {
        self->bank = 1;
        return CSePlayer_PlayByHandle(self->player, self->bank, CSeBank_GetVoiceForEffect(self, se), self->masterVolume);
    }
    return -1;
}

/* @from 0x093448
   Forwards to the player. */
int CSeBank_StopChannel(CSeBank *self, int i)
{
    return CSePlayer_StopChannel(self->player, i);
}

/* @from 0x093464
   Stops the player. */
int CSeBank_StopAll(CSeBank *self)
{
    return CSePlayer_StopAll(self->player);
}

/* @from 0x093480
   Forwards to the player. */
int CSeBank_SetChannelVolume(CSeBank *self, int i, float volume)
{
    return CSePlayer_SetChannelVolume(self->player, i, volume);
}

/* @from 0x09349c
   Forwards to the player. */
int CSeBank_IsChannelFree(CSeBank *self, int i)
{
    return CSePlayer_IsChannelFree(self->player, i);
}

/* @from 0x0934b8
   Enables one effect. */
void CSeBank_EnableEffect(CSeBank *self, int se)
{
    self->enabled[se] = 1;
}

/* @from 0x0934c8
   Disables one effect. */
void CSeBank_DisableEffect(CSeBank *self, int se)
{
    self->enabled[se] = 0;
}

/* @from 0x0934d4
   Enables every effect. */
void CSeBank_EnableAll(CSeBank *self)
{
    int i;
    for (i = 0; i < 11; i++)
        self->enabled[i] = 1;
}

/* @from 0x0934f8
   Disables every effect. */
void CSeBank_DisableAll(CSeBank *self)
{
    int i;
    for (i = 0; i < 11; i++)
        self->enabled[i] = 0;
}

/* @from 0x093518
   Sets the bank's volume and passes it to the player. */
void CSeBank_SetVolume(CSeBank *self, float volume)
{
    self->masterVolume = volume;
    CSePlayer_SetAllVolume(self->player, volume);
}

/* @from 0x093538
   Returns the bank's volume. */
float CSeBank_GetVolume(CSeBank *self)
{
    return self->masterVolume;
}

/* @from 0x093540
   Maps an effect number to the voice that plays it; unknown effects use
   voice 8. */
int CSeBank_GetVoiceForEffect(CSeBank *self, int se)
{
    int v;
    switch (se) {
    case 0: v = 3; break;
    case 1: v = 4; break;
    case 2: v = 0; break;
    case 3: v = 6; break;
    case 4: v = 10; break;
    case 5: v = 7; break;
    case 6: v = 8; break;
    case 7: v = 5; break;
    case 8: v = 9; break;
    case 9: v = 2; break;
    case 10: v = 1; break;
    default: v = 8; break;
    }
    return v;
}

