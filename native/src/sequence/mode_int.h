/* mode_int.h: what the mode jobs share: the frame of their script, the menu that is open, and the
 * rows of the game's tables that the menus choose by number. */
#ifndef MODE_INT_H
#define MODE_INT_H

#include <string.h>

#include "sequence/GameSaveData.h"
#include "sequence/ModeJobScript.h"
#include "sequence/ScreenManager.h"
#include "sequence/SequenceManager.h"
#include "system/DataBase.h"

/* The game mode job's numbers for the modes (CGameModeJob_SelectJob). */
enum {
    GAME_MODE_TITLE = 0,
    GAME_MODE_MAIN_MENU = 1,
    GAME_MODE_TOUR = 2,                 /* 2 to 4 are all the race mode */
    GAME_MODE_SINGLE_RACE = 3,
    GAME_MODE_TIME_ATTACK = 4,
    GAME_MODE_WIRELESS_BATTLE = 5,
    GAME_MODE_SAVE_LOAD = 7,
    GAME_MODE_OPTION = 8
};

/* g_selectedMode and CMainMenuData.mode: the kind of race. */
enum { RACE_KIND_TOUR = 1, RACE_KIND_SINGLE_RACE = 2, RACE_KIND_TIME_ATTACK = 3, RACE_KIND_WIRELESS = 4 };

/* What a car class is in the tables' Class column: 1 to 6, and the special cars. */
enum { CAR_CLASS_SPECIAL = 7 };

/* ---- the script ---- */
/* A tick of the script: the enter event when the state is new, then the frame event, each with the
   events the handlers push meanwhile. The frame event and what follows it go to the state the tick
   found, even when one of them changes it. */
static inline void mode_run_script(CModeJob *self)
{
    int event;

    if (self->entered) {
        CStateQueue_Push(&self->queue, MODE_EVENT_ENTER);
        while ((event = CStateQueue_Pop(&self->queue)) >= 0)
            CModeJob_ModeJobDeliverEvent(self, self->state, event);
    }
    self->entered = false;
    CStateQueue_Push(&self->queue, MODE_EVENT_FRAME);
    int state = self->state;
    while ((event = CStateQueue_Pop(&self->queue)) >= 0)
        CModeJob_ModeJobDeliverEvent(self, state, event);
    self->frames++;
}

/* From the script's first state. */
static inline void mode_restart_script(CModeJob *self)
{
    self->state = 0;
    self->frames = 0;
    self->sp = 0;
    self->entered = true;
}

/* An event for the script. */
static inline void mode_push(CModeJob *self, int event) { CStateQueue_Push(&self->queue, event); }

/* The next of the game's random numbers. */
static inline uint32_t game_random(void)
{
    g_gameModeJob.seed = g_gameModeJob.seed * 0x19660d + 0x3c6ef35f;
    return g_gameModeJob.seed;
}

/* ---- the open menu ---- */
static inline void menu_give(const void *settings)
{
    CBaseMenu *menu = g_screenManager.layer;
    menu->vt->SetSettings(menu, settings, 0);
}

static inline void menu_ask(void *settings)
{
    CBaseMenu *menu = g_screenManager.layer;
    menu->vt->GetSettings(menu, settings, 0);
}

static inline int menu_take(int kind)           /* MENU_TAKE_* */
{
    CBaseMenu *menu = g_screenManager.layer;
    return menu->vt->TakeResult(menu, kind);
}

/* What the menu waited for is over: its movie is told, and goes on at once. */
static inline void menu_wake(void)
{
    CBaseMenu *menu = g_screenManager.layer;

    menu->eventPending = true;
    if (menu->player.movie)
        SwgMovieStep(&menu->player);
}

/* The menu hears of the memory stick, and goes on. */
static inline void menu_tell_stick(bool dataPresent)
{
    CSaveMenuData save;

    CSaveMenuData_Init(&save);
    save.dataPresent = dataPresent;
    save.stickInserted = !g_memoryStick.noStick;
    menu_give(&save);
    menu_wake();
}

/* Whether the player has the game save by itself, as the menu shows it now. */
static inline bool menu_auto_save(void)
{
    COptionMenuData o;

    COptionMenuData_Init(&o);
    menu_ask(&o);
    return o.autoSave;
}

/* Turns saving by itself off, in the menu and in the game. */
static inline void menu_stop_auto_save(void)
{
    COptionMenuData o;

    COptionMenuData_Init(&o);
    menu_ask(&o);
    o.autoSave = false;
    menu_give(&o);
    g_gameSaveData.autoSave = 0;
}

