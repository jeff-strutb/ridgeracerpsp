/* The interface of the 3D sounds: starts sounds at a place through the 3D sound object, which gives the
   volume by the distance a sound starts with and then follows it. A sound too far away to hear is not
   started. */
#include "sound/SasVoice.h"
#include "sound/Sound3D.h"

C3DSound *g_sound3D;

/* @from 0x113644
   Creates the 3D sound object and sets it up. */
void CreateSound3D(void)
{
    static C3DSound sound3D;

    g_sound3D = &sound3D;
    C3DSound_SetUp(g_sound3D);
}

/* @from 0x113670
   Deletes the 3D sound object. */
int DeleteSound3D(void)
{
    g_sound3D = 0;
    return 0;
}

/* @from 0x1136b4
   Starts sound idx of the bank named name at a position. */
int Sound3DKeyOnPlain(uint16_t name, uint16_t idx, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    int id = FindBankByName(name);
    uint16_t bank = id;
    float d;

    if (id < 0)
        return id;
    if (!IsBank3D(bank))
        return NUSOUND_ERROR;
    d = C3DSound_Attenuation(g_sound3D, pos, bank, idx);
    if (d < 0.01f)
        return SOUND3D_TOO_FAR;
    StartTone(bank, idx, 0, 0, r, 0, 1.0f, -1, d);
    C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
    C3DSound_SetToneParams(g_sound3D, r->ch, bank, idx);
    return 0;
}

/* @from 0x1137cc
   Starts sound idx of the bank named name at a position with start settings
   and a volume. */
int Sound3DKeyOn(uint16_t name, uint16_t idx, int16_t pan, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    int id = FindBankByName(name);
    uint16_t bank = id;
    float d;

    if (id < 0)
        return id;
    if (!IsBank3D(bank))
        return NUSOUND_ERROR;
    d = C3DSound_Attenuation(g_sound3D, pos, bank, idx);
    if (d < 0.01f)
        return SOUND3D_TOO_FAR;
    StartTone(bank, idx, pan, pitch, r, 0, vol, -1, d);
    C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
    C3DSound_SetToneParams(g_sound3D, r->ch, bank, idx);
    return 0;
}

/* @from 0x113908
   Starts sound idx of a bank at a position. */
int Sound3DKeyOnHandlePlain(uint16_t bank, uint16_t idx, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    float d;

    if (!IsBank3D(bank))
        return NUSOUND_ERROR;
    d = C3DSound_Attenuation(g_sound3D, pos, bank, idx);
    if (d < 0.01f)
        return SOUND3D_TOO_FAR;
    StartTone(bank, idx, 0, 0, r, 0, 1.0f, -1, d);
    C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
    C3DSound_SetToneParams(g_sound3D, r->ch, bank, idx);
    return 0;
}

/* @from 0x113a10
   Starts sound idx of a bank at a position with start settings and a volume. */
int Sound3DKeyOnHandle(uint16_t bank, uint16_t idx, int16_t pan, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    float d;

    if (!IsBank3D(bank))
        return NUSOUND_ERROR;
    d = C3DSound_Attenuation(g_sound3D, pos, bank, idx);
    if (d < 0.01f)
        return SOUND3D_TOO_FAR;
    StartTone(bank, idx, pan, pitch, r, 0, vol, -1, d);
    C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
    C3DSound_SetToneParams(g_sound3D, r->ch, bank, idx);
    return 0;
}

/* @from 0x113b3c
   Starts sound idx of the bank named name at a position on a bus. */
int Sound3DKeyOnBusPlain(uint16_t name, uint16_t idx, int8_t bus, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    int id = FindBankByName(name);
    uint16_t bank = id;
    float d;

    if (id < 0)
        return id;
    if (!IsBank3D(bank))
        return NUSOUND_ERROR;
    d = C3DSound_Attenuation(g_sound3D, pos, bank, idx);
    if (d < 0.01f)
        return SOUND3D_TOO_FAR;
    StartTone(bank, idx, 0, 0, r, 0, 1.0f, bus, d);
    C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
    C3DSound_SetToneParams(g_sound3D, r->ch, bank, idx);
    return 0;
}

/* @from 0x113c60
   Starts sound idx of the bank named name at a position on a bus with start
   settings and a volume. */
