/* The NU Sound C API (retail 0x10bd70 to 0x10c948): sound system set up, per-frame update
   and pause, master volume, and the key-on entry points that start sound table entries by
   bank name (0x10da7c) or bank number, with or without start settings, a volume and a bus.
   The voice handle functions read and change a playing sound's volume, pan and pitch, stop
   it and test whether it still plays. Errors: 0x80000011 for a tone index past the bank's
   tone count, 0x80000010 for an empty bank slot, 0x8000001a for a bad voice handle,
   0x80000030 for a negative volume. The SAS voice table's init and release that follow
   (0x10c948, 0x10c9fc) belong to the next object file. */

/* A voice handle (the SoundReq of the SAS voice player). */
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
    short m30;
    int m32;
} SoundReq;

/* A SAS voice's state (0x10d160), the fields read here. */
typedef struct SasVoice {
    unsigned char on;
    char m1[31];
    int key;
} SasVoice;

/* A sound configuration record: its six language bytes at +34. */
typedef struct SoundLang {
    char m0[34];
    char lang[6];
} SoundLang;

extern char g_productCode[];         /* the product code */
extern int g_soundPaused;            /* paused */

int ParseMixerConfig(void *config);
int InitBuses(void);
int StartSasSystem(void);
void CreateVoiceGroups(void);
void CreateBankList(unsigned int size);
void OpenDelayQueue(int n);
void CloseDelayQueue(void);
void DelayQueueNothing(void);
void EndDiscStreams(void);
void DeleteBankList(void);
void StopSasSystem(void);
int StepBusFades(int t);
void StepSoundFades(int t);
int StepSasSystem(void);
void StepStreamFade(int t);
int StepDiscStream(void);
int StepDelayQueue(int t);
void SetSoundOutputMode(int a);
int GetSoundOutputMode(void);
int GetBusPan(int i);
int SetBusPanVolume(unsigned char i, float vol, short pan);
int GetBusVolume(int a);
int FindBankByName(unsigned short name);
unsigned int BankToneCount(int bank);
int IsBankSlotFree(unsigned short bank);
int StartTone(unsigned short bank, unsigned short idx, float vol, short a, short b, SoundReq *q, int mode, int bus, float gain);
int FindSasVoiceByKey(int a, int key);
SasVoice *GetSasVoice(int a, int ch);
void StopSasVoice(int ch);
void DropDelayedSounds(SoundReq *r);
void FreeGroupVoice(int ch);
void StopVoiceGroup(int ch);
void SetVoiceVolPanPitch(int ch, short pan, short pitch, float vol);
void SetVoiceVolume(int ch, float vol);
void SetVoicePan(int ch, short pan);
void SetVoicePitch(int ch, short pitch);
void UpdateDelayedSound(SoundReq *r);
int GroupFreeSlots(signed char ch);
int GroupVoiceLimit(signed char ch);
int CopySasVoiceStates(void);

/* @implements 0x10bd70 us RadioSpeakerMatches
   WHAT IT DOES: Whether language slot i (under 6) of a configuration record is lang. */
int RadioSpeakerMatches(int a, signed char lang, unsigned int i, SoundLang *p)
{
    int v = lang;

    lang = 0;
    if (i < 6)
        if (p != 0) {
            signed char *q = (signed char *)(i + (unsigned int)p);
            lang = (q[34] ^ v) == 0;
        }
    return lang;
}

/* @implements 0x10bd9c us SoundUnavailable
   WHAT IT DOES: Returns -1. */
int SoundUnavailable(void)
{
    return -1;
}

/* @implements 0x10bda4 us GetRegion
   WHAT IT DOES: Returns 1 (the region). */
int GetRegion(void)
{
    return 1;
}

/* @implements 0x10bdac us GetProductCode
   WHAT IT DOES: Returns the product code string. */
char *GetProductCode(void)
{
    return g_productCode;
}

/* @implements 0x10bdb8 us StartNuSound
   WHAT IT DOES: Sets up the sound system with a sound memory size (at most 8 MB) and a
   configuration: the configuration, the bank list, the voice player, the output, the
   memory and 64 delay queue entries. */
