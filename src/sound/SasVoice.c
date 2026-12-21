/* The SAS sound voice player (retail 0x10ed74 to 0x110790): starts sound table entries on
   SAS voices with their random pitch, pan and volume variations, bus mix and send levels,
   fades a playing sound's volume over a number of ticks, runs the SasCore output thread with
   its two triple buffers, and keeps the pan and level tables. Sounds that cannot start yet go
   to the delay queue (0x10e788). Errors: 0x8000001a for a bad sound handle, 0x80000010/11
   for a bad bank or index, 0x80000017/18 for a sound rejected by its volume range or its
   chance. */

typedef struct SoundReq {
    int ch;                 /* the voice it plays on */
    unsigned short idx;
    unsigned short bank;
    int key;
    int m12;
    float vol;
    short pan;
    short pad22;
    int delay;
    short pitch;
    short bus;
    int m32;
} SoundReq;

/* A sound table entry (0x10daa4). */
typedef struct SoundEntry {
    unsigned char m0[2];
    unsigned char flags;        /* bit 2: m15/pan */
    signed char bus;
    unsigned char priority;
    unsigned char chance;       /* percent */
    unsigned char rnd;          /* random modes: pitch bits 0-1, volume 2-3, pan 4-5 */
    unsigned char curve;
    short linkIdx;
    unsigned short m10;
    short linkKind;
    short m14;
    unsigned char bus0;
    unsigned char bus1;
    unsigned char send;
    unsigned char m19;
    int delay;
    unsigned short rate;
    unsigned short pitch;
    short pitchRange;
    unsigned char vol;
    signed char volRange;
    signed char pan;
    signed char m33;
    signed char panRange;
    signed char m35;
    float volBase;
    float minVol;
    float maxVol;
    unsigned short adsr1;
    unsigned short adsr2;
    int data;
    int size;
    int start;
} SoundEntry;

/* A SAS voice's state (0x10d160). */
typedef struct SasVoice {
    unsigned char on;
    char m1[3];
    int age;
    char m8;
    unsigned char bus;
    unsigned char curve;
    unsigned char bus0;
    unsigned char bus1;
    unsigned char send;
    char m14;
    unsigned char m15;
    char m16[8];
    float volBase;
    unsigned short rate;
    short pad30;
    int key;
    float vol;
    short pan;
    unsigned short pitch;
    float gain;
    float pitchScale;
    float setVol;
    short setPan;
    short setPitch;
    unsigned short l;
    unsigned short r;
    unsigned short sl;
    unsigned short sr;
    short pad68;
    short pan2;
    unsigned short sasPitch;
} SasVoice;

/* A bus chain mix (0x10dfcc). */
typedef struct BusMix {
    float vol;
    short pan;
    unsigned short n;
    unsigned char fx[32];
    unsigned char bus[32];
} BusMix;

typedef struct SoundVoice {
    int id;
    int kind;
    int delay;
} SoundVoice;

/* A volume fade (16 bytes, 32 of them). */
typedef struct Fade {
    float step;
    int count;
    int stop;               /* stop the sound when the fade ends */
    SoundReq *req;
} Fade;

extern Fade g_soundFades[32];
extern volatile int g_sasRunning;            /* the SasCore thread runs */
extern int g_sasThread;            /* its thread id */
extern int g_sasOutput[2];         /* the two output buffers */
extern int g_samplesPlayed;
extern unsigned int g_soundRandomState;   /* random seed */
extern int g_silentSamples[];
extern int g_nextSoundKey;            /* next request key */
extern unsigned char g_levelCurves[][256];
extern unsigned char g_panTable[];
extern int g_soundOutputMode;

