/* The radio DJ interface object file (retail 0x093fb8 to 0x094488, Radio::CInterface). It owns
   the DJ's stream player (one global object), the course drive data reader and the voice
   condition table, and passes the race's events to them: setting up a course, starting and
   stopping, and asking the DJ to say something for a condition. */

extern "C" {
unsigned int sceKernelGetSystemTimeLow(void);
}

void SoundDebugPrint(const char *fmt, ...);

namespace Radio {

/* The DJ's stream player (its own object file). */
struct Opt;

class CPlayer {
public:
    CPlayer();
    ~CPlayer();
    int LoadScripts(void *data);
    void Clear();
    void Reset();
    void StopChannel();
    int Pause();
    int Resume();
    int Update();
    int SetCondition(unsigned short voice, short cond, const Opt *opt, int b);
    int IsSilent();
    int GetTableNo(int index);
    int paused;     /* 1 while the DJ is paused */
    int parts[3];   /* the speech queue, the select channel, the script tables */
};

/* The DJ's voice condition table (its own object file). */
class CTable {
public:
    CTable();
    void Clear();
    int RequestBanks();
    int TransferBanks();
    int AreBanksReady();
    int ReleaseBanks();
    int GetVoiceBank(int id);
    int transferred;    /* banks transferred to the sound memory */
    int djBank;         /* the DJ's voice bank */
    int raceBank;       /* the race's voice bank */
    int picked[3];      /* banks picked, then the two sound memory ids */
};

}

using Radio::CPlayer;
using Radio::CTable;

/* The course drive data reader (RadioDrive.cpp). */
class RadioDrive {
public:
    RadioDrive();
    ~RadioDrive();
    int Attach(void *data);
    void Update();
    int SelectCourse(const char *course);
    void ClearSelection();
    int state[19];
};

extern "C" {
void SeedSoundRandom(unsigned int seed);
}

extern CPlayer *g_radioPlayer;

namespace Radio {

class CInterface {
public:
    CInterface();
    ~CInterface() {}
    void Clear()
    {
        drive = 0;
        banks = 0;
        conditionPending = 0;
        stoppedBeforeStart = 0;
    }
    void Create(void *streamData, void *driveData);
    void Update();
    void Delete();
    void SetupCourse(const char *course);
    void Reset();
    int HasFinishedPendingCondition();
    void StopSpeech();
    void StopBeforeStart();
    void Pause();
    void Resume();
    int IsPaused();
    int RequestBanks();
    int ReleaseBanks();
    int TransferBanks();
    int AreBanksReady();
    int GetVoiceBank(int id);
    int SetCondition(short cond);

