/* The Rally-X mini game object file (retail 0x02dfb4 to 0x031b98), played while the race
   loads. A small state machine (title, play, round start, round clear, demo, game over) runs
   the game: the player's car and up to seven enemy cars drive a 32 x 32 cell maze, the player
   collects flags against a fuel gauge, and the score, high score and lives are drawn with the
   2D sprite helpers at 0x0e79c8 on. Each state has entry, update, exit and two draw handlers
   in a table; the music cues come from the RallyX_BGM package. */

/* Both return a value, which this file leaves unused (src/sound/StreamChannelThreads.c). */
int FinishStreamChannel(int);

struct Car;

extern "C" {
int FindFileIndex(const char *name, const char *package);
int StartStreamChannel(int ch, void *data, int arg);
int SetStreamChannelVolume(int ch, float volume);
/* The sound effect bank (CSeBank, src/sound/SeBank.cpp): its methods by their symbols, the
   bank first. StopChannel, SetChannelVolume and IsChannelFree pass the voice on to the player. */
void *SeBank(void) __asm__("_ZN7CSeBank11GetInstanceEv");
int SeBankPlay(void *snd, int se) __asm__("_ZN7CSeBank4PlayEi");
void SeBankStopChannel(void *snd, int h) __asm__("_ZN7CSeBank11StopChannelEv");
void SeBankStopAll(void *snd) __asm__("_ZN7CSeBank7StopAllEv");
void SeBankSetChannelVolume(void *snd, int h, float volume) __asm__("_ZN7CSeBank16SetChannelVolumeEv");
int SeBankIsChannelFree(void *snd, int h) __asm__("_ZN7CSeBank13IsChannelFreeEv");
void SeBankEnableAll(void *snd) __asm__("_ZN7CSeBank9EnableAllEv");
void SeBankDisableAll(void *snd) __asm__("_ZN7CSeBank10DisableAllEv");
void SeBankSetVolume(void *snd, float volume) __asm__("_ZN7CSeBank9SetVolumeEf");
float SeBankGetVolume(void *snd) __asm__("_ZN7CSeBank9GetVolumeEv");
int sceDisplayWaitVblankStart(void);
int SpriteCounterHigh(void);
void ClearMazeMarks(void);
void PlaceMazeMarks(void);
void StepSpriteCounter(void);
void AutopilotDrive(Car *car, Car *enemies);
void MoveCar(Car *car);
void TakeTurn(Car *car);
void BuySmoke(Car *car, int *fuel);
void LaySmoke(Car *car);
void RunEnemyDriver(Car *car, Car *player);
int IsWithinCatchRange(Car *car, int x, int y);
void AppendSpriteColour(unsigned int color);
void AppendTextureEnable(int on);
void SetSpriteSize(int w, int h);
void DrawSprite(int x, int y, int u, int v);
unsigned char GetMazeCellKind(int x, int y);
void GetHudSlotPosition(int n, int *px, int *py);
void GetPlayerCarSpriteCell(int n, int *px, int *py);
void GetEnemyCarSpriteCell(int n, int *px, int *py, int flag);
void DrawFlagIcon(int x, int y, int n, int flag);
void AppendRect(int x, int y, int w, int h);
int DrawGlyphMessage(const char *text, int frame, int hidden);
void DrawGlyphText(int x, int y, const char *text, int n, unsigned int color);
void DrawGlyphNumber(int x, int y, int value, unsigned int color);
}

struct SoundQueue;

/* The mini game's own functions (C linkage). */
extern "C" {
void RallyXSetState(int state);
void RallyXBegin(int demo);
void RallyXNewGame(void);
void RallyXStartRound(void);
void RallyXTitleEnter(void);
void RallyXDemoEnter(void);
void RallyXResetRound(void);
int RallyXCountFuel(int start);
void RallyXEnd(void);
void RallyXStep(int pad);
void RallyXDraw(void);
void RallyXTitleUpdate(int pad);
void RallyXPlayUpdate(int pad);
void RallyXDemoUpdate(int pad);
void RallyXEmptyHandler(void);
void RallyXRoundStartUpdate(int pad);
void RallyXHighScoreUpdate(int pad);
void RallyXDrawTitle(void);
void RallyXDrawRoundStart(void);
void RallyXDrawHighScore(void);
void RallyXDrawStageIntro(void);
void RallyXDrawMaze(void);
void RallyXDrawTitlePanel(void);
void RallyXDrawPlayPanel(void);
void RallyXStepSounds(SoundQueue *q);
}

/* A package of named resources. */
class CPackage {
public:
    void *FindFile(const char *name);
    int m0;
    int m4[69];
};
extern CPackage g_rallyXBgmPackage;

/* A music cue: its name and stream arguments. */
struct BgmEntry {
    const char *name;
    int m4[2];
    int arg;
    int m16[2];
};
extern BgmEntry g_fileTable[];

/* One state of the mini game. */
struct State {
    void (*enter)(void);
    void (*update)(int pad);
    void (*exit)(void);
    void (*draw)(void);
    void (*draw2)(void);
};

/* A car in the maze (56 bytes; RallyXCar.cpp drives it). */
struct Car {
    short x, y;          /* position in maze units (384 per cell) */
    short cx, cy;        /* cell */
    short cell;          /* cy * 32 + cx */
    short slideX;        /* drift while driving vertically */
    short slideY;        /* drift while driving horizontally */
    short trail[7];      /* the cells last visited, newest first */
    short angle;         /* drawn heading, 48 per direction */
    short dir;           /* 0 up, 1 right, 2 down, 3 left */
    short want;          /* the turn asked for, -1 none */
    short turn;          /* the steering held this frame, -1 none */
    short smoke;         /* smoke screens left */
    short speed;
    short enemy;
    short spin;          /* frames spun out after a crash or smoke */
    char moved;          /* entered a new cell this frame */
    char pad45[3];
    int (*think)(Car *car);
    unsigned short thought; /* the cell the driver last ran in */
    short pad54;
};

/* A stage: its maze, the cars' speeds and the enemy drivers. */
struct Stage {
    short edgeColumn;  /* the sprite column of the cells off the maze's edge */
    short map;
    short challenging; /* 1: a challenging stage (its own music, enemies wait for the fuel to run out) */
    short speed;       /* the player's */
    short enemySpeed;
    short rocks;       /* the rock count the stage intro shows */
    short enemies;
    short driver[7];
};

/* A maze: a 32 x 56 grid of cells after its header. */
struct Map {
    short pad0[2];
    short startX, startY;
    short flagCell[16];
    short crashCell[12];
    short enemyStart[8];
    unsigned int wallColor;
    short pad84[2];
    unsigned char cell[1792]; /* each cell's kind (low 7 bits), bit 7 set while an enemy car is in it */
};

/* A flag in the maze: its state (0 none, 1 to 3 waiting, 4 on taken) and its cell. */
struct Flag {
    signed char state;
    char m1[3];
    short cx, cy;
};
extern int g_rallyXFlagNum;
extern Flag g_rallyXFlags[];

/* The sound effect queue: the voice playing each of the eleven effects (-1 none), the
   effects waiting to start, and how many wait. */
struct SoundQueue {
    int voice[11];
    int queue[11];
    int count;
};

extern signed char g_rallyXStage;
extern signed char g_rallyXStageMode;
extern Stage *g_rallyXStageList;
extern Stage g_rallyXHiddenStages[];
extern Stage g_rallyXNormalStages[];
extern unsigned char g_rallyXStageCount[];
extern Map *g_rallyXMaps[];
extern Map *g_rallyMap;

signed char g_rallyXStageSelect = 1;
unsigned int g_rallyXHighScores[2] = { 20000, 2000 };
int g_rallyXLives = 3;
float g_rallyXSeVolume = 1.0f;
float g_rallyXBgmVolume = 0.8f;
extern State g_rallyXStates[];
extern int (*g_rallyXDrivers[])(Car *car);

SoundQueue g_rallyXSounds;
signed char g_rallyXCodeStep;
signed char g_rallyXHiddenMode;
signed char g_rallyXNewHighScore;
signed char g_rallyXDemo;
signed char g_rallyXGameEnded;
signed char g_rallyXAttract;
int g_rallyXState;
int g_rallyXNextState;
int g_rallyXStateDelay;
int g_rallyXStateFrames;
int g_rallyXPhase;
int g_rallyXExtraLives;
unsigned int g_rallyXScore;
int g_rallyXFlagsTaken;
int g_rallyXCaught;
int g_rallyXSpecialTaken;
int g_rallyXFlagStreak;
int g_rallyXFuel;
int g_rallyXFuelBeforeCount;
int g_rallyXScoreAfterCount;
int g_rallyXBonusEarned;
Car g_rallyXEnemies[7];
Car g_rallyXPlayer;
int g_rallyXFuelWarned;
int g_rallyXLastPad;
signed char g_rallyXOutOfFuel;
int g_rallyXContinueStage;
int g_rallyXTitleLastPad;

