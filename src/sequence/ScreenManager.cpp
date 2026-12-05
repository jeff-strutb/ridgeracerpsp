/* The front end's screen manager (retail 0x017bd4 to 0x01908c). One global object drives the
   menu screens: it opens the screen layer for the requested menu, loads that menu's package,
   hands it the settings the game prepared, steps it until the player is done and closes it
   again. The object file also owns the menu objects themselves, the settings objects that are
   copied into them, the message text package and the loading screen; its static constructor
   and destructor build and tear them all down. */

struct CSequence;
struct CSequence;
int IsSequenceBusy(CSequence *);
void StartSequence(CSequence *, int);

void StartMenuMusic(void *, int, int);

class CPackage;
class CSequence {
public:
    CPackage *FindScenePlayer(const char *name);
    void RequestScene(const char *name);
};

extern "C" void _ZN9CSequence17SetSequenceNumberEi(void *loader, int n);
const char *AddLanguageSuffix(const char *name);
void f_08a71c(int, int);
void f_08a998(void);
void f_092d10(void);
void f_09299c(void);
extern "C" void BgmStopAndClear(void *);

void f_07183c(void *);
void f_071d18(void *);
void f_075e70(void *);
void f_075f34(void *);
void f_075304(void *);
void f_0754a0(void *);
extern "C" void _ZN6Select14CStartMenuDataC1Ev(void *);
extern "C" void _ZN6Select14CStartMenuDataD1Ev(void *);
extern "C" void _ZN6Select13CMainMenuDataC1Ev(void *);
extern "C" void _ZN6Select13CMainMenuDataD1Ev(void *);
extern "C" void _ZN6Select16CMainMenuSetDataC1Ev(void *);
extern "C" void _ZN6Select16CMainMenuSetDataD1Ev(void *);
extern "C" void _ZN6Select22CWirelessLanSwitchDataC1Ev(void *);
extern "C" void _ZN6Select22CWirelessLanSwitchDataD1Ev(void *);
extern "C" void _ZN6Select15COptionMenuDataC1Ev(void *);
extern "C" void _ZN6Select15COptionMenuDataD1Ev(void *);
extern "C" void _ZN6Select16CMusicPlayerDataC1Ev(void *);
extern "C" void _ZN6Select16CMusicPlayerDataD1Ev(void *);
extern "C" void _ZN6Select13CSaveMenuDataC1Ev(void *);
extern "C" void _ZN6Select13CSaveMenuDataD1Ev(void *);
extern "C" void _ZN6Select14CPauseMenuDataC1Ev(void *);
extern "C" void _ZN6Select14CPauseMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CResultMenuDataC1Ev(void *);
extern "C" void _ZN6Select15CResultMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CRaceResultDataC1Ev(void *);
extern "C" void _ZN6Select15CRaceResultDataD1Ev(void *);
extern "C" void _ZN6Select23CWirelessRaceResultDataC1Ev(void *);
extern "C" void _ZN6Select23CWirelessRaceResultDataD1Ev(void *);

/* A data package: one archive file from the disc, whose entries are looked up by name. */
class CPackage {
public:
    CPackage() { m0 = -1; }
    ~CPackage() { Release(); }
    void Allocate(const char *name, void *heap, int fromTop);
    void Release();
    void f_002734(int a);
    void *FindFile(const char *name);
    int m0;
    int m4[69];
};

/* The loader that owns the menu packages. */
extern char g_sequence[];

namespace An {
/* The animation player part of a menu. */
class CSwgSub {
public:
    CSwgSub();
    virtual ~CSwgSub();
    virtual void s2();
    int m4[3];
};
}

