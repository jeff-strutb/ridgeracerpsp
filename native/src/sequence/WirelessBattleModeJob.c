/* WirelessBattleModeJob.c: the wireless battle mode: finding, opening and joining races in the menu,
   the race with its pause menu, the result with the choice of the next course, and saving afterwards. */
#include <stdio.h>
#include <stdlib.h>

#include "mode_int.h"
#include "race/CarModel.h"
#include "sequence/InfoBase.h"
#include "sequence/MainMenuModeJob.h"
#include "sequence/RaceSetup.h"
#include "sequence/SwgOverlay.h"
#include "sequence/WirelessBattleModeJob.h"
#include "sound/Bgm.h"
#include "system/AdhocControl.h"
#include "system/CustomController.h"
#include "system/MainLoopJob.h"
#include "system/MsgDialog.h"
#include "system/SaveData.h"

/* START, and leaving the game by HOME. */
enum { PAD_PAUSE = 0x400002 };

/* CNetSession.mode */
enum { SESSION_AS_HOST = 0, SESSION_AS_GUEST = 1 };

/* CNetSession.state, as far as the lobby tells it apart. */
enum {
    SESSION_LOOKING = 2,
    SESSION_REFUSED = 4,
    SESSION_JOINED = 6,
    SESSION_HOSTING = 8,
    SESSION_OVER = 9,
    SESSION_FAILED = 10,
    SESSION_GROUP_TAKEN = 11,           /* a host found somebody's group already there */
    SESSION_NO_GROUP = 12               /* a guest found none */
};

/* NetRecord.sessionStatus */
enum { RECORD_RACE_STARTS = 4 };

/* g_joinStep: from the search for races to the race. */
enum { JOIN_SEARCHING = 0, JOIN_LISTED = 1, JOIN_ASKED = 2, JOIN_ANSWERED = 3, JOIN_CLOSED = 4 };

/* What the menu's wireless pages want done (MENU_TAKE_WIRELESS). */
enum {
    LOBBY_OPEN_RACE = 1,
    LOBBY_SEARCH = 2,
    LOBBY_JOIN = 5,
    LOBBY_CLOSE_ENTRY = 6,
    LOBBY_LEAVE = 7,
    LOBBY_RACE_PAGE = 8,
    LOBBY_END_SESSION = 9
};

/* How a race may end besides its finish: g_sessionEndReason. */
enum { RACE_SESSION_LOST = 2, RACE_SWITCH_OFF = 3 };

enum { SEARCH_FRAMES = 180 };
enum { NOT_FINISHED = -1, TOOK_NO_PART = -2 };  /* NetEntry.gap, NetEntry.time */
enum { OWN_COLOURS = 0x8000 };                  /* NetEntry.colours */

/* How the memory stick's job ended, as events. */
enum { FAILED = 7, SUCCEEDED = 13 };

uint8_t g_wirelessLobbyFlag = 1;
bool g_sessionStarted;
NetRecord g_racers[2];
char g_racerNames[2][8];
char *g_racerNamePtrs[2];
int32_t g_racerGroups[2];
int32_t g_racerColours[2];
int32_t g_racerCars[2];
int32_t g_racerPercent[2];
int32_t g_racerGames[2];
int32_t g_racerRanks[2];
int32_t g_racerListFrames;
int32_t g_joinStep;
bool g_lobbyPreviewLoading;
int32_t g_lobbyPreviewRequest;
int32_t g_lobbyPreviewLoadingCar;
bool g_lobbyPreviewActive;
NetRecord g_localRacer;
NetEntry g_localEntry;
int32_t g_hosting;
int32_t g_joinChoice;
int32_t g_sessionEndReason;
CResultMenuData g_wirelessScreenRequest;

/* @from 0x011670 */
void WirelessBattleModeJob_InitStatics(void)
{
    CResultMenuData_Init(&g_wirelessScreenRequest);
}

const CModeJobVtbl g_CWirelessBattleModeJobVtbl = {
    { (void (*)(CJob *))CWirelessBattleModeJob_Begin, (int (*)(CJob *))CWirelessBattleModeJob_Step,
      (void (*)(CJob *))CWirelessBattleModeJob_End },
    (void (*)(CModeJob *, int))CWirelessBattleModeJob_RunState,
    (void (*)(CModeJob *))CWirelessBattleModeJob_LeaveState,
    (void (*)(CModeJob *))CWirelessBattleModeJob_Fini,
    (void (*)(CModeJob *))CWirelessBattleModeJob_Delete,
};

