/* The 3D sound play interface (retail 0x113644 to 0x114234): starts sounds at a position
   through the 3D sound object (0x114234, g_sound3D), which gives the distance attenuation a
   sound starts with and then tracks it. A sound too far away to hear (attenuation under
   0.01) is not started (0x8000001b); 0x80000000 for an unknown bank. The variants take a bank
   by name (0x10da7c) or by number, start settings, a volume and a bus. */

struct SoundReq {
    int ch;
    unsigned short idx;
    unsigned short bank;
    int key;
    int m12;
    float vol;
};

/* A tone of a sound bank (80 bytes). */
struct BankTone {
    char m[80];
};

/* A sound bank's header (16 bytes); its tones follow it, and after them their 3D parameters. */
struct BankHeader {
    char p0[8];
    unsigned short count;
    char p10[2];
    unsigned int size;
};

struct Sound3DParams;

extern "C" {
int FindBankByName(unsigned short name);
int IsBank3D(unsigned short bank);
int StartTone(unsigned short bank, unsigned short idx, short a, short b, SoundReq *q, int mode, float vol, int bus, float gain);
void nuSoundKeyOff(SoundReq *r);
int nuSoundSetVol(SoundReq *r, float v);
int NuSoundLoadBank(BankHeader *bank, void *src, unsigned short *id);
int NuSoundReleaseLastBank(void);
}

/* The 3D sound object of the next object file. */
class C3DSound {
public:
    char m0[2888];
    float dopplerScale;
    int m2892;

    int SetUp();
    int Step(int a);
    void SetToneParams(int ch, unsigned short bank, unsigned short idx);
    void PlaceVoice(SoundReq *r, void *pos, void *vel, void *x);
    void SetPitch(int ch, short a);
    void SetListener(int a, int b, int c, int d);
    int SetBankParams(int n, unsigned short b, Sound3DParams *p);
    int FreeLastParams();
    float Attenuation(void *pos, unsigned short bank, unsigned short idx);
};

extern C3DSound *g_sound3D;

