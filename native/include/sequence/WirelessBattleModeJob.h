/* WirelessBattleModeJob.h: the wireless battle mode: finding and opening races, the lobby, the race
   and its result. */
#ifndef SEQUENCE_WIRELESSBATTLEMODEJOB_H
#define SEQUENCE_WIRELESSBATTLEMODEJOB_H

#include "sequence/ModeJobScript.h"
#include "sequence/MenuData.h"
#include "system/NetSession.h"

typedef struct CWirelessBattleModeJob CWirelessBattleModeJob;

typedef struct CWirelessBattleModeJobState {
    void (*run)(CWirelessBattleModeJob *self);
    int32_t adjust;                     /* always 0 */
} CWirelessBattleModeJobState;

struct CWirelessBattleModeJob {
    CModeJob base;
    CWirelessBattleModeJobState states[41];
    int32_t unused472;                  /* nothing reads or writes it */
    int32_t courseRecord[336];
    int32_t lapRecord[336];
    int32_t selectedCar;
    int32_t team;
    int32_t carColor;
    int32_t bgmMenuNo;
    int32_t gamesPlayed;
    int32_t gamesWon;
    int32_t useMiles;
    const char *playerName;
    int32_t group;
    int32_t rank;
    uint32_t lobbyRandom0;              /* drawn at every lobby step, not read */
    uint32_t lobbyRandom1;
    int8_t cancelHeldFrames;
    bool clientLinkReported;
    int32_t clearedOnReset3216;
};
RR_SIZE32(CWirelessBattleModeJob, 0xc94);
RR_OFF32(CWirelessBattleModeJob, states, 0x90);
RR_OFF32(CWirelessBattleModeJob, courseRecord, 0x1dc);
RR_OFF32(CWirelessBattleModeJob, selectedCar, 0xc5c);
RR_OFF32(CWirelessBattleModeJob, clearedOnReset3216, 0xc90);

extern CWirelessBattleModeJob g_wirelessBattleModeJob;       /* defined in system/GameModeJob.c */
extern const CModeJobVtbl g_CWirelessBattleModeJobVtbl;

/* The script: 22 states, and its bytes. */
extern const ScriptRange g_wirelessScriptTable[22] RR_DATA(0x1d1310);
extern const uint8_t g_wirelessScriptCode[257] RR_DATA(0x1d1368);

extern uint8_t g_wirelessLobbyFlag;         /* starts as 1 */

/* The two races of other players shown in the lobby, a list for each column of the menu. */
extern bool g_sessionStarted;
extern NetRecord g_racers[2];
extern char g_racerNames[2][8];
extern char *g_racerNamePtrs[2];
extern int32_t g_racerGroups[2];
extern int32_t g_racerColours[2];
extern int32_t g_racerCars[2];
extern int32_t g_racerPercent[2];
extern int32_t g_racerGames[2];
extern int32_t g_racerRanks[2];
extern int32_t g_racerListFrames;
extern int32_t g_joinStep;

/* The car shown in the lobby. */
extern bool g_lobbyPreviewLoading;
extern int32_t g_lobbyPreviewRequest;
extern int32_t g_lobbyPreviewLoadingCar;
extern bool g_lobbyPreviewActive;

extern NetRecord g_localRacer;              /* this player, as the others see it */
extern NetEntry g_localEntry;
extern int32_t g_hosting;
extern int32_t g_joinChoice;
extern int32_t g_sessionEndReason;
extern CResultMenuData g_wirelessScreenRequest; /* the settings of the wireless result menu */

/* Sets the handlers and the script. */
void CWirelessBattleModeJob_Init(CWirelessBattleModeJob *self);
void CWirelessBattleModeJob_Fini(CWirelessBattleModeJob *self);
void CWirelessBattleModeJob_Delete(CWirelessBattleModeJob *self);
/* Starts the mode from its first state, with a copy of the race settings it may change. */
void CWirelessBattleModeJob_Begin(CWirelessBattleModeJob *self);
/* Runs one frame of the mode inside the network session's frame. */
int CWirelessBattleModeJob_Step(CWirelessBattleModeJob *self);
/* Leaves the mode. */
void CWirelessBattleModeJob_End(CWirelessBattleModeJob *self);
void CWirelessBattleModeJob_RunState(CWirelessBattleModeJob *self, int state);
void CWirelessBattleModeJob_LeaveState(CWirelessBattleModeJob *self);

