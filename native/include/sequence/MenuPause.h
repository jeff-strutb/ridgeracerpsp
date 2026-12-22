/* MenuPause.h: the pause menu. The race also uses one (SwgOverlay.h) for the texts over the race. */
#ifndef SEQUENCE_MENUPAUSE_H
#define SEQUENCE_MENUPAUSE_H

#include "sequence/MenuBase.h"

struct CPauseMenu;
typedef struct CPauseMenuSub {
    CSwgSub base;
    struct CPauseMenu *owner;
} CPauseMenuSub;
RR_SIZE32(CPauseMenuSub, 0x10);

typedef struct CPauseMenu {
    CBaseMenu base;
    CPauseMenuSub sub;
    MusicText music;                    /* the text ids of the tracks */
    int32_t answer;                     /* CPauseMenuData's: what the player chose */
    int32_t passedWord12;
    int32_t unusedWord960;              /* cleared when the menu opens, never read */
    bool unusedFlag964;
    TexFile *textures[10];
} CPauseMenu;
RR_SIZE32(CPauseMenu, 0x3f0);
RR_OFF32(CPauseMenu, music, 0x1d8);
RR_OFF32(CPauseMenu, answer, 0x3b8);
RR_OFF32(CPauseMenu, textures, 0x3c8);

extern const CBaseMenuVtbl g_CPauseMenuVtbl;
extern const CSwgSubVtbl g_CPauseMenuSubVtbl;

void CPauseMenu_Init(CPauseMenu *self);
void CPauseMenu_Fini(CPauseMenu *self);
void CPauseMenu_Delete(CPauseMenu *self);
int  CPauseMenu_SetSettings(CPauseMenu *self, const CMenuData *data, int unused);
int  CPauseMenu_GetSettings(CPauseMenu *self, CMenuData *data, int unused);
void CPauseMenu_Setup(CPauseMenu *self, const SwgData *movie, const TexPack *textures);
void CPauseMenu_Close(CPauseMenu *self);
void PauseMenuStepMovie(CPauseMenu *self);
int  CPauseMenu_TakeResult(CPauseMenu *self, int kind);
/* START ends the menu with the answer 1. */
void CPauseMenu_StepPad(CPauseMenu *self);
const MusicText *PauseMenuGetFlagBlock(CPauseMenu *self);       /* GetMusicTextTable */

int  CPauseMenuSub_AnswerQuery(CSwgSub *self, int id);
void CPauseMenuSub_HandleEvent(CSwgSub *self, int id, int value);
int  CPauseMenuSub_DrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a);
void PauseMenuEmptySlot10(CSwgSub *self, const char *name);

#endif
