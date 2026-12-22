/* GameSaveData.c: the saved game and saved replays, and the memory stick requests.

   The game's settings, records and progress live in one object, g_gameSaveData, which writes itself
   into a stream of bytes and reads itself back; a replay or a ghost is written the same way. The
   stream signs what its objects wrote with a CRC-32. A file is byte for byte what the original
   wrote, so the saves of one are read by the other. */
#include <stdio.h>
#include <stdlib.h>

#include "sequence/GameSaveData.h"
#include "sequence/RallyX.h"
#include "sequence/ScreenManager.h"
#include "sequence/SequenceManager.h"
#include "sound/Sound.h"
#include "system/CustomController.h"
#include "system/GameModeJob.h"
#include "system/Language.h"
#include "system/LoadJob.h"
#include "system/SaveData.h"

CGameSaveData g_gameSaveData;
CGameSaveData g_savedGameCopy;
MemoryStick g_memoryStick;
CReplaySaveData g_replaySaveData;

enum {
    GAME_STREAM_SIZE = 0x4000,
    REPLAY_STREAM_SIZE = 0x80000,
    GAME_SAVE_VERSION = 105,
    REPLAY_SAVE_VERSION = 104,
    SLOT_GAME = 0,
    SLOT_REPLAY = 100,          /* 99 of them */
    SLOT_REPLAY_COUNT = 99,
    SLOT_GHOST = 200            /* one per course */
};

/* ---- the stream ---- */
/* @from 0x01908c */
uint32_t Crc32(const uint8_t *p, int n)
{
    uint32_t table[256];
    uint32_t crc = 0xffffffff;

    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;

        for (int j = 0; j < 8; j++)
            c = c & 1 ? (c >> 1) ^ 0xedb88320 : c >> 1;
        table[i] = c;
    }
    while (--n >= 0)
        crc = (crc >> 8) ^ table[(crc & 0xff) ^ *p++];
    return ~crc;
}

/* @from 0x019128 */
void CopyFourBytes(uint8_t *d, const uint8_t *s)
{
    memcpy(d, s, 4);
}

/* @from 0x019150 */
void ToStreamByteOrder(void *p)
{
    (void)p;
}

/* @from 0x019158 */
int FourBytesEqual(const uint8_t *a, const uint8_t *b)
{
    return memcmp(a, b, 4) == 0;
}

void CSaveStream_Init(CSaveStream *self)
{
    memset(self, 0, sizeof *self);
}

void CSaveStream_Fini(CSaveStream *self)
{
    CSaveStream_Free(self);
}

/* @from 0x0191c4 */
void CSaveStream_Allocate(CSaveStream *self, int n)
{
    self->size = n;
    self->buf = calloc(1, (size_t)n);
    if (!self->buf) {
        fprintf(stderr, "out of memory (%d bytes)\n", n);
        abort();
    }
    self->cur = self->buf;
}

/* @from 0x019228 */
void CSaveStream_Free(CSaveStream *self)
{
    free(self->buf);
    self->buf = NULL;
}

/* @from 0x019264 */
void CSaveStream_AddItem(CSaveStream *self, CSaveDataBase *item)
{
    self->items[self->count++] = item;
}

/* @from 0x019280 */
int CSaveStream_TotalSize(CSaveStream *self)
{
    int n = 4;

    for (int i = 0; i < self->count; i++)
        n += self->items[i]->vt->Size(self->items[i]);
    return n;
}

/* @from 0x0192f8 */
void CSaveStream_WriteAll(CSaveStream *self)
{
    uint8_t *sig = self->cur;
    uint8_t *body = sig + 4;
    uint32_t crc;

    self->cur = body;
    for (int i = 0; i < self->count; i++)
        self->items[i]->vt->Save(self->items[i], self);
    crc = Crc32(body, (int)(self->cur - body));
    ToStreamByteOrder(&crc);
    CopyFourBytes(sig, (const uint8_t *)&crc);
}