namespace Select {
/* The base of every menu screen layer: it is given settings (v2), handed its animation and
   texture (v5) or only a new texture (v4), closed (v8) and asked what the player did (v10). */
class CBaseMenu {
public:
    CBaseMenu();
    virtual ~CBaseMenu();
    virtual void v2(void *msg, int arg);
    virtual void v3(void *msg, int arg);
    virtual void v4(void *tex);
    virtual void v5(void *swg, void *tex);
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual int v10(int what);
    int f_06c61c();
    void f_06c954(void *text, void *textTex);
    char m4[456 - 4];
};

class CStartMenu : public CBaseMenu {
public:
    class CSub : public An::CSwgSub {
    public:
        virtual void s2();
    };
    virtual void v2(void *msg, int arg);
    int m456;
    CSub sub;
    char m476[524 - 476];
};

class CLoading : public CBaseMenu {
public:
    class CSub : public An::CSwgSub {
    public:
        virtual void s2();
    };
    virtual void v2(void *msg, int arg);
    void f_076328(void *swg, void *tex);
    void f_07649c();
    CSub sub;
    bool m472;
    char m473[516 - 473];
};
}

/* The other three menus, built and destroyed by their own object files. */
struct MainMenu {
    MainMenu() { f_07183c(this); }
    ~MainMenu() { f_071d18(this); }
    void f_073fa8();
    char m[0x1dd4];
};
struct PauseMenu {
    PauseMenu() { f_075e70(this); }
    ~PauseMenu() { f_075f34(this); }
    char m[0x3f0];
};
struct ResultMenu {
    ResultMenu() { f_075304(this); }
    ~ResultMenu() { f_0754a0(this); }
    char m[0x110c];
};

/* The first word of every settings object is its vtable pointer, which a copy leaves alone. */
struct VtPtr {
    void *p;
    VtPtr &operator=(const VtPtr &) { return *this; }
};

/* The settings objects the game fills in and the screen manager hands to a menu. They share
   a base whose only field is a word every one of them carries. */
struct MenuData {
    VtPtr vt;
    int m4;
};
struct StartMenuData : MenuData {
    StartMenuData() { _ZN6Select14CStartMenuDataC1Ev(this); }
    ~StartMenuData() { _ZN6Select14CStartMenuDataD1Ev(this); }
    int m8;
    bool m12;
};
struct ResultMenuHead : MenuData {
    int m8;
    int m12;
    int m16;
    int m20;
    int m24;
    int m28;
};
struct ResultMenuData : ResultMenuHead {
    ResultMenuData() { _ZN6Select13CMainMenuDataC1Ev(this); }
    ~ResultMenuData() { _ZN6Select13CMainMenuDataD1Ev(this); }
    int m32[24];
    int m128;
    int m132;
    int m136[12];
    int m184[15];
    int m244;
    int m248;
    int m252;
    int m256;
    int m260;
    int m264;
    unsigned short m268;
    short m270[5];
    int m280;
    int m284;
    bool m288;
    bool m289;
    bool m290;
    bool m291;
};
struct Data233c20 : MenuData {
    Data233c20() { _ZN6Select16CMainMenuSetDataC1Ev(this); }
    ~Data233c20() { _ZN6Select16CMainMenuSetDataD1Ev(this); }
    int m8[12];
    bool m56;
    float m60;
    int m64;
};
struct Data233c64 : MenuData {
    Data233c64() { _ZN6Select22CWirelessLanSwitchDataC1Ev(this); }
    ~Data233c64() { _ZN6Select22CWirelessLanSwitchDataD1Ev(this); }
    bool m8;
};
struct Options : MenuData {
    Options() { _ZN6Select15COptionMenuDataC1Ev(this); }
    ~Options() { _ZN6Select15COptionMenuDataD1Ev(this); }
    int m8;
    int m12;
    int m16;
    int m20;
    int m24;
    bool m28;
    bool m29;
    bool m30;
    char m31[8];
    char m39[18];
    char m57[18];
    bool m75;
    int m76;
    int m80;
    int m84[60];
};
struct Data233db4 : MenuData {
    Data233db4() { _ZN6Select16CMusicPlayerDataC1Ev(this); }
    ~Data233db4() { _ZN6Select16CMusicPlayerDataD1Ev(this); }
    int m8;
    int m12;
};
struct ScreenMsg : MenuData {
    ScreenMsg() { _ZN6Select13CSaveMenuDataC1Ev(this); }
    ~ScreenMsg() { _ZN6Select13CSaveMenuDataD1Ev(this); }
    bool m8;
    bool m9;
};
struct Data233dd0 : MenuData {
    Data233dd0() { _ZN6Select14CPauseMenuDataC1Ev(this); }
    ~Data233dd0() { _ZN6Select14CPauseMenuDataD1Ev(this); }
    int m8;
    int m12;
    bool m16;
    int m20;
};
struct Data233de8 : MenuData {
    Data233de8() { _ZN6Select15CResultMenuDataC1Ev(this); }
    ~Data233de8() { _ZN6Select15CResultMenuDataD1Ev(this); }
    bool m8;
    int m12;
    unsigned char m16;
    bool m17;
    bool m18;
    int m20;
};
struct Data233e00Head : MenuData {
    int m8;
    int m12;
    int m16;
    int m20;
    int m24;
    int m28;
    int m32;
    int m36;
    int m40;
    int m44;
    int m48;
};
struct Data233e00 : Data233e00Head {
    Data233e00() { _ZN6Select15CRaceResultDataC1Ev(this); }
    ~Data233e00() { _ZN6Select15CRaceResultDataD1Ev(this); }
    int m52;
    int m56;
    int m60;
    int m64;
    int m68;
    int m72;
    int m76;
    int m80;
    int m84;
    int m88;
    bool m92;
    char m93[16];
    int m112;
    int m116;
    int m120;
    int m124;
};
struct Data233e80 : MenuData {
    Data233e80() { _ZN6Select23CWirelessRaceResultDataC1Ev(this); }
    ~Data233e80() { _ZN6Select23CWirelessRaceResultDataD1Ev(this); }
    int m8;
    int m12[56];
};

