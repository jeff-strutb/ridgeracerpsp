/* The Rally-X game, played while the title loads: the player's car and up to seven enemies drive a maze of
 * 32 x 56 cells, the player collects ten flags before the fuel runs out. A small machine of states (title, play, round
 * start, stage intro, demo, high score) runs it; each has its steps and two halves of the picture, the maze's
 * part of 224 x 224 and the panel of 64 beside it. */
#include "sequence/RallyX.h"

#include <math.h>
#include <string.h>

#include "rr/rr_view.h"
#include "sequence/SpriteQuad.h"
#include "sequence/SpriteRect.h"
#include "sound/SeBank.h"
#include "swg/SwgPlayer.h"
#include "sound/StreamChannels.h"
#include "system/Graphics.h"
#include "system/MainLoopJob.h"

int8_t g_rallyXStageSelect = 1;
uint32_t g_rallyXHighScores[2] = { 20000, 2000 };
int32_t g_rallyXLives = 3;
float g_rallyXSeVolume = 1.0f;
float g_rallyXBgmVolume = 0.8f;

SoundQueue g_rallyXSounds;
int8_t g_rallyXCodeStep;
int8_t g_rallyXHiddenMode;
int8_t g_rallyXNewHighScore;
int8_t g_rallyXDemo;
int8_t g_rallyXGameEnded;
int8_t g_rallyXAttract;
int32_t g_rallyXState;
int32_t g_rallyXNextState;
int32_t g_rallyXStateDelay;
int32_t g_rallyXStateFrames;
int32_t g_rallyXPhase;
int32_t g_rallyXExtraLives;
uint32_t g_rallyXScore;
int32_t g_rallyXFlagsTaken;
int32_t g_rallyXCaught;
int32_t g_rallyXSpecialTaken;
int32_t g_rallyXFlagStreak;
int32_t g_rallyXFuel;
int32_t g_rallyXFuelBeforeCount;
int32_t g_rallyXScoreAfterCount;
int32_t g_rallyXBonusEarned;
RallyXCar g_rallyXEnemies[7];
RallyXCar g_rallyXPlayer;
int32_t g_rallyXFuelWarned;
int32_t g_rallyXLastPad;
int8_t g_rallyXOutOfFuel;
int32_t g_rallyXContinueStage;
int32_t g_rallyXTitleLastPad;

/* The pad's bits, RallyXStep. */
enum {
    BIT_UP = 1, BIT_DOWN = 2, BIT_LEFT = 4, BIT_RIGHT = 8, BIT_CIRCLE = 0x10, BIT_START = 0x20, BIT_R = 0x40,
    BIT_L = 0x80, BIT_CROSS = 0x100, BIT_TRIANGLE = 0x200
};

/* g_rallyXPhase: what the round is at; 0 while it is played. */
enum {
    PHASE_COUNT_IN = 1,         /* two seconds before the start */
    PHASE_GAME_OVER = 4,
    PHASE_ROUND_OVER = 8,
    PHASE_COUNT_FUEL = 0x10,    /* the fuel left becomes points */
    PHASE_ALL_FLAGS = 0x20,
    PHASE_CAR_LOST = 0x40,
    PHASE_LUCKY_COUNT = 0x80,   /* the lucky flag counts the fuel too, and the round goes on */
    PHASE_LUCKY_FLAG = 0x100,
    PHASE_PAUSED = 0x400
};

enum { FULL_TANK = 0x9600, EFFECTS = 11, FLAGS_IN_ROUND = 10, CELL_ROCK = 17 };

/* The effects of the sound bank. */
enum {
    SOUND_ENGINE_ACROSS = 0, SOUND_ENGINE_ALONG = 1, SOUND_FLAG = 3, SOUND_SPECIAL_FLAG = 4, SOUND_COUNT = 5,
    SOUND_CRASH = 6, SOUND_CLEAR = 7, SOUND_FUEL_LOW = 8, SOUND_EXTRA_CAR = 9, SOUND_CODE = 10
};

static const RallyXStage *Stage(void)
{
    return &g_rallyXStageList[g_rallyXStage];
}
static int IsChallengingStage(void)
{
    return Stage()->challenging == 1;
}

/* From the first stage of a list: the normal one or the hidden one. */
static void SelectStages(int mode)
{
    g_rallyXStage = 0;
    g_rallyXStageMode = (int8_t)mode;
    g_rallyXStageList = mode ? g_rallyXHiddenStages : g_rallyXNormalStages;
}

/* ---- the sounds ---- */
static void PlayBgm(const char *name)
{
    StartStreamChannel(0, CPackage_FindFile(&g_rallyXBgmPackage, name));
    SetStreamChannelVolume(0, g_rallyXBgmVolume);
}

/* The round's music waits until the channel is free. */
static void PlayRoundBgm(void)
{
    const void *music = CPackage_FindFile(&g_rallyXBgmPackage, "BGM1");

    while (StartStreamChannel(0, music) != 0 && GetAtracState(0) != CHAN_FREE)
        WaitVblank();
    SetStreamChannelVolume(0, g_rallyXBgmVolume);
}

static void PlayEffect(int id)
{
    CSeBank_Play(CSeBank_GetInstance(), id);
}

static int HasVoice(int id)
{
    return g_rallyXSounds.voice[id] != -1;
}

static void QueueEffect(int id)
{
    SoundQueue *b = &g_rallyXSounds;

    if (b->count < EFFECTS)
        b->queue[b->count++] = id;
}

static void StopEffect(int id)
{
    if (HasVoice(id)) {
        CSeBank_StopChannel(CSeBank_GetInstance(), g_rallyXSounds.voice[id]);
        g_rallyXSounds.voice[id] = -1;
    }
}

static void SetVoiceVolume(int id, float volume)
{
    if (HasVoice(id))
        CSeBank_SetChannelVolume(CSeBank_GetInstance(), g_rallyXSounds.voice[id], volume);
}

static void ClearSounds(void)
{
    for (int i = 0; i < EFFECTS; i++) {
        g_rallyXSounds.voice[i] = -1;
        g_rallyXSounds.queue[i] = -1;
    }
    g_rallyXSounds.count = 0;
}

