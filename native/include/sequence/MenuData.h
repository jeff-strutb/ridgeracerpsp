/* MenuData.h: the settings objects of the menus.
 *
 * Every menu is given its settings, and asked for them, as an object of its own class; the base's
 * type word says which one it is. The jobs fill one and hand it to the screen manager
 * (sequence/ScreenManager.h), which passes it on to the open menu (sequence/MenuMovie.h).
 *
 * The original's virtual method is called Init and its constructors call it. Here CXxxData_Init is
 * the constructor (base, vtable, then Reset) and CXxxData_Reset is the virtual method. */
#ifndef SEQUENCE_MENUDATA_H
#define SEQUENCE_MENUDATA_H

#include "rr/rr_types.h"

/* ---- the base ---- */
typedef struct CMenuData CMenuData;

typedef struct CMenuDataVtbl {
    void (*Fini)(CMenuData *self);
    void (*Delete)(CMenuData *self);
    void (*Reset)(CMenuData *self);     /* sets the type and clears the class's own fields */
} CMenuDataVtbl;
RR_SIZE32(CMenuDataVtbl, 0xc);

struct CMenuData {
    const CMenuDataVtbl *vt;
    int32_t type;                       /* MENU_DATA_* */
};
RR_SIZE32(CMenuData, 0x8);

/* CMenuData.type */
enum {
    MENU_DATA_START = 0,                          /* CStartMenuData */
    MENU_DATA_PAUSE = 1,                          /* CPauseMenuData */
    MENU_DATA_SOUND = 2,                          /* CSoundMenuData */
    MENU_DATA_RESULT = 3,                         /* CResultMenuData */
    MENU_DATA_TEXTURE = 4,                        /* CTextureMenuData */
    MENU_DATA_MAIN = 5,                           /* CMainMenuData */
    MENU_DATA_RACE_RESULT = 8,                    /* CRaceResultData */
    MENU_DATA_OPTION = 10,                        /* COptionMenuData */
    MENU_DATA_SAVE = 11,                          /* CSaveMenuData */
    MENU_DATA_GHOST_SAVE = 12,                    /* CGhostSaveMenuData */
    MENU_DATA_WIRELESS_RACE_LIST = 13,            /* CWirelessRaceListData */
    MENU_DATA_WIRELESS_OPPONENT_LIST = 14,        /* CWirelessOpponentListData */
    MENU_DATA_WIRELESS_RACE_RESULT = 15,          /* CWirelessRaceResultData */
    MENU_DATA_WIRELESS_LAN_SWITCH = 16,           /* CWirelessLanSwitchData */
    MENU_DATA_BEST_TIME = 17,                     /* CBestTimeData */
    MENU_DATA_MUSIC_PLAYER = 18,                  /* CMusicPlayerData */
    MENU_DATA_MAIN_MENU_SET = 19,                 /* CMainMenuSetData, CMainMenuSetData2 */
    MENU_DATA_CAR_OBJ = 20,                       /* CCarObjMenuData */
    MENU_DATA_WIRELESS_RACE_OPEN = 21,            /* CWirelessRaceOpenData */
    MENU_DATA_WIRELESS_RACE_OPEN_OPPONENT = 22,   /* CWirelessRaceOpenOpponentData */
    MENU_DATA_WIRELESS_RACE_PERM = 23,            /* CWirelessRacePermData */
    MENU_DATA_WIRELESS_RACE_ENTRY = 24,           /* CWirelessRaceEntryData */
    MENU_DATA_WIRELESS_RACE_ENTRY_LIST = 25,      /* CWirelessRaceEntryListData */
    MENU_DATA_CAR_GET_OBJ = 26,                   /* CCarGetObjMenuData */
    MENU_DATA_CAR_GET_NUMBER = 27,                /* CCarGetNumberMenuData */
    MENU_DATA_WIRELESS_RACE_ENTRY_INFO = 28,      /* CWirelessRaceEntryInfoData */
};

void CMenuData_Init(CMenuData *self);
void CMenuData_Fini(CMenuData *self);
void CMenuData_Delete(CMenuData *self);
int  CMenuData_Type(const CMenuData *self);