/* @from 0x0193a8 */
int CSaveStream_ReadAll(CSaveStream *self)
{
    uint8_t *sig = self->cur;
    uint8_t *body = sig + 4;
    uint32_t crc;

    self->cur = body;
    for (int i = 0; i < self->count; i++)
        if (self->items[i]->vt->Load(self->items[i], self)) {
            fprintf(stderr, "DataVersion Error!\n");
            return -1;
        }
    crc = Crc32(body, (int)(self->cur - body));
    ToStreamByteOrder(&crc);
    if (FourBytesEqual((const uint8_t *)&crc, sig))
        return 0;
    fprintf(stderr, "WholeSignature Error!\n");
    return -1;
}

/* @from 0x019494 */
const char *CSaveDataBase_GameTitle(CSaveDataBase *self)
{
    (void)self;
    return g_gameTitleText[GetLanguage()];
}

/* @from 0x0194c4
   Everything is compared, also what the file does not hold. */
int HasUnsavedChanges(void)
{
    if (!g_gameSaveData.autoSave)
        return 0;
    return memcmp(&g_gameSaveData, &g_savedGameCopy, sizeof g_gameSaveData) != 0;
}

/* ---- the saved game ---- */
#define SELF(T, f) ((T (*)(CSaveDataBase *))(f))
#define STREAM(f)  ((int (*)(CSaveDataBase *, CSaveStream *))(f))

const CSaveDataBaseVtbl g_CGameSaveDataVtbl = {
    SELF(int, CGameSaveData_Size), STREAM(CGameSaveData_Save), STREAM(CGameSaveData_Load),
    CSaveDataBase_GameTitle, SELF(const char *, CGameSaveData_Text1), SELF(const char *, CGameSaveData_Text2)
};

/* @from 0x01957c 0x01958c */
void CGameSaveData_Init(CGameSaveData *self)
{
    memset(self, 0, sizeof *self);
    self->base.vt = &g_CGameSaveDataVtbl;
}

/* @from 0x01be44
   Padding and all, for HasUnsavedChanges. */
void CGameSaveData_Assign(CGameSaveData *self, const CGameSaveData *from)
{
    const CSaveDataBaseVtbl *vt = self->base.vt;

    memmove(self, from, sizeof *self);
    self->base.vt = vt;
}

/* @from 0x01c1dc */
int CGameSaveData_Size(CGameSaveData *self)
{
    (void)self;
    return GAME_SAVE_SIZE;
}

/* @from 0x01951c */
const char *CGameSaveData_Text1(CGameSaveData *self)
{
    (void)self;
    return g_saveTitleText[GetLanguage()];
}

/* @from 0x01954c */
const char *CGameSaveData_Text2(CGameSaveData *self)
{
    (void)self;
    return g_saveDetailText[GetLanguage()];
}

/* @from 0x01959c */
void CGameSaveData_ApplySettings(CGameSaveData *self)
{
    CCustomController_SetAllAssignments(&g_pad[0], self->padLayout - 1);
    CSound_SetVolumePercent(&g_sound, 1, self->soundVolumeCh1);
    CSound_SetVolumePercent(&g_sound, 0, self->soundVolumeCh0);
    CSound_SetVolumePercent(&g_sound, 2, self->soundVolumeCh2);
    g_rallyXHighScores[0] = self->raceSettingWords[0];
    g_rallyXHighScores[1] = self->raceSettingWords[1];
}

static void set_all(int32_t *v, int count, int32_t value)
{
    for (int i = 0; i < count; i++)
        v[i] = value;
}

/* @from 0x019628 */
void CGameSaveData_UnlockAll(CGameSaveData *self)
{
    self->bonusUnlocked = 1;
    self->gameCompleted = 1;
    self->query12Answered = 1;
    set_all(self->tourFinishShown, RR_COUNT(self->tourFinishShown), 1);
    set_all(self->carUnlockShown, RR_COUNT(self->carUnlockShown), 1);
    set_all(self->courseUnlockShown, RR_COUNT(self->courseUnlockShown), 1);
    set_all(self->distancePrizeShown, RR_COUNT(self->distancePrizeShown), 1);
    set_all(self->tourProgress, RR_COUNT(self->tourProgress), 10);
}

/* The game mode job's random numbers. */
static uint32_t next_random(void)
{
    return g_gameModeJob.seed = g_gameModeJob.seed * 0x19660d + 0x3c6ef35f;
}

/* @from 0x0196cc
   Default settings and records, three cars and six courses open, one of ten names, miles for the
   American game, and the time with a random number as the save's identity. */
