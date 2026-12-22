/* MenuMainEvent.c: what the main menu's movie tells the game: the choices made, the page entered. */
#include <stdio.h>
#include <stdlib.h>

#include "MenuInt.h"
#include "sequence/MenuMain.h"
#include "sequence/RallyXSetup.h"
#include "sequence/SequenceManager.h"
#include "sound/MenuBgm.h"
#include "sound/Sound.h"
#include "sound/StreamChannels.h"
#include "system/Language.h"
#include "system/MoviePlayer.h"

#define SUB ((CMainMenuSub *)self)

enum { CUSTOM_TOUR = 255 };

/* @from 0x06e864 */
void MainMenuEmptySlot10(CSwgSub *self, const char *name) { (void)self; }

/* Plays a video once the last one has ended. 8 is the ending: the staff roll runs over it. */
static void play_video(CMainMenu *m, int video)
{
    static const uint8_t number[9] = { 0, 0, 1, 13, 9, 8, 7, 10, 12 };
    if (g_movieHasEnded != 1)
        return;
    g_movieHasEnded = 0;
    g_movieFramesPlayed = 0;
    m->moviePlayed = video;
    CSequence_RunSequenceUntilIdle(&g_sequence);
    CMenuBgm_Stop(&g_menuBgm);
    FinishStreamChannel(0);
    if (video < 1 || video > 8)
        return;
    m->base.moviePlaying = true;
    if (video == 8 && !g_menuEndRoll) {
        g_menuEndRoll = calloc(1, sizeof *g_menuEndRoll);
        CEndRoll_Start(g_menuEndRoll, &m->base);
    }
    StartMovie(number[video], 1);
    if (video == 2)
        g_movieTextLayer = &m->base;
    gfx_cut();
}

/* Another car on show, 0 for none. */
static void show_car(CSwgSub *self, int car)
{
    CMainMenu *m = SUB->owner;
    SUB->turn = 1.570796f;
    m->choiceTextsHidden = false;
    m->carWanted = car;
    if (car != 0 && m->carSelected == car && m->carModelReady)
        return;
    m->carRequested = car;
    m->carSelected = car;
    if (car == 0)
        CCarModel_Release(m->carModel);
    m->carModelReady = false;
}

static void open_keyboard(CMainMenu *m, const COptionMenuData *options)
{
    m->keyboardOpen = true;
    OpenNameKeyboard(m, g_nameKeyboardTitles[GetLanguage()], options->playerName);
}

static void enter_page(CMainMenu *m, int page)
{
    m->screen = page;
    switch (page) {
    case 200:
        m->screenGroup = 1;
        break;
    case 204:
        open_keyboard(m, &m->newOptions);
        break;
    case 300: case 301: case 302: case 303: case 304: case 305:
        m->screenGroup = page - 298;
        break;
    case 306:
        m->screenGroup = 9;
        break;
    case 307:
        m->screenGroup = 8;
        break;
    case 310:
        open_keyboard(m, &m->options);
        break;
    case 319:
        m->resultChoice = 8;
        break;
    case 521:
        if (m->carPageEntered)
            m->resultCarPage = 7;
        m->carRequested = -1;
        m->carSelected = 0;
        m->carPageEntered = false;
        break;
    case 524:
    case 527:
        m->musicPart = 1;
        m->musicChanged = false;
        break;
    case 525:
        m->resultCarPage = 6;
        m->carPageEntered = true;
        break;
    case 550:
    case 653:
        m->musicPart = 2;
        break;
    case 560:
        if (m->musicMode != 3)
            m->choiceTextsHidden = false;
        break;
    case 555:
        if (m->musicMode != 3)
            m->choiceTextsHidden = false;
        m->musicChanged = false;
        m->musicPart = 3;
        break;
    case 662:
        m->musicPart = 3;
        break;
    case 801:
        m->carRequested = -1;
        m->carSelected = 0;
        m->musicPart = 1;
        break;
    case 803:
        m->resultChoice = 7;
        break;
    case 900:
        RallyXStart(0);
        m->miniGameRunning = true;
        MainMenuShowParts(m, 0);
        CMenuBgm_Stop(&g_menuBgm);
        break;
    }
}

static void set_music(CMainMenu *m, int course) { m->data.bgmMenuNo = RaceMusicMenuForCourse(&m->music, course); }

/* Makes up a custom tour of so many minutes. */
static void make_tour(CSwgSub *self, int minutes)
{
    CMainMenu *m = SUB->owner;
    SUB->customTourTime = minutes * 60000;
    m->data.customCourseCount = PickCustomTourCourses(m, (uint32_t)SUB->customTourTime, SUB->customCarLevel,
                                                      m->data.customCourse);
    m->data.customTourMinutes = minutes;
    m->data.tour = CUSTOM_TOUR;
    m->carLevel = SUB->customCarLevel;
    m->data.race = 1;
    set_music(m, m->data.customCourse[0]);
}