/* Stops all that sounds or waits; only this effect follows. */
static void StopAllFor(int id)
{
    for (int i = 0; i < EFFECTS; i++)
        StopEffect(i);
    ClearSounds();
    g_rallyXSounds.queue[0] = id;
    g_rallyXSounds.count = 1;
}

/* @from 0x031a94
   Starts the first effect that waits if nothing plays it yet, and frees the voices that have ended. */
void RallyXStepSounds(SoundQueue *b)
{
    if (b->queue[0] == -1)
        b->count = 0;
    if (b->count != 0) {
        int id = b->queue[0];

        if (b->voice[id] == -1)
            b->voice[id] = CSeBank_Play(CSeBank_GetInstance(), id);
        if (b->voice[id] != -1) {
            b->count--;
            for (int i = 0; i < b->count; i++)
                b->queue[i] = b->queue[i + 1];
        }
    }
    for (int i = 0; i < EFFECTS; i++)
        if (b->voice[i] != -1 && CSeBank_IsChannelFree(CSeBank_GetInstance(), b->voice[i]))
            b->voice[i] = -1;
}

/* ---- the game's life ---- */
/* The title and its demo. */
static int IsAttractState(int state)
{
    return state == RALLYX_TITLE || state == RALLYX_DEMO;
}

/* @from 0x02dfb4 */
void RallyXSetState(int state)
{
    const RallyXState *old = &g_rallyXStates[g_rallyXState];

    if (old->exit)
        old->exit();
    if (g_rallyXState != RALLYX_ROUND_START)
        FinishStreamChannel(0);
    if (g_rallyXState == RALLYX_DEMO)
        CSeBank_EnableAll(CSeBank_GetInstance());
    if (IsAttractState(g_rallyXState))
        g_rallyXAttract = 0;
    CSeBank_StopAll(CSeBank_GetInstance());
    g_rallyXStateFrames = 0;
    g_rallyXState = state;
    if (g_rallyXStates[state].enter)
        g_rallyXStates[state].enter();
    if (g_rallyXState == RALLYX_ROUND_START)
        PlayBgm("START");
    if (g_rallyXState == RALLYX_STAGE_INTRO)
        PlayBgm("START2");
    if (g_rallyXState == RALLYX_HIGH_SCORE)
        PlayBgm("HIGH");
    if (g_rallyXState == RALLYX_DEMO)
        CSeBank_DisableAll(CSeBank_GetInstance());
    if (IsAttractState(g_rallyXState))
        g_rallyXAttract = 1;
}

/* @from 0x02e264 */
void RallyXBegin(int demo)
{
    g_rallyXDemo = (int8_t)demo;
    g_rallyXContinueStage = 0;
    g_rallyXGameEnded = 0;
    g_rallyXLastPad = 0;
    g_rallyXPhase = 0;
    g_rallyXAttract = 0;
    g_rallyXHiddenMode = 0;
    if (g_rallyXHighScores[0] < 20000)
        g_rallyXHighScores[0] = 20000;
    if (g_rallyXHighScores[1] < 2000)
        g_rallyXHighScores[1] = 2000;
    g_rallyXBonusEarned = 0;
    ClearSounds();
    SelectStages(g_rallyXHiddenMode);
    if (g_rallyXDemo) {
        RallyXNewGame();
        RallyXSetState(RALLYX_PLAY);
    } else {
        RallyXSetState(RALLYX_TITLE);
    }
    g_rallyXSeVolume = CSeBank_GetVolume(CSeBank_GetInstance());
}

/* @from 0x02e380
   Begins at the first stage unless another was chosen. */
void RallyXNewGame(void)
{
    g_rallyXLives = 3;
    g_rallyXScore = 0;
    g_rallyXExtraLives = 0;
    g_rallyXNewHighScore = 0;
    if (!g_rallyXStageSelect)
        SelectStages(g_rallyXHiddenMode);
    RallyXStartRound();
}

/* Puts a car into a cell, at rest and heading up. */
static void PlaceCar(RallyXCar *c, int cx, int cy, int speed)
{
    c->cx = (int16_t)cx;
    c->cy = (int16_t)cy;
    c->x = (int16_t)(cx * 384 + 192);
    c->y = (int16_t)(cy * 384 + 192);
    c->trail[0] = c->trail[1] = (int16_t)(cy * 32 + cx);
    c->dir = RALLY_UP;
    c->angle = 0;
    c->want = -1;
    c->spin = 0;
    c->smoke = 0;
    c->moved = 1;
    c->slideX = 0;
    c->slideY = 0;
    c->speed = (int16_t)speed;
}

static void PlaceEnemy(int i, int speed)
{
    RallyXCar *c = &g_rallyXEnemies[i];
    int cell = g_rallyMap->enemyStart[i];

    PlaceCar(c, cell % 32, cell / 32, speed);
    if (i == 5 || i == 6) {
        c->dir = RALLY_DOWN;
        c->angle = RALLY_DOWN * 48;
    }
}

/* What only the start of a round does to a car. */
static void StartCar(RallyXCar *c, int enemy, RallyXDriver think)
{
    c->thought = (uint16_t)c->cell;
    c->enemy = (int16_t)enemy;
    c->think = think;
    for (int i = 2; i < RR_COUNT(c->trail); i++)
        c->trail[i] = c->trail[0];
}

/* @from 0x02e400 */
void RallyXStartRound(void)
{
    g_rallyMap = g_rallyXMaps[Stage()->map];
    PlaceMazeMarks();
    PlaceCar(&g_rallyXPlayer, g_rallyMap->startX, g_rallyMap->startY, 2);
    StartCar(&g_rallyXPlayer, 0, NULL);
    for (int i = 0; i < Stage()->enemies; i++) {
        PlaceEnemy(i, 2);
        StartCar(&g_rallyXEnemies[i], 1, g_rallyXDrivers[Stage()->driver[i]]);
    }
    g_rallyXFlagsTaken = 0;
    RallyXResetRound();
}

/* @from 0x02e664 */
void RallyXTitleEnter(void)
{
    g_rallyXStageSelect = 0;
    g_rallyXCodeStep = 0;
    SelectStages(g_rallyXHiddenMode);
}

/* @from 0x02e6ac
   The hidden mode's demo is its fifth stage. */
void RallyXDemoEnter(void)
{
    if (g_rallyXHiddenMode) {
        SelectStages(g_rallyXHiddenMode);
        g_rallyXStage = 4;
        RallyXStartRound();
    }
}

