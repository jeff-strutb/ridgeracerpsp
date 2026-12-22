/* The voice player: starts sound table entries on voices with their random pitch, pan and volume
   variations, bus mix and send levels, fades a playing sound's volume over a number of ticks, and
   keeps the pan and level tables. Sounds that cannot start yet go to the delay queue.

   The voices themselves are mixed by the platform (rr/rr_audio.h), in grains of 256 samples; what
   the original's output thread did after each grain happens here for every grain mixed since the
   last frame. */
#include <math.h>

#include "rr/rr_audio.h"
#include "sound/SasVoice.h"
#include "sound/SasVoiceTable.h"
#include "sound/SoundBus.h"
#include "sound/SoundDelayQueue.h"
#include "sound/SoundMath.h"
#include "sound/VoiceGroups.h"

Fade g_soundFades[32];
int32_t g_samplesPlayed;
uint32_t g_soundRandomState;
int32_t g_soundOutputMode;
int32_t g_nextSoundKey = 1;             /* next request key */

/* 64 blocks of silence, for voices with nothing to play. */
static const int16_t g_silentSamples[64 * 28];

/* A request handle that names a voice. */
static inline int Valid(SoundReq *r)
{
    return r && r->ch < 32;
}

/* @from 0x10ed74
   Fades sound r's volume to a target over n ticks. */
int nuSoundFade(int n, SoundReq *r, float target)
{
    return FadeSoundTo(n, r, target);
}

/* @from 0x10ed90
   Starts a sound with a fade in over n ticks. */
int nuSoundFadeKeyOnID(uint16_t bank, uint16_t idx, int n, SoundReq *r, float vol)
{
    return FadeInSound(bank, idx, n, r, vol);
}

/* @from 0x10edb0
   Starts a sound with pan a and pitch b and a fade in. */
int SoundFadeKeySetOnID(uint16_t bank, uint16_t idx, int16_t a, int16_t b, float vol, int n, SoundReq *r)
{
    return FadeInSoundSet(bank, idx, a, b, vol, n, r);
}

/* @from 0x10edd8
   Starts a sound the second way with a fade in. */
int SoundFadeKeyOnHandle(uint16_t bank, uint16_t idx, int n, SoundReq *r, float vol)
{
    return FadeInSoundHandle(bank, idx, n, r, vol);
}

/* @from 0x10edf8
   Starts a sound the second way with pan a and pitch b and a fade in. */
int SoundFadeKeySetOnHandle(uint16_t bank, uint16_t idx, int16_t a, int16_t b, float vol, int n, SoundReq *r)
{
    return FadeInSoundHandleSet(bank, idx, a, b, vol, n, r);
}

/* @from 0x10ee20
   Fades sound r out over n ticks. */
int nuSoundFadeKeyOff(int n, SoundReq *r)
{
    return FadeOutSound(n, r);
}

/* @from 0x10ee3c
   Cancels sound r's fade. */
int SoundFadeCancel(SoundReq *r)
{
    return CancelSoundFade(r);
}

/* @from 0x10ee58
   Advances the fades by dt ticks. */
void StepSoundFades(int dt)
{
    AdvanceFades(dt);
}

/* @from 0x10ee74
   Fades sound r's volume from where it is to a target over n ticks. */
int FadeSoundTo(int n, SoundReq *r, float target)
{
    if (!Valid(r))
        return NUSOUND_BAD_HANDLE;
    g_soundFades[r->ch].step = (target - SoundVolume(r)) / (float)n;
    g_soundFades[r->ch].count = n;
    g_soundFades[r->ch].req = r;
    g_soundFades[r->ch].stop = 0;
    return 0;
}

/* @from 0x10ef34
   Starts a sound and fades it in from silence to vol over n ticks;
   with n 0 it starts at vol. NUSOUND_ERROR for a negative n. */