/* The states that play the round music's tail. */
static inline bool IsPlayState(int s)
{
    return s == 0 || s == 4;
}

/* Starts a music cue of the RallyX_BGM package on channel 0. */
static inline void PlayBgm(const char *name)
{
    int arg = g_fileTable[FindFileIndex(name, "RallyX_BGM")].arg;
    StartStreamChannel(0, g_rallyXBgmPackage.FindFile(name), arg);
    SetStreamChannelVolume(0, g_rallyXBgmVolume);
}

/* @implements 0x02dfb4 us RallyXSetState
   WHAT IT DOES: Changes the mini game state: runs the old state's exit handler, stops its
   music, enters the new state (resetting the state frame counter) and starts the new state's
   jingle (start, second start or high score). */
void RallyXSetState(int state)
{
    State *tbl = g_rallyXStates;
    if (tbl[g_rallyXState].exit)
        tbl[g_rallyXState].exit();
    if (g_rallyXState != 2)
        FinishStreamChannel(0);
    if (g_rallyXState == 4)
        SeBankEnableAll(SeBank());
    if (IsPlayState(g_rallyXState))
        g_rallyXAttract = 0;
    SeBankStopAll(SeBank());
    g_rallyXStateFrames = 0;
    g_rallyXState = state;
    if (tbl[state].enter)
        tbl[state].enter();
    if (g_rallyXState == 2)
        PlayBgm("START");
    if (g_rallyXState == 3)
        PlayBgm("START2");
    if (g_rallyXState == 5)
        PlayBgm("HIGH");
    if (g_rallyXState == 4)
        SeBankDisableAll(SeBank());
    if (IsPlayState(g_rallyXState))
        g_rallyXAttract = 1;
}

/* Selects the stage list of the current mode (normal or the hidden one) from its first stage. */
static inline void SelectStages(int mode)
{
    g_rallyXStage = 0;
    g_rallyXStageMode = mode;
    if (mode)
        g_rallyXStageList = g_rallyXHiddenStages;
    else
        g_rallyXStageList = g_rallyXNormalStages;
}

/* Whether the current stage is a challenging stage. */
static inline bool IsChallengingStage()
{
    return g_rallyXStageList[g_rallyXStage].challenging == 1;
}

/* Keeps only the car mark (bit 7) of a maze cell. */
static inline void ClearCellKind(int n)
{
    unsigned char *cell = g_rallyMap->cell + n;
    *cell &= 0x80;
}

void RallyXNewGame(void);
void RallyXStartRound(void);
void RallyXResetRound(void);

/* Forgets every voice and every waiting effect of the sound queue. */
static inline void rlx01ClearSounds()
{
    SoundQueue *b = &g_rallyXSounds;
    for (int i = 0; i < 11; i++) {
        b->voice[i] = -1;
        b->queue[i] = -1;
    }
    b->count = 0;
}

/* Whether the hidden mode is on. */
static inline bool rlx01IsHiddenMode()
{
    return g_rallyXHiddenMode != 0;
}

/* Points a car along a maze direction: its direction and its drawn heading. */
static inline void rlx01Face(Car *c, int dir)
{
    c->dir = dir;
    c->angle = dir * 48;
}

/* @implements 0x02e264 us RallyXBegin
   WHAT IT DOES: Starts the mini game (in demo mode or not): clears the flags and counters,
   keeps the two high scores at least 20000 and 2000, clears the sound queue, selects the
   normal stages and enters the title state (or, in demo mode, starts a game at once), and
   remembers the sound effect volume.
   HOW: the sound queue is cleared through one pointer, as in RallyXPlayUpdate.
   WAITS: no
   entry: demo: 1 to start in demo mode; exit: state 0, or state 1 with a new game */
void RallyXBegin(int demo)
{
    g_rallyXDemo = demo;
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
    rlx01ClearSounds();
    SelectStages(g_rallyXHiddenMode);
    if (g_rallyXDemo) {
        RallyXNewGame();
        RallyXSetState(1);
    } else {
        RallyXSetState(0);
    }
    g_rallyXSeVolume = SeBankGetVolume(SeBank());
}

/* @implements 0x02e380 us RallyXNewGame
   WHAT IT DOES: Starts a new game: three lives, no score, no extra life awarded, no new high
   score; unless a stage was chosen in stage select, starts from the first stage. Then starts
   the first round.
   REMAINING DIFFERENCE: one word when graded (retail loads the mode with lb, for an int
   parameter); SelectStages now takes it by value, changed after the one grade from what the
   listing shows, not graded again. */
void RallyXNewGame(void)
{
    signed char chosen = g_rallyXStageSelect;
    g_rallyXLives = 3;
    g_rallyXScore = 0;
    g_rallyXExtraLives = 0;
    g_rallyXNewHighScore = 0;
    if (!chosen)
        SelectStages(g_rallyXHiddenMode);
    RallyXStartRound();
}

/* @implements 0x02e400 us RallyXStartRound
   WHAT IT DOES: Starts a round of the current stage: loads its maze, puts the player's car at
   the maze start and each enemy car at its start cell with its driver (enemies 5 and 6 start
   facing down), then resets the round (RallyXResetRound).
   HOW: the maze and the stage are read through their globals each time; the compiler lifts them
   out of the loop, which is where retail's second copies of both pointers come from. The start
   cell is split by a width held in a variable (retail divides).
   PlaceMazeMarks takes no argument: a0 only holds the maze on its way to g_rallyMap.
   WAITS: no
   entry: g_rallyXStage and g_rallyXStageList chosen; exit: phase 1 (the count in) */
void RallyXStartRound(void)
{
    g_rallyMap = g_rallyXMaps[g_rallyXStageList[g_rallyXStage].map];
    PlaceMazeMarks();
    short sx = g_rallyMap->startX;
    short sy = g_rallyMap->startY;
    g_rallyXPlayer.cx = sx;
    g_rallyXPlayer.cy = sy;
    int startCell = sy * 32 + sx;
    g_rallyXPlayer.y = sy * 384 + 192;
    g_rallyXPlayer.x = sx * 384 + 192;
    g_rallyXPlayer.thought = g_rallyXPlayer.cell;
    g_rallyXPlayer.trail[0] = startCell;
    g_rallyXPlayer.trail[1] = startCell;
    g_rallyXPlayer.trail[2] = startCell;
    g_rallyXPlayer.trail[3] = startCell;
    g_rallyXPlayer.trail[4] = startCell;
    g_rallyXPlayer.trail[5] = startCell;
    g_rallyXPlayer.trail[6] = startCell;
    g_rallyXPlayer.dir = 0;
    g_rallyXPlayer.angle = 0;
    g_rallyXPlayer.want = -1;
    g_rallyXPlayer.speed = 2;
    g_rallyXPlayer.moved = 1;
    g_rallyXPlayer.enemy = 0;
    g_rallyXPlayer.spin = 0;
    g_rallyXPlayer.smoke = 0;
    g_rallyXPlayer.slideX = 0;
    g_rallyXPlayer.think = 0;
    g_rallyXPlayer.slideY = 0;
    for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
        Car *c = &g_rallyXEnemies[i];
        int width = 32;
        int pos = g_rallyMap->enemyStart[i];
        short cx = pos % width;
        short cy = pos / width;
        int cell = cy * 32 + cx;
        int enemy = 1;
        c->thought = c->cell;
        c->moved = 1;
        c->dir = 0;
        c->angle = 0;
        c->want = -1;
        c->speed = 2;
        c->enemy = enemy;
        c->spin = 0;
        c->smoke = 0;
        c->slideX = 0;
        c->slideY = 0;
        c->cx = cx;
        c->cy = cy;
        c->x = cx * 384 + 192;
        c->y = cy * 384 + 192;
        c->trail[0] = cell;
        c->trail[1] = cell;
        c->trail[2] = cell;
        c->trail[3] = cell;
        c->trail[4] = cell;
        c->trail[5] = cell;
        c->trail[6] = cell;
        c->think = g_rallyXDrivers[g_rallyXStageList[g_rallyXStage].driver[i]];
        if (i == 5 || i == 6) {
            rlx01Face(c, 2);
        }
    }
    g_rallyXFlagsTaken = 0;
    RallyXResetRound();
}