void CGameSaveData_InitNewGame(CGameSaveData *self)
{
    self->rallyXBonus = 0;
    self->raceSettingWords[0] = 20000;
    self->raceSettingWords[1] = 2000;
    set_all(self->courseRecord, SAVE_COURSES, 0x525d7d);        /* 29'59"999 */
    set_all(self->lapRecord, SAVE_COURSES, 0x1b747f);           /*  9'59"999 */
    set_all(&self->courseRecordSectors[0][0][0], 3 * SAVE_COURSES * 3, 0x7fffffff);
    self->setOnNewGame14808 = 1;
    self->selectedMode = 1;
    self->tourCar = 1;
    self->tourCarColor = 1;
    self->singleRaceCar = 1;
    self->singleRaceCourse = 1;
    self->singleRaceCarColor = 1;
    self->timeAttackCar = 1;
    self->timeAttackCourse = 1;
    self->timeAttackCarColor = 1;
    self->wirelessCar = 1;
    self->wirelessTeam = 1;
    self->wirelessCarColor = 1;
    self->tourNumber = 1;
    self->tourRace = 1;
    self->customTourMinutes = 0;
    set_all(self->tourFinishShown, RR_COUNT(self->tourFinishShown), 0);
    set_all(self->carUnlockShown, RR_COUNT(self->carUnlockShown), 0);
    set_all(self->courseUnlockShown, RR_COUNT(self->courseUnlockShown), 0);
    set_all(self->distancePrizeShown, RR_COUNT(self->distancePrizeShown), 0);
    self->tourBgmMenuNo = 1;
    self->singleRaceBgmMenuNo = 1;
    self->timeAttackBgmMenuNo = 1;
    self->wirelessBgmMenuNo = 1;
    self->query12Answered = 0;
    self->gameCompleted = 0;
    self->showGhost = 1;
    set_all(self->tourProgress, RR_COUNT(self->tourProgress), 0);
    self->bonusUnlocked = 0;
    self->distanceDriven = 0;
    self->gamesPlayed = 0;
    self->soundVolumeCh1 = 100;
    self->soundVolumeCh0 = 100;
    self->soundVolumeCh2 = 100;
    self->gamesWon = 0;
    self->autoSave = 0;
    self->titleMenuFlag = 1;
    self->setOnNewGame15712 = 1;
    CGameSaveData_SetName(self, g_defaultPlayerNames[next_random() % 10]);
    self->useMiles = GetLanguage() == 6;
    self->padLayout = 1;
    self->query11Answer = 0;
    self->disc = 1;
    self->demo = 1;
    for (int i = 1; i <= 11; i += 2)
        self->courseUnlockShown[i] = 1;
    for (int i = 1; i <= 3; i++)
        self->carUnlockShown[i] = 1;

    uint64_t tick = os_rtc_tick();
    self->createdTickHigh = (int32_t)(uint32_t)(tick >> 32);
    self->createdTickLow = (int32_t)(uint32_t)tick;
    self->gameSaved = false;
    self->createdId = (int32_t)next_random();
}

/* @from 0x019994 */
void CGameSaveData_SetName(CGameSaveData *self, const char *name)
{
    memcpy(self->name, name, 7);
    self->name[7] = 0;
}

/* The order of the file after the version byte, and how each field is written: as one byte, as four,
   or as the text it is. */
typedef struct SavedField {
    uint16_t offset;
    uint16_t count;
    uint8_t form;
} SavedField;
enum { AS_BYTE, AS_WORD, AS_TEXT, AS_RECORDS };
#define FIELD(f, form)      { offsetof(CGameSaveData, f), sizeof(((CGameSaveData *)0)->f) / 4, form }

