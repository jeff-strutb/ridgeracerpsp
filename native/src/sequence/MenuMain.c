/* MenuMain.c: the main menu: its life, the settings that go in and out, and its steps. The rest of it:
 * MenuMainQuery.c and MenuMainEvent.c (what its movie asks and tells), MenuMainDraw.c (the texts),
 * MenuMainScene.c (the cars), MenuKeyboard.c (names, and the music) and MenuTour.c (custom tours). */
#include <stdlib.h>
#include <string.h>

#include "MenuInt.h"
#include "rr/rr_os.h"
#include "race/SpeedUnit.h"
#include "rr/rr_math.h"
#include "sequence/MenuMain.h"
#include "sequence/RallyXSetup.h"
#include "sequence/SequenceManager.h"
#include "sound/MenuBgm.h"
#include "sound/RaceVoice.h"
#include "sound/Sound.h"
#include "sound/StreamChannels.h"
#include "system/DialogFont.h"
#include "system/MoviePlayer.h"
#include "system/Pad.h"

enum { CAR_AREA = 2, REFLECTION = 1911 };       /* the car's textures; the picture its paint reflects */
enum { PRESS_START = 24 };                      /* the slot of the title's picture with these words */
enum { WIRELESS_ENTRY = 73, WIRELESS_TITLE = 184 };       /* WIRELESS BATTLE, in the menu and at the head of its page */
enum { VIDEO_ENDING = 8 };
#define WON_CAR_START (-2.0f)                   /* two black frames before a won car is shown */

CEndRoll *g_menuEndRoll;
bool g_wirelessMenuTuneOn;

/* ---- construction ---- */
static CView *new_view(void)
{
    CView *v = calloc(1, sizeof *v);
    v->widthSign = 1;
    v->halfFov = 1.0471967f * 0.5f;
    v->scale = 1.0f / TanRational(v->halfFov);
    v->aspect = 1.7647059f;
    v->zNear = 300.0f;
    v->zFar = 2000000.0f;
    v->x = v->y = 2048;
    v->w = v->widthSign * 480;
    v->h = 272;
    v->clipHalfWidth = v->clipHalfHeight = 1400.0f;
    v->halfW = 240.0f;
    v->halfH = 136.0f;
    return v;
}

/* @from 0x071510 0x07183c */
void MainMenuConstruct(CMainMenu *self)
{
    CBaseMenu_Init(&self->base);
    self->base.vt = &g_CMainMenuVtbl;
    CSwgSub_Init(&self->sub.base);
    self->sub.base.vt = &g_CMainMenuSubVtbl;
    self->sub.unusedWord24 = self->sub.unusedWord28 = self->sub.unusedWord32 = 0;
    CCarGetObjMenuData_Init(&self->viewerFiles);
    CCarObjMenuData_Init(&self->carFiles);
    CMainMenuData_Init(&self->data);
    COptionMenuData_Init(&self->options);
    COptionMenuData_Init(&self->newOptions);
    CSaveMenuData_Init(&self->save);
    CMainMenuSetData2_Init(&self->progress);
    CMusicPlayerData_Init(&self->player);
    CWirelessRaceEntryListData_Init(&self->entryList);
    CWirelessRaceListData_Init(&self->raceList);
    self->carList = calloc(1, sizeof *self->carList);
    self->carModel = calloc(1, sizeof *self->carModel);
    CCarModel_Init(self->carModel);
    self->view = new_view();
    self->reflectionLoaded = false;
    CCarManager_CarListAllocate(self->carList, 1);
    CCarManager_CarListSet(self->carList, 0, self->carModel, 0, NULL);
}