int FadeInSound(uint16_t bank, uint16_t idx, int n, SoundReq *r, float vol)
{
    int ret;

    if (n < 0)
        return NUSOUND_ERROR;
    if (n == 0) {
        ret = nuSoundKeySetOnID(bank, idx, 0, 0, r, vol);
        g_soundFades[r->ch].step = vol;
    } else {
        ret = nuSoundKeySetOnID(bank, idx, 0, 0, r, 0.0f);
        g_soundFades[r->ch].step = vol / (float)n;
    }
    g_soundFades[r->ch].count = n;
    g_soundFades[r->ch].req = r;
    g_soundFades[r->ch].stop = 0;
    return ret;
}

/* @from 0x10f018
   Starts a sound with pan a and pitch b silent and fades it in to vol
   over n ticks. */
int FadeInSoundSet(uint16_t bank, uint16_t idx, int16_t a, int16_t b, float vol, int n, SoundReq *r)
{
    int ret = nuSoundKeySetOnID(bank, idx, a, b, r, 0.0f);

    g_soundFades[r->ch].step = vol / (float)n;
    g_soundFades[r->ch].count = n;
    g_soundFades[r->ch].req = r;
    g_soundFades[r->ch].stop = 0;
    return ret;
}

/* @from 0x10f0a8
   Starts a sound the second way silent and fades it in to vol over
   n ticks. */
int FadeInSoundHandle(uint16_t bank, uint16_t idx, int n, SoundReq *r, float vol)
{
    int ret = nuSoundKeySetOnHandle(bank, idx, 0, 0, r, 0.0f);

    g_soundFades[r->ch].step = vol / (float)n;
    g_soundFades[r->ch].count = n;
    g_soundFades[r->ch].req = r;
    g_soundFades[r->ch].stop = 0;
    return ret;
}

/* @from 0x10f138
   Starts a sound the second way with pan a and pitch b and fades its
   volume by vol / n per tick over n ticks. */
int FadeInSoundHandleSet(uint16_t bank, uint16_t idx, int16_t a, int16_t b, float vol, int n, SoundReq *r)
{
    int ret = nuSoundKeySetOnHandle(bank, idx, a, b, r, vol);

    g_soundFades[r->ch].step = vol / (float)n;
    g_soundFades[r->ch].count = n;
    g_soundFades[r->ch].req = r;
    g_soundFades[r->ch].stop = 0;
    return ret;
}

/* @from 0x10f1c4
   Fades sound r out to silence over n ticks and stops it at the end; a sound
   that is already silent is stopped at once. */
int FadeOutSound(int n, SoundReq *r)
{
    float step;

    if (!Valid(r))
        return NUSOUND_BAD_HANDLE;
    step = -SoundVolume(r) / (float)n;
    g_soundFades[r->ch].step = step;
    if (step >= 0.0f) {
        nuSoundKeyOff(r);
        return 0;
    }
    g_soundFades[r->ch].count = n;
    g_soundFades[r->ch].req = r;
    g_soundFades[r->ch].stop = 1;
    return 0;
}

/* @from 0x10f288
   Cancels sound r's fade. */
int CancelSoundFade(SoundReq *r)
{
    int ret = NUSOUND_BAD_HANDLE;

    if (r && r->ch < 32) {
        g_soundFades[r->ch].step = 0;
        g_soundFades[r->ch].count = 0;
        g_soundFades[r->ch].stop = 0;
        ret = 0;
    }
    return ret;
}

/* @from 0x10f2d4
   Steps every running fade by dt ticks, setting its sound's volume;
   a fade that runs out stops its sound if it was a fade out. */
void AdvanceFades(int dt)
{
    Fade *f = g_soundFades;
    int i;

    for (i = 31; i >= 0; i--, f++) {
        if (f->count > 0 && f->req) {
            nuSoundSetVol(f->req, f->req->vol + f->step * (float)dt);
            f->count -= dt;
            if (f->count <= 0 && f->stop)
                nuSoundKeyOff(f->req);
        }
    }
}

/* @from 0x10f378
   Starts the voice player: the mixer, the reverb and the voice table. */