static const SavedField s_savedFields[] = {
    FIELD(raceSettingWords, AS_WORD),
    FIELD(rallyXBonus, AS_BYTE),
    { 0, 0, AS_RECORDS },                       /* the course's record, then the lap's, course by course */
    FIELD(courseRecordSectors, AS_WORD),
    FIELD(setOnNewGame14808, AS_BYTE),
    FIELD(selectedMode, AS_BYTE),
    FIELD(tourCar, AS_BYTE),
    FIELD(tourCarColor, AS_BYTE),
    FIELD(singleRaceCar, AS_BYTE),
    FIELD(singleRaceCourse, AS_BYTE),
    FIELD(singleRaceCarColor, AS_BYTE),
    FIELD(timeAttackCar, AS_BYTE),
    FIELD(timeAttackCourse, AS_BYTE),
    FIELD(timeAttackCarColor, AS_BYTE),
    FIELD(wirelessCar, AS_BYTE),
    FIELD(wirelessTeam, AS_BYTE),
    FIELD(wirelessCarColor, AS_BYTE),
    FIELD(tourNumber, AS_BYTE),
    FIELD(tourRace, AS_BYTE),
    FIELD(customTourMinutes, AS_WORD),
    FIELD(tourFinishShown, AS_BYTE),
    FIELD(carUnlockShown, AS_BYTE),
    FIELD(courseUnlockShown, AS_BYTE),
    FIELD(distancePrizeShown, AS_BYTE),
    FIELD(tourBgmMenuNo, AS_BYTE),
    FIELD(singleRaceBgmMenuNo, AS_BYTE),
    FIELD(timeAttackBgmMenuNo, AS_BYTE),
    FIELD(wirelessBgmMenuNo, AS_BYTE),
    FIELD(query12Answered, AS_BYTE),
    FIELD(gameCompleted, AS_BYTE),
    FIELD(showGhost, AS_BYTE),
    FIELD(tourProgress, AS_BYTE),
    FIELD(bonusUnlocked, AS_BYTE),
    FIELD(distanceDriven, AS_WORD),
    FIELD(gamesPlayed, AS_WORD),
    FIELD(soundVolumeCh1, AS_BYTE),
    FIELD(soundVolumeCh0, AS_BYTE),
    FIELD(soundVolumeCh2, AS_BYTE),
    FIELD(gamesWon, AS_WORD),
    FIELD(autoSave, AS_BYTE),
    FIELD(titleMenuFlag, AS_BYTE),
    FIELD(setOnNewGame15712, AS_BYTE),
    { offsetof(CGameSaveData, name), 8, AS_TEXT },
    FIELD(useMiles, AS_BYTE),
    FIELD(padLayout, AS_BYTE),
    FIELD(query11Answer, AS_BYTE),
    FIELD(disc, AS_BYTE),
    FIELD(demo, AS_BYTE),
    FIELD(createdTickHigh, AS_WORD),
    FIELD(createdTickLow, AS_WORD),
    FIELD(createdId, AS_WORD),
};

/* @from 0x0199c0 */
int CGameSaveData_Save(CGameSaveData *self, CSaveStream *s)
{
    self->base.start = s->cur;
    self->base.version = GAME_SAVE_VERSION;
    CSaveStream_Put8(s, GAME_SAVE_VERSION);
    for (int f = 0; f < RR_COUNT(s_savedFields); f++) {
        const SavedField *d = &s_savedFields[f];
        const void *field = (const uint8_t *)self + d->offset;
        const int32_t *v = field;
        const char *text = field;

        switch (d->form) {
        case AS_BYTE:
            for (int i = 0; i < d->count; i++)
                CSaveStream_Put8(s, v[i]);
            break;
        case AS_WORD:
            for (int i = 0; i < d->count; i++)
                CSaveStream_Put32(s, (uint32_t)v[i]);
            break;
        case AS_TEXT:
            for (int i = 0; i < d->count; i++)
                CSaveStream_Put8(s, text[i]);
            break;
        case AS_RECORDS:
            for (int i = 0; i < SAVE_COURSES; i++) {
                CSaveStream_Put32(s, (uint32_t)self->courseRecord[i]);
                CSaveStream_Put32(s, (uint32_t)self->lapRecord[i]);
            }
            break;
        }
    }
    while (s->cur < self->base.start + GAME_SAVE_SIZE)
        CSaveStream_Put8(s, 0);
    return 0;
}

/* @from 0x019e7c
   A custom tour does not outlast the game's end, and the American game always shows miles. */
