/* RaceSetup.h: the setup of a race, from the menus' choices to the race rules, and its replays. */
#ifndef SEQUENCE_RACESETUP_H
#define SEQUENCE_RACESETUP_H

#include "rr/rr_types.h"
#include "system/DataBase.h"            /* DbRow */

typedef struct CPlayerInputProxy CPlayerInputProxy;         /* race/PlayerInputProxy.h */
typedef struct CStartingGridManager CStartingGridManager;   /* race/StartingGrid.h */
typedef struct CSequenceBase CSequenceBase;                 /* sequence/SequenceBase.h */

/* The cars of a race, as the car controller takes them (race/CarJobCtrl.h). The two cars of this
   console come first; other holds the computer cars, or the players of a wireless race.
   RaceSetup.cpp calls these fields car, playerId, playerNameIndex, carColour, carOption, rival,
   rivalId, rivalNameIndex, rivalBodyColour and rivalLightColour. */
typedef struct CarList {
    DbRow my[2];                /* rows of the car table */
    int32_t gridSlot[2];        /* the place on the starting grid; -1 none */
    int32_t myLinkId[2];        /* the player's number in the wireless session */
    int32_t myTransmission[2];  /* what the menus call the car's colour */
    int32_t myNitroSupply[2];   /* what the menus call the car's option */
    DbRow other[13];
    int32_t otherGridSlot[13];
    int32_t otherLinkId[13];
    int32_t bodyColour[2];      /* 0xRRGGBB, -1 the car's own */
    int32_t lightColour[2];
    int32_t otherBodyColour[13];
    int32_t otherLightColour[13];
    char name[8][20];           /* the players of a wireless race */
} CarList;
RR_SIZE32(CarList, 0x218);
RR_OFF32(CarList, other, 0x30);
RR_OFF32(CarList, otherLinkId, 0xcc);
RR_OFF32(CarList, bodyColour, 0x100);
RR_OFF32(CarList, name, 0x178);

/* Everything a race is started from: what a sequence's Start takes. */
typedef struct RaceSetup {
    DbRow sequence;             /* the row of the race table */
    int32_t seed;
    int32_t laps;
    int32_t carLevel;
    int32_t rivalSeed;
    int32_t replay;             /* 0 a race, 1 a replay, 2 the replay of the attract demo */
    int32_t endFrame;           /* the frame the replay ends at, 0 its own end */
    CarList cars;
    int32_t keptSequenceValue;
    int32_t ghostTime;
    int32_t newGhost;           /* the race set a new ghost */
    CPlayerInputProxy *playerInput;     /* the record of this race's input, written or played */
    CPlayerInputProxy *ghostInput;      /* the ghost's */
    int32_t recordTime;
    int32_t recordLapTime;
    int32_t useMiles;
    int32_t recordSplits[3][3]; /* per lap and sector */
    int32_t mirrored;           /* the course is driven the other way round */
    int32_t showGhost;
    int32_t customTourMinutes;
    int32_t customTourRace;
} RaceSetup;
RR_SIZE32(RaceSetup, 0x28c);
RR_OFF32(RaceSetup, cars, 0x20);
RR_OFF32(RaceSetup, keptSequenceValue, 0x238);
RR_OFF32(RaceSetup, playerInput, 0x244);
RR_OFF32(RaceSetup, recordSplits, 0x258);
RR_OFF32(RaceSetup, customTourRace, 0x288);

/* The setup inside a saved replay or ghost: RaceSetup's bytes as the PSP wrote them. Saving fills in
   the row numbers and loading finds the names by them; of a name only whether it is 0, no row,
   counts, and the two input records' addresses do not. */
typedef struct SavedDbRow { uint32_t name; int32_t row; } SavedDbRow;
typedef struct SavedRaceSetup {
    SavedDbRow sequence;
    int32_t seed, laps, carLevel, rivalSeed, replay, endFrame;
    SavedDbRow my[2];
    int32_t gridSlot[2], myLinkId[2], myTransmission[2], myNitroSupply[2];
    SavedDbRow other[13];
    int32_t otherGridSlot[13], otherLinkId[13];
    int32_t bodyColour[2], lightColour[2];
    int32_t otherBodyColour[13], otherLightColour[13];
    char name[8][20];
    int32_t keptSequenceValue, ghostTime, newGhost;
    uint32_t playerInput, ghostInput;
    int32_t recordTime, recordLapTime, useMiles;
    int32_t recordSplits[3][3];
    int32_t mirrored, showGhost, customTourMinutes, customTourRace;
} SavedRaceSetup;
_Static_assert(sizeof(SavedRaceSetup) == 0x28c, "a saved setup has the PSP's size on every machine");