/* @from 0x071b68 0x071d18 */
void CMainMenu_Fini(CMainMenu *self)
{
    self->base.vt = &g_CMainMenuVtbl;
    ReleaseTextureArea(CAR_AREA);
    CCarModel_Release(self->carModel);
    CCarManager_CarListFree(self->carList);
    free(self->view);
    free(self->carModel);
    free(self->carList);
    self->view = NULL;
    self->carModel = NULL;
    self->carList = NULL;
    CWirelessRaceListData_Fini(&self->raceList);
    CWirelessRaceEntryListData_Fini(&self->entryList);
    CMusicPlayerData_Fini(&self->player);
    CMainMenuSetData2_Fini(&self->progress);
    CSaveMenuData_Fini(&self->save);
    COptionMenuData_Fini(&self->newOptions);
    COptionMenuData_Fini(&self->options);
    CMainMenuData_Fini(&self->data);
    CCarObjMenuData_Fini(&self->carFiles);
    CCarGetObjMenuData_Fini(&self->viewerFiles);
    MenuSub_Fini(&self->sub.base);
    CBaseMenu_Fini(&self->base);
}

/* @from 0x071ec8 */
void CMainMenu_Delete(CMainMenu *self)
{
    CMainMenu_Fini(self);
    free(self);
}

/* ---- opening and closing ---- */
/* @from 0x0731a0 */
void CMainMenu_Setup(CMainMenu *self, const SwgData *movie, const TexPack *textures)
{
    self->sub.owner = self;
    MenuOpenMovie(&self->base, &self->sub.base, movie, textures, self->textures, MAIN_MENU_TEXTURES);
    SetStartPicture(self->textures[PRESS_START]);
    SetNetworkPictures(self->textures[WIRELESS_ENTRY], self->textures[WIRELESS_TITLE]);
    self->carLevel = 0;
    self->carPageEntered = false;
    self->musicChanged = false;
    CMainMenuData_Reset(&self->data);
    CMainMenuSetData2_Reset(&self->progress);
    COptionMenuData_Reset(&self->options);
    COptionMenuData_Reset(&self->newOptions);
    CCarObjMenuData_Reset(&self->carFiles);
    CSaveMenuData_Reset(&self->save);
    CCarGetObjMenuData_Reset(&self->viewerFiles);
    self->raceLevel = 1;
    self->raceCourse = 1;
    self->openedAtTours = false;
    self->base.moviePlaying = false;
    self->base.eventPending = false;
    self->base.codeEntered = false;
    self->miniGameRunning = false;
    self->keyboardResult = 0;
    self->keyboardOpen = false;
    self->carModelReady = false;
    self->base.scroll = 0;
    self->base.scrollWait = 0;
    self->viewerFilesIn = false;
    self->resultCarPage = 0;
    self->viewerDone = false;
    self->resultChoice = 0;
    self->resultPlayer = 0;
    self->newPlayer = 0;
    self->linkUsable = false;
    self->linkReported = false;
    self->raceCar = 0;
    self->joinReply = false;
    self->raceRow = 0;
    self->racePermitted = false;
    self->sessionClosed = false;
    self->reflectionLoaded = false;
    self->wirelessState = 0;
    CWirelessRaceListData_Reset(&self->raceList);
    CWirelessRaceEntryListData_Reset(&self->entryList);
    self->musicMode = -1;
    self->screenGroup = 1;
    self->musicPart = 1;
    self->playingPart = 1;
    self->carWanted = 0;
    self->carRequested = 0;
    self->unusedWord1200 = 0;
    self->carSelected = 0;
    self->unusedWord7216 = 0;
    self->unusedWord7220 = 0;
    self->unusedWord7224 = 0;
    self->screen = 0;
    self->carNameRow = 0;
    LoadStartMenuRecord(&self->record);
    FillMusicTextTable(&self->music);
    CMenuBgm_Load(&g_menuBgm);
    CMenuBgm_Start(&g_menuBgm, 1, -1);
}

/* @from 0x07343c */
void CMainMenu_SetTextures(CMainMenu *self, const TexPack *textures)
{
    memset(self->textures, 0, sizeof self->textures);
    MenuFillTextures(self->textures, MAIN_MENU_TEXTURES, textures);
    SetStartPicture(self->textures[PRESS_START]);
    SetNetworkPictures(self->textures[WIRELESS_ENTRY], self->textures[WIRELESS_TITLE]);
}

/* @from 0x07354c */
void CMainMenu_AddTextures(CMainMenu *self, const TexPack *textures)
{
    MenuFillTextures(self->textures, MAIN_MENU_TEXTURES, textures);
    SetStartPicture(self->textures[PRESS_START]);
    SetNetworkPictures(self->textures[WIRELESS_ENTRY], self->textures[WIRELESS_TITLE]);
}

