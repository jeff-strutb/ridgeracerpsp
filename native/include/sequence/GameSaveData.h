/* GameSaveData.h: the saved game, saved replays, and the memory stick job that stores them. */
#ifndef SEQUENCE_GAMESAVEDATA_H
#define SEQUENCE_GAMESAVEDATA_H

#include "rr/rr_types.h"

/* ---- the stream a save is written through ---- */
typedef struct CSaveStream CSaveStream;
typedef struct CSaveDataBase CSaveDataBase;

/* One object a save stream writes and reads. */
typedef struct CSaveDataBaseVtbl {
    int (*Size)(CSaveDataBase *self);                   /* the bytes it writes */
    int (*Save)(CSaveDataBase *self, CSaveStream *s);
    int (*Load)(CSaveDataBase *self, CSaveStream *s);   /* 0, or -1 when the version is wrong */
    const char *(*GameTitle)(CSaveDataBase *self);      /* the texts of the save dialog */
    const char *(*Text1)(CSaveDataBase *self);
    const char *(*Text2)(CSaveDataBase *self);
} CSaveDataBaseVtbl;
RR_SIZE32(CSaveDataBaseVtbl, 0x18);

struct CSaveDataBase {
    const CSaveDataBaseVtbl *vt;
    int32_t version;
    uint8_t *start;             /* where in the stream the object begins */
};
RR_SIZE32(CSaveDataBase, 0xc);

/* The title of the game, in the console's language. */
const char *CSaveDataBase_GameTitle(CSaveDataBase *self);

struct CSaveStream {
    int32_t size;
    uint8_t *buf;
    uint8_t *cur;
    int32_t count;
    CSaveDataBase *items[4];
};
RR_SIZE32(CSaveStream, 0x20);

void CSaveStream_Init(CSaveStream *self);
void CSaveStream_Fini(CSaveStream *self);               /* frees the buffer */
/* Gives the stream a cleared buffer of n bytes and starts at its beginning. */
void CSaveStream_Allocate(CSaveStream *self, int n);
void CSaveStream_Free(CSaveStream *self);
void CSaveStream_AddItem(CSaveStream *self, CSaveDataBase *item);
/* The bytes the objects need, with the signature. */
int  CSaveStream_TotalSize(CSaveStream *self);
/* Writes every object after room for the signature, then the CRC-32 of what they wrote. */
void CSaveStream_WriteAll(CSaveStream *self);
/* Reads every object back. 0, or -1 when a version or the signature is wrong. */
int  CSaveStream_ReadAll(CSaveStream *self);

/* A save is little-endian on every machine. */
static inline void CSaveStream_Put8(CSaveStream *s, int v) { *s->cur++ = (uint8_t)v; }
static inline void CSaveStream_Put32(CSaveStream *s, uint32_t v)
{
    CSaveStream_Put8(s, v & 0xff);
    CSaveStream_Put8(s, v >> 8 & 0xff);
    CSaveStream_Put8(s, v >> 16 & 0xff);
    CSaveStream_Put8(s, v >> 24);
}
static inline int CSaveStream_Get8(CSaveStream *s) { return *s->cur++; }
static inline uint32_t CSaveStream_Get32(CSaveStream *s)
{
    uint32_t v = s->cur[0] | (uint32_t)s->cur[1] << 8 | (uint32_t)s->cur[2] << 16 | (uint32_t)s->cur[3] << 24;

    s->cur += 4;
    return v;
}

uint32_t Crc32(const uint8_t *p, int n);
void CopyFourBytes(uint8_t *d, const uint8_t *s);
void ToStreamByteOrder(void *p);        /* nothing to do: the stream's order is the machine's */
int  FourBytesEqual(const uint8_t *a, const uint8_t *b);

/* ---- the saved game ---- */
enum {
    SAVE_COURSES = 336,         /* a record per course and car class */
    GAME_SAVE_SIZE = 0x3f00     /* what Save writes, padded with zeros */
};

/* The file is what Save writes: a version byte (105), then these fields one by one, most of them as a
   single byte, padded with zeros to GAME_SAVE_SIZE. Its order is Save's own (useMiles comes before
   padLayout there) and must stay as it is. */
