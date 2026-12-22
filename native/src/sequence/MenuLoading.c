/* MenuLoading.c: the loading screen. Its movie runs until it hears that loading is over. */
#include <stdlib.h>

#include "MenuInt.h"
#include "sequence/MenuLoading.h"

#define OWNER (((CLoadingSub *)self)->owner)

/* @from 0x018fcc */
void CLoading_Init(CLoading *self)
{
    CBaseMenu_Init(&self->base);
    self->base.vt = &g_CLoadingVtbl;
    CSwgSub_Init(&self->sub.base);
    self->sub.base.vt = &g_CLoadingSubVtbl;
}

/* @from 0x076c14 */
void CLoading_Fini(CLoading *self)
{
    MenuSub_Fini(&self->sub.base);
    CBaseMenu_Fini(&self->base);
}

/* @from 0x076c78 */
void CLoading_Delete(CLoading *self)
{
    CLoading_Fini(self);
    free(self);
}

/* @from 0x076d50 */
int CLoading_SetSettings(CLoading *self, const CMenuData *data, int unused) { return 0; }
/* @from 0x076d58 */
int CLoading_GetSettings(CLoading *self, CMenuData *data, int unused) { return 0; }

/* @from 0x076328 */
void CLoading_Setup(CLoading *self, const SwgData *movie, const TexPack *textures)
{
    self->sub.owner = self;
    MenuOpenMovie(&self->base, &self->sub.base, movie, textures, self->textures, RR_COUNT(self->textures));
    self->restartRequested = false;
    self->base.moviePlaying = false;
}

/* @from 0x07649c */
void CLoading_Close(CLoading *self) { SwgMovieRelease(menu_player(&self->base)); }

/* @from 0x076d44 */
void CLoading_LoadingFinished(CLoading *self) { self->restartRequested = true; }

/* @from 0x076300 */
int CLoadingSub_AnswerQuery(CSwgSub *self, int id)
{
    if (id != 0)
        return 0;
    bool requested = OWNER->restartRequested;
    OWNER->restartRequested = false;
    return requested;
}

/* @from 0x076320 */
void CLoadingSub_HandleEvent(CSwgSub *self, int id, int value) { (void)self; }

const CSwgSubVtbl g_CLoadingSubVtbl = {
    .destroy = MenuSub_Fini, .answerQuery = CLoadingSub_AnswerQuery,
    .answerIndexedQuery = MenuSub_AnswerIndexedQuery, .answerFloatQuery = MenuSub_AnswerFloatQuery,
    .handleEvent = CLoadingSub_HandleEvent, .handleFloatEvent = MenuSub_HandleFloatEvent,
    .drawModel = MenuSub_DrawModel, .emptySlot8 = MenuSub_EmptySlot8, .drawItem = MenuSub_DrawItem,
    .handleCommand = MenuSub_HandleCommand,
};

MENU_COMMON_SLOTS(CLoading)
MENU_VOID_SLOT(CLoading_LoadingFinished, (CBaseMenu *m), ((CLoading *)m))

const CBaseMenuVtbl g_CLoadingVtbl = {
    MENU_COMMON_ENTRIES(CLoading),
    .SetTextures = CBaseMenu_SetTextures, .AddTextures = CBaseMenu_AddTextures,
    .RemoveTextures = CBaseMenu_RemoveTextures, .StepMovie = BaseMenuStepMovie,
    .TakeResult = CBaseMenu_TakeResult, .ShowWirelessLanError = CBaseMenu_ShowWirelessLanError,
    .ShowWirelessSwitchOffType2 = CBaseMenu_ShowWirelessSwitchOffType2,
    .ShowWirelessCError = CBaseMenu_ShowWirelessCError, .StepTakeover = BaseMenuStepTakeover,
    .StepPad = CBaseMenu_StepPad, .ReleaseCarModel = BaseMenuReleaseCarModel,
    .LoadingFinished = CLoading_LoadingFinished_slot, .RallyXLoaded = BaseMenuRallyXLoaded,
    .GetStartMenuRecord = BaseMenuGetStartMenuRecord, .GetMusicTextTable = BaseMenuGetMusicTextTable,
    .SetCourse = BaseMenuSetCourse, .GetCourse = BaseMenuGetCourse,
};