/* @implements 0x02e664 us RallyXTitleEnter
   WHAT IT DOES: Enters the title state: clears the chosen stage and the hidden code progress,
   and selects the current mode's stages.
   HOW: SelectStages clears the stage before it sets the mode; the two stores come out the other
   way round, as in retail.
   WAITS: no
   entry: from RallyXSetState(0); exit: the mode's stage list from its first stage */
void RallyXTitleEnter(void)
{
    g_rallyXStageSelect = 0;
    g_rallyXCodeStep = 0;
    SelectStages(g_rallyXHiddenMode);
}

/* @implements 0x02e6ac us RallyXDemoEnter
   WHAT IT DOES: Enters the demo state: in the hidden mode, starts a round of its fifth stage.
   HOW: the mode is asked through a bool, so the compiler does not learn the mode's own value from
   it and keeps SelectStages' test (retail has both tests).
   WAITS: no
   entry: from RallyXSetState(4); exit: a round started, in the hidden mode only */
void RallyXDemoEnter(void)
{
    if (rlx01IsHiddenMode()) {
        SelectStages(g_rallyXHiddenMode);
        g_rallyXStage = 4;
        RallyXStartRound();
    }
}

/* @draft 0x02e704 us RallyXResetRound
   WHAT IT DOES: Resets the round after a start or a crash: every car back at its start cell at
   the stage's speeds, a full fuel gauge, the counters cleared, and the maze's display reset.
   HOW: as in RallyXStartRound the maze and the stage are read through their globals each time.
   The cells are ints and the speeds go through short locals (retail loads them with lh).
   REMAINING DIFFERENCE: 23 words, all one swap: retail has the player's pointer in v1 and the x
   position in a0, here the other way round. The constant 1 is served before the pointer (1260
   against 1232: 15 uses over 23 steps). Any one of these would turn it round:
   - 22 steps, with the loop counter's clear outside the first schedule's block. A test around the
     loop does that and gives retail's registers (11 words left), but the clear then misses the
     branch's delay slot, so retail has it in the block again by the end;
   - 22 steps, with the first shift of the stage's index ranked above the pointer's address. That
     takes one step more in the index, which is counted itself unless it is gone by then;
   - 16 uses of the pointer (1753). Retail shows 15, so the last would have to vanish after
     allocation; a copy of the pointer does not live that long;
   - the constant set two steps before its store. The allocator moves a constant used once right
     to its use, and a second use of this one does not show in retail.
   - one use of the pointer that the first life analysis counts and combine folds away (2547 against
     2520 in the allocator's own numbers, where the two are 2465 and 2520 now).
   No ordinary source was found for any of them. Measured: a field set again to the value it has, after
   the speed is read (dir, or slideX and slideY, or rlx01Face(&g_rallyXPlayer, 0)), leaves no word in the
   end, since postreload removes the second store, and gives the pointer its 16th use. That is too much:
   3360 also beats the stage's index (3024), so the pointer takes v0 (25 words). Block 0 has 23 memory accesses pending, below the
   scheduler's limit of 32, and no arms that could have been merged.
   Tried, same words: inline setters for the speed, the place, the stop and the stage's numbers,
   one inline reset for the player and the enemies, a one pass loop or do/while around the player,
   int speeds, a while loop, rlx01Face for the player. Worse: the fields in any other order, the
   trail in a loop, one pointer for player and enemies, the shared reset with the speed by
   reference (56 words), the stage through a pointer or reference (4 bytes short), the stage's
   index in a local or in the loop counter's variable.
   A field set twice also needs the stage's index to rank higher than it does: every such field (dir,
   the heading helper, slides, spin, want, moved), with x or y and cells or places first, before and after
   the speed's store, leaves 25 words or more. A do/while under its own test has retail's v1 and a0
   (13 words), but the clear is then not the first step after the branch. An endless loop with a break
   in it is 4 bytes short, a helper that leaves early when the stage has no enemies loses the loop.
   WAITS: no
   entry: the stage's maze loaded; exit: phase 1 (the count in) */
void RallyXResetRound(void)
{
    short sx = g_rallyMap->startX;
    short sy = g_rallyMap->startY;
    int startCell = sy * 32 + sx;
    g_rallyXPlayer.cx = sx;
    g_rallyXPlayer.cy = sy;
    g_rallyXPlayer.x = sx * 384 + 192;
    g_rallyXPlayer.y = sy * 384 + 192;
    g_rallyXPlayer.trail[0] = startCell;
    g_rallyXPlayer.trail[1] = startCell;
    g_rallyXPlayer.dir = 0;
    g_rallyXPlayer.angle = 0;
    g_rallyXPlayer.want = -1;
    g_rallyXPlayer.spin = 0;
    g_rallyXPlayer.smoke = 0;
    g_rallyXPlayer.moved = 1;
    g_rallyXPlayer.slideX = 0;
    g_rallyXPlayer.slideY = 0;
    short speed = g_rallyXStageList[g_rallyXStage].speed;
    g_rallyXPlayer.speed = speed;
    for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
        Car *c = &g_rallyXEnemies[i];
        int width = 32;
        int pos = g_rallyMap->enemyStart[i];
        short cx = pos % width;
        short cy = pos / width;
        int cell = cy * 32 + cx;
        c->cx = cx;
        c->cy = cy;
        c->x = cx * 384 + 192;
        c->y = cy * 384 + 192;
        c->trail[0] = cell;
        c->trail[1] = cell;
        c->dir = 0;
        c->angle = 0;
        c->want = -1;
        c->spin = 0;
        c->smoke = 0;
        c->moved = 1;
        c->slideX = 0;
        c->slideY = 0;
        short enemySpeed = g_rallyXStageList[g_rallyXStage].enemySpeed;
        c->speed = enemySpeed;
        if (i == 5 || i == 6) {
            rlx01Face(c, 2);
        }
    }
    g_rallyXPhase = 1;
    g_rallyXFuel = 0x9600;
    g_rallyXStateFrames = 0;
    g_rallyXCaught = 0;
    g_rallyXSpecialTaken = 0;
    g_rallyXFlagStreak = 0;
    g_rallyXStateDelay = 0;
    ClearMazeMarks();
}

/* @implements 0x02e8e8 us RallyXCountFuel
   WHAT IT DOES: Counts the fuel left into the score at the end of a round, 160 fuel units (8
   points) a frame. When asked to start, first remembers the gauge and the final score so the
   count can be skipped. Returns whether there was fuel left to count; with none, restores the
   remembered gauge and the final score.
   HOW: the empty gauge's arm returns 0 itself and the 1 stands after it. The arm then ends in a
   jump, so the scheduler lifts its 0 to the top of the function, ahead of the globals' addresses.
   WAITS: no
   entry: start: 1 on the first frame of the count; exit: 1 while there is fuel left */
int RallyXCountFuel(int start)
{
    if (start) {
        int f = g_rallyXFuel;
        g_rallyXFuelBeforeCount = f;
        g_rallyXScoreAfterCount = g_rallyXScore + ((f / 6 * 5) >> 4) / 10 * 10;
    }
    int f = g_rallyXFuel;
    if (f > 0) {
        if (f < 160) {
            g_rallyXFuel = 0;
            g_rallyXScore += (f / 6 * 5) >> 4;
        } else {
            g_rallyXFuel = f - 160;
            g_rallyXScore += 8;
        }
    } else {
        g_rallyXFuel = g_rallyXFuelBeforeCount;
        g_rallyXScore = g_rallyXScoreAfterCount;
        return 0;
    }
    return 1;
}

/* @implements 0x02e9e8 us RallyXEnd
   WHAT IT DOES: Stops the mini game's sounds and restores the music volume. */
void RallyXEnd(void)
{
    FinishStreamChannel(0);
    SeBankStopAll(SeBank());
    SeBankSetVolume(SeBank(), g_rallyXSeVolume);
}

void RallyXStepSounds(SoundQueue *b);

/* @implements 0x02ea2c us RallyXStep
   WHAT IT DOES: Runs one frame of the mini game: steps the score board and the sprite
   animation; while a state change is pending, counts down to it; otherwise counts the frame,
   awards the extra lives at 20000 and 80000 points, notes a score of 50000, keeps the high
   score, and runs the current state's update with the pad. */