/* ---- the start menu's record: the tours, courses and cars as the menus show them ---- */
/* Read from the car, course and race tables; the indexes are the tables' own numbers (TourNum,
   SelectNum). */
typedef struct StartMenuRecord {
    uint8_t tourRaces[48];              /* races in each tour */
    uint8_t tourQualifyCP[48];
    uint8_t tourCarLevel[48];           /* MyCar_Level */
    uint8_t tourCourse[48][10];         /* the course SelectNum of each race, from 1 */
    uint8_t tourPrize[48];
    uint8_t tourPrizeType[48];
    uint8_t tourCount;
    uint8_t tourType[48];
    int32_t tourSpare[48];              /* cleared with the record, never filled or read */
    int32_t courseLength[26];
    int32_t courseSpare[26];            /* the same */
    int32_t courseClassTime[8][26];     /* CLASS1TIME .. CLASS7TIME in 1..7, times 1000 */
    uint8_t courseCount;
    uint8_t carClass[60];
    uint8_t carMaker[60];
    uint8_t carGrade[60];
    uint8_t carDriftType[60];
    int32_t carTextId[60];
    int32_t carMaxSpeed[60];
    int32_t carPrizeTour[60];           /* the tour whose prize is the car */
    uint8_t carCount;
    const char *courseRow[26];          /* the course's row name in the course table */
    uint8_t minQualifyCP[3];            /* the lowest QualifyCP of tour types 2, 3 and 4 */
} StartMenuRecord;
RR_SIZE32(StartMenuRecord, 0xc08);
RR_OFF32(StartMenuRecord, tourSpare, 0x304);
RR_OFF32(StartMenuRecord, courseClassTime, 0x494);
RR_OFF32(StartMenuRecord, carTextId, 0x8c8);
RR_OFF32(StartMenuRecord, courseRow, 0xb9c);

/* Fills the record from the game's tables. ClearStartMenuRecord (sequence/StartMenu.h) empties it. */
void LoadStartMenuRecord(StartMenuRecord *s);

/* ---- the music player's texts ---- */
/* Three lists of text ids by track number. */
typedef struct MusicText {
    int32_t title[40];
    int32_t artist[40];
    int32_t third[40];
} MusicText;
RR_SIZE32(MusicText, 0x1e0);

/* Track 1..7 of disc 1..5 to a track number (track 7 of disc n is 30 + n); disc 6 gives 255. */
int MusicTrackNumber(const MusicText *t, int disc, int track);
/* Track number 1..48 to its place in the repeating order of twelve course musics; else 0. */
int RaceMusicMenuForCourse(const MusicText *t, int n);
int MusicMenuTextId(const MusicText *t, int n);
int MusicDiscNameTextId(const MusicText *t, int n);
/* The text id of a disc's track, from list which: 0 titles, 1 artists, 2 the third list. */
int MusicTrackTextId(const MusicText *t, int disc, int track, int which);
int MusicTextEntry(const MusicText *t, int n, int which);
void FillMusicTextTable(MusicText *t);

/* ---- the settings of each menu ---- */
/* One row of the wireless race result. */
typedef struct WirelessResult {
    uint32_t rank;
    int32_t car;
    int32_t gap;                        /* the time behind the winner */
    int32_t movieAnswer;                /* what the result movie asks of the row */
    char name[12];
} WirelessResult;
RR_SIZE32(WirelessResult, 0x1c);

/* The menu's texture group. */
typedef struct CTextureMenuData {
    CMenuData base;
    const void *texture;                /* the package file "Tex": a texture group */
} CTextureMenuData;
RR_SIZE32(CTextureMenuData, 0xc);
extern const CMenuDataVtbl g_CTextureMenuDataVtbl;
void CTextureMenuData_Init(CTextureMenuData *self);
void CTextureMenuData_Fini(CTextureMenuData *self);
void CTextureMenuData_Delete(CTextureMenuData *self);
void CTextureMenuData_Reset(CTextureMenuData *self);