int CGameSaveData_Load(CGameSaveData *self, CSaveStream *s)
{
    self->base.start = s->cur;
    self->base.version = CSaveStream_Get8(s);
    if (self->base.version != GAME_SAVE_VERSION)
        return -1;
    for (int f = 0; f < RR_COUNT(s_savedFields); f++) {
        const SavedField *d = &s_savedFields[f];
        void *field = (uint8_t *)self + d->offset;
        int32_t *v = field;
        char *text = field;

        switch (d->form) {
        case AS_BYTE:
            for (int i = 0; i < d->count; i++)
                v[i] = CSaveStream_Get8(s);
            break;
        case AS_WORD:
            for (int i = 0; i < d->count; i++)
                v[i] = (int32_t)CSaveStream_Get32(s);
            break;
        case AS_TEXT:
            for (int i = 0; i < d->count; i++)
                text[i] = (char)CSaveStream_Get8(s);
            break;
        case AS_RECORDS:
            for (int i = 0; i < SAVE_COURSES; i++) {
                self->courseRecord[i] = (int32_t)CSaveStream_Get32(s);
                self->lapRecord[i] = (int32_t)CSaveStream_Get32(s);
            }
            break;
        }
    }
    s->cur = self->base.start + GAME_SAVE_SIZE;
    self->customTourMinutes = 0;
    self->useMiles = GetLanguage() == 6;
    return 0;
}

/* ---- a saved replay ---- */
const CSaveDataBaseVtbl g_CReplaySaveDataVtbl = {
    SELF(int, CReplaySaveData_Size), STREAM(CReplaySaveData_Save), STREAM(CReplaySaveData_Load),
    CSaveDataBase_GameTitle, SELF(const char *, CReplaySaveData_Text1), SELF(const char *, CReplaySaveData_Text2)
};

/* @from 0x01a758 */
const char *CReplaySaveData_Text1(CReplaySaveData *self)
{
    (void)self;
    return g_replayTitleText[GetLanguage()];
}

/* @from 0x01a788 */
const char *CReplaySaveData_Text2(CReplaySaveData *self)
{
    (void)self;
    return g_saveDetailText[GetLanguage()];
}

/* @from 0x01a7b8 */
int CReplaySaveData_Size(CReplaySaveData *self)
{
    return self->size + 5;
}

/* @from 0x01a7c4 */
int CReplaySaveData_Save(CReplaySaveData *self, CSaveStream *s)
{
    self->base.start = s->cur;
    CSaveStream_Put8(s, REPLAY_SAVE_VERSION);
    CSaveStream_Put32(s, (uint32_t)self->size);
    memcpy(s->cur, self->data, (size_t)self->size);
    s->cur += self->size;
    return 0;
}

/* @from 0x01a840
   size is the room at data before, and the replay's size after. A size that cannot be is refused
   like a wrong version; the original trusted it. */
int CReplaySaveData_Load(CReplaySaveData *self, CSaveStream *s)
{
    int32_t room = self->size, size;

    self->base.start = s->cur;
    self->base.version = CSaveStream_Get8(s);
    if (self->base.version != REPLAY_SAVE_VERSION)
        return -1;
    size = (int32_t)CSaveStream_Get32(s);
    if (size < 0 || size > room || size > s->buf + s->size - s->cur)
        return -1;
    self->size = size;
    memcpy(self->data, s->cur, (size_t)size);
    s->cur += size;
    return 0;
}

/* ---- the memory stick ---- */
/* @from 0x01a900 */
int MemoryStick_Succeeded(MemoryStick *self)
{
    return self->result == OS_SAVE_OK;
}

/* @from 0x01a90c */
int MemoryStick_WasCancelled(MemoryStick *self)
{
    return self->result == OS_SAVE_CANCELLED;
}

static void *new_object(size_t size)
{
    void *p = calloc(1, size);

    if (!p) {
        fprintf(stderr, "out of memory (%zu bytes)\n", size);
        abort();
    }
    return p;
}

static CSaveStream *new_stream(int size, CSaveDataBase *item)
{
    CSaveStream *s = new_object(sizeof *s);

    CSaveStream_Init(s);
    CSaveStream_Allocate(s, size);
    CSaveStream_AddItem(s, item);
    return s;
}

static void delete_stream(MemoryStick *self)
{
    CSaveStream_Fini(self->stream);
    free(self->stream);
    self->stream = NULL;
}

