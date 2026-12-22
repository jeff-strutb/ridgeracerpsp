/* The sound effect player object file (retail 0x0f6534 to 0x0f6b90). Its one instance,
   g_sePlayer (see src/sound/SeBank.cpp), loads sound banks into the sound system and plays
   effects on sixteen channels taken round robin, and stops them, sets their volume and tells
   which are free. The file's static data are the instance's construction and destruction. */

#include <stdio.h>

extern "C" {
void SoundClearBankInfo(void *sys, void *ch) __asm__("_ZN6CSound13ClearBankInfoEP9CBankInfo");
void SoundLoadBank(void *sys, const char *name, int a, unsigned short *handle) __asm__("_ZN6CSound8LoadBankEPKciPt");
void SoundPopBank(void *sys) __asm__("_ZN6CSound7PopBankEv");
void nuSoundKeySetOnHandle(unsigned short bank, unsigned short snd, short pan, int a, void *h, float vol);
void nuSoundKeySetOnID(unsigned short bank, unsigned short snd, short pan, int a, void *h, float vol);
void nuSoundKeyOff(void *h);
int nuSoundSetVol(void *h, float vol);
int SoundHasEnded(void *h);
int NuSoundGetBankStatus(unsigned short ch, int *state);
}
extern char g_sound[];

/* One playing channel's sound request (36 bytes). */
struct SeChannel {
    char p0[36];
};

class CSePlayer {
public:
    CSePlayer();
    ~CSePlayer();
    int Init();
    int Reset();
    unsigned short LoadBank(const char *name);
    void ReleaseBank();
    int SetPlayerWord4(int v);
    int SetPlayerWord8(int v);
    int PlayByHandle(int bank, int snd, float vol);
    int PlayByName(int bank, int snd, float vol);
    int StopChannel(int i);
    int StopAll();
    int SetChannelVolume(int i, float vol);
    void SetAllVolume(float vol);
    int IsChannelFree(int i);
    int FindFreeChannel();
    int CountPlaying();

    int loads;
    int word4;
    int word8;
    float setToOne12;
    int cleared16;
    int cleared20;
    SeChannel ch[16];
    int last;
};

extern CSePlayer g_sePlayer;

/* @implements 0x0f6534 us _ZN9CSePlayerC2Ev
   WHAT IT DOES: Sets the player up (base object constructor). */
/* @implements 0x0f6550 us _ZN9CSePlayerC1Ev
   WHAT IT DOES: Sets the player up (complete object constructor). */
CSePlayer::CSePlayer()
{
    Init();
}

/* @implements 0x0f656c us _ZN9CSePlayerD2Ev
   WHAT IT DOES: Resets the player (base object destructor). */
/* @implements 0x0f6588 us _ZN9CSePlayerD1Ev
   WHAT IT DOES: Resets the player (complete object destructor). */
CSePlayer::~CSePlayer()
{
    Reset();
}

/* @implements 0x0f65a4 us GetSePlayer
   WHAT IT DOES: Returns the player instance. */
extern "C" CSePlayer *GetSePlayer()
{
    return &g_sePlayer;
}

/* @implements 0x0f65b0 us _ZN9CSePlayer4InitEv
   WHAT IT DOES: Clears the player (no bank, full volume) and registers its sixteen channels
   with the sound system. Returns 1. */
int CSePlayer::Init()
{
    loads = -1;
    word4 = 0;
    word8 = 0;
    setToOne12 = 1.0f;
    cleared16 = 0;
    cleared20 = 0;
    for (int i = 0; i < 16; i++)
        SoundClearBankInfo(g_sound, &ch[i]);
    last = 0;
    return 1;
}

/* @implements 0x0f6638 us _ZN9CSePlayer5ResetEv
   WHAT IT DOES: Clears the player (no bank, full volume). Returns 1. */
int CSePlayer::Reset()
{
    loads = -1;
    word4 = 0;
    word8 = 0;
    setToOne12 = 1.0f;
    cleared16 = 0;
    cleared20 = 0;
    return 1;
}

/* @implements 0x0f6664 us _ZN9CSePlayer8LoadBankEPKc
   WHAT IT DOES: Loads the sound bank "Sound/<name>" into the sound system, counts the load
   and returns the bank's handle. */
unsigned short CSePlayer::LoadBank(const char *name)
{
    unsigned short h;
    char buf[64];
    sprintf(buf, "Sound/%s", name);
    SoundLoadBank(g_sound, buf, 0, &h);
    loads++;
    return h;
}

/* @implements 0x0f66cc us _ZN9CSePlayer11ReleaseBankEv
   WHAT IT DOES: Releases a bank from the sound system and counts it off. */
void CSePlayer::ReleaseBank()
{
    SoundPopBank(g_sound);
    loads--;
}

