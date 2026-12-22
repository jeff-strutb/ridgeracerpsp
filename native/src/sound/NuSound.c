/* The sound library's C interface: setting the sound system up, its update once a frame and its
   pause, the master volume, and the key on calls that start tones by bank name or bank number, with
   or without start settings, a volume and a bus. The voice handle functions read and change a
   playing sound's volume, pan and pitch, stop it and tell whether it still plays. */
#include "sound/NuSound.h"
#include "sound/RadioData.h"
#include "sound/SasVoice.h"
#include "sound/SasVoiceTable.h"
#include "sound/SoundBank.h"
#include "sound/SoundBus.h"
#include "sound/SoundDelayQueue.h"
#include "sound/StreamChannels.h"
#include "sound/VoiceGroups.h"

int32_t g_soundPaused;

/* @from 0x10bd70
   Whether slot i (under 6) of a script entry's speakers is this one. */
int RadioSpeakerMatches(int8_t speaker, uint32_t i, const struct DiscRadioEnt *p)
{
    return i < 6 && p && p->spk[i] == speaker;
}

/* @from 0x10bd9c
   Returns -1. */
int SoundUnavailable(void)
{
    return -1;
}

/* @from 0x10bda4
   Returns 1 (the region). */
int GetRegion(void)
{
    return 1;
}

/* @from 0x10bdac
   Returns the product code string. */
const char *GetProductCode(void)
{
    return g_productCode;
}

/* @from 0x10bdb8
   Sets up the sound system with a sound memory size (at most 8 MB) and a
   configuration: the configuration, the bank list, the voice player, the output, the
   memory and 64 delay queue entries. */
int StartNuSound(uint32_t size, const void *config)
{
    int r;

    if (size > 0x800000)
        return NUSOUND_ERROR;
    r = ParseMixerConfig(config);
    if (r)
        return r;
    r = InitBuses();
    if (r)
        return r;
    r = StartSasSystem();
    if (r)
        return r;
    CreateVoiceGroups();
    CreateBankList(size);
    OpenDelayQueue(64);
    return 0;
}

/* @from 0x10be40
   Ends the sound system. */
int EndNuSound(void)
{
    CloseDelayQueue();
    DelayQueueNothing();
    EndDiscStreams();
    DeleteBankList();
    StopSasSystem();
    return 0;
}

/* @from 0x10be80
   Advances the sound system by t milliseconds: the bus fades, the voices, the streams,
   and the delayed starts (which stand while the sound is paused). Returns a negative error or 0. */
int StepNuSound(int t)
{
    int r = StepBusFades(t);

    if (r < 0)
        return r;
    StepSoundFades(t);
    r = StepSasSystem();
    if (r < 0)
        return r;
    StepStreamFade(t);
    r = StepDiscStream();
    if (r < 0)
        return r;
    StepStreamChannels();
    if (g_soundPaused)
        r = StepDelayQueue(0);
    else
        r = StepDelayQueue(t);
    return r < 0 ? r : 0;
}

/* @from 0x10bf04
   Sets the pause flag. */
int nuSoundSetPauseMode(int pause)
{
    g_soundPaused = pause;
    return 0;
}

/* @from 0x10bf14
   Returns 0. */
int NuSoundEmptyCall1(void)
{
    return 0;
}

/* @from 0x10bf1c
   Sets the output mode (0 or 1). */
int NuSoundSetOutputMode(int16_t mode)
{
    switch (mode) {
    case 0:
        SetSoundOutputMode(0);
        return 0;
    case 1:
        SetSoundOutputMode(0);
        return 0;
    }
    return NUSOUND_ERROR;
}

/* @from 0x10bf58
   The output mode. */
int16_t NuSoundGetOutputMode(void)
{
    return GetSoundOutputMode();
}

/* @from 0x10bf78
   Sets the master volume (not negative); a negative volume is refused. */
int NuSoundSetMasterVolume(float vol)
{
    if (vol < 0.0f)
        return NUSOUND_NEGATIVE_VOLUME;
    SetBusPanVolume(0, GetBusPan(0), vol);
    return 0;
}

/* @from 0x10bfd0
   The master volume. */
float NuSoundGetMasterVolume(void)
{
    return GetBusVolume(0);
}

/* @from 0x10bfec
   Returns 0. */
int NuSoundEmptyCall2(void)
{
    return 0;
}

/* @from 0x10bff4
   Returns 0. */