/* Starts a request that writes an object: the stream with it, and the request's data. */
static void begin_write(MemoryStick *self, int size, CSaveDataBase *item)
{
    self->stream = new_stream(size, item);
    CSaveStream_WriteAll(self->stream);
    CSaveData_InitRequest(&g_saveData);
    CSaveData_SetDataBuffer(&g_saveData, self->stream->buf, size, CSaveStream_TotalSize(self->stream));
}

/* Starts a request that reads an object. No pictures: the dialog takes them from the save. */
static void begin_read(MemoryStick *self, int size, CSaveDataBase *item, const char *title, const char *saveTitle,
                       const char *detail)
{
    self->stream = new_stream(size, item);
    CSaveData_InitRequest(&g_saveData);
    CSaveData_SetDataBuffer(&g_saveData, self->stream->buf, size, size);
    CSaveData_SetTitles(&g_saveData, title, saveTitle, detail);
    CSaveData_SetIcon0(&g_saveData, NULL, 0);
    CSaveData_SetIcon1(&g_saveData, NULL, 0);
    CSaveData_SetPic1(&g_saveData, NULL, 0);
}

/* Runs the dialog for a frame; 1 when it has closed, with its result. */
static int step_dialog(MemoryStick *self)
{
    if (!CSaveData_UpdateDialog(&g_saveData))
        return 0;
    OnDialogClosed();
    self->noStick = false;
    self->full = false;
    self->missing = false;
    self->broken = false;
    self->result = g_saveData.result;
    return 1;
}

/* The outcome of a save. */
static void note_save_result(MemoryStick *self)
{
    switch ((uint32_t)self->result) {
    case 0x80110381:
    case 0x80110382:
        self->noStick = true;
        break;
    case 0x80110383:
        self->full = true;
        break;
    }
}

/* The outcome of a load; only the replays call data the console found damaged broken. */
static void note_load_result(MemoryStick *self, bool replay)
{
    switch ((uint32_t)self->result) {
    case 0x80110301:
    case 0x80110302:
        self->noStick = true;
        break;
    case 0x80110306:
        if (replay)
            self->broken = true;
        break;
    case 0x80110307:
        self->missing = true;
        break;
    }
}

static void note_broken(MemoryStick *self)
{
    self->broken = true;
    self->result = OS_SAVE_LOAD_BROKEN;
}

static int file_size(const char *name, const char *package)
{
    return g_fileTable[FindFileIndex(name, AddLanguageSuffix(package))].size;
}

/* @from 0x01a91c
   The save shows the player's name and how far they drove, in miles or in kilometres. */
void MemoryStick_StartSave(MemoryStick *self, bool automatic)
{
    CGameSaveData *g = &g_gameSaveData;
    char detail[1024];

    if (GetLanguage() == 6)
        snprintf(detail, sizeof detail, g_saveDetailText[GetLanguage()], g->name, rr_f2i(g->distanceDriven / 1609.34f));
    else
        snprintf(detail, sizeof detail, g_saveDetailText[GetLanguage()], g->name, (int)(g->distanceDriven / 1000));
    begin_write(self, GAME_STREAM_SIZE, &g->base);
    CSaveData_SetTitles(&g_saveData, CSaveDataBase_GameTitle(&g->base), CGameSaveData_Text1(g), detail);
    CSaveData_SetIcon0(&g_saveData, CPackage_FindFile(&g_menuPackage, "Icon0"), file_size("Icon0", "MainMenuSwg"));
    CSaveData_SetIcon1(&g_saveData, CPackage_FindFile(&g_menuPackage, "Icon1"), file_size("Icon1", "MainMenuSwg"));
    CSaveData_SetPic1(&g_saveData, CPackage_FindFile(&g_menuPackage, "Pic"), file_size("Pic", "MainMenuSwg"));
    CSaveData_ClearSnd0(&g_saveData);
    if (automatic)
        CSaveData_PrepareAutoSave(&g_saveData, SLOT_GAME);
    else
        CSaveData_PrepareSave(&g_saveData, SLOT_GAME);
    CSaveData_StartDialog(&g_saveData);
}