/* @from 0x07363c
   The slots of these pictures are empty again. */
void CMainMenu_RemoveTextures(CMainMenu *self, const TexPack *textures)
{
    for (int i = 0; textures && i < textures->count; i++) {
        int slot = textures->entry[i].slot;
        if (slot >= 0 && slot < MAIN_MENU_TEXTURES)
            self->textures[slot] = NULL;
    }
    SetStartPicture(self->textures[PRESS_START]);
    SetNetworkPictures(self->textures[WIRELESS_ENTRY], self->textures[WIRELESS_TITLE]);
}

/* @from 0x073fa8 */
void CMainMenu_ReleaseCarModel(CMainMenu *self) { CCarModel_Release(self->carModel); }

/* @from 0x073fd8 */
void CMainMenu_Close(CMainMenu *self)
{
    if (self->data.mode != 3)
        CRaceVoice_PlayEvent(CRaceVoice_Get(), 15);
    if (self->base.moviePlaying)
        StopMovie();
    SetStartPicture(NULL);
    SetNetworkPictures(NULL, NULL);
    MenuDropTextures(self->textures, MAIN_MENU_TEXTURES);
    SwgMovieRelease(menu_player(&self->base));
    if (self->reflectionLoaded)
        ReleaseTexture(REFLECTION);
    self->reflectionLoaded = false;
    ReleaseTextureArea(CAR_AREA);
    CCarModel_Release(self->carModel);
    CMenuBgm_Stop(&g_menuBgm);
    CMenuBgm_Unload(&g_menuBgm);
    if (self->viewer) {
        RcoViewer_Fini(self->viewer);
        free(self->viewer);
    }
    self->viewer = NULL;
}

/* @from 0x0740ec */
int ResetWirelessMenuState(CMainMenu *self)
{
    self->wirelessState = 0;
    CWirelessRaceEntryListData_Reset(&self->entryList);
    CWirelessRaceListData_Reset(&self->raceList);
    self->raceLevel = 1;
    self->raceCourse = 1;
    self->joinReply = false;
    self->racePermitted = false;
    self->sessionClosed = false;
    self->raceRow = 0;
    self->linkReported = false;
    self->linkUsable = false;
    self->musicPart = 1;
    self->raceCar = 0;
    return 0;
}

/* ---- settings ---- */
static void go_to_page(CMainMenu *self, const char *label, int group)
{
    SwgPlayer *p = menu_player(&self->base);
    SwgMovieGotoLabel(p, "_root", label, 0);
    SwgMoviePlay(p, "_root", 0);
    self->screenGroup = group;
}

/* The page the menu opens on, with its music. */
static void open_at(CMainMenu *self, int page)
{
    switch (page) {
    case 2:
        go_to_page(self, "rrm_300", 2);
        break;
    case 3:
        go_to_page(self, "rrm_800", 5);
        self->data.mode = 3;
        break;
    case 4:
        go_to_page(self, "rrm_800", 4);
        self->data.mode = 2;
        break;
    case 5:
        go_to_page(self, "rrm_500", 3);
        self->openedAtTours = true;
        self->data.mode = 1;
        break;
    case 6:
        go_to_page(self, "rrm_600", 6);
        self->data.mode = 4;
        CMenuBgm_Start(&g_menuBgm, 6, -1);
        return;
    default:
        return;
    }
    CMenuBgm_Stop(&g_menuBgm);
    CMenuBgm_Start(&g_menuBgm, self->screenGroup, -1);
}

/* The files of the car on show have come. */
static void take_car(CMainMenu *self, const CCarObjMenuData *files)
{
    CCarModel *model = self->carModel;
    self->carSelected = self->carWanted;
    self->carModelReady = true;
    self->carFiles = *files;
    CCarModel_Release(model);
    ReleaseTextureArea(CAR_AREA);
    LoadTexturesIntoArea(CAR_AREA, (TexFile *)files->texture, 0);
    if (files->reflection && !self->reflectionLoaded) {
        EnterTextureFile((TexFile *)files->reflection, REFLECTION);
        self->reflectionLoaded = true;
    }
    CCarModel_SetupCarModel(model, (CModelHeader *)files->model, CAR_AREA, (PalFile *)files->clut, 0);
    gfx_object_cut(model);
}

