/* MenuResult.c: the result menu. */
#include <stdio.h>
#include <stdlib.h>

#include "MenuInt.h"
#include "race/SpeedUnit.h"
#include "sequence/MenuMain.h"
#include "sequence/MenuResult.h"
#include "sound/MenuVoice.h"
#include "system/CustomController.h"
#include "system/FontText.h"
#include "system/Pad.h"

#define OWNER (((CResultMenuSub *)self)->owner)

enum { RESULT_TIME_ATTACK = 3, RESULT_WIRELESS = 4 };
enum { CUSTOM_TOUR = 255, COURSES = 24 };

/* @from 0x075224 0x075304 */
void CResultMenu_Init(CResultMenu *self)
{
    CBaseMenu_Init(&self->base);
    self->base.vt = &g_CResultMenuVtbl;
    CSwgSub_Init(&self->sub.base);
    self->sub.base.vt = &g_CResultMenuSubVtbl;
    self->sub.unusedFlag16 = false;
    CRaceResultData_Init(&self->race);
    CResultMenuData_Init(&self->settings);
    CWirelessRaceResultData_Init(&self->wireless);
}

/* @from 0x0753e4 0x0754a0 */
void CResultMenu_Fini(CResultMenu *self)
{
    CWirelessRaceResultData_Fini(&self->wireless);
    CResultMenuData_Fini(&self->settings);
    CRaceResultData_Fini(&self->race);
    MenuSub_Fini(&self->sub.base);
    CBaseMenu_Fini(&self->base);
}

/* @from 0x07555c */
void CResultMenu_Delete(CResultMenu *self)
{
    CResultMenu_Fini(self);
    free(self);
}

/* @from 0x0756b4 */
int CResultMenu_SetSettings(CResultMenu *self, const CMenuData *data, int unused)
{
    switch (CMenuData_Type(data)) {
    case MENU_DATA_RESULT:
        self->settings = *(const CResultMenuData *)data;
        self->mode = self->settings.mode;
        if (self->mode == RESULT_TIME_ATTACK && self->settings.ghostSavable)
            CMenuVoice_PlayEvent(CMenuVoice_Get(), 10);
        SetSpeedUnitMph(self->settings.useMiles);
        return 1;
    case MENU_DATA_RACE_RESULT:
        self->race = *(const CRaceResultData *)data;
        self->course = self->race.course;
        return 1;
    case MENU_DATA_WIRELESS_RACE_RESULT:
        self->wireless = *(const CWirelessRaceResultData *)data;
        CWirelessRaceResultData_SortRows(&self->wireless);
        return 1;
    }
    return 0;
}

/* @from 0x075910
   As in the original the course goes into the menu's own copy after that was handed over: whoever asks gets it
   the next time. */
int CResultMenu_GetSettings(CResultMenu *self, CMenuData *data, int unused)
{
    if (CMenuData_Type(data) != MENU_DATA_RESULT)
        return 0;
    *(CResultMenuData *)data = self->settings;
    self->settings.spare = self->course;
    return 1;
}

/* @from 0x0759f0 */
void CResultMenu_Setup(CResultMenu *self, const SwgData *movie, const TexPack *textures)
{
    self->sub.owner = self;
    MenuOpenMovie(&self->base, &self->sub.base, movie, textures, self->textures, RR_COUNT(self->textures));
    LoadStartMenuRecord(&self->record);
    self->base.moviePlaying = false;
    self->base.eventPending = false;
}

/* @from 0x075bd0 */
void CResultMenu_Close(CResultMenu *self)
{
    MenuDropTextures(self->textures, RR_COUNT(self->textures));
    SwgMovieRelease(menu_player(&self->base));
    SwgHeapReset();
}

/* @from 0x075b6c */
void ResultMenuStepMovie(CResultMenu *self) { (void)self; }

/* @from 0x075b74
   With the choice the movie goes one frame on. */
int CResultMenu_TakeResult(CResultMenu *self, int kind)
{
    if (kind != MENU_TAKE_CHOICE || !self->choice)
        return 0;
    int choice = self->choice;
    self->choice = 0;
    if (self->base.player.movie)
        SwgMovieStep(menu_player(&self->base));
    return choice;
}

/* @from 0x075620 */
void CResultMenu_StepPad(CResultMenu *self)
{
    if (self->mode != RESULT_WIRELESS || !self->settings.isClient)
        return;
    int way = CCustomController_PressedHorizontal(g_pad);
    if (way < 0)
        self->course--;
    else if (way > 0)
        self->course++;
    if (self->course > COURSES)
        self->course = 1;
    if (self->course <= 0)
        self->course = COURSES;
}