int StartNuSound(unsigned int size, void *config)
{
    int r;

    if (size > 0x800000)
        return 0x80000000;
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

/* @implements 0x10be40 us EndNuSound
   WHAT IT DOES: The per-frame sound update. */
int EndNuSound(void)
{
    CloseDelayQueue();
    DelayQueueNothing();
    EndDiscStreams();
    DeleteBankList();
    StopSasSystem();
    return 0;
}

/* @implements 0x10be80 us StepNuSound
   WHAT IT DOES: Advances the sound system by t ticks: the timers, the voices, the streams,
   and the fades (stopped while paused). Returns a negative error or 0. */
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
    if (g_soundPaused)
        r = StepDelayQueue(0);
    else
        r = StepDelayQueue(t);
    return r < 0 ? r : 0;
}

/* @implements 0x10bf04 us nuSoundSetPauseMode
   WHAT IT DOES: Sets the pause flag. */
int nuSoundSetPauseMode(int pause)
{
    g_soundPaused = pause;
    return 0;
}

/* @implements 0x10bf14 us f_10bf14
   WHAT IT DOES: Returns 0. */
int f_10bf14(void)
{
    return 0;
}

/* @draft 0x10bf1c us f_10bf1c
   WHAT IT DOES: Sets the output mode (0 or 1).
   DRAFT: 13 words: retail copies the argument to v0 before seh and sets the result straight in v0;
   here the result is held in a1. An int parameter with a short local gives the same. */
int f_10bf1c(short mode)
{
    if (mode == 0)
        goto call;
    if (mode != 1)
        return 0x80000000;
call:
    SetSoundOutputMode(0);
    return 0;
}

/* @implements 0x10bf58 us NuSoundGetOutputMode
   WHAT IT DOES: The output mode. */
short NuSoundGetOutputMode(void)
{
    return GetSoundOutputMode();
}

/* @implements 0x10bf78 us NuSoundSetMasterVolume
   WHAT IT DOES: Sets the master volume (not negative); a negative volume returns 0x80000030.
   HOW: calls GetBusPan(0) for the pan and passes it with the volume to SetBusPanVolume(0, vol, pan);
   SetBusPanVolume stores the float at +4 and the short at +8 of its entry, so its parameters are
   (index, volume, pan). GetBusPan is declared int: retail's caller does the seh for the short.
   WAITS: no
   entry: vol; exit: 0, or 0x80000030 for a negative volume. */
int NuSoundSetMasterVolume(float vol)
{
    if (vol < 0.0f)
        return 0x80000030;
    SetBusPanVolume(0, vol, GetBusPan(0));
    return 0;
}

/* @implements 0x10bfd0 us NuSoundGetMasterVolume
   WHAT IT DOES: The master volume. */
int NuSoundGetMasterVolume(void)
{
    return GetBusVolume(0);
}

/* @implements 0x10bfec us f_10bfec
   WHAT IT DOES: Returns 0. */
int f_10bfec(void)
{
    return 0;
}

/* @implements 0x10bff4 us f_10bff4
   WHAT IT DOES: Returns 0. */
int f_10bff4(void)
{
    return 0;
}

/* @implements 0x10bffc us f_10bffc
   WHAT IT DOES: Returns 0. */
int f_10bffc(void)
{
    return 0;
}

/* @implements 0x10c004 us nuSoundKeyOnID
   WHAT IT DOES: Starts tone of the bank named name. */
int nuSoundKeyOnID(unsigned short name, unsigned short tone, SoundReq *voice)
{
    int id = FindBankByName(name);

    if (id < 0)
        return id;
    if (tone >= BankToneCount(id))
        return 0x80000011;
    return StartTone(id, tone, 1.0f, 0, 0, voice, 0, -1, 1.0f);
}

/* @implements 0x10c09c us nuSoundKeySetOnID
   WHAT IT DOES: Starts tone of the bank named name with start settings and a volume. */