int nuSoundKeySetOnID(unsigned short bank, unsigned short idx, short a, short b, SoundReq *r, float v);
int nuSoundKeySetOnHandle(unsigned short bank, unsigned short idx, short a, short b, SoundReq *r, float v);
int nuSoundKeyOff(SoundReq *r);
float SoundVolume(SoundReq *r);
int nuSoundSetVol(SoundReq *r, float v);
int CreateSasVoices(void);
int ClearSasVoices(void);
int UpdateSasVoices(void);
SasVoice *GetSasVoice(int a, int ch);
int FindFreeSasVoice(int a);
void StepSasVoiceStates(void);
int MarkSasVoicePitch(int ch);
int SetMarkedPitches(void);
int MarkSasVoiceKeyOn(int ch);
int KeyOnMarkedVoices(void);
int MarkSasVoiceKeyOff(int ch);
int KeyOffMarkedVoices(void);
int IsBankSlotFree(unsigned short bank);
unsigned int BankToneCount(unsigned short bank);
SoundEntry *GetBankTone(unsigned short bank, unsigned short idx);
int TakeBusDirty(int i);
int MixBusChain(short id, BusMix *m);
int QueueDelayedSound(SoundReq *r);
int StartLinkedSound(SoundReq *q, SoundVoice *v, int flag);
int FindGroupSlot(int a, int *out, int bus);
int PutGroupVoice(int a, int b, int bus, int ch);
int ApplyFxSlot(unsigned char i);
int ApplyFirstBusFx(void);
int AudioLibInit(void);
int AudioSetDataLength(int a, int b);
int AudioSetConfig(int a, int b);
int AudioOutputPannedBlocking(int a, int b, int c, int d);
int SasSetKeyOn(int ch);
int SasSetVolume(int ch, int l, int r, int sl, int sr);
int SasSetPitch(int ch, int pitch);
int SasSetVoice(int ch, int a, int b, int c);
int SasSetSimpleADSR(int ch, int a, int b);
int SasCoreMix(int a);
int SasInit(void);
int memalign(int align, int size);
float powf(float x, float y);
void free(void *p);
int sceKernelCreateThread(const char *name, int (*entry)(int, void *), int prio, int stack, int attr, void *opt);
int sceKernelStartThread(int id, int len, void *arg);
int sceKernelWaitThreadEnd(int id, void *timeout);
int sceKernelDeleteThread(int id);
int sceKernelExitThread(int status);

int FadeSoundTo(int n, SoundReq *r, float target);
int FadeInSound(unsigned short bank, unsigned short idx, int n, SoundReq *r, float vol);
int FadeInSoundSet(unsigned short bank, unsigned short idx, short a, short b, float vol, int n, SoundReq *r);
int FadeInSoundHandle(unsigned short bank, unsigned short idx, int n, SoundReq *r, float vol);
int FadeInSoundHandleSet(unsigned short bank, unsigned short idx, short a, short b, float vol, int n, SoundReq *r);
int FadeOutSound(int n, SoundReq *r);
int CancelSoundFade(SoundReq *r);
void AdvanceFades(int dt);
int SasCoreThread(int args, void *argp);
unsigned int NuSoundRandom(void);
void FillSoundRequest(SoundReq *r, int ch, int bank, unsigned short idx, float vol, short a, short b);
void FillNewSoundRequest(SoundReq *r, int ch, int bank, unsigned short idx, float vol, short a, short b);
void DrawToneVariations(SoundEntry *e, int *vol, short *pan, short *pitch);
int StartToneLink(unsigned short bank, unsigned short idx, int flag, SoundReq *q);
float PitchRatio(short cents);
int StartTone(unsigned short bank, unsigned short idx, short a, short b, SoundReq *q, int mode, float vol, int bus, float gain);
int ReadToneLink(unsigned short bank, unsigned short idx, SoundVoice *v);
int WrapPan(int pan);
int CurveLevel(int t, int level);
void PanGains(int pan, int *l, int *r);

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* A request handle that names a voice. */
static __inline__ int Valid(SoundReq *r)
{
    return r && r->ch < 32;
}

/* @implements 0x10ed74 us nuSoundFade
   WHAT IT DOES: Fades sound r's volume to a target over n ticks (0x10ee74). */