int StartSasSystem(void)
{
    aud_init();
    ApplyFirstBusFx();
    CreateSasVoices();
    return 0;
}

/* @from 0x10f470
   Stops the voice player: every voice falls silent. The mixer goes on, for whoever else plays. */
void StopSasSystem(void)
{
    int i;

    for (i = 0; i < AUD_VOICES; i++)
        aud_voice_stop(i);
}

/* @from 0x10f4c4
   What follows each grain the mixer has played: the voice states move on by what was sounding
   then, and the samples are counted. */
static void FollowGrains(void)
{
    uint32_t flags[64];
    int i, n;

    while ((n = aud_grains(flags, RR_COUNT(flags))) > 0) {
        for (i = 0; i < n; i++)
            StepSasVoiceStates(flags[i]);
        g_samplesPlayed += n * AUD_GRAIN;
    }
}

/* @from 0x10f5ac
   The per-frame sound update: applies bus 1's effect when it changed, updates the voices, and
   returns the last step's result when negative, else 0. */
int StepSasSystem(void)
{
    int r;

    FollowGrains();
    if (TakeBusDirty(1))
        ApplyFxSlot(1);
    SetMarkedPitches();
    KeyOnMarkedVoices();
    KeyOffMarkedVoices();
    r = UpdateSasVoices();
    return r < 0 ? r : 0;
}

/* @from 0x10f608
   Stops voice ch and returns 0. */
int StopSasVoice(int ch)
{
    MarkSasVoiceKeyOff(ch);
    return 0;
}

/* @from 0x10f628
   Fills a sound request from the sound table entry and the start settings. */
void FillSoundRequest(SoundReq *r, int ch, int bank, uint16_t idx, float vol, int16_t a, int16_t b)
{
    BankTone *e = GetBankTone(bank, idx);

    r->idx = idx;
    r->bank = bank;
    r->ch = ch;
    r->entryWord10 = e->word10;
    r->vol = vol;
    r->pan = a;
    r->pitch = b;
    r->delay = e->delay;
    r->bus = e->bus0;
    r->flagBit2 = (e->flags >> 2) & 1;
}

/* @from 0x10f6e0
   Fills a sound request and gives it the next request key, which
   wraps from 0x7fffffff to 1. */
void FillNewSoundRequest(SoundReq *r, int ch, int bank, uint16_t idx, float vol, int16_t a, int16_t b)
{
    FillSoundRequest(r, ch, bank, idx, vol, a, b);
    r->key = g_nextSoundKey;
    g_nextSoundKey++;
    if (g_nextSoundKey == 0x7fffffff)
        g_nextSoundKey = 1;
}

/* @from 0x10f73c
   Draws the random variations a sound table entry asks for: pitch, volume and
   pan each either both ways, down only or up only within the entry's range. */
void DrawToneVariations(BankTone *e, int *vol, int16_t *pan, int16_t *pitch)
{
    if (e->rnd & 3) switch (e->rnd & 3) {
    case 1:
        *pitch = NuSoundRandom() % (e->pitchRange * 2) - e->pitchRange;
        break;
    case 2:
        *pitch = -(NuSoundRandom() % e->pitchRange);
        break;
    case 3:
        *pitch = NuSoundRandom() % e->pitchRange;
        break;
    }
    if (e->rnd & 0x0c) switch ((e->rnd & 0x0c) >> 2) {
    case 1:
        *vol = NuSoundRandom() % (e->volRange * 2) - e->volRange;
        break;
    case 2:
        *vol = -(NuSoundRandom() % e->volRange);
        break;
    case 3:
        *vol = NuSoundRandom() % e->volRange;
        break;
    }
    if (e->rnd & 0x30) switch ((e->rnd & 0x30) >> 4) {
    case 1:
        *pan = NuSoundRandom() % (e->panRange * 2) - e->panRange;
        break;
    case 2:
        *pan = -(NuSoundRandom() % e->panRange);
        break;
    case 3:
        *pan = NuSoundRandom() % e->panRange;
        break;
    }
}