/* The wireless result screen's player list, created while that menu is open. */
struct WirelessResult {
    int f_088b58(Select::CBaseMenu *menu);
    int f_088bc8();
    int f_088bd4();
    int f_088bdc();
    int m0;
    bool done;
    char m5[32 - 5];
};

extern int D_1d46f0;
extern int D_1d8920;
extern unsigned char D_2413b8;
extern char g_bgm[];
extern char g_menuBgm[];

/* The screen manager. kind is the menu wanted (9 start, 10 main, 11 pause, 12 result, 13
   wireless result, 14 wireless result with the player list); phase steps through opening,
   loading, running and closing it. */
struct ScreenMgr {
    Select::CBaseMenu *layer;
    bool packageLoaded;
    bool loadingScreenPending;
    void *text;
    void *textTex;
    int phase;
    int request;
    int result;
    int kind;
    bool reopen;
    bool resultListFinished;

    void MarkPackageLoaded();
    void ShowLoadingScreen();
    void RestartLoadingScreen();
    void ClearPackageLoaded();
    void LoadMessagePackage();
    void ReleaseMessagePackage();
    void Init();
    void Shutdown();
    void SetStartMenuSettings(const StartMenuData &d);
    void SetResultMenuSettings(const ResultMenuData &d);
    void f_018004(const Data233c20 &d);
    void f_018070(const Data233c64 &d);
    void SetMainMenuOptions(const Options &d);
    void f_0182c0(const Data233db4 &d);
    void SetMainMenuNotice(const ScreenMsg &d);
    void SetPauseMenuSettings(const Data233dd0 &d);
    void f_01833c(const Data233de8 &d);
    void f_018380(const Data233e00 &d);
    void f_0184e8(const Data233e80 &d);
    void GiveMenuSettings();
    void OpenMenu();
    void SetupOpenMenu();
    int StepMenu();
    void CloseMenu();
    void RequestMenu(int k);
    void FinishMenu();
    void SetReopen();
    void NotifyScreenChange();
    void UpdateScreens();
};