int nuSoundFade(int n, SoundReq *r, float target)
{
    return FadeSoundTo(n, r, target);
}

/* @implements 0x10ed90 us nuSoundFadeKeyOnID
   WHAT IT DOES: Starts a sound with a fade in over n ticks (0x10ef34). */
int nuSoundFadeKeyOnID(unsigned short bank, unsigned short idx, int n, SoundReq *r, float vol)
{
    return FadeInSound(bank, idx, n, r, vol);
}

/* @implements 0x10edb0 us SoundFadeKeySetOnID
   WHAT IT DOES: Starts a sound with settings a and b and a fade in (0x10f018). */
int SoundFadeKeySetOnID(unsigned short bank, unsigned short idx, short a, short b, float vol, int n, SoundReq *r)
{
    return FadeInSoundSet(bank, idx, a, b, vol, n, r);
}

/* @implements 0x10edd8 us SoundFadeKeyOnHandle
   WHAT IT DOES: Starts a sound the second way with a fade in (0x10f0a8). */
int SoundFadeKeyOnHandle(unsigned short bank, unsigned short idx, int n, SoundReq *r, float vol)
{
    return FadeInSoundHandle(bank, idx, n, r, vol);
}

/* @implements 0x10edf8 us SoundFadeKeySetOnHandle
   WHAT IT DOES: Starts a sound the second way with settings a and b and a fade in
   (0x10f138). */
int SoundFadeKeySetOnHandle(unsigned short bank, unsigned short idx, short a, short b, float vol, int n, SoundReq *r)
{
    return FadeInSoundHandleSet(bank, idx, a, b, vol, n, r);
}

/* @implements 0x10ee20 us nuSoundFadeKeyOff
   WHAT IT DOES: Fades sound r out over n ticks (0x10f1c4). */
int nuSoundFadeKeyOff(int n, SoundReq *r)
{
    return FadeOutSound(n, r);
}

/* @implements 0x10ee3c us SoundFadeCancel
   WHAT IT DOES: Cancels sound r's fade (0x10f288). */
int SoundFadeCancel(SoundReq *r)
{
    return CancelSoundFade(r);
}

/* @implements 0x10ee58 us StepSoundFades
   WHAT IT DOES: Advances the fades by dt ticks (0x10f2d4). */
void StepSoundFades(int dt)
{
    AdvanceFades(dt);
}

/* @draft 0x10ee74 us FadeSoundTo
   WHAT IT DOES: Fades sound r's volume from where it is to a target over n ticks.
   DRAFT: control flow and stores match; retail tests and passes the incoming a1 (beqz a1,
   lw 0(a1), move a0,a1) before r is in s0, keeps the result in a2, and has n in s2 and the
   fade table base in s1 (here the other way round).
   2026-11-16: same allocation cause as FadeOutSound (see there): retail's tests use a short-lived
   copy of r in a1, so ret cannot take a1. Not resolved; no change made. */
int FadeSoundTo(int n, SoundReq *r, float target)
{
    int ret = 0x8000001a;

    if (r) {
        Fade *f = &g_soundFades[r->ch];
        if (r->ch < 32) {
            f->step = (target - SoundVolume(r)) / (float)n;
            g_soundFades[r->ch].count = n;
            g_soundFades[r->ch].req = r;
            g_soundFades[r->ch].stop = 0;
            ret = 0;
        }
    }
    return ret;
}

/* @implements 0x10ef34 us FadeInSound
   WHAT IT DOES: Starts a sound (0x10c09c) and fades it in from silence to vol over n ticks;
   with n 0 it starts at vol. 0x80000000 for a negative n. */
