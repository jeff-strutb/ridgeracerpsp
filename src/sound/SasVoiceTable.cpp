/* The SAS voice table (retail 0x10c948 to 0x10d334): the state of the 32 SAS voices and of
   8 extra voices, and three masks of voices waiting for a pitch update, a key off and a
   key-off check. One global instance (g_sasVoices), used through the plain functions at the
   end of the file. Each frame the update walks the voices: a starting voice (state 1) times
   out after 120 frames, a playing voice (state 2) has its send levels recomputed from its
   two buses and moved at most 256 a frame towards them, and an ending voice (state 3) is
   released. Errors: 0x80000000 for an unknown key, 0x80000012 when no voice is free. */

/* A bus mix (0x10dfcc). */
struct BusMix {
    float vol;
    short pan;
    unsigned short n;
    char fx[32];
    char bus[32];
};

extern "C" {
int MixBusChain(short id, BusMix *m);
int CurveLevel(int t, int level);
void PanGains(int pan, int *l, int *r);
void FreeGroupVoice(int ch);
int SasSetKeyOn(int ch);
int SasSetKeyOff(int ch);
int SasSetVolume(int ch, int l, int r, int sl, int sr);
int SasSetPitch(int ch, int pitch);
unsigned int SasGetEndFlag(void);
}

/* A voice (76 bytes). */
struct SasVoice {
    unsigned char state;    /* 0 free, 1 starting, 2 playing, 3 ending */
    int age;
    unsigned char b8;
    unsigned char group;
    unsigned char curve;
    unsigned char busA;
    unsigned char busB;
    unsigned char send;
    unsigned char b14;
    unsigned char b15;
    int i16;
    int i20;
    float base;
    short s28;
    int key;
    float vol;
    short pan;
    short s42;
    float gain;
    int i48;
    float mod;
    short pan2;
    short s58;
    short last[4];
    short level;
    short s70;
    unsigned short pitch;
};

class CSasVoices {
public:
    SasVoice voice[32];
    SasVoice ext[8];
    unsigned int pitchMask;
    unsigned int offMask;
    unsigned int endMask;

    ~CSasVoices() {}
    void ClearVoices();
    void TermVoices();
    int UpdateVoices();
    SasVoice *GetVoice(int a, int ch);
    int FindVoiceByKey(int a, int key);
    int FindFreeVoice(int a);
    void StepVoiceStates();
    void CopyVoiceStates(char *out);
    void MarkVoicePitch(int ch);
    void SetMarkedVoicePitches();
    void MarkVoiceKeyOn(int ch);
    void UnmarkVoiceKeyOn(int ch);
    void KeyOnVoices();
    void MarkVoiceKeyOff(int ch);
    void KeyOffVoices();
};

CSasVoices *g_sasVoices;

/* @implements 0x10c948 us _ZN10CSasVoices11ClearVoicesEv
   WHAT IT DOES: Clears the masks and every voice. */
void CSasVoices::ClearVoices()
{
    int i;

    pitchMask = 0;
    offMask = 0;
    endMask = 0;
    for (i = 0; i < 32; i++) {
        voice[i].state = 0;
        voice[i].age = 0;
        voice[i].b8 = 0;
        voice[i].group = 0;
        voice[i].curve = 0;
        voice[i].busA = 0;
        voice[i].busB = 0;
        voice[i].send = 0;
        voice[i].b14 = 0;
        voice[i].b15 = 0;
        voice[i].i16 = 0;
        voice[i].i20 = 0;
        voice[i].base = 0;
        voice[i].s28 = 0;
        voice[i].vol = 0;
        voice[i].pan = 0;
        voice[i].s42 = 0;
        voice[i].gain = 0;
        voice[i].mod = 0;
        voice[i].pan2 = 0;
        voice[i].s58 = 0;
        voice[i].level = 0;
        voice[i].s70 = 0;
        voice[i].pitch = 0;
        voice[i].last[0] = 0;
        voice[i].last[1] = 0;
        voice[i].last[2] = 0;
        voice[i].last[3] = 0;
    }
    for (i = 0; i < 8; i++) {
        ext[i].state = 0;
        ext[i].age = 0;
    }
}

/* @implements 0x10c9fc us _ZN10CSasVoices10TermVoicesEv
   WHAT IT DOES: Nothing. */
void CSasVoices::TermVoices()
{
}

/* @implements 0x10ca04 us _ZN10CSasVoices12UpdateVoicesEv
   WHAT IT DOES: The per frame voice update. */