ScreenMgr g_screenManager;
CPackage g_menuPackage;
Select::CStartMenu g_startMenu;
MainMenu g_mainMenu;
PauseMenu g_pauseMenu;
ResultMenu g_resultMenu;
WirelessResult *g_wirelessResultList;
Select::CLoading g_loadingScreen;
CPackage g_messagePackage;
void *g_messageText;
void *g_messageTexture;
StartMenuData g_startMenuSettings;
ResultMenuData g_resultMenuSettings;
Data233c20 g_mainMenuRecords;
Data233c64 g_mainMenuFlags;
Options g_mainMenuOptions;
Data233db4 D_233db4;
ScreenMsg g_mainMenuNotice;
Data233dd0 g_pauseMenuSettings;
Data233de8 g_resultMenuBlock1;
Data233e00 g_resultMenuBlock2;
Data233e80 g_resultMenuBlock3;
int g_closeWaitFrames;

/* @implements 0x017bd4 us f_017bd4
   WHAT IT DOES: Returns the main menu object. */
MainMenu *f_017bd4()
{
    return &g_mainMenu;
}

/* @implements 0x017be0 us _ZN9ScreenMgr17MarkPackageLoadedEv
   WHAT IT DOES: Marks the menu package as loaded (once), so the loading screen is not set up
   again. */
void ScreenMgr::MarkPackageLoaded()
{
    if (!packageLoaded) {
        packageLoaded = 1;
        loadingScreenPending = 0;
    }
}

/* @implements 0x017bfc us _ZN9ScreenMgr17ShowLoadingScreenEv
   WHAT IT DOES: Shows the loading screen. The first time after it was requested, it first
   hands the loading screen its animation and texture from the menu package. */
void ScreenMgr::ShowLoadingScreen()
{
    if (loadingScreenPending) {
        loadingScreenPending = 0;
        void *swg = g_menuPackage.FindFile("Swg");
        g_loadingScreen.f_076328(swg, g_menuPackage.FindFile("SwgTex"));
    }
    g_loadingScreen.f_06c61c();
}

/* @implements 0x017c88 us _ZN9ScreenMgr20RestartLoadingScreenEv
   WHAT IT DOES: Asks for the loading screen to be shown again from the start. */
void ScreenMgr::RestartLoadingScreen()
{
    loadingScreenPending = 1;
    g_loadingScreen.m472 = 1;
    g_loadingScreen.f_07649c();
}

/* @implements 0x017cb8 us _ZN9ScreenMgr18ClearPackageLoadedEv
   WHAT IT DOES: Clears the flag that the menu package is loaded. */
void ScreenMgr::ClearPackageLoaded()
{
    if (packageLoaded)
        packageLoaded = 0;
}

/* @implements 0x017ccc us _ZN9ScreenMgr18LoadMessagePackageEv
   WHAT IT DOES: Loads the message list package for the console's language and looks up the
   message text and its texture, which every menu draws its words from. */
void ScreenMgr::LoadMessagePackage()
{
    g_messagePackage.Allocate(AddLanguageSuffix("MsgList"), 0, 0);
    g_messagePackage.f_002734(0);
    g_messageText = g_messagePackage.FindFile("Text");
    g_messageTexture = g_messagePackage.FindFile("TextTex");
    text = g_messageText;
    textTex = g_messageTexture;
}

/* @implements 0x017d64 us _ZN9ScreenMgr21ReleaseMessagePackageEv
   WHAT IT DOES: Releases the message list package. */
void ScreenMgr::ReleaseMessagePackage()
{
    g_messagePackage.Release();
    g_messageText = 0;
    g_messageTexture = 0;
}

/* @implements 0x017d94 us _ZN9ScreenMgr4InitEv
   WHAT IT DOES: Sets the screen manager up when the game starts: no menu, nothing requested,
   then loads the message text and the menu package. */
void ScreenMgr::Init()
{
    request = 6;
    kind = -1;
    phase = 0;
    result = 0;
    packageLoaded = 0;
    layer = 0;
    LoadMessagePackage();
    MarkPackageLoaded();
}

/* @implements 0x017de0 us _ZN9ScreenMgr8ShutdownEv
   WHAT IT DOES: Shuts the screen manager down and releases its packages. */
void ScreenMgr::Shutdown()
{
    request = 6;
    phase = 0;
    result = 0;
    ClearPackageLoaded();
    ReleaseMessagePackage();
}