/* The files of a won car and of the course it is shown on have come: its presentation starts. The original
   picks a length for the jingle by the car's class; a converted jingle knows its own. */
static void present_won_car(CMainMenu *self, const CCarGetObjMenuData *files)
{
    if (!self->viewer) {
        self->viewer = calloc(1, sizeof *self->viewer);
        RcoViewer_Init(self->viewer);
        self->viewerIndex = 0;
    }
    int colour = self->record.carGrade[self->newCars.item[self->viewerIndex]];
    if (colour == 3)
        colour = 0;
    self->viewerFiles = *files;
    self->viewerFrame = WON_CAR_START;
#define FILE_OF(kind) ((void *)files->file[kind][0])
    RcoViewerInit(self->viewer, FILE_OF(CAR_GET_CAR_MODEL), FILE_OF(CAR_GET_TEXTURE), FILE_OF(CAR_GET_CLUT),
                  FILE_OF(CAR_GET_COURSE_MODEL), FILE_OF(CAR_GET_TEX_VRAM), FILE_OF(CAR_GET_TEX_MEM),
                  FILE_OF(CAR_GET_MAP_CLIP), FILE_OF(CAR_GET_EVENT), FILE_OF(CAR_GET_MAP_ENV_C),
                  FILE_OF(CAR_GET_MAP_ENV_D), FILE_OF(CAR_GET_MOTION), FILE_OF(CAR_GET_ROAD_AREA),
                  FILE_OF(CAR_GET_DANMEN), (int32_t)(intptr_t)files->file[CAR_GET_UNUSED_13][0],
                  FILE_OF(CAR_GET_CAR_MOTION), FILE_OF(CAR_GET_CAMERA_MOTION), colour);
#undef FILE_OF
    CPackage *package = CSequence_FindScenePlayer(&g_sequence, "SoundCarGet");
    if (package)
        StartStreamChannel(0, CPackage_FindFile(package, "ATRAC"));
    SetStreamChannelVolume(0, CSound_GetVolume(&g_sound, VOLUME_EFFECTS));
    self->viewerFilesIn = true;
    SwgMovieStep(menu_player(&self->base));
}

/* @from 0x07251c */
int MainMenuSetSettings(CMainMenu *self, const CMenuData *data, int unused)
{
    switch (CMenuData_Type(data)) {
    case MENU_DATA_MAIN:
        self->data = *(const CMainMenuData *)data;
        open_at(self, self->data.startPage);
        return 1;
    case MENU_DATA_OPTION:
        self->options = *(const COptionMenuData *)data;
        SetSpeedUnitMph(self->options.useMiles);
        return 1;
    case MENU_DATA_TEXTURE:             /* the original takes both for the same block */
    case MENU_DATA_SAVE:
        self->save = *(const CSaveMenuData *)data;
        return 1;
    case MENU_DATA_GHOST_SAVE:
        return 1;
    case MENU_DATA_WIRELESS_RACE_LIST:
        self->joinReply = true;
        self->raceList = *(const CWirelessRaceListData *)data;
        return 1;
    case MENU_DATA_WIRELESS_LAN_SWITCH:
        self->linkReported = true;
        self->linkUsable = ((const CWirelessLanSwitchData *)data)->linkUsable;
        return 1;
    case MENU_DATA_MAIN_MENU_SET: {
        const CMainMenuSetData *d = (const CMainMenuSetData *)data;
        CMainMenuSetData *mine = &self->progress.base;
        memcpy(mine->tourProgress, d->tourProgress, sizeof mine->tourProgress);
        mine->bonusUnlocked = d->bonusUnlocked;
        mine->distanceMiles = d->distanceMiles;
        mine->gamesPlayed = d->gamesPlayed;
        CMainMenuSetData2_ApplyTourProgress(&self->progress, &self->record);
        return 1;
    }
    case MENU_DATA_CAR_OBJ:
        take_car(self, (const CCarObjMenuData *)data);
        return 1;
    case MENU_DATA_WIRELESS_RACE_PERM:
        self->joinReply = true;
        self->racePermitted = ((const CWirelessRacePermData *)data)->permitted;
        return 1;
    case MENU_DATA_WIRELESS_RACE_ENTRY_LIST:
        self->entryList = *(const CWirelessRaceEntryListData *)data;
        return 1;
    case MENU_DATA_CAR_GET_OBJ:
        present_won_car(self, (const CCarGetObjMenuData *)data);
        return 1;
    case MENU_DATA_WIRELESS_RACE_ENTRY_INFO:
        self->joinReply = true;
        self->sessionClosed = ((const CWirelessRaceEntryInfoData *)data)->sessionClosed;
        return 1;
    }
    return 0;
}

