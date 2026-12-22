/* RallyX.h: the Rally-X game that the title hides: its states, its score and its display. */
#ifndef SEQUENCE_RALLYX_H
#define SEQUENCE_RALLYX_H

#include "rr/rr_types.h"
#include "sequence/RallyXCar.h"
#include "sequence/RallyXMaze.h"
#include "sequence/RallyXHud.h"

/* The game's states. */
enum {
    RALLYX_TITLE = 0,
    RALLYX_PLAY = 1,
    RALLYX_ROUND_START = 2,
    RALLYX_STAGE_INTRO = 3,
    RALLYX_DEMO = 4,
    RALLYX_HIGH_SCORE = 5
};

typedef struct RallyXState {
    void (*enter)(void);
    void (*update)(int pad);
    void (*exit)(void);
    void (*draw)(void);         /* the maze's part of the screen */
    void (*draw2)(void);        /* the panel beside it */
} RallyXState;
RR_SIZE32(RallyXState, 0x14);

/* The sound effects: what each voice plays and what waits for a voice. */
typedef struct SoundQueue {
    int32_t voice[11];
    int32_t queue[11];
    int32_t count;
} SoundQueue;
RR_SIZE32(SoundQueue, 0x5c);

extern const RallyXState g_rallyXStates[6] RR_DATA(0x1d1aa8);
extern const RallyXDriver g_rallyXDrivers[5] RR_DATA(0x1d1b20);

extern int8_t g_rallyXStageSelect;      /* starts as 1: the stage can be chosen */
extern uint32_t g_rallyXHighScores[2];  /* start as 20000 and 2000, per list of stages; saved with
                                           the game (the decomp's g_raceSettingWords too) */
extern int32_t g_rallyXLives;           /* starts as 3 */
extern float g_rallyXSeVolume;          /* starts as 1.0 */
extern float g_rallyXBgmVolume;         /* starts as 0.8 */

extern SoundQueue g_rallyXSounds;
extern int8_t g_rallyXCodeStep;         /* how much of the hidden stages' code was entered */
extern int8_t g_rallyXHiddenMode;
extern int8_t g_rallyXNewHighScore;
extern int8_t g_rallyXDemo;
extern int8_t g_rallyXGameEnded;
extern int8_t g_rallyXAttract;
extern int32_t g_rallyXState;           /* RALLYX_* */
extern int32_t g_rallyXNextState;
extern int32_t g_rallyXStateDelay;
extern int32_t g_rallyXStateFrames;
extern int32_t g_rallyXPhase;
extern int32_t g_rallyXExtraLives;
extern uint32_t g_rallyXScore;
extern int32_t g_rallyXFlagsTaken;
extern int32_t g_rallyXCaught;
extern int32_t g_rallyXSpecialTaken;    /* the flag that doubles the points */
extern int32_t g_rallyXFlagStreak;
extern int32_t g_rallyXFuel;
extern int32_t g_rallyXFuelBeforeCount;
extern int32_t g_rallyXScoreAfterCount;
extern int32_t g_rallyXBonusEarned;
extern RallyXCar g_rallyXEnemies[7];
extern RallyXCar g_rallyXPlayer;
extern int32_t g_rallyXFuelWarned;
extern int32_t g_rallyXLastPad;
extern int8_t g_rallyXOutOfFuel;
extern int32_t g_rallyXContinueStage;
extern int32_t g_rallyXTitleLastPad;

/* ---- the game's life (called from sequence/RallyXSetup.c) ---- */
void RallyXBegin(int demo);
/* pad: 1 up, 2 down, 4 left, 8 right, 0x10 circle, 0x20 start, 0x40 R, 0x80 L, 0x100 cross,
   0x200 triangle. */
void RallyXStep(int pad);
void RallyXDraw(void);
void RallyXEnd(void);

/* ---- the states ---- */
void RallyXSetState(int state);
void RallyXNewGame(void);
void RallyXStartRound(void);
void RallyXClearTall(void);
void RallyXResetRound(void);            /* after a start or a crash */
/* The fuel left becomes points, 160 of it a frame; start on the first. 0 once it is all counted. */
int  RallyXCountFuel(int start);
void RallyXTitleEnter(void);
void RallyXDemoEnter(void);
void RallyXTitleUpdate(int pad);
void RallyXPlayUpdate(int pad);
void RallyXDemoUpdate(int pad);
void RallyXRoundStartUpdate(int pad);
void RallyXHighScoreUpdate(int pad);
void RallyXEmptyHandler(int pad);
void RallyXDrawTitle(void);
void RallyXDrawRoundStart(void);
void RallyXDrawHighScore(void);
void RallyXDrawStageIntro(void);
void RallyXDrawMaze(void);
void RallyXDrawTitlePanel(void);
void RallyXDrawPlayPanel(void);
void RallyXStepSounds(SoundQueue *b);

#endif