/* @from 0x01abf4 */
int MemoryStick_StepSave(MemoryStick *self)
{
    if (!step_dialog(self))
        return 0;
    note_save_result(self);
    if (MemoryStick_Succeeded(self)) {
        g_gameSaveData.gameSaved = true;
        CGameSaveData_Assign(&g_savedGameCopy, &g_gameSaveData);
        ClearStickInserted();
    }
    delete_stream(self);
    return 1;
}

/* Starts reading the saved game into an object of its own. */
static void begin_game_read(MemoryStick *self)
{
    CGameSaveData *g = &g_gameSaveData;

    self->game = new_object(sizeof *self->game);
    CGameSaveData_Init(self->game);
    begin_read(self, GAME_STREAM_SIZE, &self->game->base, CSaveDataBase_GameTitle(&g->base), CGameSaveData_Text1(g),
               CGameSaveData_Text2(g));
}

static void end_game_read(MemoryStick *self)
{
    free(self->game);
    self->game = NULL;
    delete_stream(self);
}

/* @from 0x01ad04 */
void MemoryStick_StartLoad(MemoryStick *self, bool automatic)
{
    begin_game_read(self);
    if (automatic)
        CSaveData_PrepareAutoLoad(&g_saveData, SLOT_GAME);
    else
        CSaveData_PrepareLoad(&g_saveData, SLOT_GAME);
    CSaveData_StartDialog(&g_saveData);
}

/* @from 0x01ae50 */
int MemoryStick_StepLoad(MemoryStick *self)
{
    if (!step_dialog(self))
        return 0;
    note_load_result(self, false);
    if (MemoryStick_Succeeded(self)) {
        if (!CSaveStream_ReadAll(self->stream)) {
            CGameSaveData_Assign(&g_gameSaveData, self->game);
            g_gameSaveData.gameSaved = true;
            CGameSaveData_Assign(&g_savedGameCopy, &g_gameSaveData);
            CGameSaveData_ApplySettings(&g_gameSaveData);
            ClearStickInserted();
        } else {
            note_broken(self);
        }
    }
    end_game_read(self);
    return 1;
}

/* Starts writing the replay or ghost the request names, with the pictures of the result menu. */
static void begin_replay_write(MemoryStick *self, const char *saveTitle, const char *icon0, const char *icon1)
{
    CReplaySaveData *r = &g_replaySaveData;

    r->data = self->replayData;
    r->size = self->replaySize;
    begin_write(self, REPLAY_STREAM_SIZE, &r->base);
    CSaveData_SetTitles(&g_saveData, CSaveDataBase_GameTitle(&r->base), saveTitle, self->replayText);
    CSaveData_SetIcon0(&g_saveData, CSequence_FindNamedData(&g_sequence, icon0), file_size(icon0, "ResultMenu"));
    CSaveData_SetIcon1(&g_saveData, CSequence_FindNamedData(&g_sequence, icon1), file_size(icon1, "ResultMenu"));
    CSaveData_SetPic1(&g_saveData, CSequence_FindNamedData(&g_sequence, "Pic"), file_size("Pic", "ResultMenu"));
}

static int step_replay_write(MemoryStick *self)
{
    if (!step_dialog(self))
        return 0;
    note_save_result(self);
    delete_stream(self);
    return 1;
}

/* @from 0x01afa8 */
void MemoryStick_StartReplaySave(MemoryStick *self)
{
    begin_replay_write(self, CReplaySaveData_Text1(&g_replaySaveData), "RIcon0", "RIcon1");
    CSaveData_ClearSnd0(&g_saveData);
    CSaveData_PrepareSaveList(&g_saveData, SLOT_REPLAY, SLOT_REPLAY_COUNT);
    CSaveData_StartDialog(&g_saveData);
}

/* @from 0x01b1ac */
int MemoryStick_StepReplaySave(MemoryStick *self)
{
    return step_replay_write(self);
}

/* Starts reading a replay or ghost into replayData. */
static void begin_replay_read(MemoryStick *self, const char *saveTitle)
{
    CReplaySaveData *r = &g_replaySaveData;

    self->replay = new_object(sizeof *self->replay);
    self->replay->base.vt = &g_CReplaySaveDataVtbl;
    self->replay->data = self->replayData;
    self->replay->size = self->replaySize;
    begin_read(self, REPLAY_STREAM_SIZE, &self->replay->base, CSaveDataBase_GameTitle(&r->base), saveTitle,
               CReplaySaveData_Text2(r));
}