/* A place on the turntable, which turns round the origin. */
typedef struct CarPlace {
    int32_t unusedWord0;
    float x, z;
} CarPlace;
RR_SIZE32(CarPlace, 0xc);

/* The files of the car shown on the car screens. */
typedef struct CCarObjMenuData {
    CMenuData base;
    const void *model;                  /* the package files Mdl, Clut, Tex and Ref */
    const void *clut;
    const void *texture;
    const CarPlace *cameraPlace;        /* where the car stands; always NULL: in the middle */
    const void *reflection;
} CCarObjMenuData;
RR_SIZE32(CCarObjMenuData, 0x1c);
extern const CMenuDataVtbl g_CCarObjMenuDataVtbl;
void CCarObjMenuData_Init(CCarObjMenuData *self);
void CCarObjMenuData_Fini(CCarObjMenuData *self);
void CCarObjMenuData_Delete(CCarObjMenuData *self);
void CCarObjMenuData_Reset(CCarObjMenuData *self);

/* The kinds of file in CCarGetObjMenuData.file. */
enum {
    CAR_GET_CAR_MODEL, CAR_GET_CLUT, CAR_GET_TEXTURE, CAR_GET_COURSE_MODEL, CAR_GET_TEX_VRAM,
    CAR_GET_TEX_MEM, CAR_GET_MAP_CLIP, CAR_GET_EVENT, CAR_GET_MAP_ENV_C, CAR_GET_MAP_ENV_D,
    CAR_GET_MOTION, CAR_GET_ROAD_AREA, CAR_GET_DANMEN, CAR_GET_UNUSED_13, CAR_GET_CAR_MOTION,
    CAR_GET_CAMERA_MOTION
};

/* The files of a won car and of the course it is shown on. */
typedef struct CCarGetObjMenuData {
    CMenuData base;
    const void *file[16][5];            /* per kind of file (CAR_GET_*), up to five of them */
} CCarGetObjMenuData;
RR_SIZE32(CCarGetObjMenuData, 0x148);
extern const CMenuDataVtbl g_CCarGetObjMenuDataVtbl;
void CCarGetObjMenuData_Init(CCarGetObjMenuData *self);
void CCarGetObjMenuData_Fini(CCarGetObjMenuData *self);
void CCarGetObjMenuData_Delete(CCarGetObjMenuData *self);
void CCarGetObjMenuData_Reset(CCarGetObjMenuData *self);

/* The cars just won. */
typedef struct CCarGetNumberMenuData {
    CMenuData base;
    int32_t car[5];
    int32_t count;
} CCarGetNumberMenuData;
RR_SIZE32(CCarGetNumberMenuData, 0x20);
extern const CMenuDataVtbl g_CCarGetNumberMenuDataVtbl;
void CCarGetNumberMenuData_Init(CCarGetNumberMenuData *self);
void CCarGetNumberMenuData_Fini(CCarGetNumberMenuData *self);
void CCarGetNumberMenuData_Delete(CCarGetNumberMenuData *self);
void CCarGetNumberMenuData_Reset(CCarGetNumberMenuData *self);

/* What the save menu knows of the memory stick. */
typedef struct CSaveMenuData {
    CMenuData base;
    bool dataPresent;
    bool stickInserted;
} CSaveMenuData;
RR_SIZE32(CSaveMenuData, 0xc);
extern const CMenuDataVtbl g_CSaveMenuDataVtbl;
void CSaveMenuData_Init(CSaveMenuData *self);
void CSaveMenuData_Fini(CSaveMenuData *self);
void CSaveMenuData_Delete(CSaveMenuData *self);
void CSaveMenuData_Reset(CSaveMenuData *self);

/* Reset by its constructor, never used otherwise. */
typedef struct CGhostSaveMenuData {
    CMenuData base;
    bool unusedFlag8;
    bool unusedFlag9;
    int32_t unusedWord12;
} CGhostSaveMenuData;
RR_SIZE32(CGhostSaveMenuData, 0x10);
extern const CMenuDataVtbl g_CGhostSaveMenuDataVtbl;
void CGhostSaveMenuData_Init(CGhostSaveMenuData *self);
void CGhostSaveMenuData_Fini(CGhostSaveMenuData *self);
void CGhostSaveMenuData_Delete(CGhostSaveMenuData *self);
void CGhostSaveMenuData_Reset(CGhostSaveMenuData *self);

