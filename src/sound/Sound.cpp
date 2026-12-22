/* The sound system (retail 0x01c2cc to 0x01ca80): starting the sound library, the stack of
   sound banks loaded from the disc and pushed to the sound processor, and the eight volume
   settings. One global object holds it all. The static data's startup and shutdown entries
   close the object file (0x01ca30 to 0x01ca78). */

#include <stdio.h>
#include <stdlib.h>

int OpenDataFile(const char *, int, int);
int GetDataFileSize(int);
void ReadDataFile(int, void *, int);
void CloseDataFile(int);

extern "C" {
int StartNuSound(int size, void *config);
void InitDiscStreams(int);
void SetStreamBuffers(int, int, int, int);
void AllocStreamBuffers(void);
void SetStreamLoopCallback(int, int);
void InitAtracChannels(int, int);
int CreateSound3D(void);
void Sound3DSetDopplerScale(float);
int NuSoundSetOutputMode(int);
float GetBusVolume(int channel);
void SetBusPanVolume(int, int, float);
void SetBusVolume(int channel, float volume);
int NuSoundLoadBank(void *hd, void *bd, unsigned short *id);
int Sound3DLoadBank(void *hd, void *bd, unsigned short *id);
void NuSoundReleaseLastBank(void);
int NuSoundGetBankStatus(unsigned short id, unsigned short *status);
void Sound3DStep(int);
void StepNuSound(int);
void Printf(char *buf, int size, const char *fmt, ...);
}

extern char g_logBuffer[];

/* A sound bank's header and sample data addresses, as the bank stack records them. */
struct CBankInfo {
    int ch;
    short idx;
    short bank;
    int key;
    int entryWord10;
    int vol;
    short pan;
    int delay;
    short pitch;
    short bus;
    int flagBit2;
};

class CSound {
public:
    ~CSound() {}
    void Start(void *config);
    int PushBank(void *hd, void *bd, int is3d, unsigned short *out);
    void PopBank();
    void PopAllBanks();
    void ClearBankInfo(CBankInfo *info);
    void Update();
    void SetVolumePercent(int which, int percent);
    float GetVolume(int which);
    void *ReadFile(const char *name);
    int LoadBank(const char *name, int is3d, unsigned short *out);

    int count;
    int top;
    int state[64];
    void *hd[64];
    void *bd[64];
    float volume[8];
};

CSound g_sound;
int g_soundUpdateTick;
int g_soundExtraMs;

/* @implements 0x01c2cc us _ZN6CSound5StartEPv
   WHAT IT DOES: Starts the sound library with the given configuration, or with the one in
   Sound/nus_config_ps2.txt when none is given (stopping with an error report if it fails),
   sets up the output, empties the bank stack and records the library's eight default
   volumes. */
void CSound::Start(void *config)
{
    int r;

    if (config) {
        r = StartNuSound(0x4b0000, config);
        if (r) {
            Printf(g_logBuffer, 128, "NU Sound Init Error : %x \n", r);
            for (;;)
                ;
        }
    } else {
        config = ReadFile("Sound/nus_config_ps2.txt");
        r = StartNuSound(0x4b0000, config);
        if (r) {
            Printf(g_logBuffer, 128, "NU Sound Init Error : %x \n", r);
            for (;;)
                ;
        }
        free(config);
    }
    InitDiscStreams(1);
    SetStreamBuffers(0, 0x20000, 0x4000, 1);
    AllocStreamBuffers();
    SetStreamLoopCallback(0, 0);
    InitAtracChannels(0, 0);
    CreateSound3D();
    Sound3DSetDopplerScale(1.0f);
    NuSoundSetOutputMode(1);
    count = -10;
    top = -1;
    volume[0] = GetBusVolume(28);
    volume[1] = GetBusVolume(29);
    volume[2] = GetBusVolume(30);
    volume[3] = GetBusVolume(0);
    volume[4] = GetBusVolume(10);
    volume[5] = GetBusVolume(11);
    volume[6] = GetBusVolume(14);
    volume[7] = GetBusVolume(15);
    SetBusPanVolume(1, 64, 0.8f);
}

/* @implements 0x01c458 us _ZN6CSound8PushBankEPvS0_iPt
   WHAT IT DOES: Pushes a sound bank (header and sample data already in memory) to the sound
   processor, as a 3D bank when asked. On success it records the bank on the stack under the
   id the library gave it and hands the id back; otherwise it reports and returns the error. */
int CSound::PushBank(void *h, void *b, int is3d, unsigned short *out)
{
    unsigned short id;
    int r;

    if (is3d == 1) {
        r = Sound3DLoadBank(h, b, &id);
        if (r != 0) {
            Printf(g_logBuffer, 128, "Bank Puch Failed. code:%x\n", r);
            return r;
        }
    } else {
        r = NuSoundLoadBank(h, b, &id);
        if (r != 0) {
            Printf(g_logBuffer, 128, "Bank Puch Failed. code:%x\n", r);
            return r;
        }
    }
    state[id] = 1;
    hd[id] = h;
    bd[id] = b;
    top = id;
    count = id;
    Printf(g_logBuffer, 128, "hd_addr:%x bd_addr:%x tmp:%d\n", h, b, id);
    if (out)
        *out = id;
    return 0;
}