static int step_replay_read(MemoryStick *self)
{
    if (!step_dialog(self))
        return 0;
    note_load_result(self, true);
    if (MemoryStick_Succeeded(self)) {
        if (!CSaveStream_ReadAll(self->stream))
            self->loadedSize = self->replay->size;
        else
            note_broken(self);
    }
    free(self->replay);
    self->replay = NULL;
    delete_stream(self);
    return 1;
}

/* @from 0x01b284 */
void MemoryStick_StartReplayLoad(MemoryStick *self)
{
    begin_replay_read(self, CReplaySaveData_Text1(&g_replaySaveData));
    CSaveData_PrepareLoadList(&g_saveData, SLOT_REPLAY, SLOT_REPLAY_COUNT);
    CSaveData_StartDialog(&g_saveData);
}

/* @from 0x01b3b8 */
int MemoryStick_StepReplayLoad(MemoryStick *self)
{
    return step_replay_read(self);
}

/* @from 0x01b4e8 */
void MemoryStick_StartGhostSave(MemoryStick *self, int slot)
{
    begin_replay_write(self, g_replaySavedataTitleText[GetLanguage()], "GIcon0", "GIcon1");
    CSaveData_PrepareSave(&g_saveData, SLOT_GHOST + slot);
    CSaveData_StartDialog(&g_saveData);
}

/* @from 0x01b6fc */
int MemoryStick_StepGhostSave(MemoryStick *self)
{
    return step_replay_write(self);
}

/* @from 0x01b7d4 */
void MemoryStick_StartGhostLoad(MemoryStick *self, int slot)
{
    begin_replay_read(self, g_replaySavedataTitleText[GetLanguage()]);
    CSaveData_PrepareAutoLoad(&g_saveData, SLOT_GHOST + slot);
    CSaveData_StartDialog(&g_saveData);
}

/* @from 0x01b91c */
int MemoryStick_StepGhostLoad(MemoryStick *self)
{
    return step_replay_read(self);
}

/* @from 0x01ba4c */
void MemoryStick_StartFreeSpaceQuery(MemoryStick *self)
{
    (void)self;
    CSaveData_InitRequest(&g_saveData);
    CSaveData_PrepareSizeQuery(&g_saveData);
    CSaveData_StartDialog(&g_saveData);
}

/* @from 0x01ba88 */
int MemoryStick_StepFreeSpaceQuery(MemoryStick *self)
{
    if (!step_dialog(self))
        return 0;
    switch ((uint32_t)self->result) {
    case 0x80110341:
    case 0x80110342:
        self->noStick = true;
        break;
    case 0x80110347:
        self->missing = true;
        break;
    }
    return 1;
}

/* @from 0x01bb3c */
void MemoryStick_StartVerify(MemoryStick *self)
{
    begin_game_read(self);
    CSaveData_PrepareAutoLoad(&g_saveData, SLOT_GAME);
    CSaveData_StartDialog(&g_saveData);
}

/* @from 0x01bc5c
   A save made by another game, seen by its time and number, counts as broken too. */
int MemoryStick_StepVerify(MemoryStick *self)
{
    if (!step_dialog(self))
        return 0;
    note_load_result(self, false);
    if (MemoryStick_Succeeded(self)) {
        if (CSaveStream_ReadAll(self->stream))
            note_broken(self);
        else if (g_gameSaveData.createdTickHigh != self->game->createdTickHigh
                 || g_gameSaveData.createdTickLow != self->game->createdTickLow
                 || g_gameSaveData.createdId != self->game->createdId)
            self->broken = true;
        else
            ClearStickInserted();
    }
    end_game_read(self);
    return 1;
}

/* @from 0x01bdc4 0x01be24 */
void GameSaveData_InitStatics(void)
{
    CGameSaveData_Init(&g_gameSaveData);
    CGameSaveData_Init(&g_savedGameCopy);
    memset(&g_replaySaveData, 0, sizeof g_replaySaveData);
    g_replaySaveData.base.vt = &g_CReplaySaveDataVtbl;
}