/* @from 0x072e1c */
int CMainMenu_GetSettings(CMainMenu *self, CMenuData *data, int unused)
{
    switch (CMenuData_Type(data)) {
    case MENU_DATA_MAIN:
        *(CMainMenuData *)data = self->data;
        return 1;
    case MENU_DATA_OPTION:
        *(COptionMenuData *)data = self->options;
        return 1;
    case MENU_DATA_MUSIC_PLAYER: {
        CMusicPlayerData *d = (CMusicPlayerData *)data;
        d->disc = self->disc;
        d->track = self->player.track;
        return 1;
    }
    case MENU_DATA_WIRELESS_RACE_OPEN: {
        CWirelessRaceOpenData *d = (CWirelessRaceOpenData *)data;
        d->rank = self->raceCar;
        d->group = self->raceLevel;
        d->color = self->raceCourse;
        return 1;
    }
    case MENU_DATA_WIRELESS_RACE_ENTRY:
        ((CWirelessRaceEntryData *)data)->index = self->raceRow;
        return 1;
    case MENU_DATA_CAR_GET_NUMBER: {    /* it has room for five cars */
        CCarGetNumberMenuData *d = (CCarGetNumberMenuData *)data;
        d->count = self->newCars.count;
        for (int i = 0; i < self->newCars.count && i < RR_COUNT(d->car); i++)
            d->car[i] = self->newCars.item[i];
        return 1;
    }
    }
    return 0;
}

static int take(int32_t *result)
{
    int was = *result;
    *result = 0;
    return was;
}

/* @from 0x074150 */
int CMainMenu_TakeResult(CMainMenu *self, int kind)
{
    switch (kind) {
    case MENU_TAKE_CAR_PAGE:
        return take(&self->resultCarPage);
    case MENU_TAKE_WIRELESS:
        return self->wirelessState == 8 ? 8 : take(&self->wirelessState);
    case MENU_TAKE_CHOICE:
        return take(&self->resultChoice);
    case MENU_TAKE_PLAYER:
        return take(&self->resultPlayer);
    case MENU_TAKE_GROUP:
        return self->screen >= 300 && self->screen < 308 ? 2 : self->screenGroup;
    case MENU_TAKE_CAR:
        return take(&self->carRequested);
    case MENU_TAKE_WON_CAR:
        if (!self->viewerDone)
            return 0;
        self->viewerDone = false;
        return self->newCars.item[self->viewerIndex];
    case MENU_TAKE_CODE: {
        bool entered = self->base.codeEntered;
        self->base.codeEntered = false;
        return entered;
    }
    }
    return 0;
}

/* @from 0x076b2c */
const StartMenuRecord *CMainMenu_GetStartMenuRecord(CMainMenu *self) { return &self->record; }
/* @from 0x076b34 */
const MusicText *CMainMenu_GetMusicTextTable(CMainMenu *self) { return &self->music; }

/* ---- the steps ---- */
/* @from 0x0736f0
   A video over the menu. It ends by itself, or with a button after half a second; the ending ends with the
   staff roll over it. */
