/* The network battle over the local network: from the main menu into the lobby, the races, and back. */
#include "sequence/NetBattleModeJob.h"

#include <stdio.h>
#include <string.h>

#include "mode_int.h"
#include "net/NetSession.h"
#include "NetScreens.h"
#include "race/NetSim.h"
#include "rr/rr_gfx.h"
#include "rr/rr_os.h"
#include "sequence/GameSaveData.h"
#include "sequence/InfoLaps.h"
#include "sequence/MainMenuModeJob.h"
#include "sequence/RaceSetup.h"
#include "sequence/ScreenManager.h"
#include "sequence/SequenceManager.h"
#include "sound/Bgm.h"
#include "sound/MenuBgm.h"
#include "sound/RaceVoice.h"
#include "system/CustomController.h"
#include "system/GameModeJob.h"
#include "system/Language.h"
#include "system/MsgDialog.h"
#include "system/SaveData.h"

enum {
    STEP_CLOSE_MENU,            /* the main menu that led here */
    STEP_LOAD_PICTURES,
    STEP_SCREENS,
    STEP_LOAD_RACE,             /* the course and the player's car */
    STEP_LOAD_CARS,             /* the others' */
    STEP_WAIT_FOR_ALL,
    STEP_RACE,
    STEP_GIVE_UP,               /* the race is taken down before its end */
    STEP_VERIFY, STEP_SAVE, STEP_SAVE_FAILED, STEP_NO_MORE_SAVING,
    STEP_LEAVE
};
enum { PAD_PAUSE = 0x400002, PAUSE_TICKS = 6 };         /* START or HOME, held this long */
enum { MENU_TUNE = 6, VOICE_RACE_START = 15 };
enum { DATA_VERSION = 1 };      /* goes up when machines with different ones would not drive the same race */
enum { MODE_LIST = 2 };         /* g_selectedCourse: the main menu opens at the list of modes */

static struct {
    NetLobby started;           /* the lobby as it was when the race began: who is in it */
    int me;
    NetResult result[NET_PLAYERS];
    int results;
    bool music;                 /* the menus' music is loaded */
} s_battle;

static void go_to(NetBattleModeJob *self, int step)
{
    self->step = step;
    self->frames = 0;
}

/* ---- the player, as the game is saved ---- */
enum { SAVED_AUTOMATIC = 1, SAVED_MANUAL = 2 };        /* CGameSaveData.wirelessCarColor */

static void take_own(void)
{
    const CGameSaveData *g = &g_gameSaveData;

    snprintf(g_netOwn.name, sizeof g_netOwn.name, "%.*s", (int)sizeof g->name, g->name);
    if (!g_netOwn.name[0])
        snprintf(g_netOwn.name, sizeof g_netOwn.name, "%.*s", NET_NAME - 1, os_nickname());
    g_netOwn.car = (uint8_t)(g->wirelessCar >= 1 && g->wirelessCar <= 58 ? g->wirelessCar : 1);
    g_netOwn.manual = g->wirelessCarColor == SAVED_MANUAL;
    g_netCourse = g->wirelessTeam >= 1 && g->wirelessTeam <= 24 ? g->wirelessTeam : 1;
    g_netClass = car_class(g_netOwn.car);
}

static void keep_own(void)
{
    CGameSaveData *g = &g_gameSaveData;

    g->wirelessCar = g_netOwn.car;
    g->wirelessCarColor = g_netOwn.manual ? SAVED_MANUAL : SAVED_AUTOMATIC;
    g->wirelessTeam = g_netCourse;
}

/* ---- the menus' pictures and music ---- */
static const TexPack *menu_pictures(void)
{
    CPackage *p = CSequence_FindScenePlayer(&g_sequence, AddLanguageSuffix("MainMenu"));

    return p ? CPackage_FindFile(p, "SwgTex") : NULL;
}

static void start_music(void)
{
    CMenuBgm_Load(&g_menuBgm);
    CMenuBgm_Start(&g_menuBgm, MENU_TUNE, -1);
    s_battle.music = true;
}

static void stop_music(void)
{
    if (!s_battle.music)
        return;
    CMenuBgm_Stop(&g_menuBgm);
    CMenuBgm_Unload(&g_menuBgm);
    s_battle.music = false;
}

