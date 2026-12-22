/* RadioData.h: what the DJ can say: his script tables, and which scripts he has used
   (src/sound/RadioData.cpp, RadioCommon.cpp, SoundIndexCheck.cpp, SoundNoOps.c). The class is
   Radio::CData; the classes of the namespace Radio are CRadio... here, since CTable, CState and the
   like exist elsewhere too. */
#ifndef RR_SOUND_RADIODATA_H
#define RR_SOUND_RADIODATA_H

#include "rr/rr_types.h"
#include "sound/SoundFiles.h"

typedef struct DiscRadioEnt RadioEnt;
typedef struct DiscRadioCond RadioCond;

enum {                          /* RadioCond.flags */
    RADIO_COND_CUTS_IN = 0x01,  /* it cuts off what is being said */
    RADIO_COND_CLEARS = 0x02,   /* it drops waiting runs that are less important */
    RADIO_COND_ALONE = 0x08,    /* nothing may be queued while it is said */
    RADIO_COND_FINISHES = 0x10  /* it cannot be cut off */
};

/* Which speakers the game asks for, six slots, -1 for any. */
typedef struct RadioOpt {
    int8_t v[6];
} RadioOpt;
RR_SIZE32(RadioOpt, 6);

typedef struct CRadioData {
    int32_t logCount;           /* the scripts said last: how many, */
    int32_t logHead;            /* the oldest, */
    int32_t logTail;            /* and where the next goes */
    const RadioEnt *log[100];
    int16_t logMax;
    uint8_t unk_19e[2];
    uint32_t *lastPlayFrame;    /* by script: the frame it was last said, 0: never, */
    int32_t *playCount;         /* and how often */
    const DiscRadioTable *tables;
    uint32_t frame;
    int32_t playingId[1];       /* the script being said */
    void *helper;               /* an object without state */
} CRadioData;
RR_SIZE32(CRadioData, 0x1b8);
RR_OFF32(CRadioData, logMax, 0x19c);
RR_OFF32(CRadioData, tables, 0x1a8);
RR_OFF32(CRadioData, helper, 0x1b4);

/* What CRadioData_SelectScript answers when there is no script. */
enum {
    RADIO_NO_TABLE  = (int)0x80000001,
    RADIO_NO_SCRIPT = (int)0x80000002,
    RADIO_NOT_DRAWN = (int)0x80000003
};

void CRadioData_Init(CRadioData *self);
void CRadioData_Fini(CRadioData *self);
int CRadioData_SetData(CRadioData *self, const void *data);
int CRadioData_ResetData(CRadioData *self);
const RadioEnt *CRadioData_GetScriptEntry(CRadioData *self, uint16_t table, int16_t sub);
const RadioCond *CRadioData_GetTableCondition(CRadioData *self, uint16_t table, int16_t cond);
int16_t CRadioData_GetSubIndex(CRadioData *self, uint16_t table, int16_t key);
int CRadioData_SelectScript(CRadioData *self, uint16_t table, int16_t cond, const RadioOpt *opt);
int CRadioData_GetFileNumbers(CRadioData *self, const RadioEnt *e, int16_t *out);
int CRadioData_GetTableNum(CRadioData *self);
int CRadioData_GetLogMax(CRadioData *self);
int CRadioData_GetQueMax(CRadioData *self);
int CRadioData_GetStreamNum(CRadioData *self);
int CRadioData_GetScriptNum(CRadioData *self, uint16_t table);
int CRadioData_GetTotalScriptNum(CRadioData *self);
int CRadioData_GetConditionNum(CRadioData *self);
int CRadioData_ClearPlayHistory(CRadioData *self);
void CRadioData_AddPlayCount(CRadioData *self, uint16_t id);
int CRadioData_SetLogMax(CRadioData *self, int16_t v);
int CRadioData_LogPlayedScript(CRadioData *self, const RadioEnt *e);
int CRadioData_IsEqualFileNo(CRadioData *self, const RadioEnt *a, const RadioEnt *b);
int CRadioData_GetTableNo(CRadioData *self, int i);
void CRadioData_Update(CRadioData *self);
int CRadioData_SetTableData(CRadioData *self, const void *data);
int CRadioData_ResetTableData(CRadioData *self);
const DiscRadioSub *CRadioData_GetTableSubHeader(CRadioData *self, uint16_t table);
int CRadioData_GetTableIndex(CRadioData *self, uint16_t table);
int CRadioData_MatchesSpeakerOptions(CRadioData *self, const RadioOpt *opt, const RadioEnt *e);
const RadioEnt *CRadioData_GetScriptEntryOverall(CRadioData *self, uint16_t i);
int CRadioData_IsAgainTimeOk(CRadioData *self, uint16_t id, uint16_t again);
void CRadioData_ClearLog(CRadioData *self);
int CRadioData_AddToLog(CRadioData *self, const RadioEnt *e);
int CRadioData_IsRecentlyPlayed(CRadioData *self, const RadioEnt *e);

/* The hooks of the condition object (SoundNoOps.c, SoundIndexCheck.cpp, NuSound.c). */
void RadioCondInit(void);
void RadioCondTerm(void);
int RadioCondRemapFileNumber(void);     /* -1 */
int RadioConditionNumber(int unused, int16_t idx);
/* Whether slot i of a script's speakers is this one. */
int RadioSpeakerMatches(int8_t speaker, uint32_t i, const struct DiscRadioEnt *p);
int SoundUnavailable(void);             /* -1 */

/* RadioCommon.cpp */
int GetPlayCh(int speaker);             /* the stream channel of a speaker */
int CheckPlayCh(void);

#endif
