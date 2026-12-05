/* The sound voice object file (retail 0x0fa284 to 0x0fa7f0; its debug prints say "CVoice"
   and "CVoiceMgr"). A 36 byte voice wraps the sound library's voice calls (key on by bank
   id or handle, volume, pan, pitch, fades, finished test) and reports their error codes;
   the voice manager's calls pause, resume and key off every voice. */

void SoundDebugPrint(const char *fmt, ...);

extern "C" {
/* The sound library (nuSound). */
int nuSoundSetPauseMode(int pause);
int nuSoundKeyOnID(unsigned short bank, unsigned short tone, void *voice);
int nuSoundKeySetOnID(unsigned short bank, unsigned short tone, int a, int b, void *voice, float vol);
int nuSoundKeyOnHandle(unsigned short bank, unsigned short tone, void *voice);
int nuSoundKeyOff(void *voice);
int nuSoundKeyAllOff(void);
int nuSoundSetVolPanPitch(void *voice, short a, short b);
int nuSoundSetVol(void *voice, int vol);
int nuSoundSetPan(short pan, void *voice);
int nuSoundSetPitch(short pitch, void *voice);
int SoundHasEnded(void *voice);
int nuSoundFade(int time, void *voice);
int nuSoundFadeKeyOnID(unsigned short bank, unsigned short tone, int time, void *voice, float vol);
int nuSoundFadeKeyOff(int time, void *voice);
}

class CVoice {
public:
    CVoice();
    int KeyOn(unsigned int key);
    int KeyOnID(unsigned short bank, unsigned short tone);
    int KeyOnHandle(unsigned short bank, unsigned short tone);
    int KeyOnIDVol(unsigned short bank, unsigned short tone, float vol);
    int KeyOff();
    int SetVol(int vol);
    int SetPan(short pan);
    int SetPitch(short pitch);
    int SetVolPanPitch(short a, short b);
    int Fade(int time);
    int FadeKeyOff(int time);
    int FadeKeyOnID(unsigned short bank, unsigned short tone, int time, float vol);
    int IsFinished();

    int m0[2];
    int key;
    int m12[6];
};

/* The voice manager. */
struct CVoiceMgr {
    static int SetPauseOn();
    static int SetPauseOff();
    static int KeyOffAll();
};

/* @implements 0x0fa284 us _ZN6CVoiceC2Ev
   WHAT IT DOES: Makes an idle voice (base object constructor). */
/* @implements 0x0fa28c us _ZN6CVoiceC1Ev
   WHAT IT DOES: The same, complete object constructor. */
CVoice::CVoice()
{
    key = 0;
}

/* @implements 0x0fa294 us _ZN6CVoice5KeyOnEj
   WHAT IT DOES: Keys on the tone of a packed bank and tone key. Returns -1 on an error. */