/* ---- shared by the states ---- */
/* One frame of the mode, unless the game is paused. */
int CWirelessBattleModeJob_RunScriptFrame(CWirelessBattleModeJob *self);
/* Writes the mode's two kept settings back into the race settings. */
void CWirelessBattleModeJob_StoreKeptSettings(CWirelessBattleModeJob *self);
/* Asks the lobby screen for the race settings the player chose and keeps the course and the second
   setting. */
void CWirelessBattleModeJob_TakeLobbySettings(CWirelessBattleModeJob *self);
/* Clears the racers' names and values and the session's counters. */
void CWirelessBattleModeJob_ClearSession(CWirelessBattleModeJob *self);
/* Ends any network session, clears the race data this mode exchanges, puts the player's name into
   both name slots and sets the default colours. */
void CWirelessBattleModeJob_ResetSessionAndRaceData(CWirelessBattleModeJob *self);
/* Whether the wireless link can be used. */
int IsLinkUsable(void);
/* Ends the session and marks it as not started. */
void EndSession(void);

/* ---- the states, by number ---- */
/* 0. Waits for the script. */
void CWirelessBattleModeJob_WirelessState0Idle(CWirelessBattleModeJob *self);
/* 1. Sends the script event 2. */
void CWirelessBattleModeJob_WirelessState1Advance(CWirelessBattleModeJob *self);
/* 2. Asks the game mode job to switch to mode 1 (the main menu). */
void CWirelessBattleModeJob_WirelessState2LeaveToMainMenu(CWirelessBattleModeJob *self);
/* 3. Resets the session and this mode's race data. */
void CWirelessBattleModeJob_WirelessState3Reset(CWirelessBattleModeJob *self);
/* 4. The wireless lobby itself, run every frame. */
void CWirelessBattleModeJob_WirelessState4Lobby(CWirelessBattleModeJob *self);
/* 5. Waits for the script. */
void CWirelessBattleModeJob_WirelessState5Idle(CWirelessBattleModeJob *self);
/* 6. Sends the script event 2 once the screen manager is idle. */
void CWirelessBattleModeJob_WirelessState6WaitScreens(CWirelessBattleModeJob *self);
/* 7. Sends event 2 when the lobby step is done. */
void CWirelessBattleModeJob_WirelessState7LobbyStep(CWirelessBattleModeJob *self);
/* 8. On its first frame starts the lobby screen and its music. */
void CWirelessBattleModeJob_WirelessState8LobbyScreen(CWirelessBattleModeJob *self);
/* 9. On its first frame starts the next screen and its music. */
void CWirelessBattleModeJob_WirelessState9NextScreen(CWirelessBattleModeJob *self);
/* 10. Clears the retry counter, opens the lobby, starts the network session if it is not running and
   sends event 2. */
void CWirelessBattleModeJob_WirelessState10OpenLobby(CWirelessBattleModeJob *self);
/* 11. Waits in the lobby. */
void CWirelessBattleModeJob_WirelessState11InLobby(CWirelessBattleModeJob *self);
/* 12. Shows the lobby message for the session's role (1 when joining, 2 when hosting). */
void CWirelessBattleModeJob_WirelessState12LobbyMessage(CWirelessBattleModeJob *self);
/* 13. Waits for the race entry screen. */
void CWirelessBattleModeJob_WirelessState13RaceEntry(CWirelessBattleModeJob *self);
/* 14. Waits for the script. */
void CWirelessBattleModeJob_WirelessState14Idle(CWirelessBattleModeJob *self);
/* 15. On its first frame opens the wait screen. */
void CWirelessBattleModeJob_WirelessState15WaitScreen(CWirelessBattleModeJob *self);
/* 16. Closes the lobby, stops the sound and sends event 2. */
void CWirelessBattleModeJob_WirelessState16CloseLobby(CWirelessBattleModeJob *self);
/* 17. Shows the race result. */
void CWirelessBattleModeJob_WirelessState17Result(CWirelessBattleModeJob *self);
/* 18. Updates the screen manager. */
void CWirelessBattleModeJob_WirelessState18UpdateScreens(CWirelessBattleModeJob *self);
/* 19. Waits for the script. */
void CWirelessBattleModeJob_WirelessState19Idle(CWirelessBattleModeJob *self);
/* 20. The lobby. */
void CWirelessBattleModeJob_WirelessState20Lobby(CWirelessBattleModeJob *self);
/* 21. Waits for the script. */
void CWirelessBattleModeJob_WirelessState21Idle(CWirelessBattleModeJob *self);
/* 22. Opens the system message dialog, with message 2 when the race ended for reason 3 and message 0
   otherwise. */
