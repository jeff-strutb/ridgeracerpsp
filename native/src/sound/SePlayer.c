/* The sound effect player: sixteen channels taken in turn, each holding a sound it started. */
#include <stdio.h>

#include "sound/SePlayer.h"
#include "sound/Sound.h"

CSePlayer g_sePlayer;

/* @from 0x0f6534 0x0f6550
   Sets the player up. */
void CSePlayer_InitObject(CSePlayer *self)
{
    CSePlayer_Init(self);
}

/* @from 0x0f656c 0x0f6588
   Resets the player. */
void CSePlayer_Fini(CSePlayer *self)
{
    CSePlayer_Reset(self);
}

/* @from 0x0f65a4
   Returns the player instance. */
CSePlayer *GetSePlayer(void)
{
    return &g_sePlayer;
}

/* @from 0x0f65b0
   Clears the player (no bank, full volume) and its sixteen channels. Returns 1. */
int CSePlayer_Init(CSePlayer *self)
{
    self->loads = -1;
    self->word4 = 0;
    self->word8 = 0;
    self->setToOne12 = 1.0f;
    self->cleared16 = 0;
    self->cleared20 = 0;
    for (int i = 0; i < 16; i++)
        CSound_ClearBankInfo(&g_sound, &self->ch[i]);
    self->last = 0;
    return 1;
}

/* @from 0x0f6638
   Clears the player (no bank, full volume). Returns 1. */
int CSePlayer_Reset(CSePlayer *self)
{
    self->loads = -1;
    self->word4 = 0;
    self->word8 = 0;
    self->setToOne12 = 1.0f;
    self->cleared16 = 0;
    self->cleared20 = 0;
    return 1;
}

/* @from 0x0f6664
   Loads the sound bank "Sound/<name>" into the sound system, counts the load
   and returns the bank's handle. */
uint16_t CSePlayer_LoadBank(CSePlayer *self, const char *name)
{
    uint16_t h = 0;
    char buf[64];

    snprintf(buf, sizeof buf, "Sound/%s", name);
    CSound_LoadBank(&g_sound, buf, 0, &h);
    self->loads++;
    return h;
}

/* @from 0x0f66cc
   Releases a bank from the sound system and counts it off. */
void CSePlayer_ReleaseBank(CSePlayer *self)
{
    CSound_PopBank(&g_sound);
    self->loads--;
}

/* @from 0x0f6704
   Sets a value nobody reads. Returns 1. */
int CSePlayer_SetPlayerWord4(CSePlayer *self, int v)
{
    self->word4 = v;
    return 1;
}

/* @from 0x0f6710
   Sets a value nobody reads. Returns 1. */
int CSePlayer_SetPlayerWord8(CSePlayer *self, int v)
{
    self->word8 = v;
    return 1;
}

/* @from 0x0f671c
   Plays sound snd of bank on the next free channel at the given volume and remembers the
   channel. Returns the channel, or -1 when none is free. */
int CSePlayer_PlayByHandle(CSePlayer *self, int bank, int snd, float vol)
{
    int i = CSePlayer_FindFreeChannel(self);
    if (i != -1) {
        nuSoundKeySetOnHandle(bank, snd, 0, 0, &self->ch[i], vol);
        self->last = i;
        return i;
    }
    return -1;
}

/* @from 0x0f67c0
   The same with the bank given by its name. */
int CSePlayer_PlayByName(CSePlayer *self, int bank, int snd, float vol)
{
    int i = CSePlayer_FindFreeChannel(self);
    if (i != -1) {
        nuSoundKeySetOnID(bank, snd, 0, 0, &self->ch[i], vol);
        self->last = i;
        return i;
    }
    return -1;
}

/* @from 0x0f6864
   Stops channel i. Returns 1. */
int CSePlayer_StopChannel(CSePlayer *self, int i)
{
    if (i >= 0 && i < 16)
        nuSoundKeyOff(&self->ch[i]);
    return 1;
}

/* @from 0x0f6894
   Stops every channel. Returns 1. */
int CSePlayer_StopAll(CSePlayer *self)
{
    for (int i = 0; i < 16; i++)
        if (i >= 0 && i < 16)
        nuSoundKeyOff(&self->ch[i]);
    return 1;
}

/* @from 0x0f68d8
   Sets channel i's volume. */
int CSePlayer_SetChannelVolume(CSePlayer *self, int i, float vol)
{
    if (i < 0 || i >= 16)
        return NUSOUND_BAD_HANDLE;
    return nuSoundSetVol(&self->ch[i], vol);
}

/* @from 0x0f6904
   Sets every channel's volume. */
void CSePlayer_SetAllVolume(CSePlayer *self, float vol)
{
    for (int i = 0; i < 16; i++)
        nuSoundSetVol(&self->ch[i], vol);
}

/* @from 0x0f6954
   Returns 1 when channel i is free (its state is 1, or the not-playing code
   NUSOUND_ERROR). */
int CSePlayer_IsChannelFree(CSePlayer *self, int i)
{
    SoundReq *c;

    if (i < 0 || i >= 16)       /* a sound that never started: the original reads past the channels */
        return 1;
    c = &self->ch[i];
    if (SoundHasEnded(c) == 1 || SoundHasEnded(c) == NUSOUND_ERROR)
        return 1;
    return 0;
}

/* @from 0x0f69b8
   Returns the first sound bank whose status is not 3 (not loaded). */
int FindUnreadySoundBank(void)
{
    uint16_t state = 0;
    for (int i = 0;; i++) {
        NuSoundGetBankStatus(i, &state);
        if (state != 3)
            return i;
    }
}

/* @from 0x0f6a08
   Finds a free channel, starting after the last one used and wrapping round.
   Returns it, or -1 when all sixteen are busy. */
int CSePlayer_FindFreeChannel(CSePlayer *self)
{
    int k = self->last;
    for (int n = 0; n < 16; n++) {
        k++;
        if (k >= 16)
            k = 0;
        if (CSePlayer_IsChannelFree(self, k))
            return k;
    }
    return -1;
}

/* @from 0x0f6a7c
   Counts the channels whose state is 0. */
int CSePlayer_CountPlaying(CSePlayer *self)
{
    int n = 0;
    for (int i = 0; i < 16; i++)
        n += SoundHasEnded(&self->ch[i]) == 0;
    return n;
}