/* Reset by its constructor, never used otherwise. */
typedef struct CSoundMenuData {
    CMenuData base;
    bool unusedFlag8;
    int32_t unusedWord12;
    int32_t unusedWord16;
    int32_t unusedWord20;
    int32_t unusedWord24;
} CSoundMenuData;
RR_SIZE32(CSoundMenuData, 0x1c);
extern const CMenuDataVtbl g_CSoundMenuDataVtbl;
void CSoundMenuData_Init(CSoundMenuData *self);
void CSoundMenuData_Fini(CSoundMenuData *self);
void CSoundMenuData_Delete(CSoundMenuData *self);
void CSoundMenuData_Reset(CSoundMenuData *self);

/* Reset by its constructor, never used otherwise. */
typedef struct CBestTimeData {
    CMenuData base;
    uint8_t table[0xd200];
} CBestTimeData;
RR_SIZE32(CBestTimeData, 0xd208);
extern const CMenuDataVtbl g_CBestTimeDataVtbl;
void CBestTimeData_Init(CBestTimeData *self);
void CBestTimeData_Fini(CBestTimeData *self);
void CBestTimeData_Delete(CBestTimeData *self);
void CBestTimeData_Reset(CBestTimeData *self);

/* The player's progress. */
typedef struct CMainMenuSetData {
    CMenuData base;
    uint8_t tourProgress[48];           /* per tour */
    bool bonusUnlocked;
    float distanceMiles;
    int32_t gamesPlayed;
} CMainMenuSetData;
RR_SIZE32(CMainMenuSetData, 0x44);
extern const CMenuDataVtbl g_CMainMenuSetDataVtbl;
void CMainMenuSetData_Init(CMainMenuSetData *self);
void CMainMenuSetData_Fini(CMainMenuSetData *self);
void CMainMenuSetData_Delete(CMainMenuSetData *self);
void CMainMenuSetData_Reset(CMainMenuSetData *self);

/* The progress with what it has opened. */
typedef struct CMainMenuSetData2 {
    CMainMenuSetData base;
    bool carUnlocked[60];
    bool courseUnlocked[26];
    bool type3PrizeWon[8];
    bool type4PrizeWon[5];
    int32_t cp;                         /* the points won in the tours */
} CMainMenuSetData2;
RR_SIZE32(CMainMenuSetData2, 0xac);
extern const CMenuDataVtbl g_CMainMenuSetData2Vtbl;
void CMainMenuSetData2_Init(CMainMenuSetData2 *self);
void CMainMenuSetData2_Fini(CMainMenuSetData2 *self);
void CMainMenuSetData2_Delete(CMainMenuSetData2 *self);
void CMainMenuSetData2_Reset(CMainMenuSetData2 *self);
/* Works out from the tours' progress what is open and won, and the points. */
void CMainMenuSetData2_ApplyTourProgress(CMainMenuSetData2 *self, const StartMenuRecord *d);

/* The result of a race against the computer. */
typedef struct CRaceResultData {
    CMenuData base;
    int32_t place;
    int32_t car;
    int32_t course;
    int32_t tour;
    int32_t race;
    int32_t raceTime;                   /* times are in milliseconds */
    int32_t laps[6];
    int32_t average;
    int32_t lapMs[6];                   /* the average speed of each lap, thousandths of km/h */
    int32_t record;
    int32_t bestLap;
    bool newRecord;
    char text[16];
    int32_t tourOutcome;
    int32_t customTourMinutes;
    int32_t customTourRaces;
    int32_t spare;
} CRaceResultData;
RR_SIZE32(CRaceResultData, 0x80);
extern const CMenuDataVtbl g_CRaceResultDataVtbl;
void CRaceResultData_Init(CRaceResultData *self);
void CRaceResultData_Fini(CRaceResultData *self);
void CRaceResultData_Delete(CRaceResultData *self);
void CRaceResultData_Reset(CRaceResultData *self);

