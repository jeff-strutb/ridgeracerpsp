/* EnvBank.h: the course's bank of surrounding sound (src/sound/EnvBank.cpp). */
#ifndef RR_SOUND_ENVBANK_H
#define RR_SOUND_ENVBANK_H

#include "rr/rr_types.h"

typedef struct CEnvBank {
    int32_t  loadCount;
    uint16_t bankHandle;        /* bank slot */
} CEnvBank;
RR_SIZE32(CEnvBank, 8);

void CEnvBank_Init(CEnvBank *self);
void CEnvBank_Clear(CEnvBank *self);
int CEnvBank_RequestFreeScene(CEnvBank *self);
int CEnvBank_Load(CEnvBank *self);
int CEnvBank_IsReady(CEnvBank *self);
void CEnvBank_Unload(CEnvBank *self);
int CEnvBank_FreeScene(CEnvBank *self);         /* asks for the package "Env<course>_Free" */
int CEnvBank_TransferBank(CEnvBank *self);

#endif