int nuSoundKeySetOnID(unsigned short name, unsigned short tone, short a, short b, SoundReq *voice, float vol)
{
    int id = FindBankByName(name);

    if (id < 0)
        return id;
    if (tone >= BankToneCount(id))
        return 0x80000011;
    return StartTone(id, tone, vol, a, b, voice, 0, -1, 1.0f);
}

/* @implements 0x10c158 us nuSoundKeyOnHandle
   WHAT IT DOES: Starts tone of a bank. */
int nuSoundKeyOnHandle(unsigned short bank, unsigned short tone, SoundReq *voice)
{
    if (IsBankSlotFree(bank) == 0x80000010)
        return 0x80000010;
    if (tone >= BankToneCount(bank))
        return 0x80000011;
    return StartTone(bank, tone, 1.0f, 0, 0, voice, 0, -1, 1.0f);
}

/* @implements 0x10c1f8 us nuSoundKeySetOnHandle
   WHAT IT DOES: Starts tone of a bank with start settings and a volume. */
int nuSoundKeySetOnHandle(unsigned short bank, unsigned short tone, short a, short b, SoundReq *voice, float vol)
{
    if (IsBankSlotFree(bank) == 0x80000010)
        return 0x80000010;
    if (tone >= BankToneCount(bank))
        return 0x80000011;
    return StartTone(bank, tone, vol, a, b, voice, 0, -1, 1.0f);
}

/* @implements 0x10c2bc us SoundKeyOnBusPlain
   WHAT IT DOES: Starts tone of the bank named name on a bus. */
int SoundKeyOnBusPlain(unsigned short name, unsigned short tone, signed char bus, SoundReq *voice)
{
    int id = FindBankByName(name);

    if (id < 0)
        return id;
    if (tone >= BankToneCount(id))
        return 0x80000011;
    return StartTone(id, tone, 1.0f, 0, 0, voice, 0, bus, 1.0f);
}

/* @implements 0x10c360 us SoundKeyOnBus
   WHAT IT DOES: Starts tone of the bank named name on a bus with start settings and a
   volume. */
int SoundKeyOnBus(unsigned short name, unsigned short tone, signed char bus, short a, short b, SoundReq *voice, float vol)
{
    int id = FindBankByName(name);

    if (id < 0)
        return id;
    if (tone >= BankToneCount(id))
        return 0x80000011;
    return StartTone(id, tone, vol, a, b, voice, 0, bus, 1.0f);
}

/* @implements 0x10c428 us SoundKeyOnBusHandlePlain
   WHAT IT DOES: Starts tone of a bank on a bus. */
int SoundKeyOnBusHandlePlain(unsigned short bank, unsigned short tone, signed char bus, SoundReq *voice)
{
    if (IsBankSlotFree(bank) == 0x80000010)
        return 0x80000010;
    if (tone >= BankToneCount(bank))
        return 0x80000011;
    return StartTone(bank, tone, 1.0f, 0, 0, voice, 0, bus, 1.0f);
}

/* @implements 0x10c4d4 us SoundKeyOnBusHandle
   WHAT IT DOES: Starts tone of a bank on a bus with start settings and a volume. */
int SoundKeyOnBusHandle(unsigned short bank, unsigned short tone, signed char bus, short a, short b, SoundReq *voice, float vol)
{
    if (IsBankSlotFree(bank) == 0x80000010)
        return 0x80000010;
    if (tone >= BankToneCount(bank))
        return 0x80000011;
    return StartTone(bank, tone, vol, a, b, voice, 0, bus, 1.0f);
}

/* @implements 0x10c5a4 us nuSoundKeyOff
   WHAT IT DOES: Stops a playing sound: finds its voice by key, keys it off, clears the
   handle and frees the voice. 1 when the handle holds no sound. */
int nuSoundKeyOff(SoundReq *r)
{
    int ch;

    if (!r->key)
        return 1;
    ch = FindSasVoiceByKey(0, r->key);
    if ((unsigned int)ch >= 32)
        return 0x8000001a;
    StopSasVoice(ch);
    DropDelayedSounds(r);
    FreeGroupVoice(ch);
    return 0;
}

/* @implements 0x10c624 us StopVoice
   WHAT IT DOES: Stops voice ch. */
