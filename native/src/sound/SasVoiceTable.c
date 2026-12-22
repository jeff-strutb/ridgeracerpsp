/* The voice table: the state of the 32 sound voices and of 8 extra ones, and three masks of voices
   waiting for a pitch change, a key on and a key off. One global instance (g_sasVoices), used
   through the plain functions at the end of the file. Each frame the update walks the voices: a
   starting voice times out after 120 frames, a playing voice has its volumes recomputed from its
   two buses and moved at most 256 a frame towards them, and an ending voice is released. */
#include <stdlib.h>

#include "rr/rr_audio.h"
#include "sound/NuSound.h"
#include "sound/SasVoice.h"
#include "sound/SasVoiceTable.h"
#include "sound/SoundBus.h"
#include "sound/VoiceGroups.h"

CSasVoices *g_sasVoices;

/* @from 0x10c948
   Clears the masks and every voice. */
void CSasVoices_ClearVoices(CSasVoices *self)
{
    int i;

    self->pitchMask = 0;
    self->onMask = 0;
    self->endMask = 0;
    for (i = 0; i < 32; i++) {
        self->voice[i].state = 0;
        self->voice[i].age = 0;
        self->voice[i].unk_08 = 0;
        self->voice[i].bus = 0;
        self->voice[i].curve = 0;
        self->voice[i].bus0 = 0;
        self->voice[i].bus1 = 0;
        self->voice[i].send = 0;
        self->voice[i].unk_0e = 0;
        self->voice[i].flagBit2 = 0;
        self->voice[i].unk_10 = 0;
        self->voice[i].unk_14 = 0;
        self->voice[i].volBase = 0;
        self->voice[i].rate = 0;
        self->voice[i].vol = 0;
        self->voice[i].pan = 0;
        self->voice[i].pitch = 0;
        self->voice[i].gain = 0;
        self->voice[i].setVol = 0;
        self->voice[i].setPan = 0;
        self->voice[i].setPitch = 0;
        self->voice[i].level = 0;
        self->voice[i].pan2 = 0;
        self->voice[i].sasPitch = 0;
        self->voice[i].last[0] = 0;
        self->voice[i].last[1] = 0;
        self->voice[i].last[2] = 0;
        self->voice[i].last[3] = 0;
    }
    for (i = 0; i < 8; i++) {
        self->ext[i].state = 0;
        self->ext[i].age = 0;
    }
}

/* @from 0x10c9fc
   Nothing. */
void CSasVoices_TermVoices(CSasVoices *self)
{
}

/* @from 0x10ca04
   The per frame voice update. */
int CSasVoices_UpdateVoices(CSasVoices *self)
{
    int i;

    for (i = 0; i < 32; i++) {
        SasVoice *v = &self->voice[i];

        switch (v->state) {
        case SAS_FREE:
            v->age = 0;
            break;
        case SAS_STARTING:
            if (++v->age >= 120)
                v->state = 0;
            break;
        case SAS_PLAYING: {
            BusMix a, b;
            int l, r, sl, sr;
            float s;

            MixBusChain(v->bus0, &a);
            v->level = CurveLevel(v->curve, rr_f2i(a.vol * v->gain * (v->setVol * v->vol + v->volBase) * 255.0f)) << 4;
            MixBusChain(v->bus1, &b);
            if (b.n == 1 && b.bus[0] == 1)
                s = b.vol * v->send / 127.0f;
            else
                s = 0.0f;
            PanGains(v->pan + v->setPan + a.pan - 64, &l, &r);
            l = l * v->level / 256;
            r = r * v->level / 256;
            sl = rr_f2i(l * s);
            sr = rr_f2i(r * s);
            if (l - v->last[0] > 256)
                l = v->last[0] + 256;
            else if (v->last[0] - l > 256)
                l = v->last[0] - 256;
            if (r - v->last[1] > 256)
                r = v->last[1] + 256;
            else if (v->last[1] - r > 256)
                r = v->last[1] - 256;
            if (sl - v->last[2] > 256)
                sl = v->last[2] + 256;
            else if (v->last[2] - sl > 256)
                sl = v->last[2] - 256;
            if (sr - v->last[3] > 256)
                sr = v->last[3] + 256;
            else if (v->last[3] - sr > 256)
                sr = v->last[3] - 256;
            if (l > 4096)
                l = 4096;
            if (r > 4096)
                r = 4096;
            if (sl > 4096)
                sl = 4096;
            if (sr > 4096)
                sr = 4096;
            aud_voice_volume(i, l, r, sl, sr);
            v->last[0] = l;
            v->last[1] = r;
            v->last[2] = sl;
            v->last[3] = sr;
            v->age++;
            break;
        }
        case SAS_ENDING:
            FreeGroupVoice(i);
            v->age = 0;
            v->state = 0;
            v->key = 0;
            break;
        }
    }
    return 0;
}