void RallyXStep(int pad)
{
    RallyXStepSounds(&g_rallyXSounds);
    StepSpriteCounter();
    if (!(g_rallyXPhase & 0x400)) {
        if (g_rallyXStateDelay > 0) {
            if (--g_rallyXStateDelay == 0)
                RallyXSetState(g_rallyXNextState);
            return;
        }
        g_rallyXStateFrames++;
        if (g_rallyXExtraLives == 0 && g_rallyXScore >= 20000) {
            g_rallyXLives++;
            g_rallyXExtraLives = 1;
            SeBankPlay(SeBank(), 9);
        } else if (g_rallyXExtraLives == 1 && g_rallyXScore >= 80000) {
            g_rallyXLives++;
            g_rallyXExtraLives = 2;
            SeBankPlay(SeBank(), 9);
        }
        unsigned int score = g_rallyXScore;
        if (score > 49999)
            g_rallyXBonusEarned = 1;
        unsigned int *high = &g_rallyXHighScores[g_rallyXHiddenMode];
        if (*high < score) {
            *high = score;
            g_rallyXNewHighScore = 1;
        }
    }
    g_rallyXStates[g_rallyXState].update(pad);
    g_rallyXLastPad = pad;
}

/* @implements 0x02ebc8 us RallyXDraw
   WHAT IT DOES: Draws the mini game: the current state's two draw handlers. */
void RallyXDraw(void)
{
    g_rallyXStates[g_rallyXState].draw();
    g_rallyXStates[g_rallyXState].draw2();
}

/* A newly pressed pad. */
static inline bool Pressed(int pad)
{
    return g_rallyXTitleLastPad != pad && pad != 0;
}

/* @implements 0x02ec38 us RallyXTitleUpdate
   WHAT IT DOES: The title state's update. Watches for the hidden code (pad bits 0x40, 0x200,
   0x80, 0x80, 0x10, 0x100 pressed in turn) that unlocks stage select; bits 0x40, 0x80 and 1
   held together toggle the hidden mode; in stage select, left and right choose the stage; bit
   0x20 begins the game, with 0x10 held from the stage last played.
   HOW: the stage count is read again for the step back past the first stage (retail keeps the byte
   and widens a copy of it for the division).
   WAITS: no
   entry: pad: the buttons held this frame; exit: g_rallyXTitleLastPad is pad; state 2 and a
   round started when the game begins */
void RallyXTitleUpdate(int pad)
{
    if (Pressed(pad)) {
        if (g_rallyXCodeStep == 0 && (pad & 0x40))
            g_rallyXCodeStep = 1;
        else if (g_rallyXCodeStep == 1 && (pad & 0x200))
            g_rallyXCodeStep = 2;
        else if (g_rallyXCodeStep == 2 && (pad & 0x80))
            g_rallyXCodeStep = 3;
        else if (g_rallyXCodeStep == 3 && (pad & 0x80))
            g_rallyXCodeStep = 4;
        else if (g_rallyXCodeStep == 4 && (pad & 0x10))
            g_rallyXCodeStep = 5;
        else if (g_rallyXCodeStep == 5 && (pad & 0x100)) {
            g_rallyXStageSelect = 1;
            SeBankPlay(SeBank(), 10);
        } else
            g_rallyXCodeStep = 0;
    }
    if (Pressed(pad) && (pad & 0xc0) == 0xc0 && (pad & 1)) {
        g_rallyXHiddenMode = !g_rallyXHiddenMode;
        g_rallyXStateFrames = 0;
        g_rallyXContinueStage = 0;
        SelectStages(g_rallyXHiddenMode);
    }
    if (g_rallyXStageSelect) {
        if (!(g_rallyXTitleLastPad & 4) && (pad & 4)) {
            g_rallyXStage = (g_rallyXStage - 1) % g_rallyXStageCount[g_rallyXStageMode];
            if (g_rallyXStage < 0)
                g_rallyXStage = g_rallyXStageCount[g_rallyXStageMode] - 1;
        }
        if (!(g_rallyXTitleLastPad & 8) && (pad & 8))
            g_rallyXStage = (g_rallyXStage + 1) % g_rallyXStageCount[g_rallyXStageMode];
    }
    g_rallyXTitleLastPad = pad;
    if (pad & 0x20) {
        if (pad & 0x10) {
            g_rallyXStageSelect = 1;
            signed char stage = g_rallyXContinueStage;
            g_rallyXStage = stage;
        }
        RallyXSetState(2);
        RallyXStartRound();
    }
}

/* Whether an effect has a voice. */
static inline bool HasVoice(int id)
{
    return g_rallyXSounds.voice[id] != -1;
}

/* Queues a sound effect, if there is room. */
static inline void Sfx(int id)
{
    SoundQueue *b = &g_rallyXSounds;
    if (b->count < 11)
        b->queue[b->count++] = id;
}

/* Stops an effect's voice. */
static inline void StopVoice(int id)
{
    SoundQueue *b = &g_rallyXSounds;
    if (b->voice[id] != -1) {
        SeBankStopChannel(SeBank(), b->voice[id]);
        b->voice[id] = -1;
    }
}

/* Sets the volume of an effect's voice. */
static inline void SetVoiceVolume(int id, float volume)
{
    SoundQueue *b = &g_rallyXSounds;
    if (b->voice[id] != -1)
        SeBankSetChannelVolume(SeBank(), b->voice[id], volume);
}

/* Forgets every voice and empties the queue. */
static inline void ClearVoices()
{
    SoundQueue *b = &g_rallyXSounds;
    for (int i = 0; i < 11; i++) {
        g_rallyXSounds.voice[i] = -1;
        g_rallyXSounds.queue[i] = -1;
    }
    b->count = 0;
}

/* Stops every voice and leaves one effect in the queue. */
static inline void StopVoices(int id)
{
    for (int i = 0; i < 11; i++) {
        if (g_rallyXSounds.voice[i] != -1)
            SeBankStopChannel(SeBank(), g_rallyXSounds.voice[i]);
        g_rallyXSounds.voice[i] = -1;
        g_rallyXSounds.queue[i] = -1;
    }
    SoundQueue *b = &g_rallyXSounds;
    b->queue[0] = id;
    b->count = 1;
}

/* Steers the player's car: the turn held and the turn asked for. */
static inline void rlx01Steer(int dir)
{
    g_rallyXPlayer.turn = g_rallyXPlayer.want = dir;
}

/* Starts the round music of the RallyX_BGM package on channel 0, waiting for the stream. */
static inline void rlx01PlayRoundBgm()
{
    int arg = g_fileTable[FindFileIndex("BGM1", "RallyX_BGM")].arg;
    for (;;) {
        if (!StartStreamChannel(0, g_rallyXBgmPackage.FindFile("BGM1"), arg))
            break;
        sceDisplayWaitVblankStart();
    }
    SetStreamChannelVolume(0, g_rallyXBgmVolume);
}

/* @implements 0x02ef14 us RallyXPlayUpdate
   WHAT IT DOES: The play state's update, once a frame with the pad. Start toggles the pause
   (not in demo mode, not once the game is over). g_rallyXPhase holds the phase of the round: 1
   the count in before the start (after two seconds the stage music starts and the voices are
   cleared), 4 game over (three seconds, then back to the title or the high score), 8 round
   over (one second, then the next stage), 0x10 fuel being counted (then the round is over), 0x20
   all flags taken (2.5 seconds, then the fuel is counted into the score), 0x40 car lost (two
   seconds, then a new round or game over), 0x100 and 0x80 the fuel count of the lucky flag;
   with none of them the round is played: the pad steers the car (and a button buys smoke),
   the engine voices follow the car's direction, a flag reached is taken and scored (the
   special flag doubles the points), the fuel gauge drains and the cars change speed when it is
   empty, the enemies drive after two seconds, and a crash or ten flags ends the round.
   HOW: the state after a game over is entered by a call in each arm (retail branches between the
   two numbers). An empty flag is passed over by a continue, which puts the rest of the loop's
   body out of line. The stage is read through its globals in every loop. The 1 that a challenging
   stage is tested against is one local, also stored as the game ended flag (retail keeps it in s3).
   The car's direction is a switch (retail branches on 0 and on 2).
   WAITS: for the disc: the stage music's start is tried again each vblank until its channel takes
   it (not in a challenging stage)
   entry: pad: the buttons held this frame, g_rallyXLastPad the frame before's; exit: the frame's
   phase, score and cars; the state may have changed */