/* @from 0x06dcb0 */
void MainMenuHandleEvent(CSwgSub *self, int id, int value)
{
    CMainMenu *m = SUB->owner;
    switch (id) {
    case 1:                             /* a new player, or not */
        if (value == 0) {
            m->newPlayer = 1;
            snprintf(m->newOptions.playerName, sizeof m->newOptions.playerName, "%.7s",
                     kDefaultPlayerNames[MenuRandom() % 10]);
        } else {
            m->resultPlayer = 2;
            m->newPlayer = 0;
        }
        break;
    case 3:
        m->data.mode = value;
        break;
    case 5:                             /* the new player is confirmed */
        if (value && m->newPlayer) {
            CMainMenuSetData2_Reset(&m->progress);
            m->options = m->newOptions;
            m->resultChoice = 1;
            m->resultPlayer = 1;
            m->newPlayer = 0;
        }
        break;
    case 9:
        m->options.autoSave = value != 0;
        break;
    case 15:
        m->disc = value ? value : 1;
        break;
    case 61:
        m->options.soundVolumeCh1 = value;
        CSound_SetVolumePercent(&g_sound, 1, value);
        break;
    case 62:
        m->options.soundVolumeCh0 = value;
        CSound_SetVolumePercent(&g_sound, 0, value);
        break;
    case 63:
        m->options.soundVolumeCh2 = value;
        CSound_SetVolumePercent(&g_sound, 2, value);
        break;
    case 81:
        play_video(m, value);
        break;
    case 94:
        m->carNameRow = value;
        break;
    case 95:
        show_car(self, value);
        break;
    case 99:
        enter_page(m, value);
        break;
    case 100:
        m->data.tour = value;
        break;
    case 101: {                         /* the race of the tour */
        int tour = m->data.tour;
        m->data.race = value;
        m->carLevel = m->record.tourCarLevel[tour];
        if (tour == 21)
            m->data.bgmMenuNo = 27;
        else
            set_music(m, m->record.tourCourse[tour][value]);
        break;
    }
    case 102:
        make_tour(self, value);
        break;
    case 103:
        SUB->customCarLevel = value;
        break;
    case 104:
        m->data.tour = CUSTOM_TOUR;
        m->data.race = 1;
        break;
    case 105:
        m->data.course = value;
        set_music(m, value);
        break;
    case 106:
        m->carLevel = value;
        break;
    case 107:
        m->data.car = value;
        break;
    case 108:
        m->data.carColor = value;
        break;
    case 109:
        m->data.showGhost = value == 0;
        break;
    case 117:
        m->options.padLayout = value;
        break;
    case 119:
        if (value) {
            m->resultChoice = 9;
            CMenuBgm_Stop(&g_menuBgm);
        }
        break;
    case 120:
        m->options.titleMenuFlag = value != 0;
        break;
    case 121: {
        static const uint8_t choice[4] = { 5, 5, 6, 8 };
        if (value >= 1 && value <= 4)
            m->resultChoice = choice[value - 1];
        break;
    }
    case 123:
        if (m->musicMode != 3 && m->musicMode != 8)
            m->choiceTextsHidden = true;
        break;
    case 124:
        m->player.track = value;
        break;
    case 125:
        m->data.bgmMenuNo = MusicTrackNumber(&m->music, m->disc, value);
        break;
    case 126:
        m->data.nitroEndless = value != 0;
        break;
    case 127:
        m->trackOnDisc = value;
        break;
    /* the wireless battle */
    case 201:
        m->raceLevel = value;
        m->carLevel = value;
        break;
    case 202:
        m->raceCar = value;
        m->wirelessState = 1;
        m->isHost = 0;
        break;
    case 203:
        m->isHost = 1;
        m->wirelessState = 2;
        break;
    case 204:
        m->raceRow = value;
        break;
    case 205:                           /* joins the race in this row of the list */
        m->wirelessState = 5;
        m->raceRow = value;
        m->carLevel = m->raceList.group[value];
        m->data.course = m->raceList.color[value];
        m->raceCar = m->raceList.rank[value];
        set_music(m, m->data.course);
        break;
    case 207:
        m->joinReply = false;
        m->wirelessState = value ? 6 : 7;
        break;
    case 208:
        m->raceCourse = value;
        m->data.course = value;
        set_music(m, value);
        break;
    case 209:
        m->wirelessState = 8;
        break;
    case 288:
        m->wirelessState = 9;
        break;
    }
}

const CSwgSubVtbl g_CMainMenuSubVtbl = {
    .destroy = MenuSub_Fini, .answerQuery = MainMenuAnswerQuery, .answerIndexedQuery = MainMenuAnswerEntryQuery,
    .answerFloatQuery = MenuSub_AnswerFloatQuery, .handleEvent = MainMenuHandleEvent,
    .handleFloatEvent = MenuSub_HandleFloatEvent, .drawModel = MainMenuDrawScene,
    .emptySlot8 = MenuSub_EmptySlot8, .drawItem = MainMenuDrawItem, .handleCommand = MainMenuEmptySlot10,
};