/* @from 0x076b9c */
void CResultMenu_SetCourse(CResultMenu *self, int course) { self->course = course; }
/* @from 0x076ba4 */
int CResultMenu_GetCourse(CResultMenu *self) { return self->course; }

/* ---- the object behind the movie ---- */
/* The races of a tour. The custom tour's number is past the list: the original reads the byte that lies there,
   within the same record. */
static int tour_races(const CResultMenu *menu) { return ((const uint8_t *)&menu->record)[menu->race.tour]; }

/* @from 0x074240 */
int ResultMenuAnswerQuery(CSwgSub *self, int id)
{
    CResultMenu *menu = OWNER;
    switch (id) {
    case 10: {
        bool pending = menu->base.eventPending;
        menu->base.eventPending = false;
        return pending;
    }
    case 11:
        return menu->race.tour == CUSTOM_TOUR ? 0 : menu->record.tourType[menu->race.tour];
    case 12:                            /* the course, whichever way round */
        return (menu->race.course - 1) % 12 + 1;
    case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28:
        return menu->wireless.row[id - 21].movieAnswer + 1;
    case 45:
        return menu->settings.mode;
    case 46:
        return menu->race.tour == CUSTOM_TOUR;
    case 53:
    case 61:
        return menu->settings.ghostSavable;
    case 54:
        return menu->race.raceTime != 0;
    case 55:                            /* the tour's last race */
        return menu->race.race == tour_races(menu);
    case 56:
        return menu->race.tourOutcome;
    case 57:
        return menu->wireless.count;
    case 77:
        return !menu->settings.isClient;
    }
    return 0;
}

/* @from 0x074398 */
void CResultMenuSub_HandleEvent(CSwgSub *self, int id, int value)
{
    if (id == 112) {
        static const uint8_t choice[4] = { 2, 4, 1, 3 };
        if (value >= 1 && value <= 4)
            OWNER->choice = choice[value - 1];
    } else if (id == 115)
        OWNER->settings.mode = value;
}

/* @from 0x074428 */
void ResultMenuEmptySlot10(CSwgSub *self, const char *name) { (void)self; }

/* ---- the texts ---- */
/* An item on its way to the screen: the text drawer, the item's own place and colour. */
typedef struct ResultItem {
    CResultMenu *menu;
    SwgTextDrawer *text;
    int x, y;
    float r, g, b, a;
} ResultItem;
#define PAGES(menu) ((void *const *)(menu)->base.textures)

static int draw_item(const ResultItem *i, int id)
{
    SwgDrawText(i->text, i->x, i->y, i->r, i->g, i->b, i->a, id, 480, PAGES(i->menu));
    return 1;
}
static int draw_item_centred(const ResultItem *i, int id)
{
    SwgDrawTextCentred(i->text, i->x, i->y, i->r, i->g, i->b, i->a, id, 480, PAGES(i->menu));
    return 1;
}
/* In red: what is the best. */
static int draw_marked(const ResultItem *i, int id)
{
    SwgDrawText(i->text, i->x, i->y, 1.0f, 0.0f, 0.0f, 1.0f, id, 480, PAGES(i->menu));
    return 1;
}
static void set_number(const ResultItem *i, int slot, const char *format, int n)
{
    char buf[256];
    snprintf(buf, sizeof buf, format, n);
    SwgSetText(i->text, slot, buf, 0);
}
/* Minutes, seconds and thousandths into the first three slots. */
static void set_time(const ResultItem *i, int ms)
{
    int sec = ms / 1000;
    set_number(i, 2, "%03d", ms % 1000);
    set_number(i, 1, "%02d", sec % 60);
    set_number(i, 0, "%02d", sec / 60);
}

/* "RACE n" of a tour, or "FINAL RACE", with the course's name. */
static int draw_race_number(const ResultItem *i)
{
    const CRaceResultData *race = &i->menu->race;
    const StartMenuRecord *rec = &i->menu->record;
    int id = race->race + 5005011;
    if (race->race == 1)
        id = 5005006;
    if (race->tour != CUSTOM_TOUR) {
        SwgSetTextRef(i->text, 0, rec->tourCourse[race->tour][race->race] + 13002000);
        if (race->race == rec->tourRaces[race->tour])
            id = 9001006;
    } else {
        SwgSetTextRef(i->text, 0, race->course + 13002000);
        if ((uint32_t)race->race >= 7)
            id = race->race + 9001045;
        if (race->customTourRaces == race->race)
            id = 9001006;
    }
    return draw_item(i, id);
}

/* The times of the three laps (rows 0 to 2) and of the race (3); after a time attack the record is shown above
   the last. */