int FadeInSound(unsigned short bank, unsigned short idx, int n, SoundReq *r, float vol)
{
    int ret;

    if (n < 0)
        return 0x80000000;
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

/* @implements 0x10f018 us FadeInSoundSet
   WHAT IT DOES: Starts a sound with settings a and b (0x10c09c) silent and fades it in to vol
   over n ticks. */
int FadeInSoundSet(unsigned short bank, unsigned short idx, short a, short b, float vol, int n, SoundReq *r)
{
    int ret = nuSoundKeySetOnID(bank, idx, a, b, r, 0.0f);

    g_soundFades[r->ch].step = vol / (float)n;
    g_soundFades[r->ch].count = n;
    g_soundFades[r->ch].req = r;
    g_soundFades[r->ch].stop = 0;
    return ret;
}

/* @implements 0x10f0a8 us FadeInSoundHandle
   WHAT IT DOES: Starts a sound the second way (0x10c1f8) silent and fades it in to vol over
   n ticks. */
int FadeInSoundHandle(unsigned short bank, unsigned short idx, int n, SoundReq *r, float vol)
{
    int ret = nuSoundKeySetOnHandle(bank, idx, 0, 0, r, 0.0f);

    g_soundFades[r->ch].step = vol / (float)n;
    g_soundFades[r->ch].count = n;
    g_soundFades[r->ch].req = r;
    g_soundFades[r->ch].stop = 0;
    return ret;
}

/* @implements 0x10f138 us FadeInSoundHandleSet
   WHAT IT DOES: Starts a sound the second way with settings a and b (0x10c1f8) and fades its
   volume by vol / n per tick over n ticks. */
int FadeInSoundHandleSet(unsigned short bank, unsigned short idx, short a, short b, float vol, int n, SoundReq *r)
{
    int ret = nuSoundKeySetOnHandle(bank, idx, a, b, r, vol);

    g_soundFades[r->ch].step = vol / (float)n;
    g_soundFades[r->ch].count = n;
    g_soundFades[r->ch].req = r;
    g_soundFades[r->ch].stop = 0;
    return ret;
}

/* @draft 0x10f1c4 us FadeOutSound
   WHAT IT DOES: Fades sound r out to silence over n ticks and stops it at the end; a sound
   that is already silent is stopped (0x10c5a4) at once.
   DRAFT: 15 words in the head differ: as in 0x10ee74, retail uses the incoming a1 for the
   first tests and the call and keeps the result in a2 (here a1).
   2026-11-16 greg dump: ret (pseudo 184) is allocated second and takes a1 because a1 is dead
   after `s0 = a1`; the tests and the call argument then use s0. In retail ret conflicts with
   a1, so a1 must still be live over the tests: retail has a separate short-lived value for r
   (tests + call argument, given a1) apart from the saved-register r used after the call; with
   a1 taken, ret gets a2 and the table base (allocated later) a1. No source shape that keeps
   such a second pseudo found in this cycle; no change made. */
int FadeOutSound(int n, SoundReq *r)
{
    int ret = 0x8000001a;
    float step;

    if (Valid(r)) {
        step = -SoundVolume(r) / (float)n;
        g_soundFades[r->ch].step = step;
        if (step >= 0.0f) {
            nuSoundKeyOff(r);
            ret = 0;
        } else {
            g_soundFades[r->ch].count = n;
            g_soundFades[r->ch].req = r;
            g_soundFades[r->ch].stop = 1;
            ret = 0;
        }
    }
    return ret;
}

/* @implements 0x10f288 us CancelSoundFade
   WHAT IT DOES: Cancels sound r's fade. */
int CancelSoundFade(SoundReq *r)
{
    int ret = 0x8000001a;

    if (r && r->ch < 32) {
        g_soundFades[r->ch].step = 0;
        g_soundFades[r->ch].count = 0;
        g_soundFades[r->ch].stop = 0;
        ret = 0;
    }
    return ret;
}

/* @implements 0x10f2d4 us AdvanceFades
   WHAT IT DOES: Steps every running fade by dt ticks, setting its sound's volume (0x10c764);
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

/* @implements 0x10f378 us StartSasSystem
   WHAT IT DOES: Starts the SAS sound system: the SAS core and its voices, the two output
   buffers and the SasCore thread. Returns the first failure's code, else 0. */
int StartSasSystem(void)
{
    int r;

    r = AudioLibInit();
    if (r)
        return r;
    AudioSetConfig(0, 0);
    AudioSetDataLength(0, 768);
    AudioSetDataLength(1, 2048);
    AudioSetDataLength(2, 2048);
    r = SasInit();
    if (r)
        return r;
    ApplyFirstBusFx();
    CreateSasVoices();
    g_sasOutput[0] = memalign(64, 3072);
    g_sasOutput[1] = memalign(64, 3072);
    g_sasRunning = 1;
    g_sasThread = sceKernelCreateThread("SasCore thread", SasCoreThread, 16, 0x10000, 0, 0);
    sceKernelStartThread(g_sasThread, 0, 0);
    return 0;
}

/* @implements 0x10f470 us StopSasSystem
   WHAT IT DOES: Stops the SasCore thread, waits for it and frees the output buffers. */
void StopSasSystem(void)
{
    g_sasRunning = 0;
    sceKernelWaitThreadEnd(g_sasThread, 0);
    sceKernelDeleteThread(g_sasThread);
    free((void *)g_sasOutput[0]);
    free((void *)g_sasOutput[1]);
}

/* @implements 0x10f4c4 us SasCoreThread
   WHAT IT DOES: The SasCore thread: while running, renders the next 1 KB part of the current
   output buffer and updates the voices; after three parts it outputs the buffer, switches
   to the other one and counts 768 more samples. */
int SasCoreThread(int args, void *argp)
{
    volatile int buf = 0;
    volatile int part = 0;

    while (g_sasRunning) {
        SasCoreMix(g_sasOutput[buf] + part * 1024);
        StepSasVoiceStates();
        part++;
        if (part >= 3) {
            part = 0;
            AudioOutputPannedBlocking(0, 0x8000, 0x8000, g_sasOutput[buf]);
            buf ^= 1;
            g_samplesPlayed += 768;
        }
    }
    sceKernelExitThread(0);
    return 0;
}

/* @implements 0x10f5ac us StepSasSystem
   WHAT IT DOES: The per-frame sound update: applies bus 1's FX when it changed, updates the
   voices, and returns the last step's result when negative, else 0. */
int StepSasSystem(void)
{
    int r;

    if (TakeBusDirty(1))
        ApplyFxSlot(1);
    SetMarkedPitches();
    KeyOnMarkedVoices();
    KeyOffMarkedVoices();
    r = UpdateSasVoices();
    return MIN(r, 0);
}

/* @implements 0x10f608 us StopSasVoice
   WHAT IT DOES: Stops voice ch (0x10d2e8) and returns 0. */
int StopSasVoice(int ch)
{
    MarkSasVoiceKeyOff(ch);
    return 0;
}

/* @implements 0x10f628 us FillSoundRequest
   WHAT IT DOES: Fills a sound request from the sound table entry and the start settings. */
void FillSoundRequest(SoundReq *r, int ch, int bank, unsigned short idx, float vol, short a, short b)
{
    SoundEntry *e = GetBankTone(bank, idx);

    r->idx = idx;
    r->bank = bank;
    r->ch = ch;
    r->m12 = e->m10;
    r->vol = vol;
    r->pan = a;
    r->pitch = b;
    r->delay = e->delay;
    r->bus = e->bus0;
    r->m32 = (e->flags >> 2) & 1;
}

/* @implements 0x10f6e0 us FillNewSoundRequest
   WHAT IT DOES: Fills a sound request (0x10f628) and gives it the next request key, which
   wraps from 0x7fffffff to 1. */
void FillNewSoundRequest(SoundReq *r, int ch, int bank, unsigned short idx, float vol, short a, short b)
{
    FillSoundRequest(r, ch, bank, idx, vol, a, b);
    r->key = g_nextSoundKey;
    g_nextSoundKey++;
    if (g_nextSoundKey == 0x7fffffff)
        g_nextSoundKey = 1;
}

/* @implements 0x10f73c us DrawToneVariations
   WHAT IT DOES: Draws the random variations a sound table entry asks for: pitch, volume and
   pan each either both ways, down only or up only within the entry's range. */
void DrawToneVariations(SoundEntry *e, int *vol, short *pan, short *pitch)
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

/* @implements 0x10f990 us StartToneLink
   WHAT IT DOES: Reads the sound's voice settings (0x11041c) and starts request q on them now
   (0x10eb28). */
int StartToneLink(unsigned short bank, unsigned short idx, int flag, SoundReq *q)
{
    SoundVoice v;

    ReadToneLink(bank, idx, &v);
    return StartLinkedSound(q, &v, flag);
}

/* @implements 0x10f9dc us PitchRatio
   WHAT IT DOES: The pitch ratio for a pitch in cents: 1 at 0, 4 from 2400 up, else
   2 ^ (cents / 1200). */
float PitchRatio(short cents)
{
    if (cents == 0)
        return 1.0f;
    if (cents >= 2400)
        return 4.0f;
    return powf(2.0f, cents / 1200.0f);
}

/* @implements 0x10fa38 us SetVoiceVolPanPitch
   WHAT IT DOES: Sets voice ch's volume, setting a and pitch offset, and its pitch word from
   the base pitch and the offset. */
int SetVoiceVolPanPitch(int ch, short a, short pitch, float vol)
{
    SasVoice *v = GetSasVoice(0, ch);
    float base;

    v->setVol = vol;
    v->setPan = a;
    v->setPitch = pitch;
    base = v->rate;
    v->sasPitch = (int)(base * PitchRatio(pitch + v->pitch));
    return MarkSasVoicePitch(ch);
}

/* @implements 0x10fae0 us SetVoiceVolume
   WHAT IT DOES: Sets voice ch's volume. */
void SetVoiceVolume(int ch, float vol)
{
    GetSasVoice(0, ch)->setVol = vol;
}

/* @implements 0x10fb10 us SetVoicePan
   WHAT IT DOES: Sets voice ch's setting a. */
void SetVoicePan(int ch, short a)
{
    GetSasVoice(0, ch)->setPan = a;
}

/* @implements 0x10fb44 us SetVoicePitch
   WHAT IT DOES: Sets voice ch's pitch offset and recomputes its pitch word. */
int SetVoicePitch(int ch, short pitch)
{
    SasVoice *v = GetSasVoice(0, ch);
    float base;

    v->setPitch = pitch;
    base = v->rate;
    base = base * v->pitchScale;
    v->sasPitch = (unsigned int)(base * PitchRatio(pitch + v->pitch));
    return MarkSasVoicePitch(ch);
}

/* @implements 0x10fc04 us SetVoicePitchScale
   WHAT IT DOES: Sets voice ch's pitch scale and recomputes its pitch word. */
int SetVoicePitchScale(int ch, float scale)
{
    SasVoice *v = GetSasVoice(0, ch);
    float base;

    v->pitchScale = scale;
    base = v->rate;
    v->sasPitch = (unsigned int)(base * scale * PitchRatio(v->pitch + v->setPitch));
    return MarkSasVoicePitch(ch);
}

/* @implements 0x10fcbc us ResetSasVoices
   WHAT IT DOES: Resets the voice states and sets up all 31 SAS voices silent on the shared
   1 KB buffer. */
void ResetSasVoices(void)
{
    int i;

    ClearSasVoices();
    for (i = 0; i < 31; i++) {
        SasSetVoice(i, (int)g_silentSamples, 1024, 0);
        SasSetSimpleADSR(i, 255, 8134);
        SasSetVolume(i, 0, 0, 0, 0);
        SasSetPitch(i, 4096);
        SasSetKeyOn(i);
    }
}

/* @implements 0x10fd4c us StartTone
   WHAT IT DOES: Starts a sound table entry on a free voice. A sound outside its volume
   range or failing its chance is rejected; one with a delay is queued; otherwise the voice
   gets the entry's settings with their random variations, the volume and pan of its two
   buses, its level, pan and send levels and its pitch, and is keyed on. Returns 0 or an
   error. */
int StartTone(unsigned short bank, unsigned short idx, short a, short b, SoundReq *q, int mode, float vol, int bus, float gain)
{
    BusMix mixA, mixB;
    short pan, pitch;
    int tmp;
    int dvol;
    int l, r;
    SoundEntry *e = GetBankTone(bank, idx);
    int ch = FindFreeSasVoice(0);
    int res;
    int queued;
    int sr, sl;
    int g;
    float x;
    SasVoice *v;

    if (ch >= 0) {
        if (e == 0)
            return 0x80000000;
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
                    if (queued != 0x80000000)
                        return 0;

                    v = GetSasVoice(0, ch);
                    v->vol = (e->vol + dvol) / 127.0f;
                    v->pan = e->pan + pan;
                    v->pitch = e->pitch + pitch;
                    v->bus0 = e->bus0;
                    v->bus1 = e->bus1;
                    v->send = e->send;
                    v->m15 = (e->flags >> 2) & 1;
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
                        v->sasPitch = (unsigned int)(x * PitchRatio(b + v->pitch));
                        v->pan2 = a + v->pan + mixA.pan - 64;
                        sr = 0;
                        sl = 0;
                        g = CurveLevel(e->curve, (int)(mixA.vol * v->gain * (vol * v->vol + v->volBase) * 255.0f)) << 4;
                        PanGains(v->pan2, &l, &r);
                        l = l * g / 256;
                        r = r * g / 256;
                        if ((unsigned char)(e->bus1 - 1) < 2) {
                            sl = (float)l * mixB.vol * e->send / 127.0f;
                            sr = (float)r * mixB.vol * e->send / 127.0f;
                        }
                        v->l = l;
                        v->r = r;
                        v->sl = sl;
                        v->sr = sr;
                        SasSetVoice(ch, e->data + e->start, e->size, 1);
                        SasSetSimpleADSR(ch, e->adsr1, e->adsr2);
                        SasSetVolume(ch, l, r, sl, sr);
                        SasSetPitch(ch, v->sasPitch);
                        v->on = 1;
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
                return 0x80000018;
            }
        } else {
            FillSoundRequest(q, ch, bank, idx, vol, a, b);
            StartToneLink(bank, idx, 0, q);
            return 0x80000017;
        }
    } else {
        FillSoundRequest(q, ch, bank, idx, vol, a, b);
        StartToneLink(bank, idx, 0, q);
        return ch;
    }
}