void CMainMenu_StepMovie(CMainMenu *self)
{
    int ending = self->moviePlayed == VIDEO_ENDING && g_menuEndRoll;
    if (ending) {
        CEndRoll_StepEndRoll(g_menuEndRoll);
        CEndRoll_DrawFrame(g_menuEndRoll);
    }
    int state = GetMovieState();
    if (ending)
        state = g_menuEndRoll->done ? -1 : 1;
    if ((g_padReader.pressed & (PAD_START | PAD_TRIANGLE | PAD_CIRCLE | PAD_CROSS | PAD_SQUARE)) || g_resumedFromSleep)
        state = -1;
    if (!(state == -1 && g_movieDataReady == 1 && g_movieFramesPlayed >= 30) && !g_resumedFromSleep)
        return;
    CMenuBgm_Start(&g_menuBgm, self->musicMode, self->musicPart);
    self->base.moviePlaying = false;
    if (g_menuEndRoll) {
        CEndRoll_Stop(g_menuEndRoll);
        free(g_menuEndRoll);
        g_menuEndRoll = NULL;
    }
    StopMovie();
    g_movieTextLayer = NULL;
    gfx_cut();
}

static void show_wireless(CMainMenu *self, const char *label)
{
    SwgMovieGotoLabel(menu_player(&self->base), "WirelessMenu", label, 0);
    SwgMoviePlay(menu_player(&self->base), "WirelessMenu", 0);
}
/* @from 0x073ea0 */
void CMainMenu_ShowWirelessLanError(CMainMenu *self) { show_wireless(self, "WirelessLanError"); }
/* @from 0x073ef8 */
void CMainMenu_ShowWirelessSwitchOffType2(CMainMenu *self) { show_wireless(self, "WirelessSwitchOFFType2"); }
/* @from 0x073f50 */
void CMainMenu_ShowWirelessCError(CMainMenu *self) { show_wireless(self, "WirelessCError"); }

void MainMenuShowParts(CMainMenu *self, int shown)
{
    static const char *const hidden[18] = {
        "OPTION_ICON_GAME", "OPTION_ICON_AV", "Cours006", "Cours005", "Cours004", "Cours003", "Cours002",
        "Cours001", "MiniLogoPro", "Navi1", "Navi2", "Navi3", "Navi4", "Navi5", "Navi6", "MINI_LOGO1", "Navi7",
        "Navi0"
    };
    SwgPlayer *p = menu_player(&self->base);
    SwgMovieSetVisible(p, "rrm_307", 1);
    SwgMovieSetVisible(p, "r999_UNDERBAR", 1);
    for (int i = 0; i < RR_COUNT(hidden); i++)
        SwgMovieSetVisible(p, hidden[i], shown);
}

/* @from 0x073a44
   Rally-X, until SELECT is pressed without START. */
void CMainMenu_StepPad(CMainMenu *self)
{
    if (!self->miniGameRunning)
        return;
    RallyXFrame();
    uint32_t pad = g_padReader.pressed;
    if (!(pad & PAD_SELECT) || (pad & PAD_START))
        return;
    RallyXStop();
    self->miniGameRunning = false;
    MainMenuShowParts(self, 1);
    SwgMovieGotoLabel(menu_player(&self->base), "rrm_307", "MiniGameEnd", 0);
    SwgMoviePlay(menu_player(&self->base), "rrm_307", 0);
    CMenuBgm_Start(&g_menuBgm, self->musicMode, self->musicPart);
}

/* ---- the race font's glyph numbers ---- */
/* @from 0x073010 */
char MenuGlyphCodeToChar(void *unused, int code)
{
    if (code >= 1 && code <= 26)
        return (char)('A' + code - 1);
    if (code >= 27 && code <= 52)
        return (char)('a' + code - 27);
    if (code >= 53 && code <= 99)
        return kGlyphAccentedChars[code - 53];
    if (code >= 100 && code <= 109)
        return (char)('0' + code - 100);
    if (code >= 110 && code < 110 + RR_COUNT(kGlyphSymbolChars))
        return kGlyphSymbolChars[code - 110];
    return ' ';                         /* 255 */
}

/* @from 0x073198 */
void MenuGlyphEmptyHook(void) {}