/* @from 0x10f990
   Reads the sound's voice settings and starts request q on them now. */
int StartToneLink(uint16_t bank, uint16_t idx, int flag, SoundReq *q)
{
    SoundVoice v;

    ReadToneLink(bank, idx, &v);
    return StartLinkedSound(q, &v, flag);
}

/* @from 0x10f9dc
   The pitch ratio for a pitch in cents: 1 at 0, 4 from 2400 up, else
   2 ^ (cents / 1200). */
float PitchRatio(int16_t cents)
{
    if (cents == 0)
        return 1.0f;
    if (cents >= 2400)
        return 4.0f;
    return powf(2.0f, cents / 1200.0f);
}

/* @from 0x10fa38
   Sets voice ch's volume, pan and pitch offset, and its pitch word from
   the base pitch and the offset. */
void SetVoiceVolPanPitch(int ch, int16_t a, int16_t pitch, float vol)
{
    SasVoice *v = GetSasVoice(0, ch);
    float base;

    v->setVol = vol;
    v->setPan = a;
    v->setPitch = pitch;
    base = v->rate;
    v->sasPitch = (int)(base * PitchRatio(pitch + v->pitch));
    MarkSasVoicePitch(ch);
}

/* @from 0x10fae0
   Sets voice ch's volume. */
void SetVoiceVolume(int ch, float vol)
{
    GetSasVoice(0, ch)->setVol = vol;
}

/* @from 0x10fb10
   Sets voice ch's pan. */
void SetVoicePan(int ch, int16_t a)
{
    GetSasVoice(0, ch)->setPan = a;
}

/* @from 0x10fb44
   Sets voice ch's pitch offset and recomputes its pitch word. */
void SetVoicePitch(int ch, int16_t pitch)
{
    SasVoice *v = GetSasVoice(0, ch);
    float base;

    v->setPitch = pitch;
    base = v->rate;
    base = base * v->pitchScale;
    v->sasPitch = (uint32_t)(base * PitchRatio(pitch + v->pitch));
    MarkSasVoicePitch(ch);
}

/* @from 0x10fc04
   Sets voice ch's pitch scale and recomputes its pitch word. */
void SetVoicePitchScale(int ch, float scale)
{
    SasVoice *v = GetSasVoice(0, ch);
    float base;

    v->pitchScale = scale;
    base = v->rate;
    v->sasPitch = (uint32_t)(base * scale * PitchRatio(v->pitch + v->setPitch));
    MarkSasVoicePitch(ch);
}

/* @from 0x10fcbc
   Resets the voice states and sets up all 31 SAS voices silent on the shared
   1 KB buffer. */
void ResetSasVoices(void)
{
    int i;

    ClearSasVoices();
    for (i = 0; i < 31; i++) {
        aud_voice_pcm(i, g_silentSamples, RR_COUNT(g_silentSamples), -1, 0);
        aud_voice_adsr_simple(i, 255, 8134);
        aud_voice_volume(i, 0, 0, 0, 0);
        aud_voice_pitch(i, 4096);
        aud_voice_key_on(i);
    }
}

/* @from 0x10fd4c
   Starts a sound table entry on a free voice. A sound outside its volume
   range or failing its chance is rejected; one with a delay is queued; otherwise the voice
   gets the entry's settings with their random variations, the volume and pan of its two
   buses, its level, pan and send levels and its pitch, and is keyed on. Returns 0 or an
   error. */