static int draw_time(const ResultItem *i, int id)
{
    const CRaceResultData *race = &i->menu->race;
    int row = id - 9001044, time;
    if (row == 3) {
        if (i->menu->mode == RESULT_TIME_ATTACK) {
            set_time(i, race->record);
            SwgDrawText(i->text, 196, 136, 0.0f, 0.0f, 0.0f, 1.0f, 9001070, 240, PAGES(i->menu));
            SwgDrawText(i->text, 308, 136, 0.0f, 0.0f, 0.0f, 1.0f, id, 240, PAGES(i->menu));
        }
        time = race->raceTime;
    } else
        time = race->laps[row];
    if (time == 0)
        return draw_item(i, 9001028);
    set_time(i, time);
    if (race->bestLap == row + 1 || (row == 3 && race->newRecord))
        return draw_marked(i, id);
    return 0;
}

/* The average speeds in the same rows. */
static int draw_speed(const ResultItem *i, int id)
{
    const CRaceResultData *race = &i->menu->race;
    int row = id - 9001048;
    int speed = row == 3 ? race->average : race->lapMs[row];
    if (speed == 0)
        return draw_item(i, 9001030);
    speed = ConvertSpeed(speed);
    set_number(i, 1, "%03d", speed % 1000);
    set_number(i, 0, "%03d", speed / 1000);
    if (race->bestLap == row + 1 || (row == 3 && race->newRecord))
        return draw_marked(i, id);
    return 0;
}

/* A wireless race: the winner's time, and how far the others were behind. */
static int draw_wireless_time(const ResultItem *i, TextStyle *style, int row)
{
    const WirelessResult *w = &i->menu->wireless.row[row];
    char buf[256];
    if (!w->name[0])
        return 1;
    if (w->gap == 0) {
        SwgSetTextRef(i->text, 0, 9001028);
        return 0;
    }
    int ms = w->gap % 1000, sec = w->gap / 1000 % 60, min = w->gap / 1000 / 60;
    if (row == 0)
        snprintf(buf, sizeof buf, "%02d:%02d.%03d", min, sec, ms);
    else if (min > 0)
        snprintf(buf, sizeof buf, "+%02d:%02d.%03d", min, sec, ms);
    else
        snprintf(buf, sizeof buf, "+%02d.%03d", sec, ms);
    DrawKanaProportionalNoAlign(style, i->x, i->y, 0, buf, i->r, i->g, i->b, i->a);
    return 1;
}

/* @from 0x074430
   Returns 0 to let the movie draw the text, whose arguments may have been set here. */
int ResultMenuDrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a)
{
    CResultMenu *menu = OWNER;
    const CRaceResultData *race = &menu->race;
    const StartMenuRecord *rec = &menu->record;
    SwgTextDrawer *text = SwgMovieGetTextDrawer(menu_player(&menu->base));
    const ResultItem item = { menu, text, (int)x, (int)y, r, g, b, a };
    TextStyle style;
    ResetStyle(&style);
    SelectFirstGlyphSet(&style);
    SetTextures(&style, menu->base.textures);

    int id = atoi(name + 4);
    if (id > MENU_LONG_LINE) {
        menu->base.scrolling = true;
        if (SwgMeasureText(text, id, MENU_LINE_WIDTH) < MENU_LINE_WIDTH)
            return 0;
        return MenuDrawLongLine(&menu->base, item.x, item.y, r, g, b, a, id, g_padReader.buttons & PAD_L,
                                g_padReader.buttons & PAD_R);
    }
    switch (id) {
    case 3001008:                       /* the course, whichever way round */
        SwgSetTextRef(text, 0, (race->course >= 25 ? race->course - 24 : race->course) + 13001000);
        return 0;
    case 5005004:                       /* the tour's name, in two lines */
        if (race->tour == CUSTOM_TOUR)
            return 1;
        SwgSetTextRef(text, 0, TourFirstLineTextId(race->tour));
        return 0;
    case 5005005:
        if (race->tour != CUSTOM_TOUR) {
            SwgSetTextRef(text, 0, TourSecondLineTextId(race->tour));
            return 0;
        }
        set_number(&item, 0, "%d", race->customTourMinutes);
        return draw_item(&item, 15001041);
    case 5005009:                       /* the tour's car level */
        if (race->tour == CUSTOM_TOUR)
            return 1;
        SwgSetTextRef(text, 0, rec->tourCarLevel[race->tour] + 14004004);
        return 0;
    case 5005013:
        return draw_race_number(&item);
    case 9001005:
        if (race->race == tour_races(menu))
            return draw_item(&item, 9001006);
        set_number(&item, 0, "%d", race->race);
        return 0;
    case 9001009:                       /* the place; a duel has a winner and a loser */
        if ((uint32_t)(race->tour - 19) < 3)
            return draw_item_centred(&item, race->place == 1 ? 9001007 : 9001008);
        SwgSetTextRef(text, 0, race->place + id);
        return 0;
    case 9001039:
        SwgSetTextRef(text, 0, rec->carClass[race->car] + 14004004);
        SwgSetTextRef(text, 1, race->car + 14002000);
        return 0;
    case 9001040: case 9001041: case 9001042:   /* the number of the best lap */
        return race->bestLap == id - 9001039 ? draw_marked(&item, id) : 0;
    case 9001043:
        return race->newRecord ? draw_marked(&item, id) : 0;
    case 9001044: case 9001045: case 9001046: case 9001047:
        return draw_time(&item, id);
    case 9001048: case 9001049: case 9001050: case 9001051:
        return draw_speed(&item, id);
    case 9002020: case 9002021: case 9002022: case 9002023:
    case 9002024: case 9002025: case 9002026: case 9002027: {
        const WirelessResult *w = &menu->wireless.row[id - 9002020];
        if (!w->name[0])
            return 1;
        SwgSetTextRef(text, 0, (int)w->rank + 9002003);
        return 0;
    }
    case 9002028: case 9002029: case 9002030: case 9002031:
    case 9002032: case 9002033: case 9002034: case 9002035: {
        const WirelessResult *w = &menu->wireless.row[id - 9002028];
        if (w->name[0])
            DrawKanaProportionalNoAlign(&style, item.x, item.y, 0, w->name, r, g, b, a);
        return 1;
    }
    case 9002036: case 9002037: case 9002038: case 9002039:
    case 9002040: case 9002041: case 9002042: case 9002043:
        return draw_wireless_time(&item, &style, id - 9002036);
    case 9002050:                       /* the next race's course */
        SwgSetTextRef(text, 0, menu->course + 13002000);
        SwgDrawTextCentred(text, item.x, item.y, 1.0f, 0.0f, 0.0f, 1.0f,
                           menu->settings.isClient ? 9002050 : 9002051, 480, PAGES(menu));
        return 1;
    case 9004033:
        SwgSetText(text, 0, race->text, 0);
        return 0;
    }
    return 0;
}