/* Whether the wireless switch is on. */
typedef struct CWirelessLanSwitchData {
    CMenuData base;
    bool linkUsable;
} CWirelessLanSwitchData;
RR_SIZE32(CWirelessLanSwitchData, 0xc);
extern const CMenuDataVtbl g_CWirelessLanSwitchDataVtbl;
void CWirelessLanSwitchData_Init(CWirelessLanSwitchData *self);
void CWirelessLanSwitchData_Fini(CWirelessLanSwitchData *self);
void CWirelessLanSwitchData_Delete(CWirelessLanSwitchData *self);
void CWirelessLanSwitchData_Reset(CWirelessLanSwitchData *self);

/* The race a host opens. */
typedef struct CWirelessRaceOpenData {
    CMenuData base;
    int32_t rank;
    int32_t group;
    int32_t color;
} CWirelessRaceOpenData;
RR_SIZE32(CWirelessRaceOpenData, 0x14);
extern const CMenuDataVtbl g_CWirelessRaceOpenDataVtbl;
void CWirelessRaceOpenData_Init(CWirelessRaceOpenData *self);
void CWirelessRaceOpenData_Fini(CWirelessRaceOpenData *self);
void CWirelessRaceOpenData_Delete(CWirelessRaceOpenData *self);
void CWirelessRaceOpenData_Reset(CWirelessRaceOpenData *self);

/* Reset by its constructor, never used otherwise. */
typedef struct CWirelessRaceOpenOpponentData {
    CMenuData base;
    int32_t unusedWord8;
    int32_t unusedWord12;
    int32_t unusedWord16;
    int32_t unusedWord20;
} CWirelessRaceOpenOpponentData;
RR_SIZE32(CWirelessRaceOpenOpponentData, 0x18);
extern const CMenuDataVtbl g_CWirelessRaceOpenOpponentDataVtbl;
void CWirelessRaceOpenOpponentData_Init(CWirelessRaceOpenOpponentData *self);
void CWirelessRaceOpenOpponentData_Fini(CWirelessRaceOpenOpponentData *self);
void CWirelessRaceOpenOpponentData_Delete(CWirelessRaceOpenOpponentData *self);
void CWirelessRaceOpenOpponentData_Reset(CWirelessRaceOpenOpponentData *self);

/* The players who have joined the race. */
typedef struct CWirelessRaceEntryListData {
    CMenuData base;
    int32_t count;
    char names[8][8];
    int32_t consoleStats[24];           /* games, win percentage and car of the eight players */
} CWirelessRaceEntryListData;
RR_SIZE32(CWirelessRaceEntryListData, 0xac);
extern const CMenuDataVtbl g_CWirelessRaceEntryListDataVtbl;
void CWirelessRaceEntryListData_Init(CWirelessRaceEntryListData *self);
void CWirelessRaceEntryListData_Fini(CWirelessRaceEntryListData *self);
void CWirelessRaceEntryListData_Delete(CWirelessRaceEntryListData *self);
void CWirelessRaceEntryListData_Reset(CWirelessRaceEntryListData *self);

/* The races found nearby: count entries in each list. */
typedef struct CWirelessRaceListData {
    CMenuData base;
    int32_t count;
    char *const *names;
    const int32_t *car;
    const int32_t *pct;
    const int32_t *games;
    const int32_t *rank;
    const int32_t *group;
    const int32_t *color;
} CWirelessRaceListData;
RR_SIZE32(CWirelessRaceListData, 0x28);
extern const CMenuDataVtbl g_CWirelessRaceListDataVtbl;
void CWirelessRaceListData_Init(CWirelessRaceListData *self);
void CWirelessRaceListData_Fini(CWirelessRaceListData *self);
void CWirelessRaceListData_Delete(CWirelessRaceListData *self);
void CWirelessRaceListData_Reset(CWirelessRaceListData *self);

