/* SequenceManager.h: what is loaded for what the game shows: the title, the menus, the car's
 * presentation, the race. A sequence is a number and a set of scenes (packages of files); the
 * manager frees one sequence's scenes and loads the next one's, a step a tick. A new sequence is a
 * new picture: StartSequence calls gfx_cut. */
#ifndef SEQUENCE_SEQUENCEMANAGER_H
#define SEQUENCE_SEQUENCEMANAGER_H

#include "rr/rr_types.h"
#include "system/DataBase.h"            /* DbRow */
#include "system/LoadJob.h"             /* CPackage, FileLoader */
#include "system/StackHeap.h"

typedef struct CSequence CSequence;

/* The sequences by number. 13 to 19 load one menu each. */
enum {
    SEQUENCE_TITLE = 0,
    SEQUENCE_DEMO = 1,
    SEQUENCE_TIME_ATTACK = 4,           /* showing the car chosen for it */
    SEQUENCE_SINGLE_RACE = 5,           /* the same */
    SEQUENCE_RACE = 8,
    SEQUENCE_LOADING_MENU = 9,
    SEQUENCE_START_MENU = 10,
    SEQUENCE_START_TO_MAIN_MENU = 11,
    SEQUENCE_MAIN_MENU = 12,
    SEQUENCE_RESULT_MENU = 13,
    SEQUENCE_PAUSE_MENU = 14,
    SEQUENCE_WIRELESS_RESULT_MENU = 15,
    SEQUENCE_WIRELESS_PAUSE_MENU = 16,
    SEQUENCE_TEST_MAIN_MENU = 17,
    SEQUENCE_TEST_RESULT_MENU = 18,
    SEQUENCE_TEST_PAUSE_MENU = 19,
    SEQUENCE_TEST_TITLE = 20,           /* 20 to 24 the test modes */
    SEQUENCE_TEST_TIME_ATTACK = 24
};

/* A set of scenes loaded together: the heap they are in and the loaders they use. */
typedef struct SequenceSlot {
    int32_t timer;              /* index in CSequence.heaps */
    int32_t b;                  /* the end of the heap used, 0 the bottom, 1 the top */
    int32_t first;              /* CSequence.scenePlayers from first up to last */
    int32_t last;
    int32_t subFirst;           /* and CSequence.subPlayers */
    int32_t subLast;
    HeapMark saved;             /* the main heap as it was before the slot's heap was cut from it */
} SequenceSlot;
RR_SIZE32(SequenceSlot, 0x20);

/* A step of the manager; run is NULL for none. */
typedef struct SequenceStep {
    void (*run)(CSequence *self);
    int32_t adjust;             /* always 0 */
} SequenceStep;

struct CSequence {
    uint8_t noWait;             /* load over the next frames, not at once */
    int32_t requestValue1;
    int32_t nextSequence;       /* the sequence asked for */
    DbRow course;               /* the course to load: a row of the course table */
    uint8_t requestFlag;
    DbRow rivals[15];           /* the other cars to load: rows of the car table */
    int32_t currentSequence;    /* -1 none */
    int32_t unk_94[2];
    DbRow rememberedRivals[15]; /* the cars that are loaded */
    DbRow race;                 /* the race's row in the race table */
    int32_t demoNumber;         /* the demo's scene is "Demo<n>" */
    int32_t requestValue3;
    int32_t clearedForRace;     /* only cleared */
    DbRow playerCars[2];
    int32_t unk_138[2];
    int32_t carLevel;
    int32_t unk_144[2];
    int32_t heapMargin;
    int32_t menuHeapMark;
    uint8_t resetRequested;
    int32_t numActive;
    CPackage *active[80];       /* packages others load themselves, searched by name too */
    CPackage scenePlayers[80];
    FileLoader subPlayers[40];
    StackHeap heaps[16];
    SequenceSlot slots[14];
    SequenceStep stepHandler;
    SequenceStep leaveHandler;  /* frees what the current sequence loaded */
};
RR_SIZE32(CSequence, 0x61cc);
RR_OFF32(CSequence, rivals, 0x18);
RR_OFF32(CSequence, currentSequence, 0x90);
RR_OFF32(CSequence, rememberedRivals, 0x9c);
RR_OFF32(CSequence, race, 0x114);
RR_OFF32(CSequence, playerCars, 0x128);
RR_OFF32(CSequence, carLevel, 0x140);
RR_OFF32(CSequence, heapMargin, 0x14c);
RR_OFF32(CSequence, active, 0x15c);
RR_OFF32(CSequence, scenePlayers, 0x29c);
RR_OFF32(CSequence, subPlayers, 0x5a1c);
RR_OFF32(CSequence, heaps, 0x5e7c);
RR_OFF32(CSequence, slots, 0x5ffc);
RR_OFF32(CSequence, stepHandler, 0x61bc);