/* @implements 0x01c578 us _ZN6CSound7PopBankEv
   WHAT IT DOES: Pops the most recently pushed sound bank, if any, and marks its slot free. */
void CSound::PopBank()
{
    if (top >= 0) {
        NuSoundReleaseLastBank();
        Printf(g_logBuffer, 128, "BankPop %d\n", top);
        state[top--] = 0;
    }
}

/* @implements 0x01c5dc us _ZN6CSound11PopAllBanksEv
   WHAT IT DOES: Pops every sound bank. */
void CSound::PopAllBanks()
{
    while (top >= 0)
        PopBank();
}

/* @implements 0x01c618 us _ZN6CSound13ClearBankInfoEP9CBankInfo
   WHAT IT DOES: Clears a bank description. */
void CSound::ClearBankInfo(CBankInfo *info)
{
    info->ch = 0;
    info->idx = 0;
    info->bank = 0;
    info->key = 0;
    info->entryWord10 = 0;
    info->vol = 0;
    info->pan = 0;
    info->delay = 0;
    info->pitch = 0;
    info->bus = 0;
    info->flagBit2 = 0;
}

/* @implements 0x01c648 us _ZN6CSound6UpdateEv
   WHAT IT DOES: Called every frame: steps the library's update (on alternating channels), then
   checks every bank still being transferred to the sound processor. When all banks are in
   place it reports the transfer finished and stops checking. */
void CSound::Update()
{
    int i, done;
    unsigned short status;

    if (g_soundUpdateTick++ % 3 == 0) {
        Sound3DStep(g_soundExtraMs + 16);
        StepNuSound(g_soundExtraMs + 16);
    } else {
        Sound3DStep(g_soundExtraMs + 17);
        StepNuSound(g_soundExtraMs + 17);
    }
    g_soundExtraMs = 0;
    for (i = 0, done = 0; i <= count; i++) {
        if (state[i] == 1) {
            NuSoundGetBankStatus(i, &status);
            if (status == 3) {
                done++;
                state[i] = 4;
            }
        } else {
            done++;
        }
    }
    if (done == count + 1) {
        Printf(g_logBuffer, 128, "Bank Transfer End\n");
        count = -10;
    }
}

/* @implements 0x01c7a4 us _ZN6CSound16SetVolumePercentEii
   WHAT IT DOES: Sets one of the eight volumes to the given percentage of its default. */
void CSound::SetVolumePercent(int which, int percent)
{
    float f = (float)percent / 100.0f;

    switch (which) {
    case 1:
        SetBusVolume(28, volume[0] * f);
        break;
    case 0:
        SetBusVolume(30, volume[2] * f);
        break;
    case 2:
        SetBusVolume(29, volume[1] * f);
        break;
    case 3:
        SetBusVolume(0, volume[3] * f);
        break;
    case 4:
        SetBusVolume(10, volume[4] * f);
        break;
    case 5:
        SetBusVolume(11, volume[5] * f);
        break;
    case 6:
        SetBusVolume(14, volume[6] * f);
        break;
    case 7:
        SetBusVolume(15, volume[7] * f);
        break;
    }
}

/* @implements 0x01c858 us _ZN6CSound9GetVolumeEi
   WHAT IT DOES: Returns the current level of one of the first three volumes. */
float CSound::GetVolume(int which)
{
    switch (which) {
    case 0:
        return GetBusVolume(30);
    case 1:
        return GetBusVolume(28);
    case 2:
        return GetBusVolume(29);
    }
}

/* @implements 0x01c8b0 us _ZN6CSound8ReadFileEPKc
   WHAT IT DOES: Reads a whole file from the data folder into newly allocated memory and returns
   it; it stops with an error report if the file cannot be opened. */
void *CSound::ReadFile(const char *name)
{
    int fd = OpenDataFile(name, 0, 2);
    if (fd >= 0) {
        Printf(g_logBuffer, 128, "FileOpen:%s\n", name);
        int size = GetDataFileSize(fd);
        void *buf = malloc(size);
        ReadDataFile(fd, buf, size);
        CloseDataFile(fd);
        return buf;
    }
    Printf(g_logBuffer, 128, "FileCan'tOpen:%s\n", name);
    for (;;)
        ;
}

/* @implements 0x01c96c us _ZN6CSound8LoadBankEPKciPt
   WHAT IT DOES: Loads a sound bank by name (the header from name.phd, or name.p3d for a 3D
   bank, and the samples from name.pbd) and pushes it to the sound processor. */
int CSound::LoadBank(const char *name, int is3d, unsigned short *out)
{
    char h[80];
    char b[80];

    sprintf(b, "%s.pbd", name);
    if (is3d)
        sprintf(h, "%s.p3d", name);
    else
        sprintf(h, "%s.phd", name);
    void *hdata = ReadFile(h);
    return PushBank(hdata, ReadFile(b), is3d, out);
}

/* @implements 0x01ca30 us __static_initialization_and_destruction_0
   WHAT IT DOES: The sound object needs no work at startup or shutdown. */

/* @implements 0x01ca38 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x01ca58 us _GLOBAL__D_
   WHAT IT DOES: The shutdown entry for this file's static data. */
