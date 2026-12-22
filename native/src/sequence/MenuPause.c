/* MenuPause.c: the pause menu. */
#include <stdlib.h>

#include "MenuInt.h"
#include "rr/rr_os.h"
#include "sequence/MenuPause.h"
#include "sound/MenuVoice.h"
#include "system/Pad.h"

#define OWNER (((CPauseMenuSub *)self)->owner)

/* @from 0x075e10 0x075e70 */
void CPauseMenu_Init(CPauseMenu *self)
{
    CBaseMenu_Init(&self->base);
    self->base.vt = &g_CPauseMenuVtbl;
    CSwgSub_Init(&self->sub.base);
    self->sub.base.vt = &g_CPauseMenuSubVtbl;
}

/* @from 0x075ed0 0x075f34 */
void CPauseMenu_Fini(CPauseMenu *self)
{
    MenuSub_Fini(&self->sub.base);
    CBaseMenu_Fini(&self->base);
}

/* @from 0x075f98 */
void CPauseMenu_Delete(CPauseMenu *self)
{
    CPauseMenu_Fini(self);
    free(self);
}

/* @from 0x07604c */
int CPauseMenu_SetSettings(CPauseMenu *self, const CMenuData *data, int unused)
{
    if (CMenuData_Type(data) != MENU_DATA_PAUSE)
        return 0;
    self->passedWord12 = ((const CPauseMenuData *)data)->passedWord12;
    return 1;
}

/* @from 0x0760a0 */
int CPauseMenu_GetSettings(CPauseMenu *self, CMenuData *data, int unused)
{
    if (CMenuData_Type(data) != MENU_DATA_PAUSE)
        return 0;
    CPauseMenuData *d = (CPauseMenuData *)data;
    d->passedWord12 = self->passedWord12;
    d->answer = self->answer;
    return 1;
}

/* @from 0x0760fc */
void CPauseMenu_Setup(CPauseMenu *self, const SwgData *movie, const TexPack *textures)
{
    self->sub.owner = self;
    MenuOpenMovie(&self->base, &self->sub.base, movie, textures, self->textures, RR_COUNT(self->textures));
    self->passedWord12 = 0;
    self->unusedWord960 = 0;
    self->unusedFlag964 = false;
    self->base.moviePlaying = false;
    FillMusicTextTable(&self->music);
}

/* @from 0x076290 */
void CPauseMenu_Close(CPauseMenu *self)
{
    MenuDropTextures(self->textures, RR_COUNT(self->textures));
    SwgMovieRelease(menu_player(&self->base));
}

/* @from 0x076280 */
void PauseMenuStepMovie(CPauseMenu *self) { (void)self; }

/* @from 0x076288 */
int CPauseMenu_TakeResult(CPauseMenu *self, int kind) { return 0; }

/* @from 0x076004 */
void CPauseMenu_StepPad(CPauseMenu *self)
{
    os_touch_escape_is(OS_PAD_START);
    if (g_padReader.pressed & PAD_START) {
        self->base.player.state = 1;
        self->answer = 1;
        CMenuVoice_PlayEvent(CMenuVoice_Get(), 0);
    }
}

/* @from 0x076c0c */
const MusicText *PauseMenuGetFlagBlock(CPauseMenu *self) { return &self->music; }

/* ---- the object behind the movie ---- */
/* @from 0x075c48 */
int CPauseMenuSub_AnswerQuery(CSwgSub *self, int id) { return 0; }

/* @from 0x075c50 */
void CPauseMenuSub_HandleEvent(CSwgSub *self, int id, int value)
{
    if (id == 116)
        OWNER->answer = value;
}

/* @from 0x075c6c */
void PauseMenuEmptySlot10(CSwgSub *self, const char *name) { (void)self; }

/* @from 0x075c74
   Only the long lines; the movie draws the rest. */
int CPauseMenuSub_DrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a)
{
    CBaseMenu *menu = &OWNER->base;
    int text = atoi(name + 4);
    if (text <= MENU_LONG_LINE)
        return 0;
    menu->scrolling = true;
    if (SwgMeasureText(SwgMovieGetTextDrawer(menu_player(menu)), text, MENU_LINE_WIDTH) < MENU_LINE_WIDTH)
        return 0;
    return MenuDrawLongLine(menu, (int)x, (int)y, r, g, b, a, text, g_padReader.buttons & PAD_L,
                            g_padReader.buttons & PAD_R);
}

const CSwgSubVtbl g_CPauseMenuSubVtbl = {
    .destroy = MenuSub_Fini, .answerQuery = CPauseMenuSub_AnswerQuery,
    .answerIndexedQuery = MenuSub_AnswerIndexedQuery, .answerFloatQuery = MenuSub_AnswerFloatQuery,
    .handleEvent = CPauseMenuSub_HandleEvent, .handleFloatEvent = MenuSub_HandleFloatEvent,
    .drawModel = MenuSub_DrawModel, .emptySlot8 = MenuSub_EmptySlot8, .drawItem = CPauseMenuSub_DrawItem,
    .handleCommand = PauseMenuEmptySlot10,
};

MENU_COMMON_SLOTS(CPauseMenu)
MENU_VOID_SLOT(PauseMenuStepMovie, (CBaseMenu *m), ((CPauseMenu *)m))
MENU_SLOT(int, CPauseMenu_TakeResult, (CBaseMenu *m, int kind), ((CPauseMenu *)m, kind))
MENU_VOID_SLOT(CPauseMenu_StepPad, (CBaseMenu *m), ((CPauseMenu *)m))
MENU_SLOT(const MusicText *, PauseMenuGetFlagBlock, (CBaseMenu *m), ((CPauseMenu *)m))

const CBaseMenuVtbl g_CPauseMenuVtbl = {
    MENU_COMMON_ENTRIES(CPauseMenu),
    .SetTextures = CBaseMenu_SetTextures, .AddTextures = CBaseMenu_AddTextures,
    .RemoveTextures = CBaseMenu_RemoveTextures, .StepMovie = PauseMenuStepMovie_slot,
    .TakeResult = CPauseMenu_TakeResult_slot, .ShowWirelessLanError = CBaseMenu_ShowWirelessLanError,
    .ShowWirelessSwitchOffType2 = CBaseMenu_ShowWirelessSwitchOffType2,
    .ShowWirelessCError = CBaseMenu_ShowWirelessCError, .StepTakeover = BaseMenuStepTakeover,
    .StepPad = CPauseMenu_StepPad_slot, .ReleaseCarModel = BaseMenuReleaseCarModel,
    .LoadingFinished = BaseMenuLoadingFinished, .RallyXLoaded = BaseMenuRallyXLoaded,
    .GetStartMenuRecord = BaseMenuGetStartMenuRecord, .GetMusicTextTable = PauseMenuGetFlagBlock_slot,
    .SetCourse = BaseMenuSetCourse, .GetCourse = BaseMenuGetCourse,
};