typedef struct CGameSaveData {
    CSaveDataBase base;
    int32_t raceSettingWords[2];            /* the two Rally-X high scores */
    int32_t rallyXBonus;
    int32_t courseRecord[SAVE_COURSES];     /* in thirds of a millisecond */
    int32_t lapRecord[SAVE_COURSES];
    int32_t courseRecordSectors[3][SAVE_COURSES][3];    /* per lap, course and sector */
    int32_t setOnNewGame14808;
    int32_t selectedMode;
    int32_t tourCar;
    int32_t tourCarColor;
    int32_t singleRaceCar;
    int32_t singleRaceCourse;
    int32_t singleRaceCarColor;
    int32_t timeAttackCar;
    int32_t timeAttackCourse;
    int32_t timeAttackCarColor;
    int32_t wirelessCar;
    int32_t wirelessTeam;
    int32_t wirelessCarColor;
    int32_t tourNumber;
    int32_t tourRace;
    int32_t customTourMinutes;
    int32_t tourFinishShown[48];            /* whether the menu has shown what is new */
    int32_t carUnlockShown[60];
    int32_t courseUnlockShown[28];
    int32_t distancePrizeShown[10];
    int32_t tourBgmMenuNo;
    int32_t singleRaceBgmMenuNo;
    int32_t timeAttackBgmMenuNo;
    int32_t wirelessBgmMenuNo;
    int32_t query12Answered;
    int32_t gameCompleted;
    int32_t showGhost;
    int32_t tourProgress[48];
    int32_t bonusUnlocked;
    uint32_t distanceDriven;
    int32_t gamesPlayed;
    int32_t soundVolumeCh1;                 /* the sound object's channels 1, 0 and 2, in percent */
    int32_t soundVolumeCh0;
    int32_t soundVolumeCh2;
    int32_t gamesWon;
    int32_t autoSave;
    int32_t titleMenuFlag;
    int32_t setOnNewGame15712;
    char name[8];                           /* the player's */
    int32_t padLayout;
    int32_t useMiles;
    int32_t query11Answer;
    int32_t disc;
    int32_t demo;
    int32_t createdTickHigh;                /* the save's identity: when it was made, and */
    int32_t createdTickLow;
    int32_t createdId;                      /* a random number */
    bool gameSaved;                         /* there is a saved game; not in the file */
} CGameSaveData;
RR_SIZE32(CGameSaveData, 0x3d90);
RR_OFF32(CGameSaveData, courseRecord, 0x18);
RR_OFF32(CGameSaveData, courseRecordSectors, 0xa98);
RR_OFF32(CGameSaveData, setOnNewGame14808, 0x39d8);
RR_OFF32(CGameSaveData, tourFinishShown, 0x3a18);
RR_OFF32(CGameSaveData, tourProgress, 0x3c7c);
RR_OFF32(CGameSaveData, autoSave, 0x3d58);
RR_OFF32(CGameSaveData, name, 0x3d64);
RR_OFF32(CGameSaveData, gameSaved, 0x3d8c);

extern const CSaveDataBaseVtbl g_CGameSaveDataVtbl;

void CGameSaveData_Init(CGameSaveData *self);
/* Copies the fields; both objects keep their own vtable. */
void CGameSaveData_Assign(CGameSaveData *self, const CGameSaveData *from);
int  CGameSaveData_Size(CGameSaveData *self);
int  CGameSaveData_Save(CGameSaveData *self, CSaveStream *s);
int  CGameSaveData_Load(CGameSaveData *self, CSaveStream *s);
const char *CGameSaveData_Text1(CGameSaveData *self);
const char *CGameSaveData_Text2(CGameSaveData *self);
/* Applies the button layout, the volumes and the Rally-X high scores. */
void CGameSaveData_ApplySettings(CGameSaveData *self);
void CGameSaveData_UnlockAll(CGameSaveData *self);
void CGameSaveData_InitNewGame(CGameSaveData *self);
void CGameSaveData_SetName(CGameSaveData *self, const char *name);      /* seven characters */