/* The view goes to the start: nothing on the maze has moved there. */
static void CutPicture(void)
{
    gfx_object_cut(g_rallyMap);
    for (int i = 0; i < RR_COUNT(g_rallyXEnemies); i++)
        gfx_object_cut(&g_rallyXEnemies[i]);
    for (int i = 0; i < RR_COUNT(g_rallyXFlags); i++)
        gfx_object_cut(&g_rallyXFlags[i]);
}

/* @from 0x02e704 */
void RallyXResetRound(void)
{
    PlaceCar(&g_rallyXPlayer, g_rallyMap->startX, g_rallyMap->startY, Stage()->speed);
    for (int i = 0; i < Stage()->enemies; i++)
        PlaceEnemy(i, Stage()->enemySpeed);
    g_rallyXPhase = PHASE_COUNT_IN;
    g_rallyXFuel = FULL_TANK;
    g_rallyXStateFrames = 0;
    g_rallyXCaught = 0;
    g_rallyXSpecialTaken = 0;
    g_rallyXFlagStreak = 0;
    g_rallyXStateDelay = 0;
    ClearMazeMarks();
    CutPicture();
}

/* @from 0x02e8e8
   At the end the gauge is as it was before, and the score exactly what the fuel gives. */
int RallyXCountFuel(int start)
{
    if (start) {
        g_rallyXFuelBeforeCount = g_rallyXFuel;
        g_rallyXScoreAfterCount = (int32_t)(g_rallyXScore + (uint32_t)((g_rallyXFuel / 6 * 5 >> 4) / 10 * 10));
    }
    if (g_rallyXFuel <= 0) {
        g_rallyXFuel = g_rallyXFuelBeforeCount;
        g_rallyXScore = (uint32_t)g_rallyXScoreAfterCount;
        return 0;
    }
    if (g_rallyXFuel < 160) {
        g_rallyXScore += (uint32_t)(g_rallyXFuel / 6 * 5 >> 4);
        g_rallyXFuel = 0;
    } else {
        g_rallyXFuel -= 160;
        g_rallyXScore += 8;
    }
    return 1;
}

/* @from 0x02e9e8 */
void RallyXEnd(void)
{
    FinishStreamChannel(0);
    CSeBank_StopAll(CSeBank_GetInstance());
    CSeBank_SetVolume(CSeBank_GetInstance(), g_rallyXSeVolume);
}

/* An extra car at 20000 and at 80000 points. */
static void GiveExtraLives(void)
{
    static const uint32_t points[2] = { 20000, 80000 };

    if (g_rallyXExtraLives < 2 && g_rallyXScore >= points[g_rallyXExtraLives]) {
        g_rallyXLives++;
        g_rallyXExtraLives++;
        PlayEffect(SOUND_EXTRA_CAR);
    }
}

/* @from 0x02ea2c */
void RallyXStep(int pad)
{
    RallyXStepSounds(&g_rallyXSounds);
    StepSpriteCounter();
    if (!(g_rallyXPhase & PHASE_PAUSED)) {
        if (g_rallyXStateDelay > 0) {
            if (--g_rallyXStateDelay == 0)
                RallyXSetState(g_rallyXNextState);
            return;
        }
        g_rallyXStateFrames++;
        GiveExtraLives();
        if (g_rallyXScore >= 50000)
            g_rallyXBonusEarned = 1;
        if (g_rallyXHighScores[g_rallyXHiddenMode] < g_rallyXScore) {
            g_rallyXHighScores[g_rallyXHiddenMode] = g_rallyXScore;
            g_rallyXNewHighScore = 1;
        }
    }
    g_rallyXStates[g_rallyXState].update(pad);
    g_rallyXLastPad = pad;
}

/* @from 0x02ebc8 */
void RallyXDraw(void)
{
    g_rallyXStates[g_rallyXState].draw();
    g_rallyXStates[g_rallyXState].draw2();
}

/* ---- the states ---- */
/* @from 0x02ec38
   R, triangle, L, L, circle, cross one after another let the stage be chosen, with left and right. L, R and up
   together change to the hidden mode and back. START begins, with circle held at the stage last played. */
void RallyXTitleUpdate(int pad)
{
    static const int code[6] = { BIT_R, BIT_TRIANGLE, BIT_L, BIT_L, BIT_CIRCLE, BIT_CROSS };
    int pressed = pad & ~g_rallyXTitleLastPad;
    int count = g_rallyXStageCount[g_rallyXStageMode];

    if (g_rallyXTitleLastPad != pad && pad != 0) {
        int step = g_rallyXCodeStep;

        if (step < 0 || step > 5 || !(pad & code[step])) {
            g_rallyXCodeStep = 0;
        } else if (step < 5) {
            g_rallyXCodeStep++;
        } else {
            g_rallyXStageSelect = 1;
            PlayEffect(SOUND_CODE);
        }
        if ((pad & BIT_L) && (pad & BIT_R) && (pad & BIT_UP)) {
            g_rallyXHiddenMode = !g_rallyXHiddenMode;
            g_rallyXStateFrames = 0;
            g_rallyXContinueStage = 0;
            SelectStages(g_rallyXHiddenMode);
            count = g_rallyXStageCount[g_rallyXStageMode];
        }
    }
    if (g_rallyXStageSelect) {
        if (pressed & BIT_LEFT)
            g_rallyXStage = (int8_t)(g_rallyXStage > 0 ? (g_rallyXStage - 1) % count : count - 1);
        if (pressed & BIT_RIGHT)
            g_rallyXStage = (int8_t)((g_rallyXStage + 1) % count);
    }
    g_rallyXTitleLastPad = pad;
    if (pad & BIT_START) {
        if (pad & BIT_CIRCLE) {
            g_rallyXStageSelect = 1;
            g_rallyXStage = (int8_t)g_rallyXContinueStage;
        }
        RallyXSetState(RALLYX_ROUND_START);
        RallyXStartRound();
    }
}