int CVoice::KeyOn(unsigned int key)
{
    int r = nuSoundKeyOnID(key >> 16, key, this);
    if (r < 0) {
        SoundDebugPrint("CVoice: KeyOn Failed! nuSoundKeyOnID Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa2e8 us _ZN6CVoice7KeyOnIDEtt
   WHAT IT DOES: Keys on a tone of a bank given by id. Returns -1 on an error. */
int CVoice::KeyOnID(unsigned short bank, unsigned short tone)
{
    int r = nuSoundKeyOnID(bank, tone, this);
    if (r < 0) {
        SoundDebugPrint("CVoice: KeyOnID Failed! nuSoundKeyOnID ErrorCode[0x%x] BankId[%d] ToneNo[%d]\n", r,
                 bank, tone);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa354 us _ZN6CVoice11KeyOnHandleEtt
   WHAT IT DOES: Keys on a tone of a bank given by handle. Returns -1 on an error. */
int CVoice::KeyOnHandle(unsigned short bank, unsigned short tone)
{
    int r = nuSoundKeyOnHandle(bank, tone, this);
    if (r < 0) {
        SoundDebugPrint("CVoice: KeyOnHandle Failed! nuSoundKeyOnHandle ErrorCode[0x%x] BankHandle[%d] "
                 "ToneNo[%d]\n",
                 r, bank, tone);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa3c0 us _ZN6CVoice10KeyOnIDVolEttf
   WHAT IT DOES: Keys on a tone of a bank given by id at a volume. Returns -1 on an error. */
int CVoice::KeyOnIDVol(unsigned short bank, unsigned short tone, float vol)
{
    int r = nuSoundKeySetOnID(bank, tone, 0, 0, this, vol);
    if (r < 0) {
        SoundDebugPrint("CVoice: KeyOnID Failed! nuSoundKeySetOnID ErrorCode[0x%x] BankId[%d] ToneNo[%d] "
                 "Vol[%f]\n",
                 r, bank, tone, vol);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa458 us _ZN6CVoice6KeyOffEv
   WHAT IT DOES: Keys the voice off. Returns -1 on an error. */
int CVoice::KeyOff()
{
    return nuSoundKeyOff(this) < 0 ? -1 : 0;
}

/* @implements 0x0fa47c us _ZN6CVoice6SetVolEi
   WHAT IT DOES: Sets the voice's volume. Returns -1 on an error. */
int CVoice::SetVol(int vol)
{
    int r = nuSoundSetVol(this, vol);
    if (r < 0) {
        SoundDebugPrint("CVoice: SetVol Failed! nuSoundSetVol Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa4c0 us _ZN6CVoice6SetPanEs
   WHAT IT DOES: Sets the voice's pan. Returns -1 on an error. */
int CVoice::SetPan(short pan)
{
    int r = nuSoundSetPan(pan, this);
    if (r < 0) {
        SoundDebugPrint("CVoice: SetPan Failed! nuSoundSetPan Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa510 us _ZN6CVoice8SetPitchEs
   WHAT IT DOES: Sets the voice's pitch. Returns -1 on an error. */
int CVoice::SetPitch(short pitch)
{
    int r = nuSoundSetPitch(pitch, this);
    if (r < 0) {
        SoundDebugPrint("CVoice: SetPitch Failed! nuSoundSetPitch Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa560 us _ZN6CVoice14SetVolPanPitchEss
   WHAT IT DOES: Sets the voice's volume, pan and pitch together. Returns -1 on an error. */
int CVoice::SetVolPanPitch(short a, short b)
{
    int r = nuSoundSetVolPanPitch(this, a, b);
    if (r < 0) {
        SoundDebugPrint("CVoice: SetVolPanPitch Failed! nuSoundSetVolPanPitch Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa5a8 us _ZN6CVoice4FadeEi
   WHAT IT DOES: Fades the voice. Returns -1 on an error. */
int CVoice::Fade(int time)
{
    int r = nuSoundFade(time, this);
    if (r < 0) {
        SoundDebugPrint("CVoice: Fade Failed! nuSoundFade Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa5f4 us _ZN6CVoice10FadeKeyOffEi
   WHAT IT DOES: Fades the voice out and keys it off. Returns -1 on an error. */
int CVoice::FadeKeyOff(int time)
{
    int r = nuSoundFadeKeyOff(time, this);
    if (r < 0) {
        SoundDebugPrint("CVoice: FadeKeyOff Failed! nuSoundFadeKeyOff Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa640 us _ZN6CVoice11FadeKeyOnIDEttif
   WHAT IT DOES: Keys on a tone of a bank given by id, fading in to a volume. Returns -1 on
   an error. */
int CVoice::FadeKeyOnID(unsigned short bank, unsigned short tone, int time, float vol)
{
    int r = nuSoundFadeKeyOnID(bank, tone, time, this, vol);
    if (r < 0) {
        SoundDebugPrint("CVoice: FadeKeyOnID Failed! nuSoundFadeKeyOnID Error Code: 0x%x BankId[%d] "
                 "ToneNo[%d] Vol[%f]\n",
                 r, bank, tone, vol);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa6d4 us _ZN6CVoice10IsFinishedEv
   WHAT IT DOES: Tells whether the voice has finished (an error counts as finished). */
int CVoice::IsFinished()
{
    int r = SoundHasEnded(this);
    switch (r) {
    case 0:
        return 0;
    case 1:
        return 1;
    default:
        SoundDebugPrint("CVoice: IsFinished Failed! nuSoundVoiceIsFinished Error Code: 0x%x \n", r);
        return 1;
    }
}

/* @implements 0x0fa724 us _ZN9CVoiceMgr10SetPauseOnEv
   WHAT IT DOES: Pauses every voice. Returns -1 on an error. */
int CVoiceMgr::SetPauseOn()
{
    int r = nuSoundSetPauseMode(1);
    if (r < 0) {
        SoundDebugPrint("CVoiceMgr: SetPauseOn Failed! nuSoundSetPauseMode Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa768 us _ZN9CVoiceMgr11SetPauseOffEv
   WHAT IT DOES: Resumes every voice. Returns -1 on an error. */
int CVoiceMgr::SetPauseOff()
{
    int r = nuSoundSetPauseMode(0);
    if (r < 0) {
        SoundDebugPrint("CVoiceMgr: SetPauseOff Failed! nuSoundSetPauseMode Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x0fa7ac us _ZN9CVoiceMgr9KeyOffAllEv
   WHAT IT DOES: Keys off every voice. Returns -1 on an error. */
int CVoiceMgr::KeyOffAll()
{
    int r = nuSoundKeyAllOff();
    if (r < 0) {
        SoundDebugPrint("CVoiceMgr: KeyOffAll Failed! nuSoundKeyAllOff Error Code: 0x%x \n", r);
        return -1;
    }
    return 0;
}