const CSwgSubVtbl g_CResultMenuSubVtbl = {
    .destroy = MenuSub_Fini, .answerQuery = ResultMenuAnswerQuery,
    .answerIndexedQuery = MenuSub_AnswerIndexedQuery, .answerFloatQuery = MenuSub_AnswerFloatQuery,
    .handleEvent = CResultMenuSub_HandleEvent, .handleFloatEvent = MenuSub_HandleFloatEvent,
    .drawModel = MenuSub_DrawModel, .emptySlot8 = MenuSub_EmptySlot8, .drawItem = ResultMenuDrawItem,
    .handleCommand = ResultMenuEmptySlot10,
};

MENU_COMMON_SLOTS(CResultMenu)
MENU_VOID_SLOT(ResultMenuStepMovie, (CBaseMenu *m), ((CResultMenu *)m))
MENU_SLOT(int, CResultMenu_TakeResult, (CBaseMenu *m, int kind), ((CResultMenu *)m, kind))
MENU_VOID_SLOT(CResultMenu_StepPad, (CBaseMenu *m), ((CResultMenu *)m))
MENU_VOID_SLOT(CResultMenu_SetCourse, (CBaseMenu *m, int course), ((CResultMenu *)m, course))
MENU_SLOT(int, CResultMenu_GetCourse, (CBaseMenu *m), ((CResultMenu *)m))

const CBaseMenuVtbl g_CResultMenuVtbl = {
    MENU_COMMON_ENTRIES(CResultMenu),
    .SetTextures = CBaseMenu_SetTextures, .AddTextures = CBaseMenu_AddTextures,
    .RemoveTextures = CBaseMenu_RemoveTextures, .StepMovie = ResultMenuStepMovie_slot,
    .TakeResult = CResultMenu_TakeResult_slot, .ShowWirelessLanError = CBaseMenu_ShowWirelessLanError,
    .ShowWirelessSwitchOffType2 = CBaseMenu_ShowWirelessSwitchOffType2,
    .ShowWirelessCError = CBaseMenu_ShowWirelessCError, .StepTakeover = BaseMenuStepTakeover,
    .StepPad = CResultMenu_StepPad_slot, .ReleaseCarModel = BaseMenuReleaseCarModel,
    .LoadingFinished = BaseMenuLoadingFinished, .RallyXLoaded = BaseMenuRallyXLoaded,
    .GetStartMenuRecord = BaseMenuGetStartMenuRecord, .GetMusicTextTable = BaseMenuGetMusicTextTable,
    .SetCourse = CResultMenu_SetCourse_slot, .GetCourse = CResultMenu_GetCourse_slot,
};