/* @implements 0x0f6704 us SetPlayerWord4
   WHAT IT DOES: Sets the word at +4. Returns 1. */
int CSePlayer::SetPlayerWord4(int v)
{
    word4 = v;
    return 1;
}

/* @implements 0x0f6710 us SetPlayerWord8
   WHAT IT DOES: Sets the word at +8. Returns 1. */
int CSePlayer::SetPlayerWord8(int v)
{
    word8 = v;
    return 1;
}

/* @implements 0x0f671c us _ZN9CSePlayer12PlayByHandleEiif
   WHAT IT DOES: Plays sound snd of bank on the next free channel at the given volume (one
   way of starting it, 0x10c1f8) and remembers the channel. Returns the channel, or -1 when
   none is free. */
int CSePlayer::PlayByHandle(int bank, int snd, float vol)
{
    int i = FindFreeChannel();
    if (i != -1) {
        nuSoundKeySetOnHandle(bank, snd, 0, 0, &ch[i], vol);
        last = i;
        return i;
    }
    return -1;
}

/* @implements 0x0f67c0 us _ZN9CSePlayer10PlayByNameEiif
   WHAT IT DOES: The same with the other way of starting a sound (0x10c09c). */
int CSePlayer::PlayByName(int bank, int snd, float vol)
{
    int i = FindFreeChannel();
    if (i != -1) {
        nuSoundKeySetOnID(bank, snd, 0, 0, &ch[i], vol);
        last = i;
        return i;
    }
    return -1;
}

/* @implements 0x0f6864 us _ZN9CSePlayer11StopChannelEi
   WHAT IT DOES: Stops channel i. Returns 1. */
int CSePlayer::StopChannel(int i)
{
    nuSoundKeyOff(&ch[i]);
    return 1;
}

/* @implements 0x0f6894 us _ZN9CSePlayer7StopAllEv
   WHAT IT DOES: Stops every channel. Returns 1. */
int CSePlayer::StopAll()
{
    for (int i = 0; i < 16; i++)
        nuSoundKeyOff(&ch[i]);
    return 1;
}

/* @implements 0x0f68d8 us _ZN9CSePlayer16SetChannelVolumeEif
   WHAT IT DOES: Sets channel i's volume. */
int CSePlayer::SetChannelVolume(int i, float vol)
{
    return nuSoundSetVol(&ch[i], vol);
}

/* @implements 0x0f6904 us _ZN9CSePlayer12SetAllVolumeEf
   WHAT IT DOES: Sets every channel's volume. */
void CSePlayer::SetAllVolume(float vol)
{
    for (int i = 0; i < 16; i++)
        nuSoundSetVol(&ch[i], vol);
}

/* @implements 0x0f6954 us _ZN9CSePlayer13IsChannelFreeEi
   WHAT IT DOES: Returns 1 when channel i is free (its state is 1, or the not-playing code
   0x80000000). */
int CSePlayer::IsChannelFree(int i)
{
    SeChannel *c = &ch[i];
    if (SoundHasEnded(c) == 1 || SoundHasEnded(c) == (int)0x80000000)
        return 1;
    return 0;
}

/* @implements 0x0f69b8 us FindUnreadySoundBank
   WHAT IT DOES: Returns the first sound bank whose status is not 3 (not loaded). */
extern "C" int FindUnreadySoundBank()
{
    int state = 0;
    for (int i = 0;; i++) {
        NuSoundGetBankStatus(i, &state);
        if (state != 3)
            return i;
    }
}

/* @implements 0x0f6a08 us _ZN9CSePlayer15FindFreeChannelEv
   WHAT IT DOES: Finds a free channel, starting after the last one used and wrapping round.
   Returns it, or -1 when all sixteen are busy. */
int CSePlayer::FindFreeChannel()
{
    int k = last;
    for (int n = 0; n < 16; n++) {
        k++;
        if (k >= 16)
            k = 0;
        if (IsChannelFree(k))
            return k;
    }
    return -1;
}

/* @implements 0x0f6a7c us _ZN9CSePlayer12CountPlayingEv
   WHAT IT DOES: Counts the channels whose state is 0. */
int CSePlayer::CountPlaying()
{
    int n = 0;
    for (int i = 0; i < 16; i++)
        n += SoundHasEnded(&ch[i]) == 0;
    return n;
}

/* The player instance. */
CSePlayer g_sePlayer;

/* @implements 0x0f6ad4 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs (or destroys) the player instance. */
/* @implements 0x0f6b50 us _GLOBAL__I
   WHAT IT DOES: Static construction of the player. */
/* @implements 0x0f6b70 us _GLOBAL__D
   WHAT IT DOES: Static destruction of the player. */