static void step_load_pictures(NetBattleModeJob *self)
{
    const TexPack *pictures;

    if (CSequence_IsSequenceBusy(&g_sequence)) {
        ScreenMgr_ShowLoadingScreen(&g_screenManager);
        return;
    }
    pictures = menu_pictures();
    if (!pictures) {
        CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_MAIN_MENU);
        CSequence_StartSequence(&g_sequence, true);
        ScreenMgr_ShowLoadingScreen(&g_screenManager);
        return;
    }
    ScreenMgr_RestartLoadingScreen(&g_screenManager);
    start_music();
    NetScreens_Open(pictures, s_battle.result, s_battle.results, s_battle.started.course);
    s_battle.results = 0;
    go_to(self, STEP_SCREENS);
}

static void close_screens(void)
{
    NetScreens_Close();
    stop_music();
}

/* ---- the race ---- */
static bool in_game(void) { return g_net.state == NET_IN_GAME; }

/* What the race is set up from: the lobby, which is the same everywhere. */
static void choose_race(void)
{
    const CGameSaveData *g = &g_gameSaveData;
    const NetPlayer *own = NetSession_Me();
    int slot;

    s_battle.started = g_net.lobby;
    s_battle.me = g_net.me;
    g_chosenEmblem[0] = own->colour - 1;
    g_chosenUseMiles = g->useMiles;
    g_chosenMusicMenu = g->wirelessBgmMenuNo;
    g_chosenSeed = g_chosenRivalSeed = g_net.lobby.seed;
    SelectWirelessBattle(g_net.lobby.course);
    slot = record_slot(own->car);
    g_chosenRecordTime = g->courseRecord[slot];
    g_chosenRecordLapTime = g->lapRecord[slot];
    g_chosenCar[0] = own->car;
    g_chosenCarColour[0] = own->manual;
    g_chosenCarOption[0] = 0;
    g_chosenPlayers = 1;
    CSequence_ClearRivals(&g_sequence);
}

/* The session is gone before there was a race. */
static void back_from_loading(NetBattleModeJob *self)
{
    CSequence_ResetSequence(&g_sequence);
    go_to(self, STEP_LOAD_PICTURES);
}

static void step_load_race(NetBattleModeJob *self)
{
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
    if (self->frames == 0) {
        CSequence_RunSequenceUntilIdle(&g_sequence);
        if (!in_game()) {
            go_to(self, STEP_LOAD_PICTURES);
            return;
        }
        choose_race();
        BuildRaceSetup();
        CSequence_StartSequence(&g_sequence, true);
    } else if (!CSequence_IsSequenceBusy(&g_sequence)) {
        if (in_game())
            go_to(self, STEP_LOAD_CARS);
        else
            back_from_loading(self);
        return;
    }
    self->frames++;
}

static void step_load_cars(NetBattleModeJob *self)
{
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
    if (self->frames++ == 0) {
        BuildOtherCars();
        CSequence_StartSequence(&g_sequence, true);
    } else if (!CSequence_IsSequenceBusy(&g_sequence)) {
        if (!in_game()) {
            back_from_loading(self);
            return;
        }
        StartRaceRules();
        HandSetupToRules();
        NetSession_SetLoaded();
        go_to(self, STEP_WAIT_FOR_ALL);
    }
}

/* Everybody begins when the last one has loaded. */
static void step_wait_for_all(NetBattleModeJob *self)
{
    if (!in_game() || NetSession_CalledOff()) {
        ScreenMgr_RestartLoadingScreen(&g_screenManager);
        go_to(self, STEP_GIVE_UP);
    } else if (g_net.lobby.phase == NET_PHASE_RACE) {
        ScreenMgr_RestartLoadingScreen(&g_screenManager);
        self->pauseHeld = 0;
        self->paused = self->leaving = false;
        gfx_cut();
        go_to(self, STEP_RACE);
    } else {
        ScreenMgr_ShowLoadingScreen(&g_screenManager);
    }
}