/* @from 0x10cd34
   Returns voice ch, of the extra voices when a is set. */
SasVoice *CSasVoices_GetVoice(CSasVoices *self, int a, int ch)
{
    if (a)
        return &self->ext[ch];
    return &self->voice[ch];
}

/* @from 0x10cd5c
   Returns the voice playing this key. */
int CSasVoices_FindVoiceByKey(CSasVoices *self, int a, int key)
{
    int i;

    if (a == 0) {
        for (i = 0; i < 32; i++)
            if (self->voice[i].key == key)
                return i;
    }
    return NUSOUND_ERROR;
}

/* @from 0x10cd98
   Returns a free voice (one of the first 29, or of the extra voices when a is
   1). */
int CSasVoices_FindFreeVoice(CSasVoices *self, int a)
{
    uint32_t i;

    if (a == 0) {
        for (i = 0; i < 29; i++)
            if (self->voice[i].state == 0)
                return i;
    }
    if (a == 1) {
        for (i = 0; i < 8; i++)
            if (self->ext[i].state == 0)
                return i;
    }
    return NUSOUND_NO_VOICE;
}

/* @from 0x10ce10
   Moves each starting voice that is sounding to playing, and each playing
   voice that has stopped sounding to ending. */
void CSasVoices_StepVoiceStates(CSasVoices *self, uint32_t endFlags)
{
    uint32_t i;

    for (i = 0; i < 32; i++) {
        if (endFlags & (1u << i)) {
            if (self->voice[i].state == 2)
                self->voice[i].state = 3;
        } else {
            if (self->voice[i].state == 1)
                self->voice[i].state = 2;
        }
    }
}

/* @from 0x10ce80
   Copies every voice's state out. */
void CSasVoices_CopyVoiceStates(CSasVoices *self, uint8_t *out)
{
    int i;

    for (i = 0; i < 32; i++)
        out[i] = self->voice[i].state;
}

/* @from 0x10ceac
   Marks voice ch for a pitch update. */
void CSasVoices_MarkVoicePitch(CSasVoices *self, int ch)
{
    self->pitchMask |= 1u << ch;
}

/* @from 0x10cec4
   Sets the pitch of every marked voice. */
void CSasVoices_SetMarkedVoicePitches(CSasVoices *self)
{
    int i;

    for (i = 0; self->pitchMask; i++) {
        if (self->pitchMask & 1)
            aud_voice_pitch(i, self->voice[i].sasPitch);
        self->pitchMask >>= 1;
    }
}

/* @from 0x10cf38
   Marks voice ch for a key on. */
void CSasVoices_MarkVoiceKeyOn(CSasVoices *self, int ch)
{
    self->onMask |= 1u << ch;
}

/* @from 0x10cf50
   Meant to unmark voice ch for a key on; as written (with ! for ~) it clears
   the whole mask but bit 0. */
void CSasVoices_UnmarkVoiceKeyOn(CSasVoices *self, int ch)
{
    self->onMask &= !(1u << ch);
}

/* @from 0x10cf70
   Keys on every marked voice, all in the same grain: the two voices of the music must not part. */
void CSasVoices_KeyOnVoices(CSasVoices *self)
{
    aud_voices_key_on(self->onMask);
    self->onMask = 0;
}

