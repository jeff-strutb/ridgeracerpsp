/* MenuStart.c: the title's menu, and Rally-X while the game loads. */
#include <stdlib.h>

#include "MenuInt.h"
#include "sequence/MenuStart.h"
#include "sequence/RallyXSetup.h"
#include "sequence/StartMenu.h"
#include "system/Pad.h"
#include "system/SaveData.h"

bool g_rallyXStarted;

#define OWNER (((CStartMenuSub *)self)->owner)

/* @from 0x01902c */
void CStartMenu_Init(CStartMenu *self)
{
    CBaseMenu_Init(&self->base);
    self->base.vt = &g_CStartMenuVtbl;
    CSwgSub_Init(&self->sub.base);
    self->sub.base.vt = &g_CStartMenuSubVtbl;
}

/* @from 0x076d60 */
void CStartMenu_Fini(CStartMenu *self)
{
    MenuSub_Fini(&self->sub.base);
    CBaseMenu_Fini(&self->base);
}

/* @from 0x076dc4 */
void CStartMenu_Delete(CStartMenu *self)
{
    CStartMenu_Fini(self);
    free(self);
}

/* @from 0x076760 */
int CStartMenu_SetSettings(CStartMenu *self, const CMenuData *data, int unused)
{
    const CStartMenuData *d = (const CStartMenuData *)data;
    self->titleMenuFlag = d->titleMenuFlag;
    self->notice = d->notice;
    return 0;
}

/* @from 0x076778 */
void CStartMenu_Setup(CStartMenu *self, const SwgData *movie, const TexPack *textures)
{
    self->sub.owner = self;
    MenuOpenMovie(&self->base, &self->sub.base, movie, textures, self->textures, RR_COUNT(self->textures));
    self->miniGameLoaded = false;
    self->notice = 0;
    self->miniGameOffered = false;
    self->packagesLoaded = false;
    self->base.moviePlaying = false;
    self->base.eventPending = false;
    self->titleMenuFlag = true;
}

/* @from 0x0769e0 */
void CStartMenu_Close(CStartMenu *self) { SwgMovieRelease(menu_player(&self->base)); }

/* @from 0x0769b8 */
int CStartMenu_TakeResult(CStartMenu *self, int kind)
{
    if (kind != MENU_TAKE_CHOICE)
        return 0;
    int choice = self->choice;
    self->choice = 0;
    return choice;
}

/* @from 0x076904
   SELECT leaves the game, as does its demo's end, once the title has loaded. */
int CStartMenu_RunRallyX(CStartMenu *self)
{
    if (!self->miniGameOffered)
        return 0;
    if (!self->miniGameLoaded)
        return 1;
    if (!g_rallyXStarted) {
        RallyXStart(1);
        g_rallyXStarted = true;
    }
    int over = RallyXFrame();
    if (self->packagesLoaded && ((g_padReader.pressed & PAD_SELECT) || over)) {
        RallyXStop();
        self->base.player.state = 1;
        self->packagesLoaded = false;
        self->miniGameOffered = false;
    }
    return 0;
}

/* ---- the object behind the movie ---- */
/* @from 0x0764b8 */
int CStartMenuSub_AnswerQuery(CSwgSub *self, int id)
{
    switch (id) {
    case 4:
        return 0;                       /* no Rally-X before the title: from the logo straight on */
    case 5: {
        bool pending = OWNER->base.eventPending;
        OWNER->base.eventPending = false;
        return pending;
    }
    case 75:
        return OWNER->notice;
    case 100:
        return WasStickInserted();
    case 111:
        OWNER->choice = 1;
        return 0;
    }
    return 0;
}

/* @from 0x07655c */
void CStartMenuSub_HandleEvent(CSwgSub *self, int id, int value)
{
    if (id == 99) {
        if (value == 314)
            OWNER->miniGameOffered = true;
    } else if (id == 111)
        OWNER->choice = 1;
}

/* @from 0x07659c
   The line about Rally-X: nothing until the movie has started it or the title has loaded, then what to press. */
int StartMenuDrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a)
{
    CStartMenu *menu = OWNER;
    if (atoi(name + 4) <= MENU_LONG_LINE)
        return 0;
    if (!menu->packagesLoaded && !menu->miniGameOffered)
        return 1;
    int text = menu->packagesLoaded ? 104016002 : 104016003;
    menu->base.scrolling = true;
    SwgTextDrawer *drawer = SwgMovieGetTextDrawer(menu_player(&menu->base));
    if (SwgMeasureText(drawer, text, MENU_LINE_WIDTH) >= MenuLineRoom())
        return MenuDrawLongLine(&menu->base, (int)x, (int)y, r, g, b, a, text, 0, 0);
    SwgDrawText(drawer, (int)x - 3, (int)y, r, g, b, a, text, MENU_LINE_WIDTH, (void *const *)menu->base.textures);
    return 1;
}

const CSwgSubVtbl g_CStartMenuSubVtbl = {
    .destroy = MenuSub_Fini, .answerQuery = CStartMenuSub_AnswerQuery,
    .answerIndexedQuery = MenuSub_AnswerIndexedQuery, .answerFloatQuery = MenuSub_AnswerFloatQuery,
    .handleEvent = CStartMenuSub_HandleEvent, .handleFloatEvent = MenuSub_HandleFloatEvent,
    .drawModel = MenuSub_DrawModel, .emptySlot8 = MenuSub_EmptySlot8, .drawItem = StartMenuDrawItem,
    .handleCommand = MenuSub_HandleCommand,
};

MENU_COMMON_SLOTS(CStartMenu)
MENU_SLOT(int, CStartMenu_TakeResult, (CBaseMenu *m, int kind), ((CStartMenu *)m, kind))
MENU_SLOT(int, CStartMenu_RunRallyX, (CBaseMenu *m), ((CStartMenu *)m))
MENU_VOID_SLOT(CStartMenu_LoadingFinished, (CBaseMenu *m), ((CStartMenu *)m))
MENU_VOID_SLOT(CStartMenu_RallyXLoaded, (CBaseMenu *m), ((CStartMenu *)m))

const CBaseMenuVtbl g_CStartMenuVtbl = {
    MENU_COMMON_ENTRIES(CStartMenu),
    .SetTextures = CBaseMenu_SetTextures, .AddTextures = CBaseMenu_AddTextures,
    .RemoveTextures = CBaseMenu_RemoveTextures, .StepMovie = BaseMenuStepMovie,
    .TakeResult = CStartMenu_TakeResult_slot, .ShowWirelessLanError = CBaseMenu_ShowWirelessLanError,
    .ShowWirelessSwitchOffType2 = CBaseMenu_ShowWirelessSwitchOffType2,
    .ShowWirelessCError = CBaseMenu_ShowWirelessCError, .StepTakeover = CStartMenu_RunRallyX_slot,
    .StepPad = CBaseMenu_StepPad, .ReleaseCarModel = BaseMenuReleaseCarModel,
    .LoadingFinished = CStartMenu_LoadingFinished_slot, .RallyXLoaded = CStartMenu_RallyXLoaded_slot,
    .GetStartMenuRecord = BaseMenuGetStartMenuRecord, .GetMusicTextTable = BaseMenuGetMusicTextTable,
    .SetCourse = BaseMenuSetCourse, .GetCourse = BaseMenuGetCourse,
};