/* The results in the order of the places, while the race still knows them. */
static void take_results(void)
{
    int order[SIM_CARS], n = NetSim_Order(order);
    int32_t first = 0;

    s_battle.results = 0;
    for (int i = 0; i < n; i++) {
        const SimLaps *l = NetSim_CertainLaps(order[i]);
        const NetPlayer *p = &s_battle.started.player[order[i]];
        NetResult *r = &s_battle.result[s_battle.results++];
        bool home = l->finish == FINISH_DONE;

        r->how = !NetSim_Present(order[i]) ? NET_LEFT : home ? NET_CAME_HOME : NET_TIME_UP;
        r->time = 0;
        if (r->how == NET_CAME_HOME) {
            if (i == 0)
                first = l->line[l->laps];
            r->time = i == 0 ? l->line[l->laps] - l->line[0] : l->line[l->laps] - first;
        }
        r->me = order[i] == s_battle.me;
        r->car = p->car;
        r->colour = p->colour;
        memcpy(r->name, p->name, sizeof r->name);
    }
    g_gameSaveData.gamesPlayed++;
    if (s_battle.results && s_battle.result[0].me && s_battle.result[0].how == NET_CAME_HOME)
        g_gameSaveData.gamesWon++;
}

static void set_pause(NetBattleModeJob *self, bool on)
{
    if (self->paused == on)
        return;
    self->paused = on;
    NetSim_SetHandsOff(on);
    if (on) {
        NetScreens_OpenPause();
        CBgm_PauseMusic(&g_bgm);
    } else {
        CBgm_ResumeMusic(&g_bgm);
    }
}

/* The race is over: takes everything of it down. */
static void end_race(NetBattleModeJob *self)
{
    EndRaceKeepResults();
    EndRace();
    CSequence_ResetSequence(&g_sequence);
    self->paused = false;
    if (self->leaving)
        NetSession_Leave();
    self->leaving = false;
    go_to(self, STEP_LOAD_PICTURES);
}

/* The race is ended before its end. */
static void give_up(NetBattleModeJob *self)
{
    set_pause(self, false);
    CBgm_StopAndClear(&g_bgm);
    go_to(self, STEP_GIVE_UP);
}

/* A race between machines does not stand still for one of them: behind the choice to go on or not it goes on, the car
   rolling out by itself. The host can quit the race, which takes everybody back to the lobby; a guest can only leave the
   game. START or HOME has to be held a moment, as in the original; what opens the port's own pause menu elsewhere opens
   this one at once. */
static void step_race(NetBattleModeJob *self)
{
    int result = GetRulesResult(), off = NetSession_CalledOff();

    if (result) {
        CBgm_StopAndClear(&g_bgm);
        if (in_game() && !off)
            take_results();
        end_race(self);
        return;
    }
    if (off) {
        give_up(self);
        return;
    }
    if (TakeStartEvent() == 1)
        CBgm_StartGame(&g_bgm, -1);
    if (NetSim_Waiting() && !self->paused)
        NetScreens_DrawWaiting();
    if (self->paused) {
        switch (os_menu_refused() ? 1 : NetScreens_StepPause()) {
        case 1:
            set_pause(self, false);
            break;
        case 2:
            if (g_net.host)
                NetSession_CallOff();
            else
                self->leaving = true;
            give_up(self);
            break;
        }
        return;
    }
    if (CCustomController_Trig(&g_pad[0], PAD_PAUSE))
        self->pauseHeld = 1;
    else if (self->pauseHeld > 0 && CCustomController_Held(&g_pad[0], PAD_PAUSE))
        self->pauseHeld++;
    else
        self->pauseHeld = 0;
    if (os_menu_refused() || self->pauseHeld >= (os_touch_active() ? 1 : PAUSE_TICKS)) {    /* a tap on the sign is short */
        self->pauseHeld = 0;
        if (IsRaceRunning())
            set_pause(self, true);
    }
}

static void step_give_up(NetBattleModeJob *self)
{
    if (self->frames++ == 0)
        AbandonRace();
    if (GetRulesResult())
        end_race(self);
}

/* ---- the screens ---- */
static void step_screens(NetBattleModeJob *self)
{
    CMenuBgm_StepReserved(&g_menuBgm);
    if (in_game() && g_net.lobby.phase != NET_PHASE_LOBBY) {
        CRaceVoice_PlayEvent(CRaceVoice_Get(), VOICE_RACE_START);
        close_screens();
        go_to(self, STEP_LOAD_RACE);
        ScreenMgr_ShowLoadingScreen(&g_screenManager);
        return;
    }
    if (NetScreens_Step() != NET_SCREENS_LEAVE)
        return;
    close_screens();
    keep_own();
    if (!HasUnsavedChanges())
        go_to(self, STEP_LEAVE);
    else if (WasStickInserted() || !g_gameSaveData.gameSaved)
        go_to(self, STEP_SAVE);
    else
        go_to(self, STEP_VERIFY);
}