int StartTone(uint16_t bank, uint16_t idx, int16_t a, int16_t b, SoundReq *q, int mode, float vol, int bus, float gain)
{
    BusMix mixA, mixB;
    int16_t pan, pitch;
    int tmp;
    int dvol;
    int l, r;
    BankTone *e = GetBankTone(bank, idx);
    int ch = FindFreeSasVoice(0);
    int res;
    int queued;
    int sr, sl;
    int g;
    float x;
    SasVoice *v;

    if (ch >= 0) {
        if (e == 0)
            return NUSOUND_ERROR;
        if (!((e->maxVol != 1.0f && e->maxVol < vol) || (e->minVol != 0.0f && vol < e->minVol))) {
            if (NuSoundRandom() % 100 < e->chance) {
                if (bus == -1)
                    bus = e->bus;
                res = FindGroupSlot(e->priority, &tmp, bus);
                if (res >= 0) {
                    pitch = 0;
                    pan = 0;
                    dvol = 0;
                    if (e->rnd)
                        DrawToneVariations(e, &dvol, &pan, &pitch);
                    if (mode == 1) {
                        int key = q->key;
                        int delay = q->delay;
                        FillNewSoundRequest(q, ch, bank, idx, vol, a, b);
                        q->key = key;
                        q->delay = delay;
                    } else {
                        FillNewSoundRequest(q, ch, bank, idx, vol, a, b);
                    }
                    queued = QueueDelayedSound(q);
                    if (queued != NUSOUND_ERROR)
                        return 0;

                    v = GetSasVoice(0, ch);
                    v->vol = (e->vol + dvol) / 127.0f;
                    v->pan = e->pan + pan;
                    v->pitch = e->pitch + pitch;
                    v->bus0 = e->bus0;
                    v->bus1 = e->bus1;
                    v->send = e->send;
                    v->flagBit2 = (e->flags >> 2) & 1;
                    v->age = 0;
                    v->curve = e->curve;
                    v->setPan = a;
                    v->setPitch = b;
                    v->volBase = e->volBase;
                    v->gain = gain;
                    v->pitchScale = 1.0f;
                    v->rate = e->rate;
                    v->setVol = vol;
                    v->bus = bus;
                    if ((res = MixBusChain(e->bus0, &mixA)) >= 0 && (res = MixBusChain(e->bus1, &mixB)) >= 0) {
                        x = v->rate;
                        v->sasPitch = (uint32_t)(x * PitchRatio(b + v->pitch));
                        v->pan2 = a + v->pan + mixA.pan - 64;
                        sr = 0;
                        sl = 0;
                        g = CurveLevel(e->curve, rr_f2i(mixA.vol * v->gain * (vol * v->vol + v->volBase) * 255.0f)) << 4;
                        PanGains(v->pan2, &l, &r);
                        l = l * g / 256;
                        r = r * g / 256;
                        if ((uint8_t)(e->bus1 - 1) < 2) {
                            sl = (float)l * mixB.vol * e->send / 127.0f;
                            sr = (float)r * mixB.vol * e->send / 127.0f;
                        }
                        v->last[0] = l;
                        v->last[1] = r;
                        v->last[2] = sl;
                        v->last[3] = sr;
                        if (e->sample)
                            aud_voice_pcm(ch, e->sample->pcm, e->sample->frames, e->sample->loopStart, e->sample->loopEnd);
                        aud_voice_adsr_simple(ch, e->adsr1, e->adsr2);
                        aud_voice_volume(ch, l, r, sl, sr);
                        aud_voice_pitch(ch, v->sasPitch);
                        v->state = SAS_STARTING;
                        v->key = q->key;
                        MarkSasVoiceKeyOn(ch);
                        PutGroupVoice(e->priority, tmp, bus, ch);
                        StartToneLink(bank, idx, 1, q);
                        return 0;
                    } else {
                        StartToneLink(bank, idx, 0, q);
                        return res;
                    }
                } else {
                    FillSoundRequest(q, ch, bank, idx, vol, a, b);
                    StartToneLink(bank, idx, 0, q);
                    return res;
                }
            } else {
                FillSoundRequest(q, ch, bank, idx, vol, a, b);
                StartToneLink(bank, idx, 0, q);
                return NUSOUND_CHANCE;
            }
        } else {
            FillSoundRequest(q, ch, bank, idx, vol, a, b);
            StartToneLink(bank, idx, 0, q);
            return NUSOUND_OUT_OF_RANGE;
        }
    } else {
        FillSoundRequest(q, ch, bank, idx, vol, a, b);
        StartToneLink(bank, idx, 0, q);
        return ch;
    }
}