extern "C" {

/* @implements 0x113644 us CreateSound3D
   WHAT IT DOES: Creates the 3D sound object and sets it up. */
void CreateSound3D(void)
{
    g_sound3D = new C3DSound;
    g_sound3D->SetUp();
}

/* @implements 0x113670 us DeleteSound3D
   WHAT IT DOES: Deletes the 3D sound object. */
int DeleteSound3D(void)
{
    if (g_sound3D)
        delete g_sound3D;
    g_sound3D = 0;
    return 0;
}

/* @implements 0x1136b4 us Sound3DKeyOnPlain
   WHAT IT DOES: Starts sound idx of the bank named name at a position. */
int Sound3DKeyOnPlain(unsigned short name, unsigned short idx, void *pos, void *vel, void *x, SoundReq *r)
{
    int id = FindBankByName(name);
    unsigned short bank = id;
    float d;

    if (id < 0)
        return id;
    if (!IsBank3D(bank))
        return 0x80000000;
    d = g_sound3D->Attenuation(pos, bank, idx);
    if (d < 0.01f)
        return 0x8000001b;
    StartTone(bank, idx, 0, 0, r, 0, 1.0f, -1, d);
    g_sound3D->PlaceVoice(r, pos, vel, x);
    g_sound3D->SetToneParams(r->ch, bank, idx);
    return 0;
}

/* @implements 0x1137cc us Sound3DKeyOn
   WHAT IT DOES: Starts sound idx of the bank named name at a position with start settings
   and a volume. */
int Sound3DKeyOn(unsigned short name, unsigned short idx, short a, short b, float vol, void *pos, void *vel, void *x, SoundReq *r)
{
    int id = FindBankByName(name);
    unsigned short bank = id;
    float d;

    if (id < 0)
        return id;
    if (!IsBank3D(bank))
        return 0x80000000;
    d = g_sound3D->Attenuation(pos, bank, idx);
    if (d < 0.01f)
        return 0x8000001b;
    StartTone(bank, idx, a, b, r, 0, vol, -1, d);
    g_sound3D->PlaceVoice(r, pos, vel, x);
    g_sound3D->SetToneParams(r->ch, bank, idx);
    return 0;
}

/* @implements 0x113908 us Sound3DKeyOnHandlePlain
   WHAT IT DOES: Starts sound idx of a bank at a position. */
int Sound3DKeyOnHandlePlain(unsigned short bank, unsigned short idx, void *pos, void *vel, void *x, SoundReq *r)
{
    float d;

    if (!IsBank3D(bank))
        return 0x80000000;
    d = g_sound3D->Attenuation(pos, bank, idx);
    if (d < 0.01f)
        return 0x8000001b;
    StartTone(bank, idx, 0, 0, r, 0, 1.0f, -1, d);
    g_sound3D->PlaceVoice(r, pos, vel, x);
    g_sound3D->SetToneParams(r->ch, bank, idx);
    return 0;
}

/* @implements 0x113a10 us Sound3DKeyOnHandle
   WHAT IT DOES: Starts sound idx of a bank at a position with start settings and a volume. */
int Sound3DKeyOnHandle(unsigned short bank, unsigned short idx, short a, short b, float vol, void *pos, void *vel, void *x, SoundReq *r)
{
    float d;

    if (!IsBank3D(bank))
        return 0x80000000;
    d = g_sound3D->Attenuation(pos, bank, idx);
    if (d < 0.01f)
        return 0x8000001b;
    StartTone(bank, idx, a, b, r, 0, vol, -1, d);
    g_sound3D->PlaceVoice(r, pos, vel, x);
    g_sound3D->SetToneParams(r->ch, bank, idx);
    return 0;
}

/* @implements 0x113b3c us Sound3DKeyOnBusPlain
   WHAT IT DOES: Starts sound idx of the bank named name at a position on a bus. */
int Sound3DKeyOnBusPlain(unsigned short name, unsigned short idx, signed char bus, void *pos, void *vel, void *x, SoundReq *r)
{
    int id = FindBankByName(name);
    unsigned short bank = id;
    float d;

    if (id < 0)
        return id;
    if (!IsBank3D(bank))
        return 0x80000000;
    d = g_sound3D->Attenuation(pos, bank, idx);
    if (d < 0.01f)
        return 0x8000001b;
    StartTone(bank, idx, 0, 0, r, 0, 1.0f, bus, d);
    g_sound3D->PlaceVoice(r, pos, vel, x);
    g_sound3D->SetToneParams(r->ch, bank, idx);
    return 0;
}

/* @implements 0x113c60 us Sound3DKeyOnBus
   WHAT IT DOES: Starts sound idx of the bank named name at a position on a bus with start
   settings and a volume. */
int Sound3DKeyOnBus(unsigned short name, unsigned short idx, signed char bus, short a, short b, float vol, void *pos, void *vel, void *x, SoundReq *r)
{
    int id = FindBankByName(name);
    unsigned short bank = id;
    float d;

    if (id < 0)
        return id;
    if (!IsBank3D(bank))
        return 0x80000000;
    d = g_sound3D->Attenuation(pos, bank, idx);
    if (d < 0.01f)
        return 0x8000001b;
    StartTone(bank, idx, a, b, r, 0, vol, bus, d);
    g_sound3D->PlaceVoice(r, pos, vel, x);
    g_sound3D->SetToneParams(r->ch, bank, idx);
    return 0;
}

/* @implements 0x113dac us Sound3DKeyOnBusHandlePlain
   WHAT IT DOES: Starts sound idx of a bank at a position on a bus. */
int Sound3DKeyOnBusHandlePlain(unsigned short bank, unsigned short idx, signed char bus, void *pos, void *vel, void *x, SoundReq *r)
{
    float d;

    if (!IsBank3D(bank))
        return 0x80000000;
    d = g_sound3D->Attenuation(pos, bank, idx);
    if (d < 0.01f)
        return 0x8000001b;
    StartTone(bank, idx, 0, 0, r, 0, 1.0f, bus, d);
    g_sound3D->PlaceVoice(r, pos, vel, x);
    g_sound3D->SetToneParams(r->ch, bank, idx);
    return 0;
}

/* @implements 0x113ec0 us Sound3DKeyOnBusHandle
   WHAT IT DOES: Starts sound idx of a bank at a position on a bus with start settings and a
   volume. */
int Sound3DKeyOnBusHandle(unsigned short bank, unsigned short idx, signed char bus, short a, short b, float vol, void *pos, void *vel, void *x, SoundReq *r)
{
    float d;

    if (!IsBank3D(bank))
        return 0x80000000;
    d = g_sound3D->Attenuation(pos, bank, idx);
    if (d < 0.01f)
        return 0x8000001b;
    StartTone(bank, idx, a, b, r, 0, vol, bus, d);
    g_sound3D->PlaceVoice(r, pos, vel, x);
    g_sound3D->SetToneParams(r->ch, bank, idx);
    return 0;
}

/* @implements 0x113ff8 us Sound3DMove
   WHAT IT DOES: Moves playing sound r to a new position. */
int Sound3DMove(void *pos, void *vel, void *x, SoundReq *r)
{
    if ((unsigned int)r->ch < 32) {
        g_sound3D->PlaceVoice(r, pos, vel, x);
        return 0;
    }
    return 0x80000000;
}

/* @implements 0x114048 us Sound3DUpdate
   WHAT IT DOES: Sets playing sound r's volume and setting a and moves it to a new
   position. */
int Sound3DUpdate(int unused, short a, float vol, void *pos, void *vel, void *x, SoundReq *r)
{
    if ((unsigned int)r->ch < 32) {
        nuSoundSetVol(r, vol);
        g_sound3D->SetPitch(r->ch, a);
        g_sound3D->PlaceVoice(r, pos, vel, x);
        return 0;
    }
    return 0x80000000;
}

/* @implements 0x1140f4 us Sound3DKeyOff
   WHAT IT DOES: Stops sound r (0x10c5a4). */
int Sound3DKeyOff(SoundReq *r)
{
    nuSoundKeyOff(r);
    return 0;
}

/* @implements 0x114114 us Sound3DSetListener
   WHAT IT DOES: Passes four settings to the 3D sound object (0x114890). */
int Sound3DSetListener(int a, int b, int c, int d)
{
    g_sound3D->SetListener(a, b, c, d);
    return 0;
}

/* @implements 0x114154 us Sound3DSetDopplerScale
   WHAT IT DOES: Sets the 3D sound object's setting at +2888. */
int Sound3DSetDopplerScale(float v)
{
    g_sound3D->dopplerScale = v;
    return 0;
}

/* @implements 0x114168 us Sound3DEmptyCall
   WHAT IT DOES: Does nothing and returns 0. */
int Sound3DEmptyCall(void)
{
    return 0;
}

/* @implements 0x114170 us Sound3DSetDopplerScale2
   WHAT IT DOES: Sets the 3D sound object's setting at +2888 (a second entry point). */
int Sound3DSetDopplerScale2(float v)
{
    g_sound3D->dopplerScale = v;
    return 0;
}

/* @implements 0x114184 us Sound3DLoadBank
   WHAT IT DOES: Loads a sound bank (0x10d334) and gives the 3D sound object the 3D parameters that
   stand behind the bank's tones (0x1148f4).
   HOW: the count is read twice, through a second pointer to the header. */
int Sound3DLoadBank(BankHeader *bank, void *src, unsigned short *id)
{
    NuSoundLoadBank(bank, src, id);
    BankHeader *h = bank;
    bank = (BankHeader *)((BankTone *)(bank + 1) + h->count);
    g_sound3D->SetBankParams(h->count, *id, (Sound3DParams *)bank);
    return 0;
}

/* @implements 0x1141e8 us Sound3DReleaseLastBank
   WHAT IT DOES: Updates the 3D sound object (0x11490c), then 0x10d360. */
void Sound3DReleaseLastBank(void)
{
    g_sound3D->FreeLastParams();
    NuSoundReleaseLastBank();
}

/* @implements 0x114210 us Sound3DStep
   WHAT IT DOES: Advances the 3D sound object (0x114300). */
int Sound3DStep(int a)
{
    return g_sound3D->Step(a);
}
}