/* The options as the saved game has them. */
static inline void options_from_game(COptionMenuData *o)
{
    const CGameSaveData *g = &g_gameSaveData;

    COptionMenuData_Init(o);
    o->soundVolumeCh1 = g->soundVolumeCh1;
    o->soundVolumeCh0 = g->soundVolumeCh0;
    o->soundVolumeCh2 = g->soundVolumeCh2;
    o->gamesPlayed = g->gamesPlayed;
    o->gamesWon = g->gamesWon;
    o->autoSave = g->autoSave != 0;
    o->titleMenuFlag = g->titleMenuFlag != 0;
    o->saved15712 = g->setOnNewGame15712 != 0;
    memcpy(o->playerName, g->name, sizeof o->playerName);
    o->useMiles = g->useMiles;
    o->padLayout = g->padLayout;
}

/* ---- the tables ---- */
static inline int table_byte(CDataBase *t, const char *col, DbRow row)
{
    return *(const uint8_t *)CDataBase_Get(t, col, row.name, 0, 0);
}

/* A cell as it lies in the table: a text, or a number of more than a byte for DbShort and DbInt. */
static inline const char *table_text(CDataBase *t, const char *col, DbRow row)
{
    return CDataBase_Get(t, col, row.name, 0, 0);
}

/* The row whose SelectNum is the number the menus use. */
static inline DbRow table_select(CDataBase *t, int num)
{
    uint32_t i;

    for (i = 0; i < t->rows; i++)
        if (*(const uint8_t *)CDataBase_Get(t, "SelectNum", NULL, 0, (int)i) == num)
            break;
    return DbFindRow(t, CDataBase_Lookup(t, NULL, (int)i, t->rowName, t->rows), 0);
}

/* The course of the race that is selected in the race table. */
static inline DbRow selected_course(void)
{
    return DbFindRow(&g_courseDataBase, table_text(&g_raceDataBase, "CourseNumber", g_sequence.race), 0);
}

/* The kind of race that is selected: CSequenceBase.sequenceNumber. */
static inline int selected_kind(void)
{
    return table_byte(&g_raceDataBase, "SequenceNumber", g_sequence.race);
}

static inline int car_class(int car)
{
    return table_byte(&g_carDataBase, "Class", table_select(&g_carDataBase, car));
}

/* Where the records of the selected race's course are for a car: 24 courses for each class. */
static inline int record_slot(int car)
{
    CDataBase *courses = &g_courseDataBase;

    return (car_class(car) - 1) * 24 + CDataBase_Find(courses, selected_course().name, courses->rowName, courses->rows);
}

/* ---- the car shown while the player chooses ----
   Its files load while the menu runs. While one car loads, only the last car asked for after it is
   remembered; it follows once the first is in, which is then not shown. */
typedef struct CarPreview {
    bool *loading;
    int32_t *request;
    int32_t *loadingCar;
    bool *active;
} CarPreview;

/* Asks for the files of a car, for the presentation of the sequence's number. */
static inline void preview_load(int car, int sequence)
{
    CSequence_SetRival(&g_sequence, 0, table_select(&g_carDataBase, car));
    CSequence_SetSequenceNumber(&g_sequence, sequence);
    CSequence_StartSequence(&g_sequence, true);
}

static inline void preview_step(const CarPreview *p)
{
    int car = menu_take(MENU_TAKE_CAR);

    if (car < 0) {
        car = 0;
        if (*p->active) {
            *p->active = false;
            *p->request = 0;
            *p->loading = false;
            CSequence_RequestReset(&g_sequence);
        }
    }
    if (car == 0 && !*p->loading)
        car = *p->request;
    if (car != 0) {
        *p->request = car;
        if (!*p->loading && !CSequence_IsSequenceBusy(&g_sequence)) {
            preview_load(car, SEQUENCE_TIME_ATTACK);
            *p->loadingCar = car;
            *p->active = true;
            *p->loading = true;
        }
    }
    if (*p->loading && !CSequence_IsSequenceBusy(&g_sequence)) {
        *p->loading = false;
        if (*p->loadingCar == *p->request) {
            CCarObjMenuData m;

            *p->request = 0;
            CCarObjMenuData_Init(&m);
            m.model = CSequence_FindNamedData(&g_sequence, "Mdl");
            m.texture = CSequence_FindNamedData(&g_sequence, "Tex");
            m.clut = CSequence_FindNamedData(&g_sequence, "Clut");
            m.reflection = CSequence_FindNamedData(&g_sequence, "Ref");
            menu_give(&m);
        }
    }
}

#endif