/* @from 0x110364
   The sound code's random number generator: a linear congruential step,
   returning 15 bits. */
uint32_t NuSoundRandom(void)
{
    g_soundRandomState = g_soundRandomState * 0x0696542d + 12345;
    return (g_soundRandomState >> 16) & 0x7fff;
}

/* @from 0x110390
   Copies sound (bank, idx)'s length into request r; NUSOUND_BAD_BANK or NUSOUND_BAD_TONE for a bad
   bank or index. */
int ReadToneDelay(uint16_t bank, uint16_t idx, SoundReq *r)
{
    if (IsBankSlotFree(bank) == NUSOUND_BAD_BANK)
        return NUSOUND_BAD_BANK;
    if (!(idx < BankToneCount(bank)))
        return NUSOUND_BAD_TONE;
    r->delay = GetBankTone(bank, idx)->delay;
    return 0;
}

/* @from 0x11041c
   Reads sound (bank, idx)'s voice settings; NUSOUND_BAD_BANK or NUSOUND_BAD_TONE for a bad bank or
   index. */
int ReadToneLink(uint16_t bank, uint16_t idx, SoundVoice *v)
{
    if (IsBankSlotFree(bank) == NUSOUND_BAD_BANK)
        return NUSOUND_BAD_BANK;
    if (!(idx < BankToneCount(bank)))
        return NUSOUND_BAD_TONE;
    if (GetBankTone(bank, idx)->linkIdx == -1)
        v->id = -1;
    else
        v->id = GetBankTone(bank, idx)->linkIdx;
    v->kind = GetBankTone(bank, idx)->linkKind;
    v->delay = GetBankTone(bank, idx)->delay;
    return 0;
}

/* @from 0x1104ec
   Starts request r's sound now at its volume and settings;
   NUSOUND_BAD_BANK or NUSOUND_BAD_TONE for a bad bank or index. */
int StartRequestedTone(uint16_t bank, uint16_t idx, SoundReq *r)
{
    if (IsBankSlotFree(bank) == NUSOUND_BAD_BANK)
        return NUSOUND_BAD_BANK;
    if (!(idx < BankToneCount(bank)))
        return NUSOUND_BAD_TONE;
    int16_t a = r->pan;
    int16_t b = r->pitch;
    float vol = r->vol;
    StartTone(bank, idx, a, b, r, 1, vol, -1, 1.0f);
    return 0;
}

/* @from 0x1105dc
   Wraps a pan into -127 to 127 by steps of 255. */
int WrapPan(int pan)
{
    if (pan < -127)
        pan = WrapPan(pan + 255);
    if (pan > 127)
        pan = WrapPan(pan - 255);
    return pan;
}

/* @from 0x110630
   Looks a level up in curve table t: 0 below 0, 255 from 256 up. */
int CurveLevel(int t, int level)
{
    if (level < 0)
        return 0;
    if (level >= 256)
        return 255;
    return g_levelCurves[t][255 - level];
}

/* @from 0x110664
   The left and right gains for a pan from the pan table, wrapping the pan into
   range first. */
void PanGains(int pan, int *l, int *r)
{
    int i, j;

    if (pan < -127 || pan > 127)
        pan = WrapPan(pan);
    if (pan >= 0) {
        j = pan;
        i = 127 - pan;
    } else {
        j = -pan;
        i = pan + 127;
    }
    *l = g_panTable[i];
    *r = g_panTable[j];
}

/* @from 0x1106ec
   Loads curve table t from 256 bytes. */
int LoadLevelCurve(const uint8_t *src, int t)
{
    memcpy(g_levelCurves[t], src, 256);
    return 0;
}

/* @from 0x110778
   Keeps the output mode. */
void SetSoundOutputMode(int x)
{
    g_soundOutputMode = x;
}

/* @from 0x110784
   The output mode. */
int GetSoundOutputMode(void)
{
    return g_soundOutputMode;
}