extern CGameSaveData g_gameSaveData;        /* the game's state */
extern CGameSaveData g_savedGameCopy;       /* what was last saved or loaded */
/* The decomp's g_autoSave, g_savedOption120 and g_gameSaved are g_gameSaveData.autoSave,
   .titleMenuFlag and .gameSaved. */

/* Whether the state differs from the last save or load; 0 while there is no saved game. */
int HasUnsavedChanges(void);

/* ---- a saved replay or ghost ---- */
/* A version byte (104), the size in 4 bytes, the data. */
typedef struct CReplaySaveData {
    CSaveDataBase base;
    uint8_t *data;              /* what SaveRaceSetupAndGhosts wrote (sequence/RaceSetup.h) */
    int32_t size;
    int32_t unused20;
} CReplaySaveData;
RR_SIZE32(CReplaySaveData, 0x18);

extern const CSaveDataBaseVtbl g_CReplaySaveDataVtbl;
extern CReplaySaveData g_replaySaveData;

int  CReplaySaveData_Size(CReplaySaveData *self);
int  CReplaySaveData_Save(CReplaySaveData *self, CSaveStream *s);
int  CReplaySaveData_Load(CReplaySaveData *self, CSaveStream *s);
const char *CReplaySaveData_Text1(CReplaySaveData *self);
const char *CReplaySaveData_Text2(CReplaySaveData *self);

/* ---- the memory stick ---- */
/* Every request is a Start call, then a Step call each frame until it returns 1. */
typedef struct MemoryStick {
    int32_t result;             /* 0 done, 1 cancelled, below 0 an error */
    bool noStick;
    bool full;
    bool missing;               /* there is no such save */
    bool broken;
    CSaveStream *stream;
    CGameSaveData *game;
    CReplaySaveData *replay;
    uint8_t *replayData;
    int32_t replaySize;
    const char *replayText;
    int32_t loadedSize;
} MemoryStick;
RR_SIZE32(MemoryStick, 0x24);

extern MemoryStick g_memoryStick;

int  MemoryStick_Succeeded(MemoryStick *self);
int  MemoryStick_WasCancelled(MemoryStick *self);
/* Saves and loads the game: automatic, or letting the player confirm. */
void MemoryStick_StartSave(MemoryStick *self, bool automatic);
int  MemoryStick_StepSave(MemoryStick *self);
void MemoryStick_StartLoad(MemoryStick *self, bool automatic);
int  MemoryStick_StepLoad(MemoryStick *self);
/* Saves and loads a replay (replayData, replaySize, replayText) in one of 99 slots. */
void MemoryStick_StartReplaySave(MemoryStick *self);
int  MemoryStick_StepReplaySave(MemoryStick *self);
void MemoryStick_StartReplayLoad(MemoryStick *self);
int  MemoryStick_StepReplayLoad(MemoryStick *self);
/* The ghost of a course. */
void MemoryStick_StartGhostSave(MemoryStick *self, int slot);
int  MemoryStick_StepGhostSave(MemoryStick *self);
void MemoryStick_StartGhostLoad(MemoryStick *self, int slot);
int  MemoryStick_StepGhostLoad(MemoryStick *self);
void MemoryStick_StartFreeSpaceQuery(MemoryStick *self);
int  MemoryStick_StepFreeSpaceQuery(MemoryStick *self);
/* Reads the saved game back to see whether it is still this game's own. */
void MemoryStick_StartVerify(MemoryStick *self);
int  MemoryStick_StepVerify(MemoryStick *self);

/* ---- texts, by language ---- */
extern const char *const g_gameTitleText[7] RR_DATA(0x1d1654);
extern const char *const g_saveTitleText[7] RR_DATA(0x1d1670);
extern const char *const g_replayTitleText[7] RR_DATA(0x1d168c);
extern const char *const g_replaySavedataTitleText[7] RR_DATA(0x1d16a8);
extern const char *const g_saveDetailText[7] RR_DATA(0x1d16c4);
/* The names a new game picks from. */
extern const char g_defaultPlayerNames[10][8] RR_DATA(0x1d16e0);

/* Makes the saved game, its copy and the replay (the original's static constructor); call it once before
   the main loop starts. */
void GameSaveData_InitStatics(void);

#endif