/* @implements 0x017e1c us _ZN9ScreenMgr20SetStartMenuSettingsERK13StartMenuData
   WHAT IT DOES: Stores the settings for the start menu. */
void ScreenMgr::SetStartMenuSettings(const StartMenuData &d)
{
    g_startMenuSettings = d;
}

/* @draft 0x017e40 us _ZN9ScreenMgr21SetResultMenuSettingsERK14ResultMenuData
   WHAT IT DOES: Stores the settings for the race result menu.
   Remaining difference: the copy after the arrays (offsets 244 to 291) is scheduled with every
   load first and needs s1 to s4; retail interleaves the loads and stores and saves only s0.
   As one flat class the copy is not inlined at all (more than 22 member statements). */
void ScreenMgr::SetResultMenuSettings(const ResultMenuData &d)
{
    g_resultMenuSettings = d;
}

/* @implements 0x018004 us f_018004
   WHAT IT DOES: Stores one block of the main menu's settings. */
void ScreenMgr::f_018004(const Data233c20 &d)
{
    g_mainMenuRecords = d;
}

/* @implements 0x018070 us f_018070
   WHAT IT DOES: Stores one block of the main menu's settings. */
void ScreenMgr::f_018070(const Data233c64 &d)
{
    g_mainMenuFlags = d;
}

/* @implements 0x01808c us _ZN9ScreenMgr18SetMainMenuOptionsERK7Options
   WHAT IT DOES: Stores the option settings shown by the main menu. */
void ScreenMgr::SetMainMenuOptions(const Options &d)
{
    g_mainMenuOptions = d;
}

/* @implements 0x0182c0 us f_0182c0
   WHAT IT DOES: Stores one block of the main menu's settings. */
void ScreenMgr::f_0182c0(const Data233db4 &d)
{
    D_233db4 = d;
}

/* @implements 0x0182e4 us _ZN9ScreenMgr17SetMainMenuNoticeERK9ScreenMsg
   WHAT IT DOES: Stores the notice the main menu shows. */
void ScreenMgr::SetMainMenuNotice(const ScreenMsg &d)
{
    g_mainMenuNotice = d;
}

/* @implements 0x018308 us _ZN9ScreenMgr20SetPauseMenuSettingsERK10Data233dd0
   WHAT IT DOES: Stores the settings for the pause menu. */
void ScreenMgr::SetPauseMenuSettings(const Data233dd0 &d)
{
    g_pauseMenuSettings = d;
}

/* @implements 0x01833c us f_01833c
   WHAT IT DOES: Stores the first block of the result menus' settings. */
void ScreenMgr::f_01833c(const Data233de8 &d)
{
    g_resultMenuBlock1 = d;
}

/* @draft 0x018380 us f_018380
   WHAT IT DOES: Stores the second block of the result menus' settings.
   Remaining difference: retail copies the words 8 to 88 in one scattered schedule (8 to 20
   loaded first and stored together last, the pairs 24/28, 36/40, 44/48, 52/56 stored
   together); the member grouping that gives it is not found. As one flat class the copy is
   not inlined (more than 22 member statements). */
void ScreenMgr::f_018380(const Data233e00 &d)
{
    g_resultMenuBlock2 = d;
}

/* @implements 0x0184e8 us f_0184e8
   WHAT IT DOES: Stores the third block of the result menus' settings. */
void ScreenMgr::f_0184e8(const Data233e80 &d)
{
    g_resultMenuBlock3 = d;
}

/* @implements 0x018540 us _ZN9ScreenMgr16GiveMenuSettingsEv
   WHAT IT DOES: Hands the open menu the settings stored for it. */
void ScreenMgr::GiveMenuSettings()
{
    switch (kind) {
    case 9:
        layer->v2(&g_startMenuSettings, 0);
        break;
    case 10:
        layer->v2(&g_resultMenuSettings, 0);
        layer->v2(&g_mainMenuRecords, 0);
        layer->v2(&g_mainMenuFlags, 0);
        layer->v2(&g_mainMenuOptions, 0);
        layer->v2(&D_233db4, 0);
        layer->v2(&g_mainMenuNotice, 0);
        break;
    case 11:
        layer->v2(&g_pauseMenuSettings, 0);
        break;
    case 12:
    case 13:
    case 14:
        layer->v2(&g_resultMenuBlock1, 0);
        layer->v2(&g_resultMenuBlock2, 0);
        layer->v2(&g_resultMenuBlock3, 0);
        break;
    }
}

