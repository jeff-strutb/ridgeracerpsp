/* The environment sound object file (retail 0x096e18 to 0x0970e4): one global CEnviron
   that owns a small tone record and a sound player sub-object (0x0fa28c). Start plays the
   record's sound through the player and logs it; Stop logs and stops the environment
   sound. The static data's startup and shutdown entries close the object file; the tone
   record's methods are their own object file (EnvBank.cpp). */

void SoundDebugPrint(const char *fmt, ...);

extern "C" {
void CVoiceCtor(void *player) __asm__("_ZN6CVoiceC1Ev");
int VoiceKeyOnHandle(void *player, int handle, int tone) __asm__("_ZN6CVoice11KeyOnHandleEtt");
void GetBankIdByHandle(int handle, int *id);
void VoiceMgrKeyOffAll(void) __asm__("_ZN9CVoiceMgr9KeyOffAllEv");
}

struct CEnvBank {
    CEnvBank();
    void Clear();

    int loadCount;
    unsigned short bankHandle;
};

struct CEnvPlayer {
    CEnvPlayer() { CVoiceCtor(this); }
    ~CEnvPlayer() {}
    int m0;
};

class CEnviron {
public:
    CEnviron();
    ~CEnviron();
    void EnvironStepStub();
    int Start();
    void Stop();

    CEnvBank *bank;
    CEnvPlayer player;
};

static CEnviron g_environ;

/* @implements 0x096e18 us _ZN8CEnvironC2Ev
   WHAT IT DOES: Constructs the player sub-object, allocates the tone record and clears it
   (base object constructor). */
/* @implements 0x096e84 us _ZN8CEnvironC1Ev
   WHAT IT DOES: Same as the base object constructor (complete object constructor). */
CEnviron::CEnviron()
{
    bank = new CEnvBank;
    bank->Clear();
}

/* @implements 0x096ef0 us _ZN8CEnvironD2Ev
   WHAT IT DOES: Frees the tone record if there is one (base object destructor). */
/* @implements 0x096f2c us _ZN8CEnvironD1Ev
   WHAT IT DOES: Same as the base object destructor (complete object destructor). */
CEnviron::~CEnviron()
{
    if (bank) {
        delete bank;
        bank = 0;
    }
}

/* @implements 0x096f68 us EnvironStepStub
   WHAT IT DOES: Nothing (empty step). */
void CEnviron::EnvironStepStub()
{
}

/* @implements 0x096f70 us _ZN8CEnviron5StartEv
   WHAT IT DOES: Starts the environment sound: plays the record's handle on the player with
   tone 0, looks up the handle's id, logs handle, id, tone and the player's result, and
   returns that result. */
int CEnviron::Start()
{
    int handle = bank->bankHandle;
    int ret = VoiceKeyOnHandle(&player, handle, 0);
    int id;
    GetBankIdByHandle(handle, &id);
    SoundDebugPrint("Sound: CEnviron: Start: handle:%d id:%d tone:%d ret:%d\n", handle, id, 0, ret);
    return ret;
}

/* @implements 0x096fdc us _ZN8CEnviron4StopEv
   WHAT IT DOES: Logs and stops the environment sound. */
void CEnviron::Stop()
{
    SoundDebugPrint("Sound: CEnviron: Stop\n");
    VoiceMgrKeyOffAll();
}

/* @implements 0x097004 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global environment object at startup and destroys it at
   shutdown. */
/* @implements 0x097080 us _GLOBAL__I_
   WHAT IT DOES: Startup entry of the object file's static data. */
/* @implements 0x0970a0 us _GLOBAL__D_
   WHAT IT DOES: Shutdown entry of the object file's static data. */