int StopVoice(signed char ch)
{
    if ((unsigned char)ch < 32) {
        StopVoiceGroup(ch);
        return 0;
    }
    return 0x80000000;
}

/* @implements 0x10c65c us nuSoundKeyAllOff
   WHAT IT DOES: Stops all 32 voices. */
int nuSoundKeyAllOff(void)
{
    int i;

    for (i = 0; i < 32; i++)
        StopVoiceGroup(i);
    return 0;
}

/* @implements 0x10c698 us SoundVolume
   WHAT IT DOES: A handle's volume (0 for no handle or a bad voice). */
float SoundVolume(SoundReq *r)
{
    float v = 0.0f;

    if (r && r->ch < 32)
        v = r->vol;
    return v;
}

/* @implements 0x10c6bc us SoundPan
   WHAT IT DOES: A handle's pan. */
int SoundPan(SoundReq *r)
{
    int v = 0;

    if (r && r->ch < 32)
        v = r->pan;
    return v;
}

/* @implements 0x10c6dc us SoundPitch
   WHAT IT DOES: A handle's pitch. */
int SoundPitch(SoundReq *r)
{
    int v = 0;

    if (r && r->ch < 32)
        v = r->pitch;
    return v;
}

/* @implements 0x10c6fc us nuSoundSetVolPanPitch
   WHAT IT DOES: Sets a playing sound's volume, pan and pitch. */
int nuSoundSetVolPanPitch(SoundReq *r, short pan, short pitch, float vol)
{
    if ((unsigned int)r->ch >= 32)
        return 0x8000001a;
    r->vol = vol;
    r->pan = pan;
    r->pitch = pitch;
    SetVoiceVolPanPitch(r->ch, pan, pitch, vol);
    UpdateDelayedSound(r);
    return 0;
}

/* @implements 0x10c764 us nuSoundSetVol
   WHAT IT DOES: Sets a playing sound's volume. */
int nuSoundSetVol(SoundReq *r, float vol)
{
    if ((unsigned int)r->ch >= 32)
        return 0x8000001a;
    r->vol = vol;
    SetVoiceVolume(r->ch, vol);
    UpdateDelayedSound(r);
    return 0;
}

/* @implements 0x10c7b4 us nuSoundSetPan
   WHAT IT DOES: Sets a playing sound's pan. */
int nuSoundSetPan(short pan, SoundReq *r)
{
    if ((unsigned int)r->ch >= 32)
        return 0x8000001a;
    r->pan = pan;
    SetVoicePan(r->ch, pan);
    UpdateDelayedSound(r);
    return 0;
}

/* @implements 0x10c810 us nuSoundSetPitch
   WHAT IT DOES: Sets a playing sound's pitch. */
int nuSoundSetPitch(short pitch, SoundReq *r)
{
    if ((unsigned int)r->ch >= 32)
        return 0x8000001a;
    r->pitch = pitch;
    SetVoicePitch(r->ch, pitch);
    UpdateDelayedSound(r);
    return 0;
}

/* @implements 0x10c86c us SoundHasEnded
   WHAT IT DOES: 0 while the handle's sound still plays, 1 once it has ended. */
int SoundHasEnded(SoundReq *r)
{
    int ch = r->ch;
    SasVoice *v;

    if ((unsigned int)ch >= 32)
        return 0x80000000;
    if (!r->key)
        return 1;
    ch = FindSasVoiceByKey(0, r->key);
    if (ch == 0x80000000)
        return 1;
    v = GetSasVoice(0, ch);
    if (v->on && v->key)
        return 0;
    return 1;
}

/* @implements 0x10c8f4 us BusLevel1
   WHAT IT DOES: Bus ch's first level. */
int BusLevel1(signed char ch)
{
    return GroupFreeSlots(ch);
}

/* @implements 0x10c910 us BusLevel2
   WHAT IT DOES: Bus ch's second level. */
int BusLevel2(signed char ch)
{
    return GroupVoiceLimit(ch);
}

/* @implements 0x10c92c us VoicesInUse
   WHAT IT DOES: The number of voices in use. */
int VoicesInUse(void)
{
    return CopySasVoiceStates();
}