static void (*const s_states[41])(CWirelessBattleModeJob *) = {
    CWirelessBattleModeJob_WirelessState0Idle,
    CWirelessBattleModeJob_WirelessState1Advance,
    CWirelessBattleModeJob_WirelessState2LeaveToMainMenu,
    CWirelessBattleModeJob_WirelessState3Reset,
    CWirelessBattleModeJob_WirelessState4Lobby,
    CWirelessBattleModeJob_WirelessState5Idle,
    CWirelessBattleModeJob_WirelessState6WaitScreens,
    CWirelessBattleModeJob_WirelessState7LobbyStep,
    CWirelessBattleModeJob_WirelessState8LobbyScreen,
    CWirelessBattleModeJob_WirelessState9NextScreen,
    CWirelessBattleModeJob_WirelessState10OpenLobby,
    CWirelessBattleModeJob_WirelessState11InLobby,
    CWirelessBattleModeJob_WirelessState12LobbyMessage,
    CWirelessBattleModeJob_WirelessState13RaceEntry,
    CWirelessBattleModeJob_WirelessState14Idle,
    CWirelessBattleModeJob_WirelessState15WaitScreen,
    CWirelessBattleModeJob_WirelessState16CloseLobby,
    CWirelessBattleModeJob_WirelessState17Result,
    CWirelessBattleModeJob_WirelessState18UpdateScreens,
    CWirelessBattleModeJob_WirelessState19Idle,
    CWirelessBattleModeJob_WirelessState20Lobby,
    CWirelessBattleModeJob_WirelessState21Idle,
    CWirelessBattleModeJob_WirelessState22Message,
    CWirelessBattleModeJob_WirelessState23MessageClosed,
    CWirelessBattleModeJob_WirelessState24Idle,
    CWirelessBattleModeJob_WirelessState25StickCheckStart,
    CWirelessBattleModeJob_WirelessState26StickCheckDone,
    CWirelessBattleModeJob_WirelessState27Idle,
    CWirelessBattleModeJob_WirelessState28LoadStart,
    CWirelessBattleModeJob_WirelessState29LoadDone,
    CWirelessBattleModeJob_WirelessState30Idle,
    CWirelessBattleModeJob_WirelessState31FlushSettings,
    CWirelessBattleModeJob_WirelessState32SaveStart,
    CWirelessBattleModeJob_WirelessState33SaveDone,
    CWirelessBattleModeJob_WirelessState34Idle,
    CWirelessBattleModeJob_WirelessState35StickErrorMessage,
    CWirelessBattleModeJob_WirelessState36MessageClosed,
    CWirelessBattleModeJob_WirelessState37Idle,
    CWirelessBattleModeJob_WirelessState38SaveMessage,
    CWirelessBattleModeJob_WirelessState39MessageClosed,
    CWirelessBattleModeJob_WirelessState40Idle,
};

/* @from 0x00d46c 0x00d8e8 */
void CWirelessBattleModeJob_Init(CWirelessBattleModeJob *self)
{
    self->base.base.vt = &g_CWirelessBattleModeJobVtbl.base;
    self->base.queue.head = self->base.queue.tail = 0;
    for (int i = 0; i < 41; i++) {
        self->states[i].run = s_states[i];
        self->states[i].adjust = 0;
    }
    self->base.table = g_wirelessScriptTable;
    self->base.code = g_wirelessScriptCode;
}