/* The decomp's g_sequenceRaceRow is g_sequence.race. */
extern CSequence g_sequence;
extern char g_courseSceneName[64];
extern char g_demoSceneName[32];
/* What each stage of loading a race needs, in bytes, as MeasureRaceOpening found. */
extern int32_t g_openingEffectsSize;
extern int32_t g_openingNextStageSize;
extern int32_t g_openingRaceStartSize;
extern int32_t g_openingShowSceneSize;
extern int32_t g_openingCarScenesSize;
extern int32_t g_openingPauseMenuSize;

/* ---- what to load next (these are defined in system/Lz.c) ---- */
void CSequence_SetSequenceRequestValue1(CSequence *self, int v);
void CSequence_SetSequenceNumber(CSequence *self, int v);
void CSequence_SetCourse(CSequence *self, DbRow row);
void CSequence_SetSequenceRequestFlag(CSequence *self, uint8_t v);
void CSequence_ClearRivals(CSequence *self);
void CSequence_SetRival(CSequence *self, int i, DbRow row);
void CSequence_SetPlayerCar(CSequence *self, int i, DbRow row);
void CSequence_SetSequenceRequestValue3(CSequence *self, int v);
int  CSequence_GetSequenceRequestValue1(CSequence *self);
int  CSequence_GetSequenceNumber(CSequence *self);
DbRow CSequence_GetCourse(CSequence *self);
uint8_t CSequence_GetSequenceRequestFlag(CSequence *self);
DbRow CSequence_GetRival(CSequence *self, int i);
DbRow CSequence_GetPlayerCar(CSequence *self, int i);
int  CSequence_GetSequenceRequestValue3(CSequence *self);

/* ---- the scenes of each sequence. The ...Length functions ask for the same scenes, only to learn
   how many bytes they take ---- */
/* Asks for the menu of the current sequence number, in the console's language. */
void ShowSequenceMenuScene(void);
void ShowTestCommonScene(void);
void ShowTestModeScene(void);
/* Asks for the chosen car's course block and its engine sounds, for the car's presentation. */
void RequestCarAndSoundScenes(void);
/* Asks for the scenes of the other cars. */
void LoadRivalCarScenes(void);
/* Asks for the scenes that free the players' cars. */
void ReleasePlayerCarScenes(void);
/* Asks for the scenes of the players' cars. */
void LoadPlayerCarScenes(void);
/* Asks for the textures of the cars. */
void LoadPlayerCarTextures(void);
void RaceLeftSecondEmptyHook(void);
/* Asks for the scenes that free the engine sounds, the speech and the ambience. */
void StartRaceObjects(void);
/* Asks for the race's sound scenes. */
void RequestNextRaceStage(void);
/* Asks for the scenes that free the common effects. */
void FreeCommonEffects(void);
/* Asks for the common effects' scene. */
void StartShowScene(void);
/* Asks for the textures of the effects and frees the old. */
void LoadRaceTextures(void);
/* Asks for the course. */
void StartLoadCourse(void);
void RaceLeftFirstEmptyHook(void);
void SequenceEmptyHook(void);
/* Asks for the pause menu of the current race: the wireless one in a wireless race. */
void ShowPauseMenu(void);
void StartTitleScene(void);
void ShowDemoScene(void);
/* Nothing. */
void ShowSequence2Scene(void);
/* The bytes the scenes asked for need; forgets the request. */
int GetRequestedSceneLength(void);
/* Fixed sizes: the heap of the car's presentation. */
int GetSingleRaceIntroLength(void);
int GetTimeAttackIntroLength(void);
int LoadPlayerCarScenesGetLength(void);
int StartRaceGetLength(void);
int PrepareNextRaceStageAndLength(void);
int FreeEffectsAndCarScenesGetLength(void);
int StartShowSceneGetLength(void);
int ShowPauseMenuGetLength(void);