/* @implements 0x110364 us NuSoundRandom
   WHAT IT DOES: The sound code's random number generator: a linear congruential step,
   returning 15 bits. */
unsigned int NuSoundRandom(void)
{
    g_soundRandomState = g_soundRandomState * 0x0696542d + 12345;
    return (g_soundRandomState >> 16) & 0x7fff;
}

/* @implements 0x110390 us ReadToneDelay
   WHAT IT DOES: Copies sound (bank, idx)'s length into request r; 0x80000010/11 for a bad
   bank or index. */
int ReadToneDelay(unsigned short bank, unsigned short idx, SoundReq *r)
{
    if (IsBankSlotFree(bank) == 0x80000010)
        return 0x80000010;
    if (!(idx < BankToneCount(bank)))
        return 0x80000011;
    r->delay = GetBankTone(bank, idx)->delay;
    return 0;
}

/* @implements 0x11041c us ReadToneLink
   WHAT IT DOES: Reads sound (bank, idx)'s voice settings; 0x80000010/11 for a bad bank or
   index. */
int ReadToneLink(unsigned short bank, unsigned short idx, SoundVoice *v)
{
    if (IsBankSlotFree(bank) == 0x80000010)
        return 0x80000010;
    if (!(idx < BankToneCount(bank)))
        return 0x80000011;
    if (GetBankTone(bank, idx)->linkIdx == -1)
        v->id = -1;
    else
        v->id = GetBankTone(bank, idx)->linkIdx;
    v->kind = GetBankTone(bank, idx)->linkKind;
    v->delay = GetBankTone(bank, idx)->delay;
    return 0;
}