int Sound3DKeyOnBus(uint16_t name, uint16_t idx, int8_t bus, int16_t pan, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    int id = FindBankByName(name);
    uint16_t bank = id;
    float d;

    if (id < 0)
        return id;
    if (!IsBank3D(bank))
        return NUSOUND_ERROR;
    d = C3DSound_Attenuation(g_sound3D, pos, bank, idx);
    if (d < 0.01f)
        return SOUND3D_TOO_FAR;
    StartTone(bank, idx, pan, pitch, r, 0, vol, bus, d);
    C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
    C3DSound_SetToneParams(g_sound3D, r->ch, bank, idx);
    return 0;
}

/* @from 0x113dac
   Starts sound idx of a bank at a position on a bus. */
int Sound3DKeyOnBusHandlePlain(uint16_t bank, uint16_t idx, int8_t bus, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    float d;

    if (!IsBank3D(bank))
        return NUSOUND_ERROR;
    d = C3DSound_Attenuation(g_sound3D, pos, bank, idx);
    if (d < 0.01f)
        return SOUND3D_TOO_FAR;
    StartTone(bank, idx, 0, 0, r, 0, 1.0f, bus, d);
    C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
    C3DSound_SetToneParams(g_sound3D, r->ch, bank, idx);
    return 0;
}

/* @from 0x113ec0
   Starts sound idx of a bank at a position on a bus with start settings and a
   volume. */
int Sound3DKeyOnBusHandle(uint16_t bank, uint16_t idx, int8_t bus, int16_t pan, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    float d;

    if (!IsBank3D(bank))
        return NUSOUND_ERROR;
    d = C3DSound_Attenuation(g_sound3D, pos, bank, idx);
    if (d < 0.01f)
        return SOUND3D_TOO_FAR;
    StartTone(bank, idx, pan, pitch, r, 0, vol, bus, d);
    C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
    C3DSound_SetToneParams(g_sound3D, r->ch, bank, idx);
    return 0;
}

/* @from 0x113ff8
   Moves playing sound r to a new position. */
int Sound3DMove(const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    if ((uint32_t)r->ch < 32) {
        C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
        return 0;
    }
    return NUSOUND_ERROR;
}

/* @from 0x114048
   Sets playing sound r's volume and pitch and moves it to a new
   position. */
int Sound3DUpdate(int unused, int16_t pitch, float vol, const Vec4 *pos, const Vec4 *vel, const Vec4 *x, SoundReq *r)
{
    if ((uint32_t)r->ch < 32) {
        nuSoundSetVol(r, vol);
        C3DSound_SetPitch(g_sound3D, r->ch, pitch);
        C3DSound_PlaceVoice(g_sound3D, r, pos, vel, x);
        return 0;
    }
    return NUSOUND_ERROR;
}

/* @from 0x1140f4
   Stops sound r. */
int Sound3DKeyOff(SoundReq *r)
{
    nuSoundKeyOff(r);
    return 0;
}

/* @from 0x114114
   Sets where the listener is, how it moves, which way it looks and its up direction. */
int Sound3DSetListener(const Vec4 *pos, const Vec4 *vel, const Vec4 *move, const Vec4 *up)
{
    C3DSound_SetListener(g_sound3D, pos, vel, move, up);
    return 0;
}

/* @from 0x114154
   Sets how strong the Doppler effect is. */
int Sound3DSetDopplerScale(float v)
{
    g_sound3D->dopplerScale = v;
    return 0;
}

/* @from 0x114168
   Does nothing and returns 0. */
int Sound3DEmptyCall(void)
{
    return 0;
}

/* @from 0x114170
   The same. */
int Sound3DSetDopplerScale2(float v)
{
    g_sound3D->dopplerScale = v;
    return 0;
}

/* @from 0x114184
   Loads a sound bank and gives the 3D sound object the 3D parameters that
   stand behind the bank's tones. */
int Sound3DLoadBank(BankHeader *bank, const BankData *data, uint16_t *id)
{
    int r = NuSoundLoadBank(bank, data, id);

    /* the original goes on without looking */
    if (r)
        return r;
    C3DSound_SetBankParams(g_sound3D, bank->count, *id, BankHeader_Params3D(bank));
    return 0;
}

/* @from 0x1141e8
   Takes the last bank away with its 3D parameters. */
void Sound3DReleaseLastBank(void)
{
    C3DSound_FreeLastParams(g_sound3D);
    NuSoundReleaseLastBank();
}

/* @from 0x114210
   Moves the 3D sounds on by ms milliseconds. */
int Sound3DStep(int ms)
{
    return C3DSound_Step(g_sound3D, ms);
}
