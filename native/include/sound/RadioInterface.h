/* RadioInterface.h: the DJ as the race sees him (src/sound/RadioInterface.cpp,
   Radio::CInterface). */
#ifndef RR_SOUND_RADIOINTERFACE_H
#define RR_SOUND_RADIOINTERFACE_H

#include "sound/RadioBank.h"
#include "sound/RadioDrive.h"
#include "sound/RadioPlayer.h"

typedef struct CRadioInterface {
    CRadioTable *banks;
    bool conditionPending;      /* he has been asked for a race's last words */
    bool stoppedBeforeStart;
    RadioDrive *drive;
} CRadioInterface;
RR_SIZE32(CRadioInterface, 12);

extern CRadioInterface g_radioInterface;

void CRadioInterface_Init(CRadioInterface *self);
void CRadioInterface_Clear(CRadioInterface *self);
/* The files DjTbl and DjDrive of the package StreamCommon. */
void CRadioInterface_Create(CRadioInterface *self, const void *streamData, const void *driveData);
void CRadioInterface_Update(CRadioInterface *self);
void CRadioInterface_Delete(CRadioInterface *self);
void CRadioInterface_SetupCourse(CRadioInterface *self, const char *course);
void CRadioInterface_Reset(CRadioInterface *self);
int CRadioInterface_HasFinishedPendingCondition(CRadioInterface *self);
void CRadioInterface_StopSpeech(CRadioInterface *self);
void CRadioInterface_StopBeforeStart(CRadioInterface *self);
void CRadioInterface_Pause(CRadioInterface *self);
void CRadioInterface_Resume(CRadioInterface *self);
int CRadioInterface_IsPaused(CRadioInterface *self);
int CRadioInterface_RequestBanks(CRadioInterface *self);
int CRadioInterface_ReleaseBanks(CRadioInterface *self);
int CRadioInterface_TransferBanks(CRadioInterface *self);
int CRadioInterface_AreBanksReady(CRadioInterface *self);
int CRadioInterface_GetVoiceBank(CRadioInterface *self, int id);
/* Has him say something about a condition; -1: he will not. */
int CRadioInterface_SetCondition(CRadioInterface *self, int16_t cond);

#endif
