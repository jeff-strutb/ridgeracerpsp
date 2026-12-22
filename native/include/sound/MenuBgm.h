/* MenuBgm.h: the music of the menus (src/sound/MenuBgm.cpp): 24 tones that play together on 24
   voices, of which every menu lets others be heard. */
#ifndef RR_SOUND_MENUBGM_H
#define RR_SOUND_MENUBGM_H

#include "sound/Voice.h"
#include "system/DataBase.h"

typedef struct CMenuBgm {
    int32_t lastMode;
    int32_t mode;               /* 0 to 8 */
    int32_t lastPart;
    int32_t part;               /* 0 to 2 */
    int32_t reserved;           /* the table row of a start that waits for the voices, -1 none */
    uint8_t playing;
    CVoice  voice[24];
    int32_t on[24];
    int32_t tone[27][24];       /* per mode * 3 + part: whether the tone sounds, */
    int32_t fade[27][24];       /* how long it fades, in milliseconds, */
    float   vol[27][24];        /* and how loud it is */
} CMenuBgm;
RR_SIZE32(CMenuBgm, 0x2238);
RR_OFF32(CMenuBgm, voice, 0x18);
RR_OFF32(CMenuBgm, on, 0x378);
RR_OFF32(CMenuBgm, tone, 0x3d8);
RR_OFF32(CMenuBgm, vol, 0x1818);

extern CMenuBgm g_menuBgm;
extern CDataBase g_menuBgmDataBase;             /* MenuBgmDataBase.c; the main loop fills it */

void CMenuBgm_Init(CMenuBgm *self);
void CMenuBgm_Load(CMenuBgm *self);
void CMenuBgm_Unload(CMenuBgm *self);
void CMenuBgm_StepReserved(CMenuBgm *self);     /* once a frame */
/* menuMode 1 to 9, menuPart 1 to 3 or negative for the first. */
int CMenuBgm_Start(CMenuBgm *self, int menuMode, int menuPart);
int CMenuBgm_Change(CMenuBgm *self, int menuMode, int menuPart);
int CMenuBgm_Stop(CMenuBgm *self);
int CMenuBgm_MenuModeToTableMode(CMenuBgm *self, int mode);
int CMenuBgm_MenuPartToTablePart(CMenuBgm *self, int part);
void CMenuBgm_LoadMenuToneTable(CMenuBgm *self);
void CMenuBgm_ClearMenuToneTable(CMenuBgm *self);
void CMenuBgm_ResetMenuPlayState(CMenuBgm *self);
int CMenuBgm_MenuRowHasNoTone(CMenuBgm *self, uint32_t idx);
int CMenuBgm_MenuAllVoicesFinished(CMenuBgm *self);

#endif
