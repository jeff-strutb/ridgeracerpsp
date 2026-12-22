/* RadioBank.h: the two sound banks the DJ's lines of a race come from (src/sound/RadioBank.cpp,
   Radio::CTable). */
#ifndef RR_SOUND_RADIOBANK_H
#define RR_SOUND_RADIOBANK_H

#include "rr/rr_types.h"

typedef struct CRadioTable {
    int32_t transferred;        /* banks loaded */
    int32_t djBank;             /* the DJ's, an index in g_voiceBankNames */
    int32_t raceBank;           /* the race's */
    int32_t picked;
    int32_t djBankId;           /* their slots, -1: none */
    int32_t raceBankId;
} CRadioTable;
RR_SIZE32(CRadioTable, 24);

extern const char *const g_voiceBankNames[20];

void CRadioTable_Init(CRadioTable *self);
void CRadioTable_Clear(CRadioTable *self);
int CRadioTable_RequestBanks(CRadioTable *self);
int CRadioTable_TransferBanks(CRadioTable *self);
int CRadioTable_AreBanksReady(CRadioTable *self);
int CRadioTable_ReleaseBanks(CRadioTable *self);
int CRadioTable_GetVoiceBank(CRadioTable *self, int id);
int CRadioTable_RequestBankScene(CRadioTable *self, int bank);
int CRadioTable_TransferBank(CRadioTable *self, int bank);
int CRadioTable_PickDjBank(void);
int CRadioTable_PickRaceBank(CRadioTable *self);

#endif