/* The host's answer to a request to join. */
typedef struct CWirelessRacePermData {
    CMenuData base;
    bool permitted;
} CWirelessRacePermData;
RR_SIZE32(CWirelessRacePermData, 0xc);
extern const CMenuDataVtbl g_CWirelessRacePermDataVtbl;
void CWirelessRacePermData_Init(CWirelessRacePermData *self);
void CWirelessRacePermData_Fini(CWirelessRacePermData *self);
void CWirelessRacePermData_Delete(CWirelessRacePermData *self);
void CWirelessRacePermData_Reset(CWirelessRacePermData *self);

/* Whether the session joined has ended. */
typedef struct CWirelessRaceEntryInfoData {
    CMenuData base;
    bool sessionClosed;
} CWirelessRaceEntryInfoData;
RR_SIZE32(CWirelessRaceEntryInfoData, 0xc);
extern const CMenuDataVtbl g_CWirelessRaceEntryInfoDataVtbl;
void CWirelessRaceEntryInfoData_Init(CWirelessRaceEntryInfoData *self);
void CWirelessRaceEntryInfoData_Fini(CWirelessRaceEntryInfoData *self);
void CWirelessRaceEntryInfoData_Delete(CWirelessRaceEntryInfoData *self);
void CWirelessRaceEntryInfoData_Reset(CWirelessRaceEntryInfoData *self);

/* The race chosen from the list. */
typedef struct CWirelessRaceEntryData {
    CMenuData base;
    int32_t index;
} CWirelessRaceEntryData;
RR_SIZE32(CWirelessRaceEntryData, 0xc);
extern const CMenuDataVtbl g_CWirelessRaceEntryDataVtbl;
void CWirelessRaceEntryData_Init(CWirelessRaceEntryData *self);
void CWirelessRaceEntryData_Fini(CWirelessRaceEntryData *self);
void CWirelessRaceEntryData_Delete(CWirelessRaceEntryData *self);
void CWirelessRaceEntryData_Reset(CWirelessRaceEntryData *self);

/* Reset by its constructor, never used otherwise. */
typedef struct CWirelessOpponentListData {
    CMenuData base;
    int32_t unusedWord8;
    int32_t unusedWord12;
    int32_t unusedWord16;
    int32_t unusedWord20;
    int32_t unusedWord24;
    int32_t unusedWord28;
} CWirelessOpponentListData;
RR_SIZE32(CWirelessOpponentListData, 0x20);
extern const CMenuDataVtbl g_CWirelessOpponentListDataVtbl;
void CWirelessOpponentListData_Init(CWirelessOpponentListData *self);
void CWirelessOpponentListData_Fini(CWirelessOpponentListData *self);
void CWirelessOpponentListData_Delete(CWirelessOpponentListData *self);
void CWirelessOpponentListData_Reset(CWirelessOpponentListData *self);

/* The result of a wireless race. */
typedef struct CWirelessRaceResultData {
    CMenuData base;
    int32_t count;
    WirelessResult row[8];
} CWirelessRaceResultData;
RR_SIZE32(CWirelessRaceResultData, 0xec);
extern const CMenuDataVtbl g_CWirelessRaceResultDataVtbl;
void CWirelessRaceResultData_Init(CWirelessRaceResultData *self);
void CWirelessRaceResultData_Fini(CWirelessRaceResultData *self);
void CWirelessRaceResultData_Delete(CWirelessRaceResultData *self);
void CWirelessRaceResultData_Reset(CWirelessRaceResultData *self);
/* Puts the rows in the order of their ranks. */
void CWirelessRaceResultData_SortRows(CWirelessRaceResultData *self);