/* @from 0x10cfd4
   Marks voice ch for a key off. */
void CSasVoices_MarkVoiceKeyOff(CSasVoices *self, int ch)
{
    self->endMask |= 1u << ch;
}

/* @from 0x10cfec
   Keys off every marked voice that is playing; starting voices stay marked for
   the next check. */
void CSasVoices_KeyOffVoices(CSasVoices *self)
{
    uint32_t keep = 0;
    int i;

    for (i = 0; self->endMask; i++) {
        if (self->endMask & 1) {
            if (self->voice[i].state == 2)
                aud_voice_key_off(i);
            else if (self->voice[i].state == 1)
                keep |= 1u << i;
        }
        self->endMask >>= 1;
    }
    self->endMask = keep;
}

/* @from 0x10d0a4
   Creates the voice table. */
void CreateSasVoices(void)
{
    g_sasVoices = calloc(1, sizeof *g_sasVoices);
    CSasVoices_ClearVoices(g_sasVoices);
}

/* @from 0x10d0d0
   Clears the voice table. */
void ClearSasVoices(void)
{
    CSasVoices_ClearVoices(g_sasVoices);
}

/* @from 0x10d0f4
   Deletes the voice table. */
void DeleteSasVoices(void)
{
    CSasVoices_TermVoices(g_sasVoices);
    free(g_sasVoices);
    g_sasVoices = NULL;
}

/* @from 0x10d140
   The per frame voice update. */
int UpdateSasVoices(void)
{
    return CSasVoices_UpdateVoices(g_sasVoices);
}

/* @from 0x10d160
   Returns voice ch, of the extra voices when a is set. */
SasVoice *GetSasVoice(int ext, int ch)
{
    return CSasVoices_GetVoice(g_sasVoices, ext, ch);
}

/* @from 0x10d18c
   Returns the voice playing this key. */
int FindSasVoiceByKey(int ext, int key)
{
    return CSasVoices_FindVoiceByKey(g_sasVoices, ext, key);
}

/* @from 0x10d1b8
   Returns a free voice. */
int FindFreeSasVoice(int ext)
{
    return CSasVoices_FindFreeVoice(g_sasVoices, ext);
}

/* @from 0x10d1dc
   Copies every voice's state out. */
void CopySasVoiceStates(uint8_t *out)
{
    CSasVoices_CopyVoiceStates(g_sasVoices, out);
}

/* @from 0x10d204
   Advances the voice states from what is sounding. */
void StepSasVoiceStates(uint32_t endFlags)
{
    CSasVoices_StepVoiceStates(g_sasVoices, endFlags);
}

/* @from 0x10d228
   Marks voice ch for a pitch update. */
void MarkSasVoicePitch(int ch)
{
    CSasVoices_MarkVoicePitch(g_sasVoices, ch);
}

/* @from 0x10d250
   Sets the pitch of every marked voice. */
void SetMarkedPitches(void)
{
    CSasVoices_SetMarkedVoicePitches(g_sasVoices);
}

/* @from 0x10d274
   Marks voice ch for a key on. */
void MarkSasVoiceKeyOn(int ch)
{
    CSasVoices_MarkVoiceKeyOn(g_sasVoices, ch);
}

/* @from 0x10d29c
   Takes voice ch off the key on list (as CSasVoices_UnmarkVoiceKeyOn does it). */
void UnmarkSasVoiceKeyOn(int ch)
{
    CSasVoices_UnmarkVoiceKeyOn(g_sasVoices, ch);
}

/* @from 0x10d2c4
   Keys on every marked voice. */
void KeyOnMarkedVoices(void)
{
    CSasVoices_KeyOnVoices(g_sasVoices);
}

/* @from 0x10d2e8
   Marks voice ch for a key off. */
void MarkSasVoiceKeyOff(int ch)
{
    CSasVoices_MarkVoiceKeyOff(g_sasVoices, ch);
}

/* @from 0x10d310
   Keys off every marked voice that is playing. */
void KeyOffMarkedVoices(void)
{
    CSasVoices_KeyOffVoices(g_sasVoices);
}