/* @implements 0x1104ec us StartRequestedTone
   WHAT IT DOES: Starts request r's sound now (0x10fd4c) at its volume and settings;
   0x80000010/11 for a bad bank or index.
   The arguments read from r are locals: with r->vol written in the call, its $f12 load
   addresses through t0 (the copy of r), which raises the t0 move's sched1 priority above the
   a0/a1 moves. The three loads then issue in source order (lh, lh, lwc1). */
int StartRequestedTone(unsigned short bank, unsigned short idx, SoundReq *r)
{
    if (IsBankSlotFree(bank) == 0x80000010)
        return 0x80000010;
    if (!(idx < BankToneCount(bank)))
        return 0x80000011;
    short a = r->pan;
    short b = r->pitch;
    float vol = r->vol;
    StartTone(bank, idx, a, b, r, 1, vol, -1, 1.0f);
    return 0;
}

/* @implements 0x11058c us f_11058c
   WHAT IT DOES: A debug print that prints nothing. */
void f_11058c(const char *fmt, ...)
{
}

/* @implements 0x1105b4 us f_1105b4
   WHAT IT DOES: A second debug print that prints nothing. */
void f_1105b4(const char *fmt, ...)
{
}

/* @implements 0x1105dc us WrapPan
   WHAT IT DOES: Wraps a pan into -127 to 127 by steps of 255. */