/* What is chosen in the main menu. */
typedef struct CMainMenuData {
    CMenuData base;
    int32_t mode;
    int32_t car;
    int32_t course;
    int32_t carColor;
    int32_t tour;
    int32_t race;
    int32_t customCourse[24];           /* the courses of a custom tour */
    int32_t customCourseCount;
    int32_t customTourMinutes;
    uint8_t tourFinishShown[48];
    bool carUnlockShown[60];
    bool courseUnlockShown[26];
    bool distancePrizeShown[10];
    int32_t startPage;                  /* the page the menu opens on */
    int32_t bgmMenuNo;
    bool query12Answered;
    bool gameCompleted;
    bool showGhost;
    bool nitroEndless;
} CMainMenuData;
RR_SIZE32(CMainMenuData, 0x124);
extern const CMenuDataVtbl g_CMainMenuDataVtbl;
void CMainMenuData_Init(CMainMenuData *self);
void CMainMenuData_Fini(CMainMenuData *self);
void CMainMenuData_Delete(CMainMenuData *self);
void CMainMenuData_Reset(CMainMenuData *self);

/* The options. */
typedef struct COptionMenuData {
    CMenuData base;
    int32_t soundVolumeCh1;
    int32_t soundVolumeCh0;
    int32_t soundVolumeCh2;
    int32_t gamesPlayed;
    int32_t gamesWon;
    bool autoSave;
    bool titleMenuFlag;
    bool saved15712;
    char playerName[8];
    char playerText1[18];
    char playerText2[18];
    bool useMiles;
    int32_t padLayout;
    int32_t query11Answer;
    int32_t bodyColour[60];             /* per car */
} COptionMenuData;
RR_SIZE32(COptionMenuData, 0x144);
extern const CMenuDataVtbl g_COptionMenuDataVtbl;
void COptionMenuData_Init(COptionMenuData *self);
void COptionMenuData_Fini(COptionMenuData *self);
void COptionMenuData_Delete(COptionMenuData *self);
void COptionMenuData_Reset(COptionMenuData *self);

/* The music player's choice. */
typedef struct CMusicPlayerData {
    CMenuData base;
    int32_t disc;
    int32_t track;
} CMusicPlayerData;
RR_SIZE32(CMusicPlayerData, 0x10);
extern const CMenuDataVtbl g_CMusicPlayerDataVtbl;
void CMusicPlayerData_Init(CMusicPlayerData *self);
void CMusicPlayerData_Fini(CMusicPlayerData *self);
void CMusicPlayerData_Delete(CMusicPlayerData *self);
void CMusicPlayerData_Reset(CMusicPlayerData *self);

/* The pause menu. */
typedef struct CPauseMenuData {
    CMenuData base;
    int32_t answer;
    int32_t passedWord12;
    bool unusedFlag16;
    int32_t role;                       /* wireless: host or guest */
} CPauseMenuData;
RR_SIZE32(CPauseMenuData, 0x18);
extern const CMenuDataVtbl g_CPauseMenuDataVtbl;
void CPauseMenuData_Init(CPauseMenuData *self);
void CPauseMenuData_Fini(CPauseMenuData *self);
void CPauseMenuData_Delete(CPauseMenuData *self);
void CPauseMenuData_Reset(CPauseMenuData *self);

/* The result menu. */
typedef struct CResultMenuData {
    CMenuData base;
    bool isClient;
    int32_t mode;
    bool useMiles;
    bool finished;
    bool ghostSavable;
    int32_t spare;
} CResultMenuData;
RR_SIZE32(CResultMenuData, 0x18);
extern const CMenuDataVtbl g_CResultMenuDataVtbl;
void CResultMenuData_Init(CResultMenuData *self);
void CResultMenuData_Fini(CResultMenuData *self);
void CResultMenuData_Delete(CResultMenuData *self);
void CResultMenuData_Reset(CResultMenuData *self);

/* The title's menu. */
typedef struct CStartMenuData {
    CMenuData base;
    int32_t notice;
    bool titleMenuFlag;
} CStartMenuData;
RR_SIZE32(CStartMenuData, 0x10);
extern const CMenuDataVtbl g_CStartMenuDataVtbl;
void CStartMenuData_Init(CStartMenuData *self);
void CStartMenuData_Fini(CStartMenuData *self);
void CStartMenuData_Delete(CStartMenuData *self);
void CStartMenuData_Reset(CStartMenuData *self);

#endif
