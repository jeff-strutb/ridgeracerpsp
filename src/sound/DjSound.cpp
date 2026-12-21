/* The DJ sound bank object file (retail 0x09232c to 0x092900). The menu DJ (g_menuDj) holds
   three sound bank slots (title, voice, music); loading picks the console language's
   sound header and DJ data from the archive manager and opens one bank per slot, freeing
   closes them again. The first function is the tail of the event detector's file. */

int GetLanguage();

class CPackage;
class CSequence {
public:
    CPackage *FindScenePlayer(const char *name);
    void RequestScene(const char *name);
};

extern "C" void Printf(void *log, int level, const char *fmt, ...);
extern "C" void SoundPushBank(void *p, void *a, void *b, int c, short *slot) __asm__("_ZN6CSound8PushBankEPvS0_iPt");
extern "C" void SoundPopBank(void *p) __asm__("_ZN6CSound7PopBankEv");

struct CPackage {
    void *FindFile(const char *name);
};

extern char g_sequence[];
extern char g_sound[];
extern char g_logBuffer[];

/* The event detector (its file ends here). */
class CDjDetect {
public:
    void RaiseEvent(int n);
    void RequestEvent78();
};

/* @implements 0x09232c us _ZN9CDjDetect14RequestEvent78Ev
   WHAT IT DOES: Sends the detector request 78. */
void CDjDetect::RequestEvent78()
{
    RaiseEvent(78);
}

class CDjSound {
public:
    CDjSound();
    ~CDjSound();
    void ReleaseLanguageData();
    void Load();
    void Free();
    void OpenBanks();
    void CloseBanks();

    short slot[3];
};

/* @implements 0x092348 us _ZN8CDjSoundC2Ev
   WHAT IT DOES: Builds the menu DJ with no banks open. */
CDjSound::CDjSound()
{
    for (int i = 0; i < 3; i++)
        slot[i] = -1;
}

/* @implements 0x092368 us _ZN8CDjSoundC1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x092388 us _ZN8CDjSoundD2Ev
   WHAT IT DOES: Nothing to release. */
CDjSound::~CDjSound()
{
}

/* @implements 0x092390 us _ZN8CDjSoundD1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x092398 us _ZN8CDjSound19ReleaseLanguageDataEv
   WHAT IT DOES: Releases the language's DJ data from the archive manager. */
void CDjSound::ReleaseLanguageData()
{
    if (GetLanguage() == 1)
        ((CSequence *)g_sequence)->RequestScene("MenuDj_En_Free");
    else if (GetLanguage() == 2)
        ((CSequence *)g_sequence)->RequestScene("MenuDj_Fr_Free");
    else if (GetLanguage() == 3)
        ((CSequence *)g_sequence)->RequestScene("MenuDj_Sp_Free");
    else if (GetLanguage() == 4)
        ((CSequence *)g_sequence)->RequestScene("MenuDj_Ge_Free");
    else if (GetLanguage() == 5)
        ((CSequence *)g_sequence)->RequestScene("MenuDj_It_Free");
    else if (GetLanguage() == 6)
        ((CSequence *)g_sequence)->RequestScene("MenuDj_En_Free");
    else
        ((CSequence *)g_sequence)->RequestScene("MenuDj_En_Free");
    Printf(g_logBuffer, 0x800000, "MenuDj_Free Data Loaded!!\n");
}

/* @implements 0x092488 us _ZN8CDjSound4LoadEv
   WHAT IT DOES: Loads the menu DJ's banks. */
void CDjSound::Load()
{
    OpenBanks();
}

/* @implements 0x0924a4 us _ZN8CDjSound4FreeEv
   WHAT IT DOES: Frees the menu DJ's banks. */
void CDjSound::Free()
{
    CloseBanks();
}

/* Opens the three banks from a sound header and a DJ data archive. */
#define OPEN_BANKS(hd, dj)                                                                    \
    do {                                                                                      \
        void *a = ((CSequence *)g_sequence)->FindScenePlayer(hd)->FindFile("TITLE");                                  \
        SoundPushBank(g_sound, a, ((CSequence *)g_sequence)->FindScenePlayer(dj)->FindFile("TITLE"), 0, &slot[0]);        \
        a = ((CSequence *)g_sequence)->FindScenePlayer(hd)->FindFile("S_VOICE");                                      \
        SoundPushBank(g_sound, a, ((CSequence *)g_sequence)->FindScenePlayer(dj)->FindFile("S_VOICE"), 0, &slot[1]);      \
        a = ((CSequence *)g_sequence)->FindScenePlayer(hd)->FindFile("S_BGM");                                        \
        SoundPushBank(g_sound, a, ((CSequence *)g_sequence)->FindScenePlayer(dj)->FindFile("S_BGM"), 0, &slot[2]);        \
    } while (0)

/* @implements 0x0924c0 us _ZN8CDjSound9OpenBanksEv
   WHAT IT DOES: Opens the title, voice and music banks for the console language (English by
   default). */
void CDjSound::OpenBanks()
{
    if (GetLanguage() == 1)
        OPEN_BANKS("SoundCommonHD_En", "MenuDj_En_Free");
    else if (GetLanguage() == 2)
        OPEN_BANKS("SoundCommonHD_Fr", "MenuDj_Fr_Free");
    else if (GetLanguage() == 3)
        OPEN_BANKS("SoundCommonHD_Sp", "MenuDj_Sp_Free");
    else if (GetLanguage() == 4)
        OPEN_BANKS("SoundCommonHD_Ge", "MenuDj_Ge_Free");
    else if (GetLanguage() == 5)
        OPEN_BANKS("SoundCommonHD_It", "MenuDj_It_Free");
    else if (GetLanguage() == 6)
        OPEN_BANKS("SoundCommonHD_En", "MenuDj_En_Free");
    else
        OPEN_BANKS("SoundCommonHD_En", "MenuDj_En_Free");
}

/* @implements 0x0927f0 us _ZN8CDjSound10CloseBanksEv
   WHAT IT DOES: Closes the three banks. */
void CDjSound::CloseBanks()
{
    for (int i = 0; i < 3; i++) {
        SoundPopBank(g_sound);
        slot[i] = -1;
    }
}

CDjSound g_menuDj;

/* @implements 0x09284c us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, constructs the menu DJ; at exit, destroys it. */

/* @implements 0x0928c0 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x0928e0 us _GLOBAL__D_
   WHAT IT DOES: The exit entry for this file's static data. */