/* @implements 0x01869c us _ZN9ScreenMgr8OpenMenuEv
   WHAT IT DOES: Makes the requested menu the current screen layer and tells the package
   loader which menu package to load. */
void ScreenMgr::OpenMenu()
{
    switch (kind) {
    case 9:
        _ZN9CSequence17SetSequenceNumberEi(g_sequence, 10);
        layer = &g_startMenu;
        break;
    case 10:
        _ZN9CSequence17SetSequenceNumberEi(g_sequence, 12);
        layer = (Select::CBaseMenu *)&g_mainMenu;
        break;
    case 11:
        _ZN9CSequence17SetSequenceNumberEi(g_sequence, 14);
        layer = (Select::CBaseMenu *)&g_pauseMenu;
        break;
    case 12:
    case 14:
        _ZN9CSequence17SetSequenceNumberEi(g_sequence, 13);
        layer = (Select::CBaseMenu *)&g_resultMenu;
        break;
    case 13:
        _ZN9CSequence17SetSequenceNumberEi(g_sequence, 15);
        layer = (Select::CBaseMenu *)&g_resultMenu;
        break;
    }
    StartSequence((CSequence *)g_sequence, 1);
}

/* @implements 0x018784 us _ZN9ScreenMgr13SetupOpenMenuEv
   WHAT IT DOES: Once the menu package is loaded, gives the menu its animation and texture and
   the message text (or, when the menu is only being reopened, a new texture and a sound), and
   for the wireless result menu creates the list of players. Unless reopened, the menu then
   gets its settings. */
void ScreenMgr::SetupOpenMenu()
{
    CPackage *pkg = 0;

    switch (kind) {
    case 9:
        pkg = ((CSequence *)g_sequence)->FindScenePlayer(AddLanguageSuffix("StartMenu"));
        break;
    case 10:
        pkg = ((CSequence *)g_sequence)->FindScenePlayer(AddLanguageSuffix("MainMenu"));
        break;
    case 11:
        pkg = ((CSequence *)g_sequence)->FindScenePlayer(AddLanguageSuffix("PauseMenu"));
        break;
    case 12:
        pkg = ((CSequence *)g_sequence)->FindScenePlayer(AddLanguageSuffix("ResultMenu"));
        break;
    case 13:
        pkg = ((CSequence *)g_sequence)->FindScenePlayer(AddLanguageSuffix("WirelessResultMenu"));
        break;
    case 14:
        pkg = ((CSequence *)g_sequence)->FindScenePlayer(AddLanguageSuffix("ResultMenu"));
        break;
    }
    if (!reopen) {
        void *swg;
        if (kind == 10)
            swg = g_menuPackage.FindFile("MainSwg");
        else
            swg = pkg->FindFile("Swg");
        layer->v5(swg, pkg->FindFile("SwgTex"));
        layer->f_06c954(g_messageText, g_messageTexture);
    } else {
        layer->v4(pkg->FindFile("SwgTex"));
        StartMenuMusic(g_menuBgm, 8, -1);
    }
    switch (kind) {
    case 10:
        break;
    case 14:
        BgmStopAndClear(g_bgm);
        WirelessResult *w = new WirelessResult;
        g_wirelessResultList = w;
        w->f_088b58(layer);
        f_08a71c(12, 1);
        resultListFinished = 0;
        break;
    }
    if (!reopen)
        GiveMenuSettings();
    reopen = 0;
}

/* @implements 0x01896c us _ZN9ScreenMgr8StepMenuEv
   WHAT IT DOES: Runs one frame of the open menu and returns what it reports (zero while the
   player is still busy). The wireless result menu with the player list first waits until the
   list is done or the player presses a button, then frees the list and turns into the plain
   result menu. */
