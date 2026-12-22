/* RadioState.h: saying one run of scripts, file after file (src/sound/RadioState.cpp,
   Radio::CState). */
#ifndef RR_SOUND_RADIOSTATE_H
#define RR_SOUND_RADIOSTATE_H

#include "sound/RadioQue.h"
#include "sound/RadioStream.h"

/* CRadioState.step */
enum {
    RADIO_STEP_BEGIN, RADIO_STEP_CHANNEL, RADIO_STEP_NEXT_CHANNEL, RADIO_STEP_PREPARE, RADIO_STEP_NEXT_FILE,
    RADIO_STEP_WAIT_READY, RADIO_STEP_START, RADIO_STEP_PREPARE_NEXT, RADIO_STEP_WAIT_END,
    RADIO_STEP_WAIT_BLANK, RADIO_STEP_ADVANCE, RADIO_STEP_NEXT_SCRIPT, RADIO_STEP_PAUSED, RADIO_STEP_ERROR
};

typedef struct CRadioState {
    int32_t firstCh;            /* the stream channel of the first player, */
    int32_t secondCh;           /* and of the second, -1: none */
    int32_t channel;            /* the one that plays, -1: none */
    CRadioStream *cur;          /* the player in use */
    CRadioStream *next;         /* the one that prepares the next file */
    CRadioStream *streams[2];
    int32_t curIndex;
    int32_t otherIndex;
    int32_t playing;
    int32_t step;               /* RADIO_STEP_* */
    int32_t savedStep;          /* while paused */
    int32_t fileIndex;          /* the script's file */
    int32_t scriptIndex;        /* the run's script */
    uint16_t scriptCount;
    int32_t blankLeft;
    RadioItem items[8];         /* the run; items[0].ent NULL: none */
    int32_t retries;
    int32_t stopAfter;          /* stop when this script is said */
    int32_t readyWait;
    int32_t endWait;
} CRadioState;
RR_SIZE32(CRadioState, 240);
RR_OFF32(CRadioState, scriptCount, 56);
RR_OFF32(CRadioState, items, 64);
RR_OFF32(CRadioState, retries, 224);

extern int32_t g_radioReadyWait;

void CRadioState_Init(CRadioState *self);
void CRadioState_Fini(CRadioState *self);
int CRadioState_Initialize(CRadioState *self, int ch, int ch2);
int16_t CRadioState_GetCurrentFile(CRadioState *self);
int CRadioState_GetCurrentTable(CRadioState *self);
int CRadioState_GetCurrentScript(CRadioState *self);
int CRadioState_GetScriptId(CRadioState *self);
int CRadioState_GetCondition(CRadioState *self);
int CRadioState_IsPlayingScript(CRadioState *self, uint16_t id);
int CRadioState_WillUseChannel(CRadioState *self, int ch);
int CRadioState_CanQueue(CRadioState *self);
int CRadioState_CanBeCut(CRadioState *self);
int CRadioState_IsIdle(CRadioState *self);
int CRadioState_IsEmpty(CRadioState *self);
void CRadioState_TakeNode(CRadioState *self, const RadioNode *n, uint16_t num, int ch);
void CRadioState_Stop(CRadioState *self);
void CRadioState_ReserveStop(CRadioState *self);
int CRadioState_PauseOn(CRadioState *self);
int CRadioState_PauseOff(CRadioState *self);
void CRadioState_Update(CRadioState *self);
void CRadioState_StepIdle(CRadioState *self);
void CRadioState_StepBegin(CRadioState *self);
void CRadioState_StepSetChannel(CRadioState *self);
void CRadioState_StepSetNextChannel(CRadioState *self);
void CRadioState_StepPrepareFile(CRadioState *self);
void CRadioState_StepNextFile(CRadioState *self);
void CRadioState_StepSwapStreams(CRadioState *self);
void CRadioState_StepWaitReady(CRadioState *self);
void CRadioState_StepStart(CRadioState *self);
void CRadioState_StepPrepareNext(CRadioState *self);
void CRadioState_StepWaitEnd(CRadioState *self);
void CRadioState_StepWaitBlank(CRadioState *self);
void CRadioState_StepAdvance(CRadioState *self);
void CRadioState_StepNextScript(CRadioState *self);
void CRadioState_StepPaused(CRadioState *self);
void CRadioState_StepError(CRadioState *self);
void CRadioState_Clear(CRadioState *self);
int CRadioState_GetFileCount(CRadioState *self);
int16_t CRadioState_GetNextFile(CRadioState *self);
int CRadioState_GetNextChannel(CRadioState *self);

#endif
