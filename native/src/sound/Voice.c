/* A sound somebody holds on to: the library's calls for one sound with their errors turned into -1. */
#include "sound/SasVoice.h"
#include "sound/Voice.h"

/* @from 0x0fa284 0x0fa28c
   Makes an idle voice. */
void CVoice_Init(CVoice *self)
{
    self->base.key = 0;
}

/* @from 0x0fa294
   Keys on the tone of a packed bank and tone key. Returns -1 on an error. */
int CVoice_KeyOn(CVoice *self, uint32_t key)
{
    int r = nuSoundKeyOnID(key >> 16, key, &self->base);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa2e8
   Keys on a tone of a bank given by id. Returns -1 on an error. */
int CVoice_KeyOnID(CVoice *self, uint16_t bank, uint16_t tone)
{
    int r = nuSoundKeyOnID(bank, tone, &self->base);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa354
   Keys on a tone of a bank given by handle. Returns -1 on an error. */
int CVoice_KeyOnHandle(CVoice *self, uint16_t bank, uint16_t tone)
{
    int r = nuSoundKeyOnHandle(bank, tone, &self->base);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa3c0
   Keys on a tone of a bank given by id at a volume. Returns -1 on an error. */
int CVoice_KeyOnIDVol(CVoice *self, uint16_t bank, uint16_t tone, float vol)
{
    int r = nuSoundKeySetOnID(bank, tone, 0, 0, &self->base, vol);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa458
   Keys the voice off. Returns -1 on an error. */
int CVoice_KeyOff(CVoice *self)
{
    return nuSoundKeyOff(&self->base) < 0 ? -1 : 0;
}

/* @from 0x0fa47c
   Sets the voice's volume. Returns -1 on an error. */
int CVoice_SetVol(CVoice *self, float vol)
{
    int r = nuSoundSetVol(&self->base, vol);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa4c0
   Sets the voice's pan. Returns -1 on an error. */
int CVoice_SetPan(CVoice *self, int16_t pan)
{
    int r = nuSoundSetPan(pan, &self->base);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa510
   Sets the voice's pitch. Returns -1 on an error. */
int CVoice_SetPitch(CVoice *self, int16_t pitch)
{
    int r = nuSoundSetPitch(pitch, &self->base);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa560
   Sets the voice's volume, pan and pitch together. Returns -1 on an error. */
int CVoice_SetVolPanPitch(CVoice *self, int16_t pan, int16_t pitch, float vol)
{
    int r = nuSoundSetVolPanPitch(&self->base, pan, pitch, vol);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa5a8
   Fades the voice. Returns -1 on an error. */
int CVoice_Fade(CVoice *self, int time, float vol)
{
    int r = nuSoundFade(time, &self->base, vol);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa5f4
   Fades the voice out and keys it off. Returns -1 on an error. */
int CVoice_FadeKeyOff(CVoice *self, int time)
{
    int r = nuSoundFadeKeyOff(time, &self->base);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa640
   Keys on a tone of a bank given by id, fading in to a volume. Returns -1 on
   an error. */
int CVoice_FadeKeyOnID(CVoice *self, uint16_t bank, uint16_t tone, int time, float vol)
{
    int r = nuSoundFadeKeyOnID(bank, tone, time, &self->base, vol);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa6d4
   Tells whether the voice has finished (an error counts as finished). */
int CVoice_IsFinished(CVoice *self)
{
    return SoundHasEnded(&self->base) != 0;
}

/* @from 0x0fa724
   Pauses every voice. Returns -1 on an error. */
int CVoiceMgr_SetPauseOn(void)
{
    int r = nuSoundSetPauseMode(1);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa768
   Resumes every voice. Returns -1 on an error. */
int CVoiceMgr_SetPauseOff(void)
{
    int r = nuSoundSetPauseMode(0);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x0fa7ac
   Keys off every voice. Returns -1 on an error. */
int CVoiceMgr_KeyOffAll(void)
{
    int r = nuSoundKeyAllOff();
    if (r < 0)
        return -1;
    return 0;
}