void RallyXPlayUpdate(int pad)
{
    if (!(g_rallyXLastPad & 0x20) && (pad & 0x20)) {
        if (g_rallyXPhase & 0x400) {
            g_rallyXPhase &= ~0x400;
            SetStreamChannelVolume(0, g_rallyXBgmVolume);
            SeBankSetVolume(SeBank(), g_rallyXSeVolume);
        } else if (!g_rallyXDemo && !(g_rallyXPhase & 4)) {
            g_rallyXPhase |= 0x400;
            SetStreamChannelVolume(0, 0.0f);
            g_rallyXSeVolume = SeBankGetVolume(SeBank());
            SeBankSetVolume(SeBank(), 0.0f);
        }
    }
    if (g_rallyXPhase & 0x400)
        return;
    if (g_rallyXPhase != 0) {
        int yes = 1;
        if (g_rallyXPhase & 1) {
            if (g_rallyXStateFrames > 120) {
                g_rallyXPhase &= ~1;
                g_rallyXStateFrames = 0;
                FinishStreamChannel(0);
                if (g_rallyXStageList[g_rallyXStage].challenging == yes)
                    PlayBgm("BGM2");
                else
                    rlx01PlayRoundBgm();
                ClearVoices();
                g_rallyXFuelWarned = 0;
                g_rallyXOutOfFuel = 0;
            }
            return;
        }
        if (g_rallyXPhase & 4) {
            g_rallyXContinueStage = g_rallyXStage;
            if (g_rallyXStateFrames > 180) {
                if (g_rallyXDemo) {
                    g_rallyXGameEnded = yes;
                    g_rallyXStateFrames = 0;
                } else if (g_rallyXNewHighScore) {
                    RallyXSetState(5);
                } else {
                    RallyXSetState(0);
                }
            }
            return;
        }
        if (g_rallyXPhase & 8) {
            if (g_rallyXStateFrames > 60) {
                g_rallyXStage = (g_rallyXStage + 1) % g_rallyXStageCount[g_rallyXStageMode];
                RallyXStartRound();
                if (g_rallyXStageList[g_rallyXStage].challenging == yes)
                    RallyXSetState(3);
                else
                    RallyXSetState(1);
            }
            return;
        }
        if (g_rallyXPhase & 0x10) {
            if (!RallyXCountFuel(0)) {
                StopVoice(5);
                g_rallyXStateFrames = 0;
                g_rallyXPhase |= 8;
                g_rallyXFuel = 0;
            }
            return;
        }
        if (g_rallyXPhase & 0x20) {
            if (g_rallyXStateFrames > 150) {
                g_rallyXStateFrames = 0;
                g_rallyXPhase |= 0x10;
                RallyXCountFuel(1);
                Sfx(5);
            }
            return;
        }
        if (g_rallyXPhase & 0x40) {
            if (g_rallyXStateFrames > 120) {
                if (g_rallyXLives > 0) {
                    RallyXResetRound();
                } else {
                    g_rallyXPhase |= 4;
                    g_rallyXStateFrames = 0;
                }
            }
            return;
        }
        if (g_rallyXPhase & 0x80) {
            if (!RallyXCountFuel(0)) {
                g_rallyXPhase = 0;
                StopVoice(5);
            }
            return;
        }
        if (g_rallyXPhase & 0x100) {
            if (!RallyXCountFuel(1))
                g_rallyXPhase = 0;
            else
                g_rallyXPhase = (g_rallyXPhase & ~0x100) | 0x80;
            return;
        }
    }
    if (pad & 1)
        rlx01Steer(0);
    else if (pad & 2)
        rlx01Steer(2);
    else if (pad & 4)
        rlx01Steer(3);
    else if (pad & 8)
        rlx01Steer(1);
    if ((pad & 0x10) && !(g_rallyXLastPad & 0x10) && !IsChallengingStage())
        BuySmoke(&g_rallyXPlayer, &g_rallyXFuel);
    TakeTurn(&g_rallyXPlayer);
    MoveCar(&g_rallyXPlayer);
    LaySmoke(&g_rallyXPlayer);
    if (!HasVoice(1))
        Sfx(1);
    if (!HasVoice(0))
        Sfx(0);
    switch (g_rallyXPlayer.dir) {
    default:
        SetVoiceVolume(1, 0.0f);
        SetVoiceVolume(0, 1.0f);
        break;
    case 0:
    case 2:
        SetVoiceVolume(0, 0.0f);
        SetVoiceVolume(1, 1.0f);
        break;
    }
    for (int i = 0; i < g_rallyXFlagNum; i++) {
        if (g_rallyXFlags[i].state == 0)
            continue;
        if (g_rallyXFlags[i].state < 4) {
            if (g_rallyXFlags[i].cx == g_rallyXPlayer.cx && g_rallyXFlags[i].cy == g_rallyXPlayer.cy) {
                ClearCellKind(g_rallyXPlayer.cell);
                if (g_rallyXFlags[i].state == 3 && g_rallyXFuel > 0) {
                    g_rallyXPhase |= 0x100;
                    Sfx(3);
                    Sfx(5);
                    StopVoice(0);
                    StopVoice(1);
                } else if (g_rallyXFlags[i].state == 2) {
                    g_rallyXSpecialTaken = 1;
                    Sfx(4);
                } else {
                    Sfx(3);
                }
                if (g_rallyXSpecialTaken)
                    g_rallyXScore += (g_rallyXFlagStreak + 1) * 200;
                else
                    g_rallyXScore += (g_rallyXFlagStreak + 1) * 100;
                g_rallyXFlags[i].state = g_rallyXFlagStreak + 4;
                g_rallyXFlagStreak++;
                g_rallyXFlagsTaken++;
                break;
            }
        }
    }
    if ((g_rallyMap->cell[g_rallyXPlayer.cell] & 0x7f) == 17)
        g_rallyXCaught = 1;
    if (g_rallyXFuel > 0) {
        g_rallyXFuel -= 7;
        if (g_rallyXFuel <= 0 && !g_rallyXOutOfFuel) {
            g_rallyXPlayer.speed -= 19;
            for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
                Car *c = &g_rallyXEnemies[i];
                c->speed += 16;
            }
            g_rallyXOutOfFuel = 1;
            g_rallyXFuel = 0;
        }
    }
    if ((g_rallyXFuel / 40 >> 4) < 11 && !g_rallyXFuelWarned) {
        Sfx(8);
        g_rallyXFuelWarned = 1;
    }
    if (g_rallyXStateFrames >= 120) {
        for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
            Car *c = &g_rallyXEnemies[i];
            if (!IsChallengingStage() || g_rallyXFuel <= 0) {
                RunEnemyDriver(c, &g_rallyXPlayer);
                MoveCar(c);
            }
            if (IsWithinCatchRange(c, (unsigned short)g_rallyXPlayer.x >> 4,
                                   (unsigned short)g_rallyXPlayer.y >> 4))
                g_rallyXCaught = 1;
        }
    }
    if (g_rallyXCaught) {
        if (!IsChallengingStage()) {
            g_rallyXStateFrames = 0;
            g_rallyXLives--;
            g_rallyXPhase |= 0x40;
        } else {
            g_rallyXStateFrames = 0;
            g_rallyXPhase |= 8;
        }
        FinishStreamChannel(0);
        StopVoices(6);
    }
    if (g_rallyXFlagsTaken >= 10) {
        g_rallyXPhase |= 0x20;
        g_rallyXStateFrames = 0;
        FinishStreamChannel(0);
        StopVoices(7);
    }
}

/* @implements 0x02fc50 us RallyXDemoUpdate
   WHAT IT DOES: The demo state's update: the player's car drives itself; a flag reached is
   taken (its cell cleared, numbered by the flags taken so far); a crash cell or an enemy
   catching the car (enemies move after two seconds) ends the demo. Pad bit 0x20 begins a game
   (round start state); once the demo has ended or ten flags are taken it returns to the title in
   three seconds, and before that the smoke button returns at once.
   HOW: the flags are indexed (retail sets their pointer after the loop's entry test) and an empty
   one is passed over by a continue, as in RallyXPlayUpdate. The player's car and the stage are
   read through their globals.
   WAITS: no
   entry: pad: the buttons held this frame; exit: state 2 or 0 entered, or the change to state 0
   set to come in 180 frames, or neither */