/* ---- the game saves by itself when the player leaves the mode ---- */
/* First whether the save there is this game's own. */
static void step_verify(NetBattleModeJob *self)
{
    if (self->frames++ == 0)
        MemoryStick_StartVerify(&g_memoryStick);
    else if (MemoryStick_StepVerify(&g_memoryStick))
        go_to(self, !g_memoryStick.broken && MemoryStick_Succeeded(&g_memoryStick) ? STEP_SAVE : STEP_SAVE_FAILED);
}

static void step_save(NetBattleModeJob *self)
{
    if (self->frames++ == 0)
        MemoryStick_StartSave(&g_memoryStick, true);
    else if (MemoryStick_StepSave(&g_memoryStick))
        go_to(self, MemoryStick_Succeeded(&g_memoryStick) ? STEP_LEAVE : STEP_SAVE_FAILED);
}

static void step_save_failed(NetBattleModeJob *self)
{
    if (self->frames++ == 0)
        OpenErrorDialog(&g_msgDialog, g_memoryStick.result);
    else if (StepDialog(&g_msgDialog))
        go_to(self, STEP_NO_MORE_SAVING);
}

/* Without a save the game stops saving by itself, and says so. */
static void step_no_more_saving(NetBattleModeJob *self)
{
    if (self->frames++ == 0) {
        g_gameSaveData.autoSave = 0;
        OpenMessageDialog(&g_msgDialog, 1);
    } else if (StepDialog(&g_msgDialog)) {
        go_to(self, STEP_LEAVE);
    }
}

/* ---- the job ---- */
static void Begin(CJob *job)
{
    NetBattleModeJob *self = (NetBattleModeJob *)job;

    s_battle.results = 0;
    s_battle.music = false;
    self->paused = self->leaving = false;
    NetScreens_Setup();
    NetSession_Setup(NetScreens_FitCar, NetSim_Kind() * 31u + DATA_VERSION);
    take_own();
    /* the main menu says "ready to race" when it closes, but not for a time attack; here that comes with the race */
    GetMainMenu()->data.mode = RACE_KIND_TIME_ATTACK;
    if (g_screenManager.phase != 0)
        ScreenMgr_FinishMenu(&g_screenManager);
    go_to(self, STEP_CLOSE_MENU);
}

static int Step(CJob *job)
{
    NetBattleModeJob *self = (NetBattleModeJob *)job;

    switch (self->step) {
    case STEP_CLOSE_MENU:
        ScreenMgr_UpdateScreens(&g_screenManager);
        if (g_screenManager.phase == 0)
            go_to(self, STEP_LOAD_PICTURES);
        break;
    case STEP_LOAD_PICTURES:    step_load_pictures(self); break;
    case STEP_SCREENS:          step_screens(self); break;
    case STEP_LOAD_RACE:        step_load_race(self); break;
    case STEP_LOAD_CARS:        step_load_cars(self); break;
    case STEP_WAIT_FOR_ALL:     step_wait_for_all(self); break;
    case STEP_RACE:             step_race(self); break;
    case STEP_GIVE_UP:          step_give_up(self); break;
    case STEP_VERIFY:           step_verify(self); break;
    case STEP_SAVE:             step_save(self); break;
    case STEP_SAVE_FAILED:      step_save_failed(self); break;
    case STEP_NO_MORE_SAVING:   step_no_more_saving(self); break;
    case STEP_LEAVE:
        g_selectedCourse = MODE_LIST;
        CGameModeJob_RequestMode(&g_gameModeJob, GAME_MODE_MAIN_MENU);
        break;
    }
    return 0;
}

static void End(CJob *job)
{
    (void)job;
    NetSession_Leave();
    if (s_battle.music)
        close_screens();
}

static void RunState(CModeJob *self, int state) { (void)self; (void)state; }
static void LeaveState(CModeJob *self) { (void)self; }
static void Fini(CModeJob *self) { (void)self; }

static const CModeJobVtbl s_vtbl = {
    .base = { Begin, Step, End },
    .RunState = RunState,
    .LeaveState = LeaveState,
    .Fini = Fini,
    .Delete = Fini,
};

void NetBattleModeJob_Init(NetBattleModeJob *self)
{
    memset(self, 0, sizeof *self);
    self->base.base.vt = &s_vtbl.base;
}