/* ---- the method table ---- */
MENU_VOID_SLOT(CMainMenu_Fini, (CBaseMenu *m), ((CMainMenu *)m))
MENU_VOID_SLOT(CMainMenu_Delete, (CBaseMenu *m), ((CMainMenu *)m))
MENU_SLOT(int, MainMenuSetSettings, (CBaseMenu *m, const CMenuData *d, int unused), ((CMainMenu *)m, d, unused))
MENU_SLOT(int, CMainMenu_GetSettings, (CBaseMenu *m, CMenuData *d, int unused), ((CMainMenu *)m, d, unused))
MENU_VOID_SLOT(CMainMenu_SetTextures, (CBaseMenu *m, const TexPack *t), ((CMainMenu *)m, t))
MENU_VOID_SLOT(CMainMenu_Setup, (CBaseMenu *m, const SwgData *movie, const TexPack *t), ((CMainMenu *)m, movie, t))
MENU_VOID_SLOT(CMainMenu_AddTextures, (CBaseMenu *m, const TexPack *t), ((CMainMenu *)m, t))
MENU_VOID_SLOT(CMainMenu_RemoveTextures, (CBaseMenu *m, const TexPack *t), ((CMainMenu *)m, t))
MENU_VOID_SLOT(CMainMenu_Close, (CBaseMenu *m), ((CMainMenu *)m))
MENU_VOID_SLOT(CMainMenu_StepMovie, (CBaseMenu *m), ((CMainMenu *)m))
MENU_SLOT(int, CMainMenu_TakeResult, (CBaseMenu *m, int kind), ((CMainMenu *)m, kind))
MENU_VOID_SLOT(CMainMenu_ShowWirelessLanError, (CBaseMenu *m), ((CMainMenu *)m))
MENU_VOID_SLOT(CMainMenu_ShowWirelessSwitchOffType2, (CBaseMenu *m), ((CMainMenu *)m))
MENU_VOID_SLOT(CMainMenu_ShowWirelessCError, (CBaseMenu *m), ((CMainMenu *)m))
MENU_SLOT(int, MainMenuStepKeyboard, (CBaseMenu *m), ((CMainMenu *)m))
MENU_VOID_SLOT(CMainMenu_StepPad, (CBaseMenu *m), ((CMainMenu *)m))
MENU_VOID_SLOT(CMainMenu_ReleaseCarModel, (CBaseMenu *m), ((CMainMenu *)m))
MENU_SLOT(const StartMenuRecord *, CMainMenu_GetStartMenuRecord, (CBaseMenu *m), ((CMainMenu *)m))
MENU_SLOT(const MusicText *, CMainMenu_GetMusicTextTable, (CBaseMenu *m), ((CMainMenu *)m))

const CBaseMenuVtbl g_CMainMenuVtbl = {
    .Fini = CMainMenu_Fini_slot, .Delete = CMainMenu_Delete_slot, .SetSettings = MainMenuSetSettings_slot,
    .GetSettings = CMainMenu_GetSettings_slot, .SetTextures = CMainMenu_SetTextures_slot,
    .Setup = CMainMenu_Setup_slot, .AddTextures = CMainMenu_AddTextures_slot,
    .RemoveTextures = CMainMenu_RemoveTextures_slot, .Close = CMainMenu_Close_slot,
    .StepMovie = CMainMenu_StepMovie_slot, .TakeResult = CMainMenu_TakeResult_slot,
    .ShowWirelessLanError = CMainMenu_ShowWirelessLanError_slot,
    .ShowWirelessSwitchOffType2 = CMainMenu_ShowWirelessSwitchOffType2_slot,
    .ShowWirelessCError = CMainMenu_ShowWirelessCError_slot, .StepTakeover = MainMenuStepKeyboard_slot,
    .StepPad = CMainMenu_StepPad_slot, .ReleaseCarModel = CMainMenu_ReleaseCarModel_slot,
    .LoadingFinished = BaseMenuLoadingFinished, .RallyXLoaded = BaseMenuRallyXLoaded,
    .GetStartMenuRecord = CMainMenu_GetStartMenuRecord_slot, .GetMusicTextTable = CMainMenu_GetMusicTextTable_slot,
    .SetCourse = BaseMenuSetCourse, .GetCourse = BaseMenuGetCourse,
};