/* ---- the choices of the menus ---- */
extern int32_t g_chosenMusicMenu;
extern uint32_t g_chosenSeed;
extern uint32_t g_chosenRivalSeed;
extern int32_t g_chosenRecordTime;
extern int32_t g_chosenRecordLapTime;
extern int32_t g_chosenRecordSplits[3][3];
extern int32_t g_chosenPlayers;
extern int32_t g_chosenCar[2];
extern int32_t g_chosenCarColour[2];        /* CarList.myTransmission */
extern int32_t g_chosenCarOption[2];        /* CarList.myNitroSupply */
extern int32_t g_chosenUseMiles;
extern int32_t g_chosenEmblem[2];           /* start as -1 */
extern int32_t g_chosenMenuAnswer109;       /* starts as 1; RaceSetup.showGhost */
extern int32_t g_chosenCustomTourMinutes;   /* starts as 5 */
extern int32_t g_chosenCustomTourRace;      /* starts as -1 */
extern int32_t g_bgmMenuNo;                 /* starts as 1; the decomp's g_raceMusicMenu too */

/* ---- the race being set up ---- */
extern RaceSetup g_setup;
extern CSequenceBase *g_raceSequence;       /* the rules of the race, made by StartRaceRules */
extern CPlayerInputProxy g_playerInputRecord;
extern CPlayerInputProxy g_ghostInputRecord;
extern int32_t g_playersSwapped;            /* the two records have changed places */

extern CStartingGridManager g_startingGrid; /* of a wireless race */
extern int32_t g_startingGridCount;
extern int32_t g_startingGridDue;           /* starts as 1: the grid is still to be sent */
extern uint8_t g_startingGridSteps;

extern char g_tourRaceName[32];             /* the race table's names: "wt_<tour>_<race>" ... */
extern char g_singleRaceName[32];
extern char g_timeAttackName[32];
extern char g_wirelessBattleName[32];

/* Per row of the course table, the course's number in the race names; and per demo replay, from 1, the
   frame it ends at, -1 its own end. */
extern const int32_t s_courseSequenceNumber[24] RR_DATA(0x1a0e48);
extern const int32_t s_courseEndFrame[6] RR_DATA(0x1a0f28);

/* No second car, no ghost and no record, and the sequence manager's second car emptied. */
void ClearSecondCarAndGhosts(void);
/* The race mode is 2 or 6. */
int  IsGhostMode(void);
int  IsRaceRunning(void);
/* Takes the race information's pending start event; 0 without one. */
int  TakeStartEvent(void);
/* A course number of the menus to its number in the race names; past 24 it is 1..24 reversed. */
int  CourseSequenceNumber(int course, bool *reverse);
int  CarClassOf(int car);                   /* 0..6 */

/* Select the race of the race table that belongs to what was chosen. */
void SelectTourRace(int tour, int race);
void SelectSingleRace(int course, int car);
void SelectTimeAttack(int course);
void SelectWirelessBattle(int course);
/* The selected race: its name, its course, its laps. */
const char *RaceSequenceName(void);
DbRow RaceCourse(void);
int  RaceLaps(void);
int  IsNewGhost(void);
bool IsReverseCourse(void);

/* Fill g_setup from the choices, and give the sequence manager what to load. */
void BuildRaceSetup(void);
void BuildWirelessRaceSetup(void);
/* One step of waiting for the players of a wireless race; returns whether the wait is over. */
int  WaitLinkPlayers(void);
void MarkSetupFromReplay(void);
void RaceSetupEmptyHook(void);

/* The race's life: StartRaceRules once its packages are loaded, then HandSetupToRules, a
   StepRaceRulesAndEffects each frame until GetRulesResult is not 0, EndRaceKeepResults, EndRace. */
void StartRaceRules(void);
void HandSetupToRules(void);
int  GetRulesResult(void);
void AbandonRace(void);
void StartRaceEffects(int unused);
int  StepRaceRulesAndEffects(void);         /* what StepSwgOverlay answers: the pause menu's choice */
void StopRaceEffects(void);
void EndRaceKeepResults(void);
void EndRace(void);

/* ---- replays ---- */
/* A block of memory written and read from its start. */
typedef struct Stream {
    uint32_t size;
    uint32_t pos;
    uint8_t *p;
} Stream;
RR_SIZE32(Stream, 0xc);

void Stream_Begin(Stream *self, uint8_t *buf, uint32_t n);
/* As much as fits, or is left; returns how much. */
uint32_t Stream_Write(Stream *self, const uint8_t *src, uint32_t n);
uint32_t Stream_Read(Stream *self, uint8_t *dst, uint32_t n);

/* Saves the setup and the two input records into data (*total bytes): a zero word, the race's row,
   the packed setup, then the records. *firstEnd is where the first record ends, *total the end.
   Returns 0, or below 0 the part that did not fit. */
int  SaveRaceSetupAndGhosts(uint8_t *data, int32_t *firstEnd, int32_t *total);
/* Loads that into g_setup and the two records. 0, or below 0 the part missing or wrong. */
int  LoadSetup(const uint8_t *data, uint32_t total);
/* Loads it as the second player: the car, colours, options, record times and input of its first. */
int  LoadReplayIntoSecondPlayer(const uint8_t *data, uint32_t total);
/* Makes the race just run the replay to run next. */
void PrepareReplay(void);
/* What a wireless race's sequence is loaded from, worked out from g_setup. */
void BuildWirelessSequenceView(void);
void SetReplayEndFrame(int course);         /* from 1 */
void SwapRacePlayers(void);

/* Makes the setup and the two input records (the original's static constructor); call it once before
   the main loop starts. */
void RaceSetup_InitStatics(void);

#endif