int CSasVoices::UpdateVoices()
{
    int i;

    for (i = 0; i < 32; i++) {
        SasVoice *v = &voice[i];

        switch (v->state) {
        case 0:
            v->age = 0;
            break;
        case 1:
            if (++v->age >= 120)
                v->state = 0;
            break;
        case 2: {
            BusMix a, b;
            int l, r, sl, sr;
            float s;

            MixBusChain(v->busA, &a);
            v->level = CurveLevel(v->curve, (int)(a.vol * v->gain * (v->mod * v->vol + v->base) * 255.0f)) << 4;
            MixBusChain(v->busB, &b);
            if (b.n == 1 && b.bus[0] == 1)
                s = b.vol * v->send / 127.0f;
            else
                s = 0.0f;
            PanGains(v->pan + v->pan2 + a.pan - 64, &l, &r);
            l = l * v->level / 256;
            r = r * v->level / 256;
            sl = (int)(l * s);
            sr = (int)(r * s);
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
            SasSetVolume(i, l, r, sl, sr);
            v->last[0] = l;
            v->last[1] = r;
            v->last[2] = sl;
            v->last[3] = sr;
            v->age++;
            break;
        }
        case 3:
            FreeGroupVoice(i);
            v->age = 0;
            v->state = 0;
            v->key = 0;
            break;
        }
    }
    return 0;
}

/* @implements 0x10cd34 us _ZN10CSasVoices8GetVoiceEii
   WHAT IT DOES: Returns voice ch, of the extra voices when a is set. */
SasVoice *CSasVoices::GetVoice(int a, int ch)
{
    if (a)
        return &ext[ch];
    return &voice[ch];
}

/* @implements 0x10cd5c us _ZN10CSasVoices14FindVoiceByKeyEii
   WHAT IT DOES: Returns the voice playing this key. */
int CSasVoices::FindVoiceByKey(int a, int key)
{
    int i;

    if (a == 0) {
        for (i = 0; i < 32; i++)
            if (voice[i].key == key)
                return i;
    }
    return 0x80000000;
}

/* @implements 0x10cd98 us _ZN10CSasVoices13FindFreeVoiceEi
   WHAT IT DOES: Returns a free voice (one of the first 29, or of the extra voices when a is
   1). */
int CSasVoices::FindFreeVoice(int a)
{
    unsigned int i;

    if (a == 0) {
        for (i = 0; i < 29; i++)
            if (voice[i].state == 0)
                return i;
    }
    if (a == 1) {
        for (i = 0; i < 8; i++)
            if (ext[i].state == 0)
                return i;
    }
    return 0x80000012;
}

/* @implements 0x10ce10 us _ZN10CSasVoices15StepVoiceStatesEv
   WHAT IT DOES: Moves each starting voice that is sounding to playing, and each playing
   voice that has stopped sounding to ending. */
void CSasVoices::StepVoiceStates()
{
    unsigned int m = SasGetEndFlag();
    unsigned int i;

    for (i = 0; i < 32; i++) {
        if (m & (1 << i)) {
            if (voice[i].state == 2)
                voice[i].state = 3;
        } else {
            if (voice[i].state == 1)
                voice[i].state = 2;
        }
    }
}

/* @implements 0x10ce80 us _ZN10CSasVoices15CopyVoiceStatesEPc
   WHAT IT DOES: Copies every voice's state out. */
void CSasVoices::CopyVoiceStates(char *out)
{
    int i;

    for (i = 0; i < 32; i++)
        out[i] = voice[i].state;
}

/* @implements 0x10ceac us _ZN10CSasVoices14MarkVoicePitchEi
   WHAT IT DOES: Marks voice ch for a pitch update. */
void CSasVoices::MarkVoicePitch(int ch)
{
    pitchMask |= 1 << ch;
}

/* @implements 0x10cec4 us _ZN10CSasVoices21SetMarkedVoicePitchesEv
   WHAT IT DOES: Sets the pitch of every marked voice. */
void CSasVoices::SetMarkedVoicePitches()
{
    int i;

    for (i = 0; pitchMask; i++) {
        if (pitchMask & 1)
            SasSetPitch(i, voice[i].pitch);
        pitchMask >>= 1;
    }
}

/* @implements 0x10cf38 us _ZN10CSasVoices14MarkVoiceKeyOnEi
   WHAT IT DOES: Marks voice ch for a key off. */
void CSasVoices::MarkVoiceKeyOn(int ch)
{
    offMask |= 1 << ch;
}

/* @implements 0x10cf50 us _ZN10CSasVoices16UnmarkVoiceKeyOnEi
   WHAT IT DOES: Meant to unmark voice ch for a key off; as written (with ! for ~) it clears
   the whole mask but bit 0. */
void CSasVoices::UnmarkVoiceKeyOn(int ch)
{
    offMask &= !(1 << ch);
}

/* @implements 0x10cf70 us _ZN10CSasVoices11KeyOnVoicesEv
   WHAT IT DOES: Keys off every marked voice. */
void CSasVoices::KeyOnVoices()
{
    int i;

    for (i = 0; offMask; i++) {
        if (offMask & 1)
            SasSetKeyOn(i);
        offMask >>= 1;
    }
}