/* ---- the manager ---- */
void CSequence_Init(CSequence *self);
/* Each Enter frees what was loaded and starts loading its own; its Leave frees that again. */
void CSequence_EnterMenuSequence(CSequence *self);
void CSequence_LeaveMenuSequence(CSequence *self);
void CSequence_EnterStartMenu(CSequence *self);
/* From the start menu into the main menu (sequence 11). */
void CSequence_EnterStartToMainMenu(CSequence *self);
/* Loads the main menu in the start menu's place. */
void CSequence_SwitchToMainMenuScene(CSequence *self);
void CSequence_LeaveMainMenu(CSequence *self);
void CSequence_EnterMainMenu(CSequence *self);
void CSequence_RestartMenuPlayers(CSequence *self);
void CSequence_LeaveRunningMenu(CSequence *self);
void CSequence_EnterTestSequence(CSequence *self);
void CSequence_StartTestModeScene(CSequence *self);
void CSequence_StopTestMode(CSequence *self);
void CSequence_LeaveTestSequence(CSequence *self);
void CSequence_EnterAltMenuSequence(CSequence *self);
void CSequence_LeaveAltMenuSequence(CSequence *self);
void CSequence_EnterSequence3(CSequence *self);
void CSequence_LeaveSequence3(CSequence *self);
/* Frees the car shown and loads the chosen one, for the car's presentation (sequence 5). */
void CSequence_EnterSingleRace(CSequence *self);
/* Remembers the cars that are now loaded. */
void CSequence_RememberSingleRaceParams(CSequence *self);
void CSequence_LeaveSingleRace(CSequence *self);
/* The same for the time attack (sequence 4), which needs only the car itself. */
void CSequence_EnterTimeAttack(CSequence *self);
/* Remembers the cars that are now loaded. */
void CSequence_RememberTimeAttackParams(CSequence *self);
void CSequence_LeaveTimeAttack(CSequence *self);
void CSequence_EnterSequence6(CSequence *self);
void CSequence_LeaveSequence6(CSequence *self);
void CSequence_EnterSequence7(CSequence *self);
void CSequence_LeaveSequence7(CSequence *self);
/* Works out how much memory the race's stages take, and makes the main heap that big. */
void CSequence_MeasureRaceOpening(CSequence *self);
/* Frees the main heap. */
void CSequence_StopMainTimer(CSequence *self);
/* Cuts the heap of stage 1 from the main one. */
void CSequence_StartOpeningStage1(CSequence *self);
/* Gives it back. */
void CSequence_StopOpeningStage1(CSequence *self);
void CSequence_StartOpeningStage2(CSequence *self);
void CSequence_StopOpeningStage2(CSequence *self);
void CSequence_StartOpeningStage3(CSequence *self);
void CSequence_StopOpeningStage3(CSequence *self);
void CSequence_StartOpeningStages4To6(CSequence *self);
void CSequence_StopOpeningStages4To6(CSequence *self);
/* The race (sequence 8), loaded in stages: each frees or loads some scenes in a heap of its own cut
   from the main heap, and gives the heap back once they are loaded. */
void CSequence_EnterRace(CSequence *self);
/* The steps of loading a race, in order. */
void CSequence_AdvanceRaceOpening(CSequence *self);
void CSequence_FinishRaceOpening(CSequence *self);
/* Waits for the sounds, the speech and the ambience to be ready, then loads the last three stages. */
void CSequence_RunRaceFinalStages(CSequence *self);
void CSequence_StartRaceLastEffect(CSequence *self);
void CSequence_LeaveRace(CSequence *self);
void CSequence_EnterTitle(CSequence *self);
void CSequence_LeaveTitle(CSequence *self);
void CSequence_EnterDemo(CSequence *self);
void CSequence_LeaveDemo(CSequence *self);
void CSequence_EnterSequence2(CSequence *self);
void CSequence_LeaveSequence2(CSequence *self);
/* Places every wanted scene and file in the slot's heap and starts loading them. */
void CSequence_StartSlot(CSequence *self, SequenceSlot *s);
/* Frees a slot's scenes and files. */
void CSequence_StopSlot(CSequence *self, SequenceSlot *s);
/* Starts the sequence asked for; without nowait, loads all of it before returning. */
void CSequence_StartSequence(CSequence *self, bool nowait);
void CSequence_SetCurrentSequence(CSequence *self);
int CSequence_IsSequenceBusy(CSequence *self);
/* Loads to the end while the screen shows a cleared frame. */
void CSequence_RunSequenceUntilIdle(CSequence *self);
/* Resets once nothing is loading. */
void CSequence_RequestReset(CSequence *self);
/* Frees everything the current sequence loaded. */
void CSequence_ResetSequence(CSequence *self);
/* Opens the disc archive and empties the cars. */
void CSequence_InitEnvironment(CSequence *self);
void CSequence_StepSequence(CSequence *self);
void CSequence_ShutdownLoader(CSequence *self);
/* Adds a package loaded by somebody else to those searched by name. */
void CSequence_AddScenePlayer(CSequence *self, CPackage *e);
/* The loader of the named scene. */
CPackage *CSequence_FindScenePlayer(CSequence *self, const char *name);
/* The loader of the named file. */
FileLoader *CSequence_FindSubPlayer(CSequence *self, const char *name);
/* The named file in whichever scene or file holds it; NULL if none does. */
void *CSequence_FindNamedData(CSequence *self, const char *name);
/* Asks for a scene. */
void CSequence_RequestScene(CSequence *self, const char *name);
/* Asks for one file of a package. */
void CSequence_RequestScenePart(CSequence *self, const char *file, const char *package);

/* Makes the sequence manager (the original's static constructor); call it once before
   the main loop starts. */
void SequenceManager_InitStatics(void);

#endif