int ScreenMgr::StepMenu()
{
    if (kind == 14) {
        g_wirelessResultList->f_088bd4();
        g_wirelessResultList->f_088bdc();
        if (!resultListFinished) {
            if (g_wirelessResultList->done || (D_1d8920 & 2) || D_2413b8)
                resultListFinished = 1;
        }
        if (!resultListFinished || !D_1d46f0)
            return 0;
        g_wirelessResultList->f_088bc8();
        delete g_wirelessResultList;
        f_08a998();
        kind = 12;
    }
    return layer->f_06c61c();
}

/* @implements 0x018a48 us _ZN9ScreenMgr9CloseMenuEv
   WHAT IT DOES: Closes the open menu (unless it is only being reopened) and forgets which menu
   was open; closing the main menu also stops two of its sound and display effects. */
void ScreenMgr::CloseMenu()
{
    if (!reopen)
        layer->v8();
    if (kind == 10) {
        f_092d10();
        f_09299c();
    }
    kind = -1;
}

/* @implements 0x018abc us _ZN9ScreenMgr11RequestMenuEi
   WHAT IT DOES: Requests a menu. If that menu is already open it is only given its settings
   again. */
void ScreenMgr::RequestMenu(int k)
{
    if (kind == k) {
        GiveMenuSettings();
    } else {
        request = 7;
        kind = k;
        result = 0;
    }
}

/* @implements 0x018af8 us _ZN9ScreenMgr10FinishMenuEv
   WHAT IT DOES: Asks the open menu to finish. */
void ScreenMgr::FinishMenu()
{
    request = 8;
}

/* @implements 0x018b04 us _ZN9ScreenMgr9SetReopenEv
   WHAT IT DOES: Marks the next menu as a reopening of the current one. */
void ScreenMgr::SetReopen()
{
    reopen = 1;
}

/* @implements 0x018b10 us _ZN9ScreenMgr18NotifyScreenChangeEv
   WHAT IT DOES: Lets the main menu, if it is the one open, react to a change of screen. */
void ScreenMgr::NotifyScreenChange()
{
    if (kind == 10)
        g_mainMenu.f_073fa8();
}

/* @implements 0x018b48 us _ZN9ScreenMgr13UpdateScreensEv
   WHAT IT DOES: Steps the screen manager once a frame: waits for a menu request, opens the
   menu, waits for its package, sets it up, runs it until the player is done or it is asked
   to finish, then, after the package loader is idle (and at least three frames later),
   closes it and waits for the next request. */
void ScreenMgr::UpdateScreens()
{
    for (;;) {
        switch (phase) {
        case 0:
            if (request != 7)
                return;
            request = 6;
            phase = 1;
            break;
        case 1:
            OpenMenu();
            phase = 2;
            break;
        case 2:
            if (IsSequenceBusy((CSequence *)g_sequence))
                return;
            phase = 3;
            break;
        case 3:
            SetupOpenMenu();
            phase = 4;
            break;
        case 4:
            if (request == 8) {
                request = 6;
                result = 1;
            } else {
                result = StepMenu();
            }
            if (!result)
                return;
            phase = 5;
            g_closeWaitFrames = 0;
            return;
        case 5:
            g_closeWaitFrames++;
            if (IsSequenceBusy((CSequence *)g_sequence) && kind != 9)
                return;
            if (g_closeWaitFrames < 3)
                return;
            CloseMenu();
            phase = 0;
            break;
        }
    }
}

/* @implements 0x018cac us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, builds the menus, the loading screen, the two packages (each
   starting with no file) and the settings objects; at shutdown, destroys them in reverse. */

/* @implements 0x018f8c us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x018fac us _GLOBAL__D_
   WHAT IT DOES: The shutdown entry for this file's static data. */

/* @implements 0x018fcc us _ZN6Select8CLoadingC1Ev
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: The loading screen's constructor as the startup code calls it. */

/* @implements 0x01902c us _ZN6Select10CStartMenuC1Ev
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: The start menu's constructor as the startup code calls it. */