int WrapPan(int pan)
{
    if (pan < -127)
        pan = WrapPan(pan + 255);
    if (pan > 127)
        pan = WrapPan(pan - 255);
    return pan;
}

/* @implements 0x110630 us CurveLevel
   WHAT IT DOES: Looks a level up in curve table t: 0 below 0, 255 from 256 up. */
int CurveLevel(int t, int level)
{
    if (level < 0)
        return 0;
    if (level >= 256)
        return 255;
    return g_levelCurves[t][255 - level];
}

/* @draft 0x110664 us PanGains
   WHAT IT DOES: The left and right gains for a pan from the pan table, wrapping the pan into
   range first.
   DRAFT: 3 words differ: retail forms the table address before li 127 and reuses v0 for
   the constant; here 127 goes in v1 first. -da (2026-11-16): sched1 orders the block j=pan
   copy, lui (t's high), li 127, lo_sum, subu: the li fills the lui->lo_sum latency slot, so
   the 127 pseudo is live across t's high part and cannot share its register. Retail needs the
   lo_sum to issue before the li; the source shape is not yet known. */
void PanGains(int pan, int *l, int *r)
{
    unsigned char *t;
    int i, j;

    if (pan < -127 || pan > 127)
        pan = WrapPan(pan);
    t = g_panTable;
    i = 127 - pan;
    j = pan;
    if (pan < 0) {
        i = pan + 127;
        j = -pan;
    }
    *l = t[i];
    *r = t[j];
}

/* @implements 0x1106ec us LoadLevelCurve
   WHAT IT DOES: Loads curve table t from 256 bytes. */
int LoadLevelCurve(const unsigned char *src, int t)
{
    __builtin_memcpy(g_levelCurves[t], src, 256);
    return 0;
}

/* @implements 0x110778 us SetSoundOutputMode
   WHAT IT DOES: Stores a value for 0x110784. */
void SetSoundOutputMode(int x)
{
    g_soundOutputMode = x;
}

/* @implements 0x110784 us GetSoundOutputMode
   WHAT IT DOES: Returns the value stored by 0x110778. */
int GetSoundOutputMode(void)
{
    return g_soundOutputMode;
}