/* START holds the game and lets it go on; not in the demo while the title loads, nor once it is over. */
static void StepPause(void)
{
    if (g_rallyXPhase & PHASE_PAUSED) {
        g_rallyXPhase &= ~PHASE_PAUSED;
        SetStreamChannelVolume(0, g_rallyXBgmVolume);
        CSeBank_SetVolume(CSeBank_GetInstance(), g_rallyXSeVolume);
    } else if (!g_rallyXDemo && !(g_rallyXPhase & PHASE_GAME_OVER)) {
        g_rallyXPhase |= PHASE_PAUSED;
        SetStreamChannelVolume(0, 0.0f);
        g_rallyXSeVolume = CSeBank_GetVolume(CSeBank_GetInstance());
        CSeBank_SetVolume(CSeBank_GetInstance(), 0.0f);
    }
}

/* What goes on before, between and after play. The first of the bits that is set decides. */
static void StepPhase(void)
{
    if (g_rallyXPhase & PHASE_COUNT_IN) {
        if (g_rallyXStateFrames > 120) {
            g_rallyXPhase &= ~PHASE_COUNT_IN;
            g_rallyXStateFrames = 0;
            FinishStreamChannel(0);
            if (IsChallengingStage())
                PlayBgm("BGM2");
            else
                PlayRoundBgm();
            ClearSounds();
            g_rallyXFuelWarned = 0;
            g_rallyXOutOfFuel = 0;
        }
    } else if (g_rallyXPhase & PHASE_GAME_OVER) {
        g_rallyXContinueStage = g_rallyXStage;
        if (g_rallyXStateFrames > 180) {
            if (g_rallyXDemo) {
                g_rallyXGameEnded = 1;
                g_rallyXStateFrames = 0;
            } else {
                RallyXSetState(g_rallyXNewHighScore ? RALLYX_HIGH_SCORE : RALLYX_TITLE);
            }
        }
    } else if (g_rallyXPhase & PHASE_ROUND_OVER) {
        if (g_rallyXStateFrames > 60) {
            g_rallyXStage = (int8_t)((g_rallyXStage + 1) % g_rallyXStageCount[g_rallyXStageMode]);
            RallyXStartRound();
            RallyXSetState(IsChallengingStage() ? RALLYX_STAGE_INTRO : RALLYX_PLAY);
        }
    } else if (g_rallyXPhase & PHASE_COUNT_FUEL) {
        if (!RallyXCountFuel(0)) {
            StopEffect(SOUND_COUNT);
            g_rallyXStateFrames = 0;
            g_rallyXPhase |= PHASE_ROUND_OVER;
            g_rallyXFuel = 0;
        }
    } else if (g_rallyXPhase & PHASE_ALL_FLAGS) {
        if (g_rallyXStateFrames > 150) {
            g_rallyXStateFrames = 0;
            g_rallyXPhase |= PHASE_COUNT_FUEL;
            RallyXCountFuel(1);
            QueueEffect(SOUND_COUNT);
        }
    } else if (g_rallyXPhase & PHASE_CAR_LOST) {
        if (g_rallyXStateFrames > 120) {
            if (g_rallyXLives > 0) {
                RallyXResetRound();
            } else {
                g_rallyXPhase |= PHASE_GAME_OVER;
                g_rallyXStateFrames = 0;
            }
        }
    } else if (g_rallyXPhase & PHASE_LUCKY_COUNT) {
        if (!RallyXCountFuel(0)) {
            g_rallyXPhase = 0;
            StopEffect(SOUND_COUNT);
        }
    } else if (g_rallyXPhase & PHASE_LUCKY_FLAG) {
        if (!RallyXCountFuel(1))
            g_rallyXPhase = 0;
        else
            g_rallyXPhase = (g_rallyXPhase & ~PHASE_LUCKY_FLAG) | PHASE_LUCKY_COUNT;
    }
}

static void Steer(int dir)
{
    g_rallyXPlayer.turn = g_rallyXPlayer.want = (int16_t)dir;
}

/* The flag in the player's cell, NULL without one. */
static RallyXFlag *FlagUnderPlayer(void)
{
    for (int i = 0; i < g_rallyXFlagNum; i++) {
        RallyXFlag *f = &g_rallyXFlags[i];

        if (f->state != 0 && f->state < 4 && f->cx == g_rallyXPlayer.cx && f->cy == g_rallyXPlayer.cy) {
            g_rallyMap->cell[g_rallyXPlayer.cell] &= 0x80;
            return f;
        }
    }
    return NULL;
}

/* Each flag gives a hundred more than the one before; the special one doubles it and all that follow. The
   lucky one counts the fuel into the score at once. */
static void TakeFlag(RallyXFlag *f)
{
    if (f->state == 3 && g_rallyXFuel > 0) {
        g_rallyXPhase |= PHASE_LUCKY_FLAG;
        QueueEffect(SOUND_FLAG);
        QueueEffect(SOUND_COUNT);
        StopEffect(SOUND_ENGINE_ACROSS);
        StopEffect(SOUND_ENGINE_ALONG);
    } else if (f->state == 2) {
        g_rallyXSpecialTaken = 1;
        QueueEffect(SOUND_SPECIAL_FLAG);
    } else {
        QueueEffect(SOUND_FLAG);
    }
    g_rallyXScore += (uint32_t)((g_rallyXFlagStreak + 1) * (g_rallyXSpecialTaken ? 200 : 100));
    f->state = (int8_t)(g_rallyXFlagStreak + 4);
    g_rallyXFlagStreak++;
    g_rallyXFlagsTaken++;
}

/* Out of fuel the player slows down and the enemies speed up, once. */
static void BurnFuel(void)
{
    if (g_rallyXFuel > 0) {
        g_rallyXFuel -= 7;
        if (g_rallyXFuel <= 0 && !g_rallyXOutOfFuel) {
            g_rallyXPlayer.speed -= 19;
            for (int i = 0; i < Stage()->enemies; i++)
                g_rallyXEnemies[i].speed += 16;
            g_rallyXOutOfFuel = 1;
            g_rallyXFuel = 0;
        }
    }
    if (g_rallyXFuel / 40 >> 4 < 11 && !g_rallyXFuelWarned) {
        QueueEffect(SOUND_FUEL_LOW);
        g_rallyXFuelWarned = 1;
    }
}

static int IsOnRock(void)
{
    return (g_rallyMap->cell[g_rallyXPlayer.cell] & 0x7f) == CELL_ROCK;
}

