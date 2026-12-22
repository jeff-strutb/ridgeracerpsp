/* OptionModeJob.c: the option mode: the options, the music player with its movies, demo replays and
   replays from the memory stick, and saving on the way out. */
#include <stdio.h>
#include <stdlib.h>

#include "mode_int.h"
#include "sequence/MainMenuModeJob.h"
#include "sequence/OptionModeJob.h"
#include "sequence/RaceSetup.h"
#include "sequence/RallyX.h"
#include "sound/AvPlayerManager.h"
#include "sound/MenuBgm.h"
#include "system/CustomController.h"
#include "system/MainLoopJob.h"
#include "system/MsgDialog.h"
#include "system/SaveData.h"

/* What the menu's page answers. */
enum { MENU_SAVE = 8, MENU_PLAY = 9 };
enum { MENU_GROUP_OPTION = 8 };

/* What the music plays to, in the music player: 1 to 6 are the demo replays. */
enum { PLAY_MOVIE = 7, PLAY_STICK_REPLAY = 8 };

/* How the memory stick's job ended, as events. */
enum { SUCCEEDED = 9, FAILED = 10 };

enum { REPLAY_SIZE = 0x80000 };

CSequenceAVPlayer *g_movieSequence;
bool g_movieSkipped;
uint8_t *g_replayBuffer;

const CModeJobVtbl g_COptionModeJobVtbl = {
    { (void (*)(CJob *))COptionModeJob_Begin, (int (*)(CJob *))COptionModeJob_Step,
      (void (*)(CJob *))COptionModeJob_End },
    (void (*)(CModeJob *, int))COptionModeJob_RunState,
    (void (*)(CModeJob *))COptionModeJob_LeaveState,
    (void (*)(CModeJob *))COptionModeJob_Fini,
    (void (*)(CModeJob *))COptionModeJob_Delete,
};

static void (*const s_states[37])(COptionModeJob *) = {
    COptionModeJob_StateReturnRallyXScores,
    COptionModeJob_StateAdvance1,
    COptionModeJob_StateIdle2,
    COptionModeJob_StateMenu,
    COptionModeJob_StateIdle4,
    COptionModeJob_StateWaitScreensIdle,
    COptionModeJob_StateReplayStart,
    COptionModeJob_StateReplayRun,
    COptionModeJob_StateReplayEnd,
    COptionModeJob_StateDemoStart,
    COptionModeJob_StateDemoLoad,
    COptionModeJob_StateIdle11,
    COptionModeJob_StateStickReplayRead,
    COptionModeJob_StateStickReplayLoaded,
    COptionModeJob_StateIdle14,
    COptionModeJob_StateSoundTestStart,
    COptionModeJob_StateBackToMenuSequence,
    COptionModeJob_StateStickReplayBegin,
    COptionModeJob_StateStickReplayRun,
    COptionModeJob_StateStickReplayEnd,
    COptionModeJob_StateStickReplayFree,
    COptionModeJob_StateStickCheckStart,
    COptionModeJob_StateStickCheckDone,
    COptionModeJob_StateIdle23,
    COptionModeJob_StateSaveConfirmStart,
    COptionModeJob_StateSaveConfirmDone,
    COptionModeJob_StateIdle26,
    COptionModeJob_StateAutoSaveStart,
    COptionModeJob_StateAutoSaveDone,
    COptionModeJob_StateIdle29,
    COptionModeJob_StateErrorDialogOpen,
    COptionModeJob_StateErrorDialogWait,
    COptionModeJob_StateIdle32,
    COptionModeJob_StateNoticeDialogOpen,
    COptionModeJob_StateNoticeDialogWait,
    COptionModeJob_StateIdle35,
    COptionModeJob_StateExitToMainMenu,
};