void RallyXDemoUpdate(int pad)
{
    AutopilotDrive(&g_rallyXPlayer, g_rallyXEnemies);
    MoveCar(&g_rallyXPlayer);
    LaySmoke(&g_rallyXPlayer);
    for (int i = 0; i < g_rallyXFlagNum; i++) {
        if (g_rallyXFlags[i].state == 0)
            continue;
        if (g_rallyXFlags[i].state < 4) {
            if (g_rallyXFlags[i].cx == g_rallyXPlayer.cx && g_rallyXFlags[i].cy == g_rallyXPlayer.cy) {
                ClearCellKind(g_rallyXPlayer.cell);
                g_rallyXFlags[i].state = g_rallyXFlagStreak + 4;
                g_rallyXFlagStreak++;
                break;
            }
        }
    }
    if ((g_rallyMap->cell[g_rallyXPlayer.cell] & 0x7f) == 17)
        g_rallyXCaught = 1;
    if (g_rallyXStateFrames >= 120) {
        for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
            Car *c = &g_rallyXEnemies[i];
            RunEnemyDriver(c, &g_rallyXPlayer);
            MoveCar(c);
            if (IsWithinCatchRange(c, (unsigned short)g_rallyXPlayer.x >> 4,
                                   (unsigned short)g_rallyXPlayer.y >> 4))
                g_rallyXCaught = 1;
        }
    }
    if (pad & 0x20) {
        RallyXSetState(2);
    } else if (g_rallyXCaught || g_rallyXFlagStreak >= 10) {
        g_rallyXStateDelay = 180;
        g_rallyXNextState = 0;
    } else if (pad & 0x10) {
        RallyXSetState(0);
    }
}

/* @implements 0x02fec4 us RallyXEmptyHandler
   WHAT IT DOES: An empty state handler. */
void RallyXEmptyHandler(void)
{
}

/* @implements 0x02fecc us RallyXRoundStartUpdate
   WHAT IT DOES: The round start state's update: after three seconds starts play (state 1)
   and clears the remembered stage. */
void RallyXRoundStartUpdate(int pad)
{
    if (g_rallyXStateFrames > 180) {
        RallyXSetState(1);
        g_rallyXContinueStage = 0;
    }
}

/* @implements 0x02ff08 us RallyXHighScoreUpdate
   WHAT IT DOES: The new high score state's update: after eight seconds goes back to the
   title state. */
void RallyXHighScoreUpdate(int pad)
{
    if (g_rallyXStateFrames > 480)
        RallyXSetState(0);
}

/* The glyph code of a digit. */
static inline int Digit(int n)
{
    return n + 16;
}

/* @implements 0x02ff40 us RallyXDrawTitle
   WHAT IT DOES: Draws the title screen (state 0): clears the 224 x 224 area in the mode's
   colour and runs the title text (the game name, the cast list of the cars and the maze
   objects; devil cars in the hidden mode, red cars otherwise) through the glyph writer, a
   frame every four ticks. When the writer has finished and no stage was chosen in stage
   select, starts a new game (state 4, the demo). */
void RallyXDrawTitle(void)
{
    AppendRect(0, 0, 224, 224);
    AppendTextureEnable(0);
    AppendSpriteColour(g_rallyXHiddenMode ? 0xffa0a0a0u : 0xff4797ffu);
    SetSpriteSize(288, 224);
    DrawSprite(0, 0, 0, 0);
    if (g_rallyXHiddenMode) {
        char t[212] = {
            61, 67, 16, 60, -1, 0, 0, 45, 36, 54, 15, 49, 32, 43, 43, 56, 13, 55, 63, 10, 61, 91, 32,
            60, -1, -1, -1, 34, 32, 50, 51, 63, 10, 61, 24, 46, 64, 63, 2, 61, 59, 56, 44, 56, 15,
            34, 32, 49, 63, 10, 61, 24, 64, 65, 63, 2, 61, 59, 72, 35, 36, 53, 40, 43, 15, 34, 32,
            49, 63, 10, 61, 24, 82, 66, 63, 2, 61, 59, 88, 34, 39, 36, 34, 42, 15, 47, 46, 40, 45,
            51, 63, 10, 61, 24, 98, 67, 63, 2, 61, 59, 104, 50, 47, 36, 34, 40, 32, 43, 15, 34, 39,
            36, 34, 42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, 114, 68, 63, 2, 61, 59, 120, 43, 52,
            34, 42, 56, 15, 34, 39, 36, 34, 42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, -120, 69, 63,
            2, 61, 59, -112, 49, 46, 34, 42, 15, 8, 15, 35, 32, 45, 38, 36, 49, 15, 1, 15, 9, 63, 10,
            61, 24, -96, 70, 63, 10, 61, 59, -88, 50, 44, 46, 42, 36, 15, 50, 34, 49, 36, 36, 45, 63,
            10, 61, 89, -57, 71, 72, 73, 74, 75, 63, 30, 62
        };
        if (DrawGlyphMessage(t, g_rallyXStateFrames / 4, g_rallyXHiddenMode))
            return;
    } else {
        char t[210] = {
            61, 67, 16, 60, -1, 0, 0, 45, 36, 54, 15, 49, 32, 43, 43, 56, 13, 55, 63, 10, 61, 91, 32,
            60, -1, -1, -1, 34, 32, 50, 51, 63, 10, 61, 24, 46, 64, 63, 2, 61, 59, 56, 44, 56, 15,
            34, 32, 49, 63, 10, 61, 24, 64, 65, 63, 2, 61, 59, 72, 49, 36, 35, 15, 34, 32, 49, 63,
            10, 61, 24, 82, 66, 63, 2, 61, 59, 88, 34, 39, 36, 34, 42, 15, 47, 46, 40, 45, 51, 63,
            10, 61, 24, 98, 67, 63, 2, 61, 59, 104, 50, 47, 36, 34, 40, 32, 43, 15, 34, 39, 36, 34,
            42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, 114, 68, 63, 2, 61, 59, 120, 43, 52, 34, 42,
            56, 15, 34, 39, 36, 34, 42, 15, 47, 46, 40, 45, 51, 63, 10, 61, 24, -120, 69, 63, 2, 61,
            59, -112, 49, 46, 34, 42, 15, 8, 15, 35, 32, 45, 38, 36, 49, 15, 1, 15, 9, 63, 10, 61,
            24, -96, 70, 63, 10, 61, 59, -88, 50, 44, 46, 42, 36, 15, 50, 34, 49, 36, 36, 45, 63, 10,
            61, 89, -57, 71, 72, 73, 74, 75, 63, 30, 62
        };
        if (DrawGlyphMessage(t, g_rallyXStateFrames / 4, g_rallyXHiddenMode))
            return;
    }
    if (!g_rallyXStageSelect) {
        RallyXNewGame();
        RallyXSetState(4);
    }
}

/* @implements 0x030148 us RallyXDrawRoundStart
   WHAT IT DOES: Draws the round start screen (state 2): clears the 224 x 224 area to black and
   lists the extra life awards ("1ST BONUS FOR 20000 PTS", "2ND BONUS FOR 80000 PTS") and, in
   red, the copyright lines at the bottom. */
void RallyXDrawRoundStart(void)
{
    char bonus[9] = { 33, 46, 45, 52, 50, 15, 37, 46, 49 };
    char pts[3] = { 47, 51, 50 };
    char copyright[27] = { 59, 15, 17, 25, 24, 16, 15, 17, 25, 24, 17, 15, 18, 16, 16, 20, 15, 45,
                           32, 44, 34, 46, 15, 43, 51, 35, 14 };
    char rights[20] = { 32, 43, 43, 15, 49, 40, 38, 39, 51, 50, 15, 49, 36, 50, 36, 49, 53, 36, 35, 14 };
    AppendRect(0, 0, 224, 224);
    AppendTextureEnable(0);
    AppendSpriteColour(0xff000000u);
    SetSpriteSize(288, 224);
    DrawSprite(0, 0, 0, 0);
    static const int bonusPoints[2] = { 20000, 80000 };
    DrawGlyphText(23, 98, "\021" "23", 3, 0xffffffffu);
    DrawGlyphText(23, 114, "\022-#", 3, 0xffffffffu);
    DrawGlyphText(55, 98, bonus, 9, 0xffffffffu);
    DrawGlyphText(55, 114, bonus, 9, 0xffffffffu);
    DrawGlyphNumber(181, 98, bonusPoints[0], 0xffffffffu);
    DrawGlyphNumber(181, 114, bonusPoints[1], 0xffffffffu);
    DrawGlyphText(191, 98, pts, 3, 0xffffffffu);
    DrawGlyphText(191, 114, pts, 3, 0xffffffffu);
    DrawGlyphText(10, 186, copyright, 27, 0xff0000ffu);
    DrawGlyphText(27, 202, rights, 20, 0xff0000ffu);
}

/* @implements 0x0304a0 us RallyXDrawHighScore
   WHAT IT DOES: Draws the new high score screen (state 5): clears the area to dark blue and
   writes "YOU DID IT !!" in red and "THE HIGH SCORE OF THE DAY." in black; the score itself
   blinks in red (shown for 30 ticks of every 61), as glyph digits between two marker
   glyphs, centred; below it "GO FOR THE WORLD RECORD NOW !!" in yellow. */