/* Drives the enemies, or lets them stand, and sees whether one has caught the player. */
static void StepEnemies(int drive)
{
    for (int i = 0; i < Stage()->enemies; i++) {
        RallyXCar *c = &g_rallyXEnemies[i];

        if (drive) {
            RunEnemyDriver(c, &g_rallyXPlayer);
            MoveCar(c);
        }
        if (IsWithinCatchRange(c, (uint16_t)g_rallyXPlayer.x >> 4, (uint16_t)g_rallyXPlayer.y >> 4))
            g_rallyXCaught = 1;
    }
}

/* @from 0x02ef14
   The enemies start two seconds after the player; in a challenging stage they wait until the fuel is gone, and
   a crash there costs no car. */
void RallyXPlayUpdate(int pad)
{
    int along;
    RallyXFlag *f;

    if ((pad & BIT_START) && !(g_rallyXLastPad & BIT_START))
        StepPause();
    if (g_rallyXPhase & PHASE_PAUSED)
        return;
    if (g_rallyXPhase & (PHASE_COUNT_IN | PHASE_GAME_OVER | PHASE_ROUND_OVER | PHASE_COUNT_FUEL | PHASE_ALL_FLAGS |
                         PHASE_CAR_LOST | PHASE_LUCKY_COUNT | PHASE_LUCKY_FLAG)) {
        StepPhase();
        return;
    }

    if (pad & BIT_UP)
        Steer(RALLY_UP);
    else if (pad & BIT_DOWN)
        Steer(RALLY_DOWN);
    else if (pad & BIT_LEFT)
        Steer(RALLY_LEFT);
    else if (pad & BIT_RIGHT)
        Steer(RALLY_RIGHT);
    if ((pad & BIT_CIRCLE) && !(g_rallyXLastPad & BIT_CIRCLE) && !IsChallengingStage())
        BuySmoke(&g_rallyXPlayer, &g_rallyXFuel);
    TakeTurn(&g_rallyXPlayer);
    MoveCar(&g_rallyXPlayer);
    LaySmoke(&g_rallyXPlayer);

    /* the engine has one sound for up and down and another for left and right */
    if (!HasVoice(SOUND_ENGINE_ALONG))
        QueueEffect(SOUND_ENGINE_ALONG);
    if (!HasVoice(SOUND_ENGINE_ACROSS))
        QueueEffect(SOUND_ENGINE_ACROSS);
    along = g_rallyXPlayer.dir == RALLY_UP || g_rallyXPlayer.dir == RALLY_DOWN;
    SetVoiceVolume(SOUND_ENGINE_ALONG, along ? 1.0f : 0.0f);
    SetVoiceVolume(SOUND_ENGINE_ACROSS, along ? 0.0f : 1.0f);

    f = FlagUnderPlayer();
    if (f)
        TakeFlag(f);
    if (IsOnRock())
        g_rallyXCaught = 1;
    BurnFuel();
    if (g_rallyXStateFrames >= 120)
        StepEnemies(!IsChallengingStage() || g_rallyXFuel <= 0);

    if (g_rallyXCaught) {
        g_rallyXStateFrames = 0;
        if (!IsChallengingStage()) {
            g_rallyXLives--;
            g_rallyXPhase |= PHASE_CAR_LOST;
        } else {
            g_rallyXPhase |= PHASE_ROUND_OVER;
        }
        FinishStreamChannel(0);
        StopAllFor(SOUND_CRASH);
    }
    if (g_rallyXFlagsTaken >= FLAGS_IN_ROUND) {
        g_rallyXPhase |= PHASE_ALL_FLAGS;
        g_rallyXStateFrames = 0;
        FinishStreamChannel(0);
        StopAllFor(SOUND_CLEAR);
    }
}

/* @from 0x02fc50
   The car drives by itself until it is caught or has all flags, three seconds before the title comes back. START
   begins a game, circle goes back at once. */
void RallyXDemoUpdate(int pad)
{
    RallyXFlag *f;

    AutopilotDrive(&g_rallyXPlayer, g_rallyXEnemies);
    MoveCar(&g_rallyXPlayer);
    LaySmoke(&g_rallyXPlayer);
    f = FlagUnderPlayer();
    if (f) {
        f->state = (int8_t)(g_rallyXFlagStreak + 4);
        g_rallyXFlagStreak++;
    }
    if (IsOnRock())
        g_rallyXCaught = 1;
    if (g_rallyXStateFrames >= 120)
        StepEnemies(1);
    if (pad & BIT_START) {
        RallyXSetState(RALLYX_ROUND_START);
    } else if (g_rallyXCaught || g_rallyXFlagStreak >= FLAGS_IN_ROUND) {
        g_rallyXStateDelay = 180;
        g_rallyXNextState = RALLYX_TITLE;
    } else if (pad & BIT_CIRCLE) {
        RallyXSetState(RALLYX_TITLE);
    }
}

/* @from 0x02fec4 */
void RallyXEmptyHandler(int pad)
{
    (void)pad;
}

/* @from 0x02fecc */
void RallyXRoundStartUpdate(int pad)
{
    (void)pad;
    if (g_rallyXStateFrames > 180) {
        RallyXSetState(RALLYX_PLAY);
        g_rallyXContinueStage = 0;
    }
}

/* @from 0x02ff08 */
void RallyXHighScoreUpdate(int pad)
{
    (void)pad;
    if (g_rallyXStateFrames > 480)
        RallyXSetState(RALLYX_TITLE);
}

/* ---- the picture ---- */
#define WHITE 0xffffffffu
#define RED 0xff0000ffu
#define YELLOW 0xff00ffffu
#define BLACK 0xff000000u

/* Texts are the numbers of glyphs: 16 to 25 the digits, 32 to 57 the letters, 15 a space. */
#define DRAW_TEXT(x, y, text, colour) DrawGlyphText(x, y, text, RR_COUNT(text), colour)
#define DIGIT(n) (uint8_t)((n) + 16)

static const char s_game[] = { 38, 32, 44, 36 };
static const char s_over[] = { 46, 53, 36, 49 };
static const char s_pause[] = { 47, 32, 52, 50, 36 };
static const char s_hiScore[] = { 39, 40, 13, 50, 34, 46, 49, 36 };
static const char s_score[] = { 50, 34, 46, 49, 36 };
static const char s_round[] = { 49, 46, 52, 45, 35 };