/* @from 0x012c2c 0x013048 */
void COptionModeJob_Init(COptionModeJob *self)
{
    self->base.base.vt = &g_COptionModeJobVtbl.base;
    self->base.queue.head = self->base.queue.tail = 0;
    for (int i = 0; i < 37; i++) {
        self->states[i].run = s_states[i];
        self->states[i].adjust = 0;
    }
    self->base.table = g_optionScriptRanges;
    self->base.code = g_optionScriptCode;
}

/* @from 0x014918 */
void COptionModeJob_Fini(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x014928 */
void COptionModeJob_Delete(COptionModeJob *self)
{
    COptionModeJob_Fini(self);
    free(self);
}

/* @from 0x013464 */
void COptionModeJob_Begin(COptionModeJob *self)
{
    const CGameSaveData *g = &g_gameSaveData;

    self->soundVolumeCh1 = g->soundVolumeCh1;
    self->soundVolumeCh0 = g->soundVolumeCh0;
    self->soundVolumeCh2 = g->soundVolumeCh2;
    self->gamesWon = g->gamesWon;
    self->autoSave = g->autoSave;
    self->titleMenuFlag = g->titleMenuFlag;
    self->saved15712 = g->setOnNewGame15712 != 0;
    memcpy(self->name, g->name, sizeof self->name);
    self->useMiles = g->useMiles;
    self->padLayout = g->padLayout;
    self->query11Answer = g->query11Answer;
    self->disc = g->disc;
    self->demo = g->demo;
    self->rallyXScore0 = g->raceSettingWords[0];
    self->rallyXScore1 = g->raceSettingWords[1];
    self->rallyXBonus = g->rallyXBonus != 0;
    self->bonusUnlocked = g->bonusUnlocked != 0;
    mode_restart_script(&self->base);
}

/* @from 0x013540 */
int COptionModeJob_Step(COptionModeJob *self)
{
    if (!g_mainLoopJob->paused)
        mode_run_script(&self->base);
    switch (self->base.state) {
    case 4:
    case 7:
    case 15:
    case 16:
    case 17:
        break;
    default:
        ScreenMgr_UpdateScreens(&g_screenManager);
        break;
    }
    return 0;
}

/* @from 0x0136d4 */
void COptionModeJob_End(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x0136dc */
void COptionModeJob_StoreSettings(COptionModeJob *self)
{
    CGameSaveData *g = &g_gameSaveData;

    g->soundVolumeCh1 = self->soundVolumeCh1;
    g->soundVolumeCh0 = self->soundVolumeCh0;
    g->soundVolumeCh2 = self->soundVolumeCh2;
    g->gamesWon = self->gamesWon;
    g->autoSave = self->autoSave;
    g->titleMenuFlag = self->titleMenuFlag;
    g->setOnNewGame15712 = self->saved15712;
    memcpy(g->name, self->name, sizeof g->name);
    g->useMiles = self->useMiles;
    g->padLayout = self->padLayout;
    g->query11Answer = self->query11Answer;
    g->disc = self->disc;
    g->demo = self->demo;
    g->raceSettingWords[0] = self->rallyXScore0;
    g->raceSettingWords[1] = self->rallyXScore1;
    g->rallyXBonus = self->rallyXBonus;
    g->bonusUnlocked = self->bonusUnlocked;
}

/* @from 0x013794 */
void COptionModeJob_StateReturnRallyXScores(COptionModeJob *self)
{
    g_rallyXHighScores[0] = self->rallyXScore0;
    g_rallyXHighScores[1] = self->rallyXScore1;
}

/* @from 0x0137b0 */
void COptionModeJob_StateAdvance1(COptionModeJob *self)
{
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x0137e0 */
void COptionModeJob_StateIdle2(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x0137e8
   The music player shows a demo replay (event 7: the menu closes, keeping its movie), the movie
   (event 6) or a replay from the stick (event 8). Leaving the page, or saving, keeps every option;
   saving first checks that the save on the stick is this game's own (event 4), but not when a stick
   was put in meanwhile or the game was never saved (event 5). */
void COptionModeJob_StateMenu(COptionModeJob *self)
{
    CMusicPlayerData music;
    COptionMenuData o;
    bool save = false;

    CMusicPlayerData_Init(&music);
    switch (menu_take(MENU_TAKE_CHOICE)) {
    case MENU_SAVE:
        save = true;
        break;
    case MENU_PLAY:
        menu_ask(&music);
        self->disc = music.disc;
        self->demo = music.track;
        CSequence_ClearRivals(&g_sequence);
        if (self->demo >= 1 && self->demo <= 6) {
            g_sequence.demoNumber = self->demo;
            ScreenMgr_SetReopen(&g_screenManager);
            ScreenMgr_FinishMenu(&g_screenManager);
            mode_push(&self->base, 7);
        } else if (self->demo == PLAY_MOVIE) {
            mode_push(&self->base, 6);
        } else if (self->demo == PLAY_STICK_REPLAY) {
            mode_push(&self->base, 8);
        }
        break;
    }
    if (menu_take(MENU_TAKE_GROUP) == MENU_GROUP_OPTION && !save)
        return;

    COptionMenuData_Init(&o);
    menu_ask(&o);
    self->soundVolumeCh1 = o.soundVolumeCh1;
    self->soundVolumeCh0 = o.soundVolumeCh0;
    self->soundVolumeCh2 = o.soundVolumeCh2;
    self->gamesWon = o.gamesWon;
    self->autoSave = o.autoSave;
    self->titleMenuFlag = o.titleMenuFlag;
    self->saved15712 = o.saved15712;
    memcpy(self->name, o.playerName, sizeof self->name);
    self->useMiles = o.useMiles;
    self->padLayout = o.padLayout;
    self->query11Answer = o.query11Answer;
    CMusicPlayerData_Init(&music);
    menu_ask(&music);
    self->disc = music.disc;
    self->demo = music.track;
    self->rallyXScore0 = g_rallyXHighScores[0];
    self->rallyXScore1 = g_rallyXHighScores[1];
    if (g_rallyXBonusEarned)
        self->rallyXBonus = true;
    if (self->rallyXBonus && g_gameSaveData.gameCompleted)
        self->bonusUnlocked = true;
    COptionModeJob_StoreSettings(self);
    CGameSaveData_ApplySettings(&g_gameSaveData);
    if (!save)
        mode_push(&self->base, MODE_EVENT_DONE);
    else if (WasStickInserted() || !g_gameSaveData.gameSaved)
        mode_push(&self->base, 5);
    else
        mode_push(&self->base, 4);
}

/* @from 0x013b60 */
void COptionModeJob_StateIdle4(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x013b68 */
void COptionModeJob_StateWaitScreensIdle(COptionModeJob *self)
{
    if (g_screenManager.phase == 0)
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x013bac */
void COptionModeJob_StateReplayStart(COptionModeJob *self)
{
    g_movieSequence = calloc(1, sizeof *g_movieSequence);
    CSequenceAVPlayer_Init(g_movieSequence);
    CSequenceAVPlayer_StartMovie(g_movieSequence);
    CAvPlayerManager_StartDisc(&g_avPlayer, self->disc);
    CAvPlayerManager_RequestStart(&g_avPlayer);
    g_movieSkipped = false;
}

/* @from 0x013c44
   Circle or cross ends the movie early. */
void COptionModeJob_StateReplayRun(COptionModeJob *self)
{
    CSequenceBase *movie = &g_movieSequence->base;

    g_mainLoopJob->powerTickDefault = false;
    if (CCustomController_PressedCircleOrCross(&g_pad[0])) {
        movie->finished = 1;
        g_movieSkipped = true;
    }
    if (!g_movieSkipped)
        CAvPlayerManager_Step(&g_avPlayer);
    if (movie->vt->Step(movie))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x013d0c */
void COptionModeJob_StateReplayEnd(COptionModeJob *self)
{
    CSequenceBase *movie = &g_movieSequence->base;

    (void)self;
    CAvPlayerManager_Stop(&g_avPlayer);
    movie->vt->End(movie);
    movie->vt->Delete(movie);
    g_movieSequence = NULL;
    CMenuBgm_Start(&g_menuBgm, 8, -1);
}

/* @from 0x013ef0 */
void COptionModeJob_StateDemoStart(COptionModeJob *self)
{
    g_sequence.demoNumber = self->demo;
    CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_DEMO);
    CSequence_StartSequence(&g_sequence, true);
}

/* @from 0x013f34
   The demo replay is in: it becomes the race to run. */
void COptionModeJob_StateDemoLoad(COptionModeJob *self)
{
    if (!CSequence_IsSequenceBusy(&g_sequence)) {
        const uint8_t *data = CSequence_FindNamedData(&g_sequence, "Data");
        char name[256];

        snprintf(name, sizeof name, "Demo%d", (int)self->demo);
        LoadSetup(data, GetFileSize(FindFileIndex("Data", name)));
        SetReplayEndFrame(self->demo);
        mode_push(&self->base, MODE_EVENT_DONE);
    }
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
}

/* @from 0x01400c */
void COptionModeJob_StateIdle11(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x013d84 */
void COptionModeJob_StateStickReplayRead(COptionModeJob *self)
{
    (void)self;
    g_replayBuffer = calloc(1, REPLAY_SIZE);
    g_memoryStick.replayData = g_replayBuffer;
    g_memoryStick.replaySize = REPLAY_SIZE;
    MemoryStick_StartReplayLoad(&g_memoryStick);
}

/* @from 0x013dc4 */
void COptionModeJob_StateStickReplayLoaded(COptionModeJob *self)
{
    if (!MemoryStick_StepReplayLoad(&g_memoryStick))
        return;
    if (MemoryStick_Succeeded(&g_memoryStick)) {
        LoadSetup(g_replayBuffer, g_memoryStick.loadedSize);
        mode_push(&self->base, SUCCEEDED);
        ScreenMgr_SetReopen(&g_screenManager);
        ScreenMgr_FinishMenu(&g_screenManager);
    } else {
        CMenuBgm_Start(&g_menuBgm, 8, -1);
        mode_push(&self->base, FAILED);
    }
    free(g_replayBuffer);
    g_replayBuffer = NULL;
}

/* @from 0x013ee8 */
void COptionModeJob_StateIdle14(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x014014 */
void COptionModeJob_StateSoundTestStart(COptionModeJob *self)
{
    if (self->base.frames == 1) {
        g_selectedCourse = 7;
        CSequence_RunSequenceUntilIdle(&g_sequence);
        PrepareReplay();
        CSequence_StartSequence(&g_sequence, true);
    } else if (!CSequence_IsSequenceBusy(&g_sequence)) {
        mode_push(&self->base, MODE_EVENT_DONE);
    }
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
}

/* @from 0x0140c8
   Loads the course and the cars of the replay. */
void COptionModeJob_StateBackToMenuSequence(COptionModeJob *self)
{
    if (self->base.frames == 1) {
        BuildWirelessSequenceView();
        CSequence_StartSequence(&g_sequence, true);
    } else if (!CSequence_IsSequenceBusy(&g_sequence)) {
        ScreenMgr_RestartLoadingScreen(&g_screenManager);
        StartRaceRules();
        CAvPlayerManager_StartDisc(&g_avPlayer, self->disc);
        CAvPlayerManager_RequestStart(&g_avPlayer);
        mode_push(&self->base, MODE_EVENT_DONE);
        return;
    }
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
}

/* @from 0x01419c */
void COptionModeJob_StateStickReplayBegin(COptionModeJob *self)
{
    HandSetupToRules();
    self->skipped = false;
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x0141f0
   Circle or cross ends the replay early (event 9). */
void COptionModeJob_StateStickReplayRun(COptionModeJob *self)
{
    CAvPlayerManager_Step(&g_avPlayer);
    if (CCustomController_PressedCircleOrCross(&g_pad[0])) {
        self->skipped = true;
        AbandonRace();
        CAvPlayerManager_Stop(&g_avPlayer);
    }
    if (GetRulesResult())
        mode_push(&self->base, self->skipped ? 9 : MODE_EVENT_DONE);
}

/* @from 0x0142b8 */
void COptionModeJob_StateStickReplayEnd(COptionModeJob *self)
{
    EndRaceKeepResults();
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x014308 */
void COptionModeJob_StateStickReplayFree(COptionModeJob *self)
{
    EndRaceKeepResults();
    EndRace();
    CSequence_ResetSequence(&g_sequence);
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x01436c */
void COptionModeJob_StateStickCheckStart(COptionModeJob *self)
{
    (void)self;
    MemoryStick_StartVerify(&g_memoryStick);
}

/* @from 0x01438c */
void COptionModeJob_StateStickCheckDone(COptionModeJob *self)
{
    if (!MemoryStick_StepVerify(&g_memoryStick))
        return;
    if (!g_memoryStick.broken && MemoryStick_Succeeded(&g_memoryStick)) {
        mode_push(&self->base, SUCCEEDED);
        return;
    }
    menu_tell_stick(true);
    mode_push(&self->base, FAILED);
}

/* @from 0x0144c8 */
void COptionModeJob_StateIdle23(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x0144d0 */
void COptionModeJob_StateSaveConfirmStart(COptionModeJob *self)
{
    (void)self;
    MemoryStick_StartSave(&g_memoryStick, false);
}

/* @from 0x0144f4 */
void COptionModeJob_StateSaveConfirmDone(COptionModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    mode_push(&self->base, MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x01458c */
void COptionModeJob_StateIdle26(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x014594 */
void COptionModeJob_StateAutoSaveStart(COptionModeJob *self)
{
    (void)self;
    MemoryStick_StartSave(&g_memoryStick, true);
}

/* @from 0x0145b8 */
void COptionModeJob_StateAutoSaveDone(COptionModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    menu_tell_stick(!g_memoryStick.missing);
    mode_push(&self->base, MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x0146c0 */
void COptionModeJob_StateIdle29(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x0146c8 */
void COptionModeJob_StateErrorDialogOpen(COptionModeJob *self)
{
    (void)self;
    OpenErrorDialog(&g_msgDialog, g_memoryStick.result);
}

/* @from 0x0146f0 */
void COptionModeJob_StateErrorDialogWait(COptionModeJob *self)
{
    if (StepDialog(&g_msgDialog))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x01474c */
void COptionModeJob_StateIdle32(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x014754
   Without a save the game stops saving by itself, and says so. */
void COptionModeJob_StateNoticeDialogOpen(COptionModeJob *self)
{
    menu_stop_auto_save();
    self->autoSave = 0;
    OpenMessageDialog(&g_msgDialog, 1);
}

/* @from 0x0147f8 */
void COptionModeJob_StateNoticeDialogWait(COptionModeJob *self)
{
    if (StepDialog(&g_msgDialog))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x014854 */
void COptionModeJob_StateIdle35(COptionModeJob *self)
{
    (void)self;
}

/* @from 0x01485c */
void COptionModeJob_StateExitToMainMenu(COptionModeJob *self)
{
    (void)self;
    CGameModeJob_RequestMode(&g_gameModeJob, GAME_MODE_MAIN_MENU);
}

/* @from 0x014880 */
void COptionModeJob_RunState(COptionModeJob *self, int state)
{
    self->states[state].run(self);
}

/* @from 0x0148e8 */
void COptionModeJob_LeaveState(COptionModeJob *self)
{
    mode_push(&self->base, MODE_EVENT_LEAVE);
}