int NuSoundEmptyCall3(void)
{
    return 0;
}

/* @from 0x10bffc
   Returns 0. */
int NuSoundEmptyCall4(void)
{
    return 0;
}

/* @from 0x10c004
   Starts tone of the bank named name. */
int nuSoundKeyOnID(uint16_t name, uint16_t tone, SoundReq *r)
{
    int id = FindBankByName(name);

    if (id < 0)
        return id;
    if (tone >= BankToneCount(id))
        return NUSOUND_BAD_TONE;
    return StartTone((uint16_t)id, tone, 0, 0, r, 0, 1.0f, -1, 1.0f);
}

/* @from 0x10c09c
   Starts tone of the bank named name with start settings and a volume. */
int nuSoundKeySetOnID(uint16_t name, uint16_t tone, int16_t pan, int16_t pitch, SoundReq *r, float vol)
{
    int id = FindBankByName(name);

    if (id < 0)
        return id;
    if (tone >= BankToneCount(id))
        return NUSOUND_BAD_TONE;
    return StartTone((uint16_t)id, tone, pan, pitch, r, 0, vol, -1, 1.0f);
}

/* @from 0x10c158
   Starts tone of a bank. */
int nuSoundKeyOnHandle(uint16_t bank, uint16_t tone, SoundReq *r)
{
    if (IsBankSlotFree(bank) == NUSOUND_BAD_BANK)
        return NUSOUND_BAD_BANK;
    if (tone >= BankToneCount(bank))
        return NUSOUND_BAD_TONE;
    return StartTone(bank, tone, 0, 0, r, 0, 1.0f, -1, 1.0f);
}

/* @from 0x10c1f8
   Starts tone of a bank with start settings and a volume. */
int nuSoundKeySetOnHandle(uint16_t bank, uint16_t tone, int16_t pan, int16_t pitch, SoundReq *r, float vol)
{
    if (IsBankSlotFree(bank) == NUSOUND_BAD_BANK)
        return NUSOUND_BAD_BANK;
    if (tone >= BankToneCount(bank))
        return NUSOUND_BAD_TONE;
    return StartTone(bank, tone, pan, pitch, r, 0, vol, -1, 1.0f);
}

/* @from 0x10c2bc
   Starts tone of the bank named name on a bus. */
int SoundKeyOnBusPlain(uint16_t name, uint16_t tone, int8_t bus, SoundReq *r)
{
    int id = FindBankByName(name);

    if (id < 0)
        return id;
    if (tone >= BankToneCount(id))
        return NUSOUND_BAD_TONE;
    return StartTone((uint16_t)id, tone, 0, 0, r, 0, 1.0f, bus, 1.0f);
}

/* @from 0x10c360
   Starts tone of the bank named name on a bus with start settings and a
   volume. */
int SoundKeyOnBus(uint16_t name, uint16_t tone, int8_t bus, int16_t pan, int16_t pitch, SoundReq *r, float vol)
{
    int id = FindBankByName(name);

    if (id < 0)
        return id;
    if (tone >= BankToneCount(id))
        return NUSOUND_BAD_TONE;
    return StartTone((uint16_t)id, tone, pan, pitch, r, 0, vol, bus, 1.0f);
}

/* @from 0x10c428
   Starts tone of a bank on a bus. */
int SoundKeyOnBusHandlePlain(uint16_t bank, uint16_t tone, int8_t bus, SoundReq *r)
{
    if (IsBankSlotFree(bank) == NUSOUND_BAD_BANK)
        return NUSOUND_BAD_BANK;
    if (tone >= BankToneCount(bank))
        return NUSOUND_BAD_TONE;
    return StartTone(bank, tone, 0, 0, r, 0, 1.0f, bus, 1.0f);
}

/* @from 0x10c4d4
   Starts tone of a bank on a bus with start settings and a volume. */
int SoundKeyOnBusHandle(uint16_t bank, uint16_t tone, int8_t bus, int16_t pan, int16_t pitch, SoundReq *r, float vol)
{
    if (IsBankSlotFree(bank) == NUSOUND_BAD_BANK)
        return NUSOUND_BAD_BANK;
    if (tone >= BankToneCount(bank))
        return NUSOUND_BAD_TONE;
    return StartTone(bank, tone, pan, pitch, r, 0, vol, bus, 1.0f);
}