/* NEW RALLY-X, CAST, and who is in it: MY CAR, DEVIL CAR, CHECK POINT, SPECIAL CHECK POINT, LUCKY CHECK
   POINT, ROCK (DANGER), SMOKE SCREEN. As DrawGlyphMessage reads it. */
static const uint8_t s_titleHidden[] = {
    61, 67, 16, 60, 255, 0, 0, 45, 36, 54, 15, 49, 32, 43, 43, 56, 13, 55, 63, 10, 61, 91, 32, 60, 255, 255,
    255, 34, 32, 50, 51, 63, 10, 61, 24, 46, 64, 63, 2, 61, 59, 56, 44, 56, 15, 34, 32, 49, 63, 10, 61, 24,
    64, 65, 63, 2, 61, 59, 72, 35, 36, 53, 40, 43, 15, 34, 32, 49, 63, 10, 61, 24, 82, 66, 63, 2, 61, 59, 88,
    34, 39, 36, 34, 42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, 98, 67, 63, 2, 61, 59, 104, 50, 47, 36, 34,
    40, 32, 43, 15, 34, 39, 36, 34, 42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, 114, 68, 63, 2, 61, 59, 120,
    43, 52, 34, 42, 56, 15, 34, 39, 36, 34, 42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, 136, 69, 63, 2, 61,
    59, 144, 49, 46, 34, 42, 15, 8, 15, 35, 32, 45, 38, 36, 49, 15, 1, 15, 9, 63, 10, 61, 24, 160, 70, 63, 10,
    61, 59, 168, 50, 44, 46, 42, 36, 15, 50, 34, 49, 36, 36, 45, 63, 10, 61, 89, 199, 71, 72, 73, 74, 75, 63,
    30, 62
};
/* The same with RED CAR. */
static const uint8_t s_title[] = {
    61, 67, 16, 60, 255, 0, 0, 45, 36, 54, 15, 49, 32, 43, 43, 56, 13, 55, 63, 10, 61, 91, 32, 60, 255, 255,
    255, 34, 32, 50, 51, 63, 10, 61, 24, 46, 64, 63, 2, 61, 59, 56, 44, 56, 15, 34, 32, 49, 63, 10, 61, 24,
    64, 65, 63, 2, 61, 59, 72, 49, 36, 35, 15, 34, 32, 49, 63, 10, 61, 24, 82, 66, 63, 2, 61, 59, 88, 34, 39,
    36, 34, 42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, 98, 67, 63, 2, 61, 59, 104, 50, 47, 36, 34, 40, 32,
    43, 15, 34, 39, 36, 34, 42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, 114, 68, 63, 2, 61, 59, 120, 43, 52,
    34, 42, 56, 15, 34, 39, 36, 34, 42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, 136, 69, 63, 2, 61, 59, 144,
    49, 46, 34, 42, 15, 8, 15, 35, 32, 45, 38, 36, 49, 15, 1, 15, 9, 63, 10, 61, 24, 160, 70, 63, 10, 61, 59,
    168, 50, 44, 46, 42, 36, 15, 50, 34, 49, 36, 36, 45, 63, 10, 61, 89, 199, 71, 72, 73, 74, 75, 63, 30, 62
};

/* In an upright window the panel is not beside the maze but below it, in three pieces: the map with the fuel gauge at
   the right, the scores and the cars left at the left. What is drawn from here on belongs to that one. */
enum { PART_MAZE, PART_SCORES, PART_MAP, PART_CARS };
/* The menu's line at the foot, which says how to begin and quit, stays free (SwgTall.c). */
#define LINE_HIGH (26.0f * SWG_HELP_SCALE)
static void BeginPart(int part)
{
    enum { GAP = 8, HIGH = 224 + GAP + 136 };
    static const struct {
        float x, y;                     /* in the original's 480 x 272 */
        float toX, toY;                 /* from the maze's corner */
    } at[4] = { { 96, 10, 0, 0 }, { 320, 10, 24, 224 + GAP }, { 320, 66, 136, 224 + GAP }, { 320, 202, 24, HIGH - 24 } };
    const RrView *v = rr_view();
    float k, foot = v->safe_y1 - LINE_HIGH;

    if (!v->tall)
        return;
    k = rr_minf(464.0f / 224.0f, (foot - v->safe_y0 - 16.0f) / HIGH);
    gfx_place(GetSpriteListCursor(), k, 240.0f + (at[part].toX - 112.0f - at[part].x) * k,
              k, (v->safe_y0 + foot) * 0.5f + (at[part].toY - HIGH * 0.5f - at[part].y) * k);
}

static void DrawBox(int x, int y, int w, int h, uint32_t colour)
{
    AppendTextureEnable(0);
    AppendSpriteColour(colour);
    SetSpriteSize(w, h);
    DrawSpriteQuad(x, y, 0, 0);
}

/* An upright window is black down to the menu's line. */
void RallyXClearTall(void)
{
    const RrView *v = rr_view();
    int top = (int)floorf(v->y0), foot = (int)(v->safe_y1 - LINE_HIGH);

    if (v->tall)
        DrawBox((int)floorf(v->x0) - 97, top - 10, (int)(v->x1 - v->x0) + 2, foot - top, BLACK);
}

/* The maze's part of the picture, in one colour. */
static void ClearField(uint32_t colour)
{
    BeginPart(PART_MAZE);
    AppendRect(0, 0, 224, 224);
    DrawBox(0, 0, 288, 224, colour);
}
static uint32_t FieldColour(void)
{
    return g_rallyXHiddenMode ? 0xffa0a0a0u : 0xff4797ffu;
}

static void DrawGameOver(void)
{
    DRAW_TEXT(96, 104, s_game, WHITE);
    DRAW_TEXT(96, 112, s_over, WHITE);
}

/* @from 0x02ff40
   A glyph comes every four frames. After the last the demo begins, unless the stage is being chosen. */
void RallyXDrawTitle(void)
{
    ClearField(FieldColour());
    if (DrawGlyphMessage(g_rallyXHiddenMode ? s_titleHidden : s_title, g_rallyXStateFrames / 4, g_rallyXHiddenMode))
        return;
    if (!g_rallyXStageSelect) {
        RallyXNewGame();
        RallyXSetState(RALLYX_DEMO);
    }
}