void CWirelessBattleModeJob_WirelessState22Message(CWirelessBattleModeJob *self);
/* 23. Sends event 2 when the message dialog closes. */
void CWirelessBattleModeJob_WirelessState23MessageClosed(CWirelessBattleModeJob *self);
/* 24. Waits for the script. */
void CWirelessBattleModeJob_WirelessState24Idle(CWirelessBattleModeJob *self);
/* 25. Starts checking the memory stick. */
void CWirelessBattleModeJob_WirelessState25StickCheckStart(CWirelessBattleModeJob *self);
/* 26. When the memory stick check is done, sends event 13 if the stick can be written, and event 7
   otherwise. */
void CWirelessBattleModeJob_WirelessState26StickCheckDone(CWirelessBattleModeJob *self);
/* 27. Waits for the script. */
void CWirelessBattleModeJob_WirelessState27Idle(CWirelessBattleModeJob *self);
/* 28. Starts saving the game, letting the player confirm. */
void CWirelessBattleModeJob_WirelessState28LoadStart(CWirelessBattleModeJob *self);
/* 29. When the memory stick access is done, sends event 13 on success and event 7 on failure. */
void CWirelessBattleModeJob_WirelessState29LoadDone(CWirelessBattleModeJob *self);
/* 30. Waits for the script. */
void CWirelessBattleModeJob_WirelessState30Idle(CWirelessBattleModeJob *self);
/* 31. Writes the kept settings back, then sends event 15 when there is nothing new to save, event 14
   when the game should save automatically, and event 16 otherwise. */
void CWirelessBattleModeJob_WirelessState31FlushSettings(CWirelessBattleModeJob *self);
/* 32. Starts writing the save data to the memory stick. */
void CWirelessBattleModeJob_WirelessState32SaveStart(CWirelessBattleModeJob *self);
/* 33. When the memory stick access is done, sends event 13 on success and event 7 on failure. */
void CWirelessBattleModeJob_WirelessState33SaveDone(CWirelessBattleModeJob *self);
/* 34. Waits for the script. */
void CWirelessBattleModeJob_WirelessState34Idle(CWirelessBattleModeJob *self);
/* 35. Opens the system message dialog for the memory stick's error. */
void CWirelessBattleModeJob_WirelessState35StickErrorMessage(CWirelessBattleModeJob *self);
/* 36. Sends event 2 when the message dialog closes. */
void CWirelessBattleModeJob_WirelessState36MessageClosed(CWirelessBattleModeJob *self);
/* 37. Waits for the script. */
void CWirelessBattleModeJob_WirelessState37Idle(CWirelessBattleModeJob *self);
/* 38. Clears the pending save flag and opens the system message dialog with message 1. */
void CWirelessBattleModeJob_WirelessState38SaveMessage(CWirelessBattleModeJob *self);
/* 39. Sends event 2 when the message dialog closes. */
void CWirelessBattleModeJob_WirelessState39MessageClosed(CWirelessBattleModeJob *self);
/* 40. Waits for the script. */
void CWirelessBattleModeJob_WirelessState40Idle(CWirelessBattleModeJob *self);

/* Makes the lobby's screen request (the original's static constructor); call it once before
   the main loop starts. */
void WirelessBattleModeJob_InitStatics(void);

#endif