/* @from 0x0117c4 */
void CWirelessBattleModeJob_Fini(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x0117d4 */
void CWirelessBattleModeJob_Delete(CWirelessBattleModeJob *self)
{
    CWirelessBattleModeJob_Fini(self);
    free(self);
}

/* @from 0x00dd64 */
void CWirelessBattleModeJob_Begin(CWirelessBattleModeJob *self)
{
    const CGameSaveData *g = &g_gameSaveData;

    memcpy(self->courseRecord, g->courseRecord, sizeof self->courseRecord);
    memcpy(self->lapRecord, g->lapRecord, sizeof self->lapRecord);
    self->selectedCar = g->wirelessCar;
    self->playerName = g->name;
    self->team = g->wirelessTeam;
    self->carColor = g->wirelessCarColor;
    self->bgmMenuNo = g->wirelessBgmMenuNo;
    self->gamesPlayed = g->gamesPlayed;
    self->gamesWon = g->gamesWon;
    self->useMiles = g->useMiles;
    mode_restart_script(&self->base);
}

/* @from 0x00ddf8
   The original holds the session's lock around the tick; here everything runs in one thread. */
int CWirelessBattleModeJob_Step(CWirelessBattleModeJob *self)
{
    CNetSession_NetSessionFrame(&g_netSession);
    return CWirelessBattleModeJob_RunScriptFrame(self);
}

/* @from 0x00de58
   The race goes on behind the console's own pause, for the other players' sake. */
int CWirelessBattleModeJob_RunScriptFrame(CWirelessBattleModeJob *self)
{
    if (!g_mainLoopJob->paused)
        mode_run_script(&self->base);
    switch (self->base.state) {
    case 7:
    case 18:
    case 20:
        break;
    case 10:
        if (g_mainLoopJob->paused)
            GetRulesResult();
        break;
    case 11:
        if (g_mainLoopJob->paused)
            StepRaceRulesAndEffects();
        break;
    default:
        ScreenMgr_UpdateScreens(&g_screenManager);
        break;
    }
    return 0;
}

/* @from 0x00e034 */
void CWirelessBattleModeJob_End(CWirelessBattleModeJob *self)
{
    CNetSession_End(&g_netSession);
    CWirelessBattleModeJob_StoreKeptSettings(self);
}

/* @from 0x00e068 */
void CWirelessBattleModeJob_StoreKeptSettings(CWirelessBattleModeJob *self)
{
    g_gameSaveData.gamesPlayed = self->gamesPlayed;
    g_gameSaveData.gamesWon = self->gamesWon;
}

/* @from 0x00e084 */
void CWirelessBattleModeJob_TakeLobbySettings(CWirelessBattleModeJob *self)
{
    CMainMenuData d;

    CMainMenuData_Init(&d);
    menu_ask(&d);
    self->carColor = d.carColor;
    self->bgmMenuNo = d.bgmMenuNo;
}

/* @from 0x00e12c */
void CWirelessBattleModeJob_ClearSession(CWirelessBattleModeJob *self)
{
    memset(g_racerNames, 0, sizeof g_racerNames);
    memset(g_racerNamePtrs, 0, sizeof g_racerNamePtrs);
    memset(g_racerGroups, 0, sizeof g_racerGroups);
    memset(g_racerColours, 0, sizeof g_racerColours);
    memset(g_racerCars, 0, sizeof g_racerCars);
    memset(g_racerPercent, 0, sizeof g_racerPercent);
    memset(g_racerGames, 0, sizeof g_racerGames);
    memset(g_racerRanks, 0, sizeof g_racerRanks);
    g_racerListFrames = 0;
    g_joinStep = JOIN_SEARCHING;
    g_lobbyPreviewLoading = false;
    g_lobbyPreviewRequest = 0;
    g_lobbyPreviewLoadingCar = 0;
    g_lobbyPreviewActive = false;
    g_joinChoice = 0;
    self->clientLinkReported = false;
}

/* The player's name, which may fill all its 8 characters. */
static void copy_player_name(char *to, const char *name)
{
    strncpy(to, name, 8);
    to[8] = 0;
}

/* @from 0x00e238
   Until the player's car is known its body is orange and its lights are azure. */
void CWirelessBattleModeJob_ResetSessionAndRaceData(CWirelessBattleModeJob *self)
{
    CNetSession_End(&g_netSession);
    self->clearedOnReset3216 = 0;
    g_sessionStarted = false;
    CWirelessBattleModeJob_ClearSession(self);
    copy_player_name(g_localRacer.name, self->playerName);
    copy_player_name(g_localEntry.name, self->playerName);
    g_localEntry.colours = (g_localEntry.colours & OWN_COLOURS) + 0xfbe001ff;
}

/* @from 0x00e2c8 */
int IsLinkUsable(void)
{
    int link;

    if (!g_sessionStarted)
        return 1;
    link = CAdhocControl_GetState(&g_adhocControl);
    return link < ADHOC_FAILED || link > ADHOC_FAILED_DISCONNECTED;
}

/* @from 0x00e30c */
void EndSession(void)
{
    g_sessionStarted = false;
    CNetSession_End(&g_netSession);
}

/* @from 0x00e0f4 */
void CWirelessBattleModeJob_WirelessState0Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x00e0fc */
void CWirelessBattleModeJob_WirelessState1Advance(CWirelessBattleModeJob *self)
{
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00fcb4 */
void CWirelessBattleModeJob_WirelessState2LeaveToMainMenu(CWirelessBattleModeJob *self)
{
    (void)self;
    CGameModeJob_RequestMode(&g_gameModeJob, GAME_MODE_MAIN_MENU);
}

/* @from 0x00e21c */
void CWirelessBattleModeJob_WirelessState3Reset(CWirelessBattleModeJob *self)
{
    CWirelessBattleModeJob_ResetSessionAndRaceData(self);
}

/* ---- the lobby ---- */
/* The menu hears whether the link works: always while hosting, once as a guest. */
static void tell_link(CWirelessBattleModeJob *self, int state)
{
    CBaseMenu *menu = g_screenManager.layer;
    int link = CAdhocControl_GetState(&g_adhocControl);

    if (state == SESSION_HOSTING || (g_netSession.mode == SESSION_AS_GUEST && !self->clientLinkReported)) {
        CWirelessLanSwitchData d;

        CWirelessLanSwitchData_Init(&d);
        d.linkUsable = IsLinkUsable();
        menu_give(&d);
        if (state != SESSION_HOSTING)
            self->clientLinkReported = true;
    }
    if (state == SESSION_GROUP_TAKEN)
        menu->vt->ShowWirelessCError(menu);
    else if (g_sessionStarted && (link == ADHOC_ERROR || state == SESSION_REFUSED || state == SESSION_FAILED
                || state == SESSION_OVER))
        menu->vt->ShowWirelessLanError(menu);
    else if (!IsLinkUsable())
        menu->vt->ShowWirelessSwitchOffType2(menu);
}

/* A player in the menu's list: the games, the percentage won and the car. */
static void add_member(CWirelessRaceEntryListData *list, int n, const NetEntry *e)
{
    snprintf(list->names[n], sizeof list->names[n], "%s", e->name);
    list->consoleStats[n] = NetRecordGames(e->record);
    list->consoleStats[8 + n] = NetRecordWinPercent(e->record);
    list->consoleStats[16 + n] = e->car;
}

/* The host's list of who has joined; a full race takes no more. */
static void list_members_joining(void)
{
    CWirelessRaceEntryListData list;
    int n = 0;

    CWirelessRaceEntryListData_Init(&list);
    for (int i = 0; i < NET_MEMBERS; i++) {
        const NetEntry *e = &g_netSession.ent[i];

        if (e->present && e->status == 1)
            add_member(&list, n++, e);
    }
    list.count = n;
    if (n == NET_MEMBERS)
        CNetSession_StopTakingMembers(&g_netSession, true);
    menu_give(&list);
}

/* The races found, for the menu's list. Returns how many. */
static int copy_races(void)
{
    int n = 0;

    for (int i = 0; i < 2; i++) {
        const NetRecord *r = &g_netSession.pend[i];

        g_racers[i] = *r;
        if (!r->hostFlag)
            continue;
        snprintf(g_racerNames[n], sizeof g_racerNames[n], "%s", r->name);
        g_racerGroups[n] = (r->raceSettings & 0x1c) >> 2;
        g_racerColours[n] = (int8_t)r->team;
        g_racerCars[n] = r->memberCount;
        g_racerPercent[n] = NetRecordWinPercent(r->record);
        g_racerGames[n] = NetRecordGames(r->record);
        g_racerRanks[n] = r->raceSettings & 3;
        n++;
    }
    return n;
}

/* Looks for races for three seconds, then gives the menu the list; it reads the columns by itself, so
   they are only kept up to date from then on. A search that found nothing ends. */
static void step_race_list(int state)
{
    CWirelessRaceListData list;

    g_racerListFrames++;
    if (g_joinStep == JOIN_LISTED) {
        copy_races();
        return;
    }
    if (g_joinStep != JOIN_SEARCHING || g_racerListFrames <= SEARCH_FRAMES)
        return;

    g_joinStep = JOIN_LISTED;
    for (int i = 0; i < 2; i++)
        g_racerNamePtrs[i] = g_racerNames[i];
    CWirelessRaceListData_Init(&list);
    list.names = g_racerNamePtrs;
    list.group = g_racerGroups;
    list.color = g_racerColours;
    list.car = g_racerCars;
    list.pct = g_racerPercent;
    list.games = g_racerGames;
    list.rank = g_racerRanks;
    list.count = copy_races();
    for (int n = list.count; n < 2; n++)
        g_racerNames[n][0] = 0;
    if (state == SESSION_LOOKING && list.count == 0 && CAdhocControl_GetState(&g_adhocControl) == ADHOC_CONNECTED)
        CNetSession_End(&g_netSession);
    menu_give(&list);
}

static void tell_join_answer(bool permitted)
{
    CWirelessRacePermData d;

    CWirelessRacePermData_Init(&d);
    d.permitted = permitted;
    menu_give(&d);
}

/* The answer to a request to join, and later the end of the session joined. */
static void step_join(CWirelessBattleModeJob *self, int state)
{
    if (state == SESSION_JOINED && g_joinStep == JOIN_ASKED) {
        g_joinStep = JOIN_ANSWERED;
        tell_join_answer(true);
        if (!CNetSession_HasJoinedHost(&g_netSession)) {
            CSequence_ResetSequence(&g_sequence);
            mode_push(&self->base, 7);
        }
    } else if (state == SESSION_REFUSED) {
        if (g_joinStep == JOIN_ASKED) {
            g_joinStep = JOIN_ANSWERED;
            if (CAdhocControl_GetState(&g_adhocControl) == ADHOC_CONNECTED)
                CNetSession_End(&g_netSession);
            tell_join_answer(false);
        }
    } else if (!CNetSession_IsOpenToJoin(&g_netSession) && g_joinStep == JOIN_ANSWERED) {
        CWirelessRaceEntryInfoData d;

        g_joinStep = JOIN_CLOSED;
        CWirelessRaceEntryInfoData_Init(&d);
        d.sessionClosed = true;
        menu_give(&d);
    }
}

/* The player's own games and percentage won. */
static uint32_t own_record(const CWirelessBattleModeJob *self)
{
    int percent = self->gamesPlayed ? self->gamesWon * 100 / self->gamesPlayed : 0;

    return ((uint32_t)percent << 24) + ((uint32_t)self->gamesPlayed & 0xffffff);
}

static void start_session(int mode)
{
    g_sessionStarted = true;
    g_hosting = mode;
    CNetSession_Start(&g_netSession, mode, &g_localRacer, &g_localEntry);
    g_racerListFrames = 0;
    g_joinStep = JOIN_SEARCHING;
}

/* Opens a race with the course, rank and group chosen. */
static void open_race(CWirelessBattleModeJob *self)
{
    CWirelessRaceOpenData d;

    CWirelessBattleModeJob_ClearSession(self);
    g_localEntry.record = own_record(self);
    CWirelessRaceOpenData_Init(&d);
    menu_ask(&d);
    self->group = d.group;
    self->team = d.color;
    self->rank = d.rank;
    CNetSession_End(&g_netSession);
    g_localRacer.team = (char)self->team;
    g_localRacer.record = own_record(self);
    g_localRacer.raceSettings = (uint8_t)((self->rank & 3) + ((self->group & 7) << 2));
    start_session(SESSION_AS_HOST);
}

/* Asks to join the race chosen from the list; it may be gone. */
static void join_race(CWirelessBattleModeJob *self, int state)
{
    CWirelessRaceEntryData d;
    NetRecord *host;

    CWirelessRaceEntryData_Init(&d);
    menu_ask(&d);
    g_racerListFrames = 0;
    g_joinChoice = d.index;
    g_joinStep = JOIN_ASKED;
    if (state != SESSION_LOOKING)
        return;
    host = CNetSession_FindHostSeenByMac(&g_netSession, g_racers[d.index].mac);
    if (!host) {
        g_joinStep = JOIN_ANSWERED;
        tell_join_answer(false);
        return;
    }
    self->team = (int8_t)host->team;
    self->rank = host->raceSettings & 3;
    g_netSession.ent[0].record = own_record(self);
    CNetSession_RequestJoin(&g_netSession, host);
}

/* The colours every player's car is seen in: 5 5 5 bits for the lights below 5 6 5 for the body, and a
   bit for a car that keeps its own. */
static uint32_t pack_colours(uint32_t old, int emblem)
{
    uint32_t body, light;

    if (!emblem)
        return old | OWN_COLOURS;
    body = GetBodyColourPacked(emblem - 1);
    light = GetLightColourPacked(emblem - 1);
    return (body >> 19 << 27) + ((body >> 10 & 0x3f) << 21) + ((body & 0xff) >> 3 << 16)
        + ((light >> 16 & 0xff) >> 3 << 10) + ((light >> 8 & 0xff) >> 3 << 5) + ((light & 0xff) >> 3);
}

/* In the race's own page: tells the others this player's car and colours, shows who is there, and
   closes the menu once everybody is ready. */
static void show_race_members(CWirelessBattleModeJob *self)
{
    NetEntry *me = &g_netSession.ent[0];
    CWirelessRaceEntryListData list;
    CMainMenuData chosen;
    COptionMenuData options;
    int n = 0;

    g_wirelessLobbyFlag = 0;
    CMainMenuData_Init(&chosen);
    menu_ask(&chosen);
    self->selectedCar = chosen.car;
    COptionMenuData_Init(&options);
    menu_ask(&options);
    me->colours = pack_colours(me->colours, options.bodyColour[self->selectedCar]);
    me->car = (uint8_t)self->selectedCar;
    CNetSession_AnnounceMemberEntry(&g_netSession);

    CWirelessRaceEntryListData_Init(&list);
    for (int i = 0; i < NET_MEMBERS; i++) {
        const NetEntry *e = CNetSession_FindMemberByNumber(&g_netSession, i);

        if (e)
            add_member(&list, n++, e);
    }
    list.count = n;
    for (; n < NET_MEMBERS; n++)
        list.names[n][0] = 0;
    menu_give(&list);
    CNetSession_SetReady(&g_netSession, true);
    if (CNetSession_AreOthersReady(&g_netSession))
        ScreenMgr_FinishMenu(&g_screenManager);
}

/* What the menu's wireless pages want done. */
static void answer_lobby(CWirelessBattleModeJob *self, int state)
{
    switch (menu_take(MENU_TAKE_WIRELESS)) {
    case LOBBY_OPEN_RACE:
        open_race(self);
        break;
    case LOBBY_SEARCH:
        CWirelessBattleModeJob_ClearSession(self);
        CNetSession_End(&g_netSession);
        start_session(SESSION_AS_GUEST);
        break;
    case LOBBY_JOIN:
        join_race(self, state);
        break;
    case LOBBY_CLOSE_ENTRY:
        CNetSession_StopTakingMembers(&g_netSession, true);
        break;
    case LOBBY_LEAVE:
        EndSession();
        break;
    case LOBBY_RACE_PAGE:
        show_race_members(self);
        break;
    case LOBBY_END_SESSION:
        CNetSession_End(&g_netSession);
        break;
    }
}

/* Selects the race on the course, and the records it is run against. */
static void choose_race(CWirelessBattleModeJob *self, int course)
{
    int slot;

    SelectWirelessBattle(course);
    slot = record_slot(self->selectedCar);
    g_chosenRecordLapTime = self->lapRecord[slot];
    g_chosenRecordTime = self->courseRecord[slot];
}

/* @from 0x00e334
   The menu's wireless pages. It hears of the link, the players and races found, and the answer to a
   request to join; and it opens, joins and leaves sessions. Backing out ends the session (event 6);
   once everybody is ready the race is set up (event 4). */
void CWirelessBattleModeJob_WirelessState4Lobby(CWirelessBattleModeJob *self)
{
    static const CarPreview preview = {
        &g_lobbyPreviewLoading, &g_lobbyPreviewRequest, &g_lobbyPreviewLoadingCar, &g_lobbyPreviewActive
    };
    CMainMenuData chosen;
    COptionMenuData options;
    int state;

    self->lobbyRandom0 = game_random();
    self->lobbyRandom1 = game_random();
    state = g_netSession.state;
    tell_link(self, state);
    if (state == SESSION_HOSTING)
        list_members_joining();
    if (state == SESSION_NO_GROUP || state == SESSION_LOOKING)
        step_race_list(state);
    step_join(self, state);
    answer_lobby(self, state);
    preview_step(&preview);

    menu_take(MENU_TAKE_CHOICE);
    if (menu_take(MENU_TAKE_GROUP) == 2) {
        EndSession();
        CWirelessBattleModeJob_TakeLobbySettings(self);
        CWirelessBattleModeJob_StoreKeptSettings(self);
        mode_push(&self->base, 6);
        return;
    }
    if (!g_screenManager.result)
        return;

    CMainMenuData_Init(&chosen);
    menu_ask(&chosen);
    g_selectedMode = chosen.mode;
    g_selectedCourse = 6;
    CWirelessBattleModeJob_TakeLobbySettings(self);
    CSequence_ClearRivals(&g_sequence);
    COptionMenuData_Init(&options);
    menu_ask(&options);
    g_chosenEmblem[0] = options.bodyColour[self->selectedCar] - 1;
    g_chosenUseMiles = self->useMiles;
    g_chosenMusicMenu = self->bgmMenuNo;
    g_chosenSeed = game_random();
    g_chosenRivalSeed = game_random();
    choose_race(self, self->team);
    g_chosenCar[0] = self->selectedCar;
    g_chosenCarColour[0] = self->carColor - 1;
    g_chosenCarOption[0] = 0;
    g_chosenPlayers = 1;
    mode_push(&self->base, 4);
}

/* @from 0x00fc68 */
void CWirelessBattleModeJob_WirelessState5Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x00fc70 */
void CWirelessBattleModeJob_WirelessState6WaitScreens(CWirelessBattleModeJob *self)
{
    if (g_screenManager.phase == 0)
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00fcd8
   Waits until every player has the same race; a session lost meanwhile gives up (event 7). */
void CWirelessBattleModeJob_WirelessState7LobbyStep(CWirelessBattleModeJob *self)
{
    if (WaitLinkPlayers())
        mode_push(&self->base, MODE_EVENT_DONE);
    if (!CNetSession_IsUp(&g_netSession) || !CNetSession_HasJoinedHost(&g_netSession)) {
        CSequence_ResetSequence(&g_sequence);
        mode_push(&self->base, 7);
    }
}

/* @from 0x00fd98 */
void CWirelessBattleModeJob_WirelessState8LobbyScreen(CWirelessBattleModeJob *self)
{
    if (self->base.frames == 1) {
        CSequence_RunSequenceUntilIdle(&g_sequence);
        BuildRaceSetup();
        CSequence_StartSequence(&g_sequence, true);
    } else if (!CSequence_IsSequenceBusy(&g_sequence)) {
        mode_push(&self->base, MODE_EVENT_DONE);
    }
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
}

/* @from 0x00fe44 */
void CWirelessBattleModeJob_WirelessState9NextScreen(CWirelessBattleModeJob *self)
{
    if (self->base.frames == 1) {
        BuildWirelessRaceSetup();
        CSequence_StartSequence(&g_sequence, true);
    } else if (!CSequence_IsSequenceBusy(&g_sequence)) {
        ScreenMgr_RestartLoadingScreen(&g_screenManager);
        StartRaceRules();
        mode_push(&self->base, MODE_EVENT_DONE);
        return;
    }
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
}

/* @from 0x00fefc */
void CWirelessBattleModeJob_WirelessState10OpenLobby(CWirelessBattleModeJob *self)
{
    self->cancelHeldFrames = 0;
    HandSetupToRules();
    if (g_netSession.mode == SESSION_AS_HOST)
        CNetSession_OpenLobby(&g_netSession);
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00ff74
   The race. A lost session, or the wireless switch turned off, ends it with a message (event 9),
   anything else with the result (event 5). START or HOME has to be held for six ticks to open the pause menu. */
void CWirelessBattleModeJob_WirelessState11InLobby(CWirelessBattleModeJob *self)
{
    int result = GetRulesResult();

    if (result) {
        EndRaceKeepResults();
        CBgm_StopAndClear(&g_bgm);
        if (result == RACE_SESSION_LOST || result == RACE_SWITCH_OFF) {
            EndSession();
            g_sessionEndReason = result;
            mode_push(&self->base, 9);
        } else {
            mode_push(&self->base, 5);
        }
        return;
    }
    if (TakeStartEvent() == 1)
        CBgm_StartGame(&g_bgm, -1);
    if (CCustomController_Trig(&g_pad[0], PAD_PAUSE)) {
        self->cancelHeldFrames = 1;
    } else if (self->cancelHeldFrames > 0 && CCustomController_Held(&g_pad[0], PAD_PAUSE)) {
        self->cancelHeldFrames++;
        if (self->cancelHeldFrames >= 6) {
            self->cancelHeldFrames = 0;
            if (IsRaceRunning()) {
                CBgm_PauseMusic(&g_bgm);
                mode_push(&self->base, 8);
            }
        }
    } else {
        self->cancelHeldFrames = 0;
    }
}

/* @from 0x010100
   The pause menu differs for the host and the guests. */
void CWirelessBattleModeJob_WirelessState12LobbyMessage(CWirelessBattleModeJob *self)
{
    CBaseMenu *overlay = &GetSwgOverlay()->base;
    CPauseMenuData settings;

    (void)self;
    CPauseMenuData_Init(&settings);
    settings.role = (g_hosting != 0) + 1;
    overlay->vt->SetSettings(overlay, &settings.base, 0);
}

/* @from 0x010170
   The pause menu, with the race going on behind it. The host may start the race over once everybody
   is ready; leaving ends the session (event 10). */
void CWirelessBattleModeJob_WirelessState13RaceEntry(CWirelessBattleModeJob *self)
{
    switch (StepRaceRulesAndEffects()) {
    case 2:
        if (g_netSession.mode == SESSION_AS_HOST && CNetSession_AreOthersReady(&g_netSession)) {
            CBgm_StopAndClear(&g_bgm);
            CNetSession_StartRaceAsHost(&g_netSession);
        }
        break;
    case 4:
    case 5:
        EndSession();
        CBgm_StopAndClear(&g_bgm);
        mode_push(&self->base, 10);
        break;
    case 1:
        CBgm_ResumeMusic(&g_bgm);
        mode_push(&self->base, 6);
        break;
    default:
        if (CNetSession_GetSessionStatus(&g_netSession) != 7) {
            CBgm_ResumeMusic(&g_bgm);
            mode_push(&self->base, 6);
        }
        break;
    }
}

/* @from 0x010284 */
void CWirelessBattleModeJob_WirelessState14Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x01028c */
void CWirelessBattleModeJob_WirelessState15WaitScreen(CWirelessBattleModeJob *self)
{
    if (self->base.frames == 1)
        AbandonRace();
    if (GetRulesResult()) {
        EndRaceKeepResults();
        mode_push(&self->base, MODE_EVENT_DONE);
        g_mainLoopJob->pauseMenuOpen = false;
    }
}

/* @from 0x01031c */
void CWirelessBattleModeJob_WirelessState16CloseLobby(CWirelessBattleModeJob *self)
{
    EndRace();
    CSequence_ResetSequence(&g_sequence);
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* Whether a player came in ahead of another: by the gap to the winner, and those who did not finish
   behind them by the distance they drove. Of equals the later in the table goes first. */
static bool ranks_before(const NetEntry *a, const NetEntry *b)
{
    if (a->gap == NOT_FINISHED)
        return b->gap == NOT_FINISHED && !(a->distance < b->distance);
    return b->gap == NOT_FINISHED || !(b->gap < a->gap);
}

/* The players who took part, in the order they came in. */
static int rank_players(const NetEntry *players, int order[NET_MEMBERS])
{
    int n = 0;

    for (int i = 0; i < NET_MEMBERS; i++)
        if (players[i].present && players[i].time != TOOK_NO_PART)
            order[n++] = i;
    for (int i = 0; i < n - 1; i++) {
        int first = i, t;

        for (int j = i + 1; j < n; j++)
            if (ranks_before(&players[order[j]], &players[order[first]]))
                first = j;
        t = order[first];
        order[first] = order[i];
        order[i] = t;
    }
    return n;
}

/* @from 0x010378
   The players in the order they came in, and the player's own result. A tie for the first place counts as
   a win. */
void CWirelessBattleModeJob_WirelessState17Result(CWirelessBattleModeJob *self)
{
    const RaceResult *race = &g_raceResult;
    const NetEntry *players = g_netSession.ent;
    int order[NET_MEMBERS];
    int count;
    CResultMenuData menu;
    CRaceResultData m;
    CWirelessRaceResultData list;

    CResultMenuData_Init(&menu);
    menu.mode = g_selectedMode;
    menu.useMiles = self->useMiles;
    menu.isClient = g_hosting == 0;
    menu.finished = false;
    menu.ghostSavable = false;
    ScreenMgr_SetResultMenu(&g_screenManager, &menu);

    CRaceResultData_Init(&m);
    m.place = race->me + 1;
    m.car = self->selectedCar;
    m.course = self->team;
    m.tour = 1;
    m.race = 1;
    m.raceTime = race->time[race->me] / 3;
    m.record = (int32_t)((uint32_t)self->courseRecord[record_slot(self->selectedCar)] / 3);
    for (int i = 0; i < 6; i++)
        m.laps[i] = m.lapMs[i] = 0;
    m.average = 0;
    m.bestLap = -1;
    for (int i = 0; i < 3; i++) {
        m.laps[i] = race->best[i] / 3;
        m.lapMs[i] = rr_f2i(race->lap[i] * 1000.0f);
    }
    m.newRecord = false;
    m.text[0] = 0;
    m.tourOutcome = 0;
    ScreenMgr_SetRaceResult(&g_screenManager, &m);

    count = rank_players(players, order);
    CWirelessRaceResultData_Init(&list);
    for (int i = 0; i < NET_MEMBERS; i++) {
        WirelessResult *row = &list.row[i];
        const NetEntry *p;

        if (i >= count) {
            row->name[0] = 0;
            continue;
        }
        p = &players[order[i]];
        row->rank = i + 1;
        row->car = p->car;
        if (i == 0)
            row->gap = p->time / 3;             /* the winner's own time */
        else if (p->gap == NOT_FINISHED)
            row->gap = 0;
        else
            row->gap = (p->gap - players[order[0]].gap) / 3;
        row->movieAnswer = 1;
        snprintf(row->name, sizeof row->name, "%s", p->name);
    }
    list.count = count;
    ScreenMgr_SetWirelessRaceResult(&g_screenManager, &list);
    if (count > 0 && players[order[0]].time == race->time[race->me])
        self->gamesWon++;
    self->gamesPlayed++;
    ScreenMgr_RequestMenu(&g_screenManager, SCREEN_WIRELESS_RESULT_MENU);
}

/* @from 0x010ac4 */
void CWirelessBattleModeJob_WirelessState18UpdateScreens(CWirelessBattleModeJob *self)
{
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
    if (g_screenManager.phase == 4) {
        ScreenMgr_RestartLoadingScreen(&g_screenManager);
        mode_push(&self->base, MODE_EVENT_DONE);
    }
}

/* @from 0x010b44 */
void CWirelessBattleModeJob_WirelessState19Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* The next race on the course: closes the result menu. */
static void start_next_race(CWirelessBattleModeJob *self, int course)
{
    choose_race(self, course);
    ScreenMgr_FinishMenu(&g_screenManager);
    mode_push(&self->base, 12);
}

/* @from 0x010b4c
   The result menu between races: the host chooses the next course and the guests see it; the race starts
   when everybody has heard (event 12). A session that has fallen apart gives up (event 7). */
void CWirelessBattleModeJob_WirelessState20Lobby(CWirelessBattleModeJob *self)
{
    CNetSession *net = &g_netSession;
    CBaseMenu *menu = g_screenManager.layer;
    CResultMenuData chosen;

    if (net->mode == SESSION_AS_GUEST) {
        menu->vt->SetCourse(menu, (int8_t)net->self.team);
        self->team = menu->vt->GetCourse(menu);
        if (CNetSession_IsRaceStarting(net)) {
            CNetSession_AcknowledgeRaceStart(net);
            start_next_race(self, self->team);
            return;
        }
    } else {
        int8_t course = (int8_t)menu->vt->GetCourse(menu);

        if ((int8_t)net->self.team != course) {
            net->self.team = course;
            CNetSession_AnnounceSessionStatus(net);
            self->team = course;
        }
        if (CNetSession_GetSessionStatus(net) == RECORD_RACE_STARTS
                && (net->state != SESSION_HOSTING || CNetSession_CountMembers(net) < 2)) {
            CNetSession_End(net);
            mode_push(&self->base, 7);
            return;
        }
        if (CNetSession_AllMembersHaveStatus(net, 4, 1)) {
            if (net->state != SESSION_HOSTING)
                mode_push(&self->base, 7);
            else
                start_next_race(self, course);
            return;
        }
    }
    if (!g_screenManager.result)
        return;

    CResultMenuData_Init(&chosen);
    menu_ask(&chosen);
    switch (chosen.mode) {
    case 1:
        if (net->mode == SESSION_AS_HOST && CNetSession_GetSessionStatus(net) != RECORD_RACE_STARTS)
            CNetSession_StartRaceAsHost(net);
        break;
    case 2:
    default:
        EndSession();
        g_selectedCourse = 6;
        mode_push(&self->base, 10);
        break;
    case 3:
        EndSession();
        g_selectedCourse = 2;
        mode_push(&self->base, 10);
        break;
    case 4:
        mode_push(&self->base, 12);
        break;
    }
}

/* @from 0x011184 */
void CWirelessBattleModeJob_WirelessState21Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x01118c */
void CWirelessBattleModeJob_WirelessState22Message(CWirelessBattleModeJob *self)
{
    (void)self;
    OpenMessageDialog(&g_msgDialog, g_sessionEndReason == RACE_SWITCH_OFF ? 2 : 0);
}

/* @from 0x0111d0 */
void CWirelessBattleModeJob_WirelessState23MessageClosed(CWirelessBattleModeJob *self)
{
    if (StepDialog(&g_msgDialog))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x01122c */
void CWirelessBattleModeJob_WirelessState24Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x011234 */
void CWirelessBattleModeJob_WirelessState25StickCheckStart(CWirelessBattleModeJob *self)
{
    (void)self;
    MemoryStick_StartVerify(&g_memoryStick);
}

/* @from 0x011254 */
void CWirelessBattleModeJob_WirelessState26StickCheckDone(CWirelessBattleModeJob *self)
{
    if (!MemoryStick_StepVerify(&g_memoryStick))
        return;
    mode_push(&self->base,
            !g_memoryStick.broken && MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x011308 */
void CWirelessBattleModeJob_WirelessState27Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x011310 */
void CWirelessBattleModeJob_WirelessState28LoadStart(CWirelessBattleModeJob *self)
{
    (void)self;
    MemoryStick_StartSave(&g_memoryStick, false);
}

/* @from 0x011334 */
void CWirelessBattleModeJob_WirelessState29LoadDone(CWirelessBattleModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    mode_push(&self->base, MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x0113cc */
void CWirelessBattleModeJob_WirelessState30Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x0113d4
   Nothing new to save (event 15); or a save, first checking that the one on the stick is this game's
   own (event 14), but not when a stick was put in meanwhile or the game was never saved (event 16). */
void CWirelessBattleModeJob_WirelessState31FlushSettings(CWirelessBattleModeJob *self)
{
    CWirelessBattleModeJob_StoreKeptSettings(self);
    if (!HasUnsavedChanges())
        mode_push(&self->base, 15);
    else if (WasStickInserted() || !g_gameSaveData.gameSaved)
        mode_push(&self->base, 16);
    else
        mode_push(&self->base, 14);
}

/* @from 0x011490 */
void CWirelessBattleModeJob_WirelessState32SaveStart(CWirelessBattleModeJob *self)
{
    (void)self;
    MemoryStick_StartSave(&g_memoryStick, true);
}

/* @from 0x0114b4 */
void CWirelessBattleModeJob_WirelessState33SaveDone(CWirelessBattleModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    mode_push(&self->base, MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x01154c */
void CWirelessBattleModeJob_WirelessState34Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x011554 */
void CWirelessBattleModeJob_WirelessState35StickErrorMessage(CWirelessBattleModeJob *self)
{
    (void)self;
    OpenErrorDialog(&g_msgDialog, g_memoryStick.result);
}

/* @from 0x01157c */
void CWirelessBattleModeJob_WirelessState36MessageClosed(CWirelessBattleModeJob *self)
{
    if (StepDialog(&g_msgDialog))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x0115d8 */
void CWirelessBattleModeJob_WirelessState37Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x0115e0
   Without a save the game stops saving by itself, and says so. */
void CWirelessBattleModeJob_WirelessState38SaveMessage(CWirelessBattleModeJob *self)
{
    (void)self;
    g_gameSaveData.autoSave = 0;
    OpenMessageDialog(&g_msgDialog, 1);
}

/* @from 0x01160c */
void CWirelessBattleModeJob_WirelessState39MessageClosed(CWirelessBattleModeJob *self)
{
    if (StepDialog(&g_msgDialog))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x011668 */
void CWirelessBattleModeJob_WirelessState40Idle(CWirelessBattleModeJob *self)
{
    (void)self;
}

/* @from 0x01172c */
void CWirelessBattleModeJob_RunState(CWirelessBattleModeJob *self, int state)
{
    self->states[state].run(self);
}

/* @from 0x011794 */
void CWirelessBattleModeJob_LeaveState(CWirelessBattleModeJob *self)
{
    mode_push(&self->base, MODE_EVENT_LEAVE);
}