/* @from 0x030148 */
void RallyXDrawRoundStart(void)
{
    static const char first[] = { 17, 50, 51 };                         /* 1ST */
    static const char second[] = { 18, 45, 35 };                        /* 2ND */
    static const char bonus[] = { 33, 46, 45, 52, 50, 15, 37, 46, 49 }; /* BONUS FOR */
    static const char pts[] = { 47, 51, 50 };                           /* PTS */
    static const char copyright[] = {                                   /* (C) 1980 1981 2004 NAMCO LTD. */
        59, 15, 17, 25, 24, 16, 15, 17, 25, 24, 17, 15, 18, 16, 16, 20, 15, 45, 32, 44, 34, 46, 15, 43, 51, 35, 14
    };
    static const char rights[] = {                                      /* ALL RIGHTS RESERVED. */
        32, 43, 43, 15, 49, 40, 38, 39, 51, 50, 15, 49, 36, 50, 36, 49, 53, 36, 35, 14
    };

    ClearField(BLACK);
    DRAW_TEXT(23, 98, first, WHITE);
    DRAW_TEXT(23, 114, second, WHITE);
    DRAW_TEXT(55, 98, bonus, WHITE);
    DRAW_TEXT(55, 114, bonus, WHITE);
    DrawGlyphNumber(181, 98, 20000, WHITE);
    DrawGlyphNumber(181, 114, 80000, WHITE);
    DRAW_TEXT(191, 98, pts, WHITE);
    DRAW_TEXT(191, 114, pts, WHITE);
    DRAW_TEXT(10, 186, copyright, RED);
    DRAW_TEXT(27, 202, rights, RED);
}

/* @from 0x0304a0
   The score blinks between two marks. */
void RallyXDrawHighScore(void)
{
    static const char didIt[] = { 56, 46, 52, 15, 35, 40, 35, 15, 40, 51, 15, 1, 1 };   /* YOU DID IT !! */
    static const char theHigh[] = { 51, 39, 36, 15, 39, 40, 38, 39, 15, 50, 34, 46, 49, 36 };  /* THE HIGH SCORE */
    static const char ofTheDay[] = { 46, 37, 15, 51, 39, 36, 15, 35, 32, 56, 14 };      /* OF THE DAY. */
    /* GO FOR THE WORLD */
    static const char goFor[] = { 38, 46, 15, 37, 46, 49, 15, 51, 39, 36, 15, 54, 46, 49, 43, 35 };
    static const char record[] = { 49, 36, 34, 46, 49, 35, 15, 45, 46, 54, 15, 1, 1 };  /* RECORD NOW !! */

    ClearField(0xff940000u);
    DRAW_TEXT(64, 48, didIt, RED);
    DRAW_TEXT(52, 80, theHigh, BLACK);
    DRAW_TEXT(76, 96, ofTheDay, BLACK);
    if (g_rallyXStateFrames % 61 < 30) {
        char text[12];
        int i = RR_COUNT(text) - 1, n;

        text[i] = 2;
        for (uint32_t v = g_rallyXScore; v != 0; v /= 10)
            text[--i] = (char)(v % 10 + 16);
        text[--i] = 2;
        n = RR_COUNT(text) - i;
        DrawGlyphText(112 - n * 4, 120, &text[i], n, RED);
    }
    DRAW_TEXT(52, 144, goFor, YELLOW);
    DRAW_TEXT(68, 160, record, YELLOW);
}

/* Which of the challenging stages this is. */
static int ChallengeNumber(void)
{
    int stage = g_rallyXStage;

    if (g_rallyXHiddenMode)
        return stage == 2 ? 1 : stage == 8 ? 2 : 3;
    return stage < 3 ? 1 : (stage - 6) / 4 + 2;
}

/* @from 0x0308cc
   CHALLENGING STAGE NO. n, how many rocks and cars, and that the cars do not move until the fuel runs out. Play
   begins when it has been written. */
void RallyXDrawStageIntro(void)
{
    static const uint8_t red[] = { 49, 36, 35, 15 };                    /* RED */
    static const uint8_t devil[] = { 35, 36, 53, 40, 43, 15 };          /* DEVIL */
    const uint8_t head[] = {
        61, 36, 40, 60, 255, 0, 0,
        34, 39, 32, 43, 43, 36, 45, 38, 40, 45, 38, 15, 50, 51, 32, 38, 36,         /* CHALLENGING STAGE */
        63, 2, 61, 92, 63, 60, 255, 255, 255,
        45, 46, 14, DIGIT(ChallengeNumber()),                                       /* NO. */
        63, 2, 61, 83, 88, 69,
        63, 2, 61, 116, 96, 29, 15, DIGIT(Stage()->rocks),
        63, 2, 61, 83, 123, 65,
        63, 2, 61, 116, 128, 29, 15, DIGIT(Stage()->enemies),
        63, 2, 61, 36, 152
    };
    static const uint8_t tail[] = {
        34, 32, 49, 50, 15, 35, 46, 45, 7, 51, 15, 44, 46, 53, 36,                  /* CARS DON'T MOVE */
        63, 2, 61, 28, 167,
        52, 45, 51, 40, 43, 15, 37, 52, 36, 43, 15, 49, 52, 45, 50, 15, 46, 52, 51, 14, /* UNTIL FUEL RUNS OUT. */
        63, 30, 62
    };
    uint8_t text[sizeof head + sizeof devil + sizeof tail];
    size_t n = sizeof head;

    ClearField(FieldColour());
    memcpy(text, head, n);
    if (g_rallyXHiddenMode) {
        memcpy(text + n, devil, sizeof devil);
        n += sizeof devil;
    } else {
        memcpy(text + n, red, sizeof red);
        n += sizeof red;
    }
    memcpy(text + n, tail, sizeof tail);
    if (!DrawGlyphMessage(text, g_rallyXStateFrames / 4, g_rallyXHiddenMode))
        RallyXSetState(RALLYX_PLAY);
}

/* @from 0x031094
   The 12 x 12 cells around the player's car, which stays in the middle. What lies on the maze is named, so that it
   scrolls and drives smoothly between two frames. */