void RallyXDrawHighScore(void)
{
    AppendRect(0, 0, 224, 224);
    AppendTextureEnable(0);
    AppendSpriteColour(0xff940000u);
    SetSpriteSize(288, 224);
    DrawSprite(0, 0, 0, 0);
    char didIt[13] = { 56, 46, 52, 15, 35, 40, 35, 15, 40, 51, 15, 1, 1 };
    DrawGlyphText(64, 48, didIt, 13, 0xff0000ffu);
    char theHigh[14] = { 51, 39, 36, 15, 39, 40, 38, 39, 15, 50, 34, 46, 49, 36 };
    DrawGlyphText(52, 80, theHigh, 14, 0xff000000u);
    char ofTheDay[11] = { 46, 37, 15, 51, 39, 36, 15, 35, 32, 56, 14 };
    DrawGlyphText(76, 96, ofTheDay, 11, 0xff000000u);
    if (g_rallyXStateFrames % 61 < 30) {
        unsigned char buf[64];
        unsigned char i = 62;
        unsigned char n = 1;
        unsigned int v = g_rallyXScore;
        buf[63] = 2;
        if (v != 0) {
            do {
                buf[i--] = v % 10 + 16;
                n++;
                v /= 10;
            } while (v != 0);
        }
        buf[i] = 2;
        n++;
        DrawGlyphText(112 - n * 4, 120, (const char *)&buf[i], n, 0xff0000ffu);
    }
    char goFor[16] = { 38, 46, 15, 37, 46, 49, 15, 51, 39, 36, 15, 54, 46, 49, 43, 35 };
    DrawGlyphText(52, 144, goFor, 16, 0xff00ffffu);
    char record[13] = { 49, 36, 34, 46, 49, 35, 15, 45, 46, 54, 15, 1, 1 };
    DrawGlyphText(68, 160, record, 13, 0xff00ffffu);
}

/* @implements 0x0308cc us RallyXDrawStageIntro
   WHAT IT DOES: Draws the stage intro (state 3): clears the 224 x 224 screen area in the
   mode's colour and runs the intro text through the glyph writer, a frame every four ticks.
   The message names the stage ("CHALLENGING STAGE NO." the round number, the stage's two
   counts) and says that the red cars (devil cars in the hidden mode) do not move until the
   fuel runs out. When the writer has finished the text, play starts (state 1). */
void RallyXDrawStageIntro(void)
{
    AppendRect(0, 0, 224, 224);
    AppendTextureEnable(0);
    AppendSpriteColour(g_rallyXHiddenMode ? 0xffa0a0a0u : 0xff4797ffu);
    SetSpriteSize(288, 224);
    DrawSprite(0, 0, 0, 0);
    int round;
    if (g_rallyXHiddenMode) {
        int s = g_rallyXStage;
        round = 1;
        if (s != 2) {
            int h = s != 8;
            round = h + 2;
        }
    } else {
        int s = g_rallyXStage;
        round = 1;
        if (s >= 3)
            round = (s - 6) / 4 + 2;
    }
    if (g_rallyXHiddenMode) {
        char text[119] = {
            61, 36, 40, 60, -1, 0, 0,
            34, 39, 32, 43, 43, 36, 45, 38, 40, 45, 38, 15, 50, 51, 32, 38, 36, /* CHALLENGING STAGE */
            63, 2, 61, 92, 63, 60, -1, -1, -1,
            45, 46, 14, round + 16, /* NO. */
            63, 2, 61, 83, 88, 69,
            63, 2, 61, 116, 96, 29, 15, Digit(g_rallyXStageList[g_rallyXStage].rocks),
            63, 2, 61, 83, 123, 65,
            63, 2, 61, 116, -128, 29, 15, Digit(g_rallyXStageList[g_rallyXStage].enemies),
            63, 2, 61, 36, -104,
            35, 36, 53, 40, 43, 15, 34, 32, 49, 50, 15, 35, 46, 45, 7, 51, 15, 44, 46, 53, 36, /* DEVIL CARS DON'T MOVE */
            63, 2, 61, 28, -89,
            52, 45, 51, 40, 43, 15, 37, 52, 36, 43, 15, 49, 52, 45, 50, 15, 46, 52, 51, 14, /* UNTIL FUEL RUNS OUT. */
            63, 30, 62
        };
        if (DrawGlyphMessage(text, g_rallyXStateFrames / 4, g_rallyXHiddenMode))
            return;
        RallyXSetState(1);
    } else {
        char text[117] = {
            61, 36, 40, 60, -1, 0, 0,
            34, 39, 32, 43, 43, 36, 45, 38, 40, 45, 38, 15, 50, 51, 32, 38, 36, /* CHALLENGING STAGE */
            63, 2, 61, 92, 63, 60, -1, -1, -1,
            45, 46, 14, round + 16, /* NO. */
            63, 2, 61, 83, 88, 69,
            63, 2, 61, 116, 96, 29, 15, Digit(g_rallyXStageList[g_rallyXStage].rocks),
            63, 2, 61, 83, 123, 65,
            63, 2, 61, 116, -128, 29, 15, Digit(g_rallyXStageList[g_rallyXStage].enemies),
            63, 2, 61, 36, -104,
            49, 36, 35, 15, 34, 32, 49, 50, 15, 35, 46, 45, 7, 51, 15, 44, 46, 53, 36, /* RED CARS DON'T MOVE */
            63, 2, 61, 28, -89,
            52, 45, 51, 40, 43, 15, 37, 52, 36, 43, 15, 49, 52, 45, 50, 15, 46, 52, 51, 14, /* UNTIL FUEL RUNS OUT. */
            63, 30, 62
        };
        if (DrawGlyphMessage(text, g_rallyXStateFrames / 4, g_rallyXHiddenMode))
            return;
        RallyXSetState(1);
    }
}

/* The texts of the draw handlers in glyph codes, without terminators. */
static const char D_game[4] = { 38, 32, 44, 36 };
static const char D_over[4] = { 46, 53, 36, 49 };
static const char D_pause[5] = { 47, 32, 52, 50, 36 };
static const char D_hiScoreA[8] = { 39, 40, 13, 50, 34, 46, 49, 36 };
static const char D_round[5] = { 49, 46, 52, 45, 35 };

/* The colour of the maze's walls, 0 without a maze. */
static inline unsigned int MazeWallColour()
{
    unsigned int color = 0;
    if (g_rallyMap)
        color = g_rallyMap->wallColor;
    return color;
}

/* The colour the wall tiles are drawn in: the maze's own, grey in the hidden mode. */
static inline unsigned int WallTileColour()
{
    unsigned int color = 0xff808080u;
    if (!g_rallyXHiddenMode)
        color = MazeWallColour();
    return color;
}

/* @implements 0x031094 us RallyXDrawMaze
   WHAT IT DOES: Draws the maze (play and demo states): clears the 224 x 224 area in the
   mode's colour, scrolls the view to the player's car (the 12 x 12 cells around it, 24 units
   a cell, each wall tile in the maze's colour, the rest white), draws the flags in view
   (taken flags that have scrolled out of view are cleared), then the enemy cars, and the
   player's car in the middle of the view (the crash picture after a crash). Over the maze it
   writes GAME OVER when the game is over, or the blinking PAUSE when paused.
   HOW: the view's position is a 16-bit value held in full words, so its remainder by the cell size
   is not cut to 16 bits again. The first and last row and column are named once and used by the
   wall loops and by the flags' test (retail keeps the first row in the lowest spill slot, ahead
   of the view's origin).
   The column's x goes back to the left edge at the end of each row, and a flag's state is
   read again before it is cleared.
   Each arm of the wall test sets its own colour, and the column steps in the loop's head.
   WAITS: no
   entry: a sprite list is open and the maze loaded; exit: the maze's sprites are appended */