    CTable *banks;
    bool conditionPending;   /* a condition is pending */
    bool stoppedBeforeStart; /* stopped before the start */
    RadioDrive *drive;
};

/* @implements 0x093fb8 us _ZN5Radio10CInterfaceC2Ev
   WHAT IT DOES: Makes an interface with nothing created (base object constructor). */
/* @implements 0x093fcc us _ZN5Radio10CInterfaceC1Ev
   WHAT IT DOES: Makes an interface with nothing created (complete object constructor). */
CInterface::CInterface()
{
    drive = 0;
    banks = 0;
    conditionPending = 0;
    stoppedBeforeStart = 0;
}

/* @implements 0x093fe0 us _ZN5Radio10CInterface6CreateEPvS1_
   WHAT IT DOES: Creates the stream player, the drive data reader and the condition table,
   gives them their data, and seeds the DJ's random choices from the system clock. */
void CInterface::Create(void *streamData, void *driveData)
{
    g_radioPlayer = new CPlayer;
    drive = new RadioDrive;
    banks = new CTable;
    g_radioPlayer->LoadScripts(streamData);
    drive->Attach(driveData);
    banks->Clear();
    conditionPending = 0;
    stoppedBeforeStart = 0;
    SeedSoundRandom(sceKernelGetSystemTimeLow());
    SoundDebugPrint("Radio CInterface: Random Seed:%d\n", sceKernelGetSystemTimeLow());
}

/* @implements 0x0940e8 us _ZN5Radio10CInterface6UpdateEv
   WHAT IT DOES: The per frame step: runs the DJ player's step and the drive data reader's
   (empty) one. */
void CInterface::Update()
{
    g_radioPlayer->Update();
    drive->Update();
}

/* @implements 0x09411c us _ZN5Radio10CInterface6DeleteEv
   WHAT IT DOES: Deletes the drive data reader, the stream player and the condition table and
   clears the interface. */
void CInterface::Delete()
{
    delete drive;
    delete g_radioPlayer;
    if (banks)
        delete banks;
    g_radioPlayer = 0;
    Clear();
}

/* @implements 0x0941c8 us _ZN5Radio10CInterface11SetupCourseEPKc
   WHAT IT DOES: Sets up the player and the drive data for a course. */
void CInterface::SetupCourse(const char *course)
{
    g_radioPlayer->Clear();
    drive->SelectCourse(course);
    conditionPending = 0;
    stoppedBeforeStart = 0;
}

/* @implements 0x094214 us _ZN5Radio10CInterface5ResetEv
   WHAT IT DOES: Resets the player and the drive data. */
void CInterface::Reset()
{
    g_radioPlayer->Reset();
    drive->ClearSelection();
    conditionPending = 0;
    stoppedBeforeStart = 0;
}

/* @implements 0x094254 us _ZN5Radio10CInterface27HasFinishedPendingConditionEv
   WHAT IT DOES: Whether a condition (50 to 62, 78) is pending and the DJ has fallen silent:
   the DJ has finished saying it. */
int CInterface::HasFinishedPendingCondition()
{
    int r = 0;
    if (conditionPending)
        r = g_radioPlayer->IsSilent() == 1;
    return r;
}

/* @implements 0x094290 us _ZN5Radio10CInterface10StopSpeechEv
   WHAT IT DOES: Stops the DJ talking (stops the select channel). */
void CInterface::StopSpeech()
{
    g_radioPlayer->StopChannel();
}

/* @implements 0x0942b4 us _ZN5Radio10CInterface15StopBeforeStartEv
   WHAT IT DOES: Stops the DJ before the race starts and remembers that. */
void CInterface::StopBeforeStart()
{
    SoundDebugPrint("Radio CInterface: StopBeforeStart\n");
    stoppedBeforeStart = 1;
    StopSpeech();
}

/* @implements 0x0942f0 us _ZN5Radio10CInterface5PauseEv
   WHAT IT DOES: Pauses the DJ. */
void CInterface::Pause()
{
    g_radioPlayer->Pause();
}

/* @implements 0x094310 us _ZN5Radio10CInterface6ResumeEv
   WHAT IT DOES: Resumes the DJ. */
void CInterface::Resume()
{
    g_radioPlayer->Resume();
}

/* @implements 0x094330 us _ZN5Radio10CInterface8IsPausedEv
   WHAT IT DOES: Whether the DJ is paused. */
int CInterface::IsPaused()
{
    return g_radioPlayer->paused != 0;
}

/* @implements 0x094344 us _ZN5Radio10CInterface12RequestBanksEv
   WHAT IT DOES: Asks for the two voice banks of the race to be loaded. */
int CInterface::RequestBanks()
{
    return banks->RequestBanks();
}

/* @implements 0x094360 us _ZN5Radio10CInterface12ReleaseBanksEv
   WHAT IT DOES: Frees the voice banks from the sound memory. */
int CInterface::ReleaseBanks()
{
    return banks->ReleaseBanks();
}

/* @implements 0x09437c us _ZN5Radio10CInterface13TransferBanksEv
   WHAT IT DOES: Transfers the loaded voice banks to the sound memory. */
int CInterface::TransferBanks()
{
    return banks->TransferBanks();
}

/* @implements 0x094398 us _ZN5Radio10CInterface13AreBanksReadyEv
   WHAT IT DOES: Whether the voice banks are ready (always 1). */
int CInterface::AreBanksReady()
{
    return banks->AreBanksReady();
}

/* @implements 0x0943b4 us _ZN5Radio10CInterface12GetVoiceBankEi
   WHAT IT DOES: The sound memory id of the bank holding a voice (the voice id arrives
   in a1 and goes to the table unchanged). */
int CInterface::GetVoiceBank(int id)
{
    return banks->GetVoiceBank(id);
}

/* @implements 0x0943d0 us _ZN5Radio10CInterface12SetConditionEs
   WHAT IT DOES: Asks the DJ to talk about a condition. Conditions 50 to 62 and 78 mark a
   condition pending. Condition 0 is dropped once the player was stopped before the start.
   Returns 0, or -1 when the player refused. */
int CInterface::SetCondition(short cond)
{
    int c = cond;
    int bank;
    if (c >= 50) {
        if (c < 63)
            conditionPending = 1;
        else if (c == 78)
            conditionPending = 1;
    }
    if (c == 0) {
        if (stoppedBeforeStart) {
            SoundDebugPrint("Radio CInterface: SetCondition: Condition[%d] is Canceled\n", 0);
            return -1;
        }
        bank = banks->raceBank;
    } else {
        bank = banks->djBank;
    }
    int table = g_radioPlayer->GetTableNo(bank);
    if (g_radioPlayer->SetCondition((unsigned short)table, cond, 0, -1) < 0)
        return -1;
    return 0;
}

}

/* The DJ interface the race uses. */
Radio::CInterface g_radioInterface;

/* @implements 0x094488 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global DJ interface at startup (its destructor does nothing). */
/* @implements 0x0944cc us _GLOBAL__I_
   WHAT IT DOES: Startup entry of the object file's static data. */
/* @implements 0x0944ec us _GLOBAL__D_
   WHAT IT DOES: Shutdown entry of the object file's static data. */
