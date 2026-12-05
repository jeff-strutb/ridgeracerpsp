/* The sound effect bank object file (retail 0x0932c0 to 0x093680): one global object that
   plays the game's eleven fixed sound effects through the sound player g_sePlayer. Each
   effect has an enable flag; a request plays the effect's voice at the object's volume.
   The static data's startup and shutdown entries close the object file. */

extern "C" {
void *GetSePlayer(void);
int SePlayerPlay(void *player, int state, int voice, float volume) __asm__("_ZN9CSePlayer12PlayByHandleEiif");
int SePlayerStopChannel(void *player) __asm__("_ZN9CSePlayer11StopChannelEi");
int SePlayerStopAll(void *player) __asm__("_ZN9CSePlayer7StopAllEv");
int SePlayerSetChannelVolume(void *player) __asm__("_ZN9CSePlayer16SetChannelVolumeEif");
int SePlayerIsChannelFree(void *player) __asm__("_ZN9CSePlayer13IsChannelFreeEi");
void SePlayerSetAllVolume(void *player, float volume) __asm__("_ZN9CSePlayer12SetAllVolumeEf");
}

class CSeBank {
public:
    CSeBank();
    ~CSeBank();
    static CSeBank *GetInstance();
    static void Shutdown();
    void Init();
    void Reset();
    int Play(int se);
    int StopChannel();
    int StopAll();
    int SetChannelVolume();
    int IsChannelFree();
    void EnableEffect(int se);
    void DisableEffect(int se);
    void EnableAll();
    void DisableAll();
    void SetVolume(float volume);
    float GetVolume();
    int GetVoiceForEffect(int se);

    int bank;
    void *player;
    unsigned char enabled[11];
    float masterVolume;
};

static CSeBank g_seBank;

/* @implements 0x0932c0 us _ZN7CSeBankC2Ev
   WHAT IT DOES: Constructs the bank by initialising it (base object constructor). */
/* @implements 0x0932dc us _ZN7CSeBankC1Ev
   WHAT IT DOES: Constructs the bank by initialising it (complete object constructor). */
CSeBank::CSeBank()
{
    Init();
}

/* @implements 0x0932f8 us _ZN7CSeBankD2Ev
   WHAT IT DOES: Destroys the bank by shutting it down (base object destructor). */
/* @implements 0x093314 us _ZN7CSeBankD1Ev
   WHAT IT DOES: Destroys the bank by shutting it down (complete object destructor). */
CSeBank::~CSeBank()
{
    Reset();
}

/* @implements 0x093330 us _ZN7CSeBank11GetInstanceEv
   WHAT IT DOES: Returns the one global bank. */
CSeBank *CSeBank::GetInstance()
{
    return &g_seBank;
}

/* @implements 0x09333c us _ZN7CSeBank8ShutdownEv
   WHAT IT DOES: Shuts the global bank down: stops its player and enables every effect. */
void CSeBank::Shutdown()
{
    GetInstance()->Reset();
}

/* @implements 0x093360 us _ZN7CSeBank4InitEv
   WHAT IT DOES: Attaches the sound player, marks the bank ready, enables all eleven effects
   and sets the volume to full. */
void CSeBank::Init()
{
    int i;
    player = GetSePlayer();
    bank = 1;
    for (i = 0; i < 11; i++)
        enabled[i] = 1;
    masterVolume = 1.0f;
}

/* @implements 0x0933b8 us _ZN7CSeBank5ResetEv
   WHAT IT DOES: Stops the player and enables every effect again. */
void CSeBank::Reset()
{
    int i;
    StopAll();
    for (i = 0; i < 11; i++)
        enabled[i] = 1;
}

/* @implements 0x0933f8 us _ZN7CSeBank4PlayEi
   WHAT IT DOES: Plays an effect if it is enabled, on its voice at the bank's volume; returns
   the player's result, or -1 for a disabled effect. */
int CSeBank::Play(int se)
{
    if (enabled[se]) {
        bank = 1;
        return SePlayerPlay(player, bank, GetVoiceForEffect(se), masterVolume);
    }
    return -1;
}

/* @implements 0x093448 us _ZN7CSeBank11StopChannelEv
   WHAT IT DOES: Forwards to the player (0x0f6864). */
int CSeBank::StopChannel()
{
    return SePlayerStopChannel(player);
}

/* @implements 0x093464 us _ZN7CSeBank7StopAllEv
   WHAT IT DOES: Stops the player (0x0f6894). */
int CSeBank::StopAll()
{
    return SePlayerStopAll(player);
}

/* @implements 0x093480 us _ZN7CSeBank16SetChannelVolumeEv
   WHAT IT DOES: Forwards to the player (0x0f68d8). */
int CSeBank::SetChannelVolume()
{
    return SePlayerSetChannelVolume(player);
}

/* @implements 0x09349c us _ZN7CSeBank13IsChannelFreeEv
   WHAT IT DOES: Forwards to the player (0x0f6954). */
int CSeBank::IsChannelFree()
{
    return SePlayerIsChannelFree(player);
}

/* @implements 0x0934b8 us _ZN7CSeBank12EnableEffectEi
   WHAT IT DOES: Enables one effect. */
void CSeBank::EnableEffect(int se)
{
    enabled[se] = 1;
}

/* @implements 0x0934c8 us _ZN7CSeBank13DisableEffectEi
   WHAT IT DOES: Disables one effect. */
void CSeBank::DisableEffect(int se)
{
    enabled[se] = 0;
}

/* @implements 0x0934d4 us _ZN7CSeBank9EnableAllEv
   WHAT IT DOES: Enables every effect. */
void CSeBank::EnableAll()
{
    int i;
    for (i = 0; i < 11; i++)
        enabled[i] = 1;
}

/* @implements 0x0934f8 us _ZN7CSeBank10DisableAllEv
   WHAT IT DOES: Disables every effect. */
void CSeBank::DisableAll()
{
    int i;
    for (i = 0; i < 11; i++)
        enabled[i] = 0;
}

/* @implements 0x093518 us _ZN7CSeBank9SetVolumeEf
   WHAT IT DOES: Sets the bank's volume and passes it to the player. */
void CSeBank::SetVolume(float volume)
{
    masterVolume = volume;
    SePlayerSetAllVolume(player, volume);
}

/* @implements 0x093538 us _ZN7CSeBank9GetVolumeEv
   WHAT IT DOES: Returns the bank's volume. */
float CSeBank::GetVolume()
{
    return masterVolume;
}

/* @implements 0x093540 us _ZN7CSeBank17GetVoiceForEffectEi
   WHAT IT DOES: Maps an effect number to the voice that plays it; unknown effects use
   voice 8. */
int CSeBank::GetVoiceForEffect(int se)
{
    int v;
    switch (se) {
    case 0: v = 3; break;
    case 1: v = 4; break;
    case 2: v = 0; break;
    case 3: v = 6; break;
    case 4: v = 10; break;
    case 5: v = 7; break;
    case 6: v = 8; break;
    case 7: v = 5; break;
    case 8: v = 9; break;
    case 9: v = 2; break;
    case 10: v = 1; break;
    default: v = 8; break;
    }
    return v;
}

/* @implements 0x0935c4 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global bank at startup and destroys it at shutdown. */
/* @implements 0x093640 us _GLOBAL__I_
   WHAT IT DOES: Startup entry of the object file's static data. */
/* @implements 0x093660 us _GLOBAL__D_
   WHAT IT DOES: Shutdown entry of the object file's static data. */