/* @from 0x10c5a4
   Stops a playing sound: finds its voice by key, keys it off, clears the
   handle and frees the voice. 1 when the handle holds no sound. */
int nuSoundKeyOff(SoundReq *r)
{
    int ch;

    if (!r->key)
        return 1;
    ch = FindSasVoiceByKey(0, r->key);
    if ((uint32_t)ch >= 32)
        return NUSOUND_BAD_HANDLE;
    StopSasVoice(ch);
    DropDelayedSounds(r);
    FreeGroupVoice(ch);
    return 0;
}

/* @from 0x10c624
   Stops voice ch. */
int StopVoice(int8_t ch)
{
    if ((uint8_t)ch < 32) {
        StopVoiceGroup(ch);
        return 0;
    }
    return NUSOUND_ERROR;
}

/* @from 0x10c65c
   Stops all 32 voices. */
int nuSoundKeyAllOff(void)
{
    int i;

    for (i = 0; i < 32; i++)
        StopVoiceGroup(i);
    return 0;
}

/* @from 0x10c698
   A handle's volume (0 for no handle or a bad voice). */
float SoundVolume(SoundReq *r)
{
    float v = 0.0f;

    if (r && r->ch < 32)
        v = r->vol;
    return v;
}

/* @from 0x10c6bc
   A handle's pan. */
int SoundPan(SoundReq *r)
{
    int v = 0;

    if (r && r->ch < 32)
        v = r->pan;
    return v;
}

/* @from 0x10c6dc
   A handle's pitch. */
int SoundPitch(SoundReq *r)
{
    int v = 0;

    if (r && r->ch < 32)
        v = r->pitch;
    return v;
}

/* @from 0x10c6fc
   Sets a playing sound's volume, pan and pitch. */
int nuSoundSetVolPanPitch(SoundReq *r, int16_t pan, int16_t pitch, float vol)
{
    if ((uint32_t)r->ch >= 32)
        return NUSOUND_BAD_HANDLE;
    r->vol = vol;
    r->pan = pan;
    r->pitch = pitch;
    SetVoiceVolPanPitch(r->ch, pan, pitch, vol);
    UpdateDelayedSound(r);
    return 0;
}

/* @from 0x10c764
   Sets a playing sound's volume. */
int nuSoundSetVol(SoundReq *r, float vol)
{
    if ((uint32_t)r->ch >= 32)
        return NUSOUND_BAD_HANDLE;
    r->vol = vol;
    SetVoiceVolume(r->ch, vol);
    UpdateDelayedSound(r);
    return 0;
}

/* @from 0x10c7b4
   Sets a playing sound's pan. */
int nuSoundSetPan(int16_t pan, SoundReq *r)
{
    if ((uint32_t)r->ch >= 32)
        return NUSOUND_BAD_HANDLE;
    r->pan = pan;
    SetVoicePan(r->ch, pan);
    UpdateDelayedSound(r);
    return 0;
}

/* @from 0x10c810
   Sets a playing sound's pitch. */
int nuSoundSetPitch(int16_t pitch, SoundReq *r)
{
    if ((uint32_t)r->ch >= 32)
        return NUSOUND_BAD_HANDLE;
    r->pitch = pitch;
    SetVoicePitch(r->ch, pitch);
    UpdateDelayedSound(r);
    return 0;
}

/* @from 0x10c86c
   0 while the handle's sound still plays, 1 once it has ended. */
int SoundHasEnded(SoundReq *r)
{
    int ch = r->ch;
    SasVoice *v;

    if ((uint32_t)ch >= 32)
        return NUSOUND_ERROR;
    if (!r->key)
        return 1;
    ch = FindSasVoiceByKey(0, r->key);
    if (ch == NUSOUND_ERROR)
        return 1;
    v = GetSasVoice(0, ch);
    if (v->state && v->key)
        return 0;
    return 1;
}

/* @from 0x10c8f4
   Bus ch's first level. */
int BusLevel1(int8_t ch)
{
    return GroupFreeSlots(ch);
}

/* @from 0x10c910
   Bus ch's second level. */
int BusLevel2(int8_t ch)
{
    return GroupVoiceLimit(ch);
}

/* @from 0x10c92c
   The number of voices in use. */
int VoicesInUse(void)
{
    uint8_t state[32];
    int i, n = 0;

    CopySasVoiceStates(state);
    for (i = 0; i < 32; i++)
        n += state[i] != SAS_FREE;
    return n;
}