/* @implements 0x10cfd4 us _ZN10CSasVoices15MarkVoiceKeyOffEi
   WHAT IT DOES: Marks voice ch for a key-off check. */
void CSasVoices::MarkVoiceKeyOff(int ch)
{
    endMask |= 1 << ch;
}

/* @implements 0x10cfec us _ZN10CSasVoices12KeyOffVoicesEv
   WHAT IT DOES: Keys off every marked voice that is playing; starting voices stay marked for
   the next check. */
void CSasVoices::KeyOffVoices()
{
    unsigned int keep = 0;
    int i;

    for (i = 0; endMask; i++) {
        if (endMask & 1) {
            if (voice[i].state == 2)
                SasSetKeyOff(i);
            else if (voice[i].state == 1)
                keep |= 1 << i;
        }
        endMask >>= 1;
    }
    endMask = keep;
}

extern "C" {
/* @implements 0x10d0a4 us CreateSasVoices
   WHAT IT DOES: Creates the voice table. */
void CreateSasVoices(void)
{
    g_sasVoices = new CSasVoices;
    g_sasVoices->ClearVoices();
}

/* @implements 0x10d0d0 us ClearSasVoices
   WHAT IT DOES: Clears the voice table. */
void ClearSasVoices(void)
{
    g_sasVoices->ClearVoices();
}

/* @implements 0x10d0f4 us DeleteSasVoices
   WHAT IT DOES: Deletes the voice table. */
void DeleteSasVoices(void)
{
    g_sasVoices->TermVoices();
    delete g_sasVoices;
    g_sasVoices = 0;
}

/* @implements 0x10d140 us UpdateSasVoices
   WHAT IT DOES: The per frame voice update. */
int UpdateSasVoices(void)
{
    return g_sasVoices->UpdateVoices();
}

/* @implements 0x10d160 us GetSasVoice
   WHAT IT DOES: Returns voice ch, of the extra voices when a is set. */
SasVoice *GetSasVoice(int a, int ch)
{
    return g_sasVoices->GetVoice(a, ch);
}

/* @implements 0x10d18c us FindSasVoiceByKey
   WHAT IT DOES: Returns the voice playing this key. */
int FindSasVoiceByKey(int a, int key)
{
    return g_sasVoices->FindVoiceByKey(a, key);
}

/* @implements 0x10d1b8 us FindFreeSasVoice
   WHAT IT DOES: Returns a free voice. */
int FindFreeSasVoice(int a)
{
    return g_sasVoices->FindFreeVoice(a);
}

/* @implements 0x10d1dc us CopySasVoiceStates
   WHAT IT DOES: Copies every voice's state out. */
void CopySasVoiceStates(char *out)
{
    g_sasVoices->CopyVoiceStates(out);
}

/* @implements 0x10d204 us StepSasVoiceStates
   WHAT IT DOES: Advances the voice states from what is sounding. */
void StepSasVoiceStates(void)
{
    g_sasVoices->StepVoiceStates();
}

/* @implements 0x10d228 us MarkSasVoicePitch
   WHAT IT DOES: Marks voice ch for a pitch update. */
void MarkSasVoicePitch(int ch)
{
    g_sasVoices->MarkVoicePitch(ch);
}

/* @implements 0x10d250 us SetMarkedPitches
   WHAT IT DOES: Sets the pitch of every marked voice. */
void SetMarkedPitches(void)
{
    g_sasVoices->SetMarkedVoicePitches();
}

/* @implements 0x10d274 us MarkSasVoiceKeyOn
   WHAT IT DOES: Marks voice ch for a key off. */
void MarkSasVoiceKeyOn(int ch)
{
    g_sasVoices->MarkVoiceKeyOn(ch);
}

/* @implements 0x10d29c us UnmarkSasVoiceKeyOn
   WHAT IT DOES: Unmarks voice ch for a key off (see 0x10cf50). */
void UnmarkSasVoiceKeyOn(int ch)
{
    g_sasVoices->UnmarkVoiceKeyOn(ch);
}

/* @implements 0x10d2c4 us KeyOnMarkedVoices
   WHAT IT DOES: Keys off every marked voice. */
void KeyOnMarkedVoices(void)
{
    g_sasVoices->KeyOnVoices();
}

/* @implements 0x10d2e8 us MarkSasVoiceKeyOff
   WHAT IT DOES: Marks voice ch for a key-off check. */
void MarkSasVoiceKeyOff(int ch)
{
    g_sasVoices->MarkVoiceKeyOff(ch);
}

/* @implements 0x10d310 us KeyOffMarkedVoices
   WHAT IT DOES: Keys off every marked voice that is playing. */
void KeyOffMarkedVoices(void)
{
    g_sasVoices->KeyOffVoices();
}
}