void RallyXDrawMaze(void)
{
    int u, v;
    int cu, cv;

    AppendRect(0, 0, 224, 224);
    AppendTextureEnable(0);
    AppendSpriteColour(g_rallyXHiddenMode ? 0xffa0a0a0u : 0xff4797ffu);
    SetSpriteSize(224, 224);
    DrawSprite(0, 0, 0, 0);
    unsigned int sx = (unsigned short)(((unsigned short)g_rallyXPlayer.x + g_rallyXPlayer.slideX) >> 4);
    unsigned int sy = (unsigned short)(((unsigned short)g_rallyXPlayer.y + g_rallyXPlayer.slideY) >> 4);
    unsigned short col = sx / 24;
    unsigned short row = sy / 24;
    int firstRow = row - 6;
    int lastRow = row + 6;
    int firstCol = col - 6;
    int lastCol = col + 6;
    int viewX = sx - 100;
    int viewY = sy - 100;
    int left = -144 - sx % 24;
    int top = -144 - sy % 24;
    short x0 = left + 112;
    short y = top + 112;
    AppendTextureEnable(1);
    SetSpriteSize(24, 24);
    short x = x0;
    for (int r = firstRow; r < lastRow; r++, y += 24) {
        for (int c = firstCol; c < lastCol; c++, x += 24) {
            int kind = GetMazeCellKind(c, r);
            if (kind >= 1 && kind <= 19) {
                if (kind >= 1 && kind <= 16)
                    AppendSpriteColour(WallTileColour());
                else
                    AppendSpriteColour(0xffffffffu);
                GetHudSlotPosition(kind, &u, &v);
                DrawSprite(x, y, u, v);
            }
        }
        x = x0;
    }
    AppendSpriteColour(0xffffffffu);
    for (int i = 0; i < g_rallyXFlagNum; i++) {
        int state = g_rallyXFlags[i].state;
        if (state == 0)
            continue;
        Flag *f = &g_rallyXFlags[i];
        if (f->cx < firstCol || lastCol < f->cx || f->cy < firstRow || lastRow < f->cy) {
            if (g_rallyXFlags[i].state >= 4)
                g_rallyXFlags[i].state = 0;
            continue;
        }
        DrawFlagIcon(f->cx * 24 - viewX + 12, f->cy * 24 - viewY + 12, state, g_rallyXSpecialTaken);
    }
    for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
        Car *c = &g_rallyXEnemies[i];
        GetEnemyCarSpriteCell(c->angle >> 4, &cu, &cv, g_rallyXHiddenMode);
        DrawSprite(((unsigned short)c->x >> 4) - viewX, ((unsigned short)c->y >> 4) - viewY, cu, cv);
    }
    if (g_rallyXCaught) {
        DrawSprite(100, 100, 192, 96);
    } else {
        GetPlayerCarSpriteCell(g_rallyXPlayer.angle >> 4, &cu, &cv);
        DrawSprite(100, 100, cu, cv);
    }
    if (g_rallyXPhase & 4) {
        DrawGlyphText(96, 104, D_game, 4, 0xffffffffu);
        DrawGlyphText(96, 112, D_over, 4, 0xffffffffu);
    } else if (g_rallyXPhase & 0x400) {
        if (SpriteCounterHigh())
            DrawGlyphText(92, 108, D_pause, 5, 0xffffffffu);
    }
}

/* @implements 0x031540 us RallyXDrawTitlePanel
   WHAT IT DOES: Draws the side panel of the title, demo and high score states: clears the
   64 x 224 strip right of the maze, writes "HI-SCORE" with the mode's high score below it,
   and, when a stage was chosen in stage select, "ROUND" with the stage's number. */
void RallyXDrawTitlePanel(void)
{
    AppendRect(224, 0, 64, 224);
    AppendTextureEnable(0);
    AppendSpriteColour(0xff000000u);
    SetSpriteSize(64, 224);
    DrawSprite(224, 0, 0, 0);
    DrawGlyphText(224, 0, D_hiScoreA, 8, 0xffffffffu);
    DrawGlyphNumber(288, 8, g_rallyXHighScores[g_rallyXHiddenMode], 0xff0000ffu);
    if (g_rallyXStageSelect) {
        DrawGlyphText(224, 207, D_round, 5, 0xffffffffu);
        DrawGlyphNumber(288, 207, g_rallyXStage + 1, 0xffffffffu);
    }
}

static const char D_hiScoreB[8] = { 39, 40, 13, 50, 34, 46, 49, 36 };
static const char D_score[5] = { 50, 34, 46, 49, 36 };

/* @implements 0x031634 us RallyXDrawPlayPanel
   WHAT IT DOES: Draws the side panel of the play states: clears the 64 x 224 strip, draws the
   radar (a 64 x 112 box with a red dot for each enemy car, a blinking yellow dot for the
   player's car, a yellow dot for each flag waiting and a blinking one for the special flag),
   the fuel gauge (a bar that turns red when low) and the texts "HI-SCORE" with the high score,
   "SCORE" with the score (rounded down to tens), "ROUND" with the stage number, the spare
   cars, and GAME OVER over the strip when the game is over.
   HOW: the flags are indexed (retail sets their pointer after the loop's entry test). The gauge is
   held in fortieths and shifted at each use, after the bar's usual colour is set, which leaves the
   low colour as a branch. Each kind of flag sets its colour with a
   call in its own arm (retail joins the two at the call).
   WAITS: no
   entry: a sprite list is open, in a play state; exit: the panel's sprites are appended */
void RallyXDrawPlayPanel(void)
{
    AppendRect(224, 0, 64, 224);
    AppendTextureEnable(0);
    AppendSpriteColour(0xff000000u);
    SetSpriteSize(64, 224);
    DrawSprite(224, 0, 0, 0);
    AppendSpriteColour(0xff944a25u);
    SetSpriteSize(64, 112);
    DrawSprite(224, 80, 0, 0);
    SetSpriteSize(2, 2);
    AppendSpriteColour(0xff0000ffu);
    for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
        Car *c = &g_rallyXEnemies[i];
        DrawSprite(c->cx * 2 + 224, c->cy * 2 + 80, 0, 0);
    }
    AppendSpriteColour(SpriteCounterHigh() ? 0xff000000u : 0xff00ffffu);
    DrawSprite(g_rallyXPlayer.cx * 2 + 224, g_rallyXPlayer.cy * 2 + 80, 0, 0);
    for (int i = 0; i < g_rallyXFlagNum; i++) {
        Flag *f = &g_rallyXFlags[i];
        if (f->state == 0)
            continue;
        if (f->state < 4) {
            if (f->state == 2)
                AppendSpriteColour(SpriteCounterHigh() ? 0u : 0xff00ffffu);
            else
                AppendSpriteColour(0xff00ffffu);
            DrawSprite(f->cx * 2 + 224, f->cy * 2 + 80, 0, 0);
        }
    }
    AppendTextureEnable(1);
    AppendSpriteColour(0xffffffffu);
    SetSpriteSize(64, 8);
    DrawSprite(224, 57, 129, 248);
    int fuel = g_rallyXFuel / 40;
    AppendTextureEnable(0);
    unsigned int barColor = 0xff00ffffu;
    if (fuel >> 4 < 11)
        barColor = 0xff0000ffu;
    AppendSpriteColour(barColor);
    SetSpriteSize(fuel >> 4, 6);
    DrawSprite(286 - (fuel >> 4), 66, 0, 0);
    DrawGlyphText(224, 0, D_hiScoreB, 8, 0xffffffffu);
    DrawGlyphNumber(288, 8, g_rallyXHighScores[g_rallyXHiddenMode], 0xff0000ffu);
    DrawGlyphText(224, 16, D_score, 5, 0xffffffffu);
    DrawGlyphNumber(288, 24, g_rallyXScore / 10 * 10, 0xffde9400u);
    DrawGlyphText(224, 207, D_round, 5, 0xffffffffu);
    DrawGlyphNumber(288, 207, g_rallyXStage + 1, 0xffffffffu);
    AppendSpriteColour(0xffffffffu);
    SetSpriteSize(18, 11);
    int x = 224;
    for (int i = 0; i < g_rallyXLives - 1; i++) {
        DrawSprite(x, 192, 237, 0);
        x += 14;
    }
    if (g_rallyXPhase & 4) {
        DrawGlyphText(96, 104, D_game, 4, 0xffffffffu);
        DrawGlyphText(96, 112, D_over, 4, 0xffffffffu);
    }
}

/* @implements 0x031a94 us RallyXStepSounds
   WHAT IT DOES: Steps the sound effect queue: starts the effect at the head of the queue if
   no voice plays it yet, and once it plays, drops it from the queue; then frees the voices
   whose effect has ended. */
void RallyXStepSounds(SoundQueue *b)
{
    int busy = b->count != 0;
    if (b->queue[0] == -1) {
        b->count = 0;
        busy = 0;
    }
    if (busy) {
        if (b->voice[b->queue[0]] == -1)
            b->voice[b->queue[0]] = SeBankPlay(SeBank(), b->queue[0]);
        if (b->voice[b->queue[0]] != -1) {
            int n = --b->count;
            for (int i = 0; i < n; i++)
                b->queue[i] = b->queue[i + 1];
        }
    }
    for (int i = 0; i < 11; i++) {
        if (b->voice[i] != -1) {
            if (SeBankIsChannelFree(SeBank(), b->voice[i]))
                b->voice[i] = -1;
        }
    }
}