void RallyXDrawMaze(void)
{
    GfxList *l = GetSpriteListCursor();
    int sx = (uint16_t)(((uint16_t)g_rallyXPlayer.x + g_rallyXPlayer.slideX) >> 4);
    int sy = (uint16_t)(((uint16_t)g_rallyXPlayer.y + g_rallyXPlayer.slideY) >> 4);
    int firstCol = sx / 24 - 6, lastCol = sx / 24 + 6;
    int firstRow = sy / 24 - 6, lastRow = sy / 24 + 6;
    int viewX = sx - 100, viewY = sy - 100;
    int left = -32 - sx % 24, top = -32 - sy % 24;
    int32_t u, v;

    BeginPart(PART_MAZE);
    AppendRect(0, 0, 224, 224);
    DrawBox(0, 0, 224, 224, FieldColour());
    AppendTextureEnable(1);
    SetSpriteSize(24, 24);
    for (int r = firstRow; r < lastRow; r++) {
        for (int c = firstCol; c < lastCol; c++) {
            int kind = GetMazeCellKind(c, r);

            if (kind < 1 || kind > 19)
                continue;
            if (kind <= 16)
                AppendSpriteColour(g_rallyXHiddenMode ? 0xff808080u : g_rallyMap->wallColor);
            else
                AppendSpriteColour(WHITE);
            GetHudSlotPosition(kind, &u, &v);
            gfx_object(l, g_rallyMap, ((r + 8) * 64 + c + 8) * 32 + kind);
            DrawSpriteQuad(left + (c - firstCol) * 24, top + (r - firstRow) * 24, u, v);
        }
    }

    AppendSpriteColour(WHITE);
    for (int i = 0; i < g_rallyXFlagNum; i++) {
        RallyXFlag *f = &g_rallyXFlags[i];

        if (f->state == 0)
            continue;
        if (f->cx < firstCol || f->cx > lastCol || f->cy < firstRow || f->cy > lastRow) {
            if (f->state >= 4)
                f->state = 0;                           /* taken, and its points are out of sight */
            continue;
        }
        gfx_object(l, f, f->state);
        DrawFlagIcon(f->cx * 24 - viewX + 12, f->cy * 24 - viewY + 12, f->state, g_rallyXSpecialTaken);
    }
    for (int i = 0; i < Stage()->enemies; i++) {
        const RallyXCar *c = &g_rallyXEnemies[i];

        GetEnemyCarSpriteCell(c->angle >> 4, &u, &v, g_rallyXHiddenMode);
        gfx_object(l, c, 0);
        DrawSpriteQuad(((uint16_t)c->x >> 4) - viewX, ((uint16_t)c->y >> 4) - viewY, u, v);
    }
    gfx_object(l, NULL, 0);
    if (g_rallyXCaught) {
        DrawSpriteQuad(100, 100, 192, 96);
    } else {
        GetPlayerCarSpriteCell(g_rallyXPlayer.angle >> 4, &u, &v);
        DrawSpriteQuad(100, 100, u, v);
    }
    if (g_rallyXPhase & PHASE_GAME_OVER)
        DrawGameOver();
    else if ((g_rallyXPhase & PHASE_PAUSED) && SpriteCounterHigh())
        DRAW_TEXT(92, 108, s_pause, WHITE);
}

/* The panel beside the maze: black, with the high score at the top. */
static void ClearPanel(void)
{
    BeginPart(PART_SCORES);
    AppendRect(224, 0, 64, 224);
    if (!rr_view()->tall)               /* there all of it is black: RallyXClearTall */
        DrawBox(224, 0, 64, 224, BLACK);
}
static void DrawHighScore(void)
{
    BeginPart(PART_SCORES);
    DRAW_TEXT(224, 0, s_hiScore, WHITE);
    DrawGlyphNumber(288, 8, (int)g_rallyXHighScores[g_rallyXHiddenMode], RED);
}
static void DrawRound(void)
{
    BeginPart(PART_CARS);
    DRAW_TEXT(224, 207, s_round, WHITE);
    DrawGlyphNumber(288, 207, g_rallyXStage + 1, WHITE);
}

/* @from 0x031540 */
void RallyXDrawTitlePanel(void)
{
    ClearPanel();
    DrawHighScore();
    if (g_rallyXStageSelect)
        DrawRound();
}

/* A point on the small map. */
static void DrawDot(int cx, int cy)
{
    DrawSpriteQuad(cx * 2 + 224, cy * 2 + 80, 0, 0);
}

/* @from 0x031634
   The map with a dot for every car and flag, the player's and the special flag's blinking, the fuel gauge, the
   scores, the round and the cars left. */
void RallyXDrawPlayPanel(void)
{
    int fuel = g_rallyXFuel / 40 >> 4;

    ClearPanel();
    BeginPart(PART_MAP);
    DrawBox(224, 80, 64, 112, 0xff944a25u);
    SetSpriteSize(2, 2);
    AppendSpriteColour(RED);
    for (int i = 0; i < Stage()->enemies; i++)
        DrawDot(g_rallyXEnemies[i].cx, g_rallyXEnemies[i].cy);
    AppendSpriteColour(SpriteCounterHigh() ? BLACK : YELLOW);
    DrawDot(g_rallyXPlayer.cx, g_rallyXPlayer.cy);
    for (int i = 0; i < g_rallyXFlagNum; i++) {
        const RallyXFlag *f = &g_rallyXFlags[i];

        if (f->state == 0 || f->state >= 4)
            continue;
        AppendSpriteColour(f->state == 2 && SpriteCounterHigh() ? 0 : YELLOW);
        DrawDot(f->cx, f->cy);
    }

    AppendTextureEnable(1);
    AppendSpriteColour(WHITE);
    SetSpriteSize(64, 8);
    DrawSpriteQuad(224, 57, 129, 248);
    DrawBox(286 - fuel, 66, fuel, 6, fuel < 11 ? RED : YELLOW);

    DrawHighScore();
    DRAW_TEXT(224, 16, s_score, WHITE);
    DrawGlyphNumber(288, 24, (int)(g_rallyXScore / 10 * 10), 0xffde9400u);
    DrawRound();
    AppendSpriteColour(WHITE);
    SetSpriteSize(18, 11);
    for (int i = 0; i < g_rallyXLives - 1; i++)
        DrawSpriteQuad(224 + i * 14, 192, 237, 0);
    if (g_rallyXPhase & PHASE_GAME_OVER)
        DrawGameOver();
}
