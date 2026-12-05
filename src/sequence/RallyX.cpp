/* The Rally-X mini game object file (retail 0x02dfb4 to 0x031b98), played while the race
   loads. A small state machine (title, play, round start, round clear, demo, game over) runs
   the game: the player's car and up to seven enemy cars drive a 32 x 32 cell maze, the player
   collects flags against a fuel gauge, and the score, high score and lives are drawn with the
   2D sprite helpers at 0x0e79c8 on. Each state has entry, update, exit and two draw handlers
   in a table; the music cues come from the RallyX_BGM package. */

void FinishStreamChannel(int);

struct Car;

extern "C" {
int FindFileIndex(const char *name, const char *package);
int StartStreamChannel(int ch, void *data, int arg);
void SetStreamChannelVolume(int ch, float volume);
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
void PlaceMazeMarks(void *map);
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

/* A car in the maze. */
struct Car {
    short x, y;          /* position in maze units (384 per cell) */
    short cx, cy;        /* cell */
    unsigned short m8;
    short m10;
    short m12;
    short trail[6];
    short cell;
    short m28;
    short m30;
    short m32;
    short m34;
    short m36;
    short dir;
    short m40;
    short m42;
    char alive;
    char m45[3];
    int (*think)(Car *car);
    unsigned short m52;
    short m54;
};

/* A stage: its maze, the cars' starting directions and the enemy drivers. */
struct Stage {
    short m0;
    short map;
    short challenging; /* 1: a challenging stage (its own music, enemies wait for the fuel to run out) */
    short dir;
    short enemyDir;
    short rocks;       /* the rock count the stage intro shows */
    short enemies;
    short driver[7];
};

/* A maze. */
struct Map {
    short m0[2];
    short startX, startY;
    short m8[28];
    short enemyStart[8];
    unsigned int wallColor;
    short m84[2];
    unsigned char cell[1024]; /* each cell's kind (low 7 bits) */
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
int g_rallyXOutOfFuel;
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
static inline void SelectStages()
{
    signed char hidden = g_rallyXHiddenMode;
    g_rallyXStageMode = hidden;
    g_rallyXStage = 0;
    Stage *list = g_rallyXHiddenStages;
    if (!hidden)
        list = g_rallyXNormalStages;
    g_rallyXStageList = list;
}

void RallyXNewGame(void);
void RallyXStartRound(void);
void RallyXResetRound(void);

/* @draft 0x02e264 us RallyXBegin
   WHAT IT DOES: Starts the mini game (in demo mode or not): clears the flags and counters,
   keeps the two high scores at least 20000 and 2000, clears the score board, selects the
   normal stages and enters the title state (or, in demo mode, starts a game at once), and
   remembers the music volume. */
void RallyXBegin(int demo)
{
    g_rallyXContinueStage = 0;
    g_rallyXGameEnded = 0;
    g_rallyXLastPad = 0;
    g_rallyXDemo = demo;
    g_rallyXPhase = 0;
    g_rallyXAttract = 0;
    g_rallyXHiddenMode = 0;
    if (g_rallyXHighScores[0] < 20000)
        g_rallyXHighScores[0] = 20000;
    if (g_rallyXHighScores[1] < 2000)
        g_rallyXHighScores[1] = 2000;
    g_rallyXBonusEarned = 0;
    for (int i = 0; i < 11; i++) {
        g_rallyXSounds.voice[i] = -1;
        g_rallyXSounds.queue[i] = -1;
    }
    g_rallyXSounds.count = 0;
    SelectStages();
    if (g_rallyXDemo) {
        RallyXNewGame();
        RallyXSetState(1);
    } else {
        RallyXSetState(0);
    }
    g_rallyXSeVolume = SeBankGetVolume(SeBank());
}

/* @draft 0x02e380 us RallyXNewGame
   WHAT IT DOES: Starts a new game: three lives, no score, no extra life awarded, no new high
   score; unless a stage was chosen in stage select, starts from the first stage. Then starts
   the first round.
   Remaining difference: sched1's interblock pass moves SelectStages' address setup (insns 56,
   64, 70, 76: the lui's and g_rallyXHiddenStages's addiu) speculatively into the entry block; retail
   keeps the entry block to its own five lui's and the inlined block intact (then the two
   byte stores come out 75 then 74 as in retail). What stops the motion in retail is open. */
void RallyXNewGame(void)
{
    signed char chosen = g_rallyXStageSelect;
    g_rallyXLives = 3;
    g_rallyXScore = 0;
    g_rallyXExtraLives = 0;
    g_rallyXNewHighScore = 0;
    if (!chosen)
        SelectStages();
    RallyXStartRound();
}

/* Places a car at the start of the round in a cell. */
static inline void Place(Car *c, short cx, short cy)
{
    c->x = cx * 384 + 192;
    c->y = cy * 384 + 192;
}

/* @draft 0x02e400 us RallyXStartRound
   WHAT IT DOES: Starts a round of the current stage: loads its maze, puts the player's car at
   the maze start and each enemy car at its start cell with its driver (enemies 5 and 6 wait
   before leaving), then resets the round (RallyXResetRound). */
void RallyXStartRound(void)
{
    Stage *st = &g_rallyXStageList[g_rallyXStage];
    g_rallyMap = g_rallyXMaps[st->map];
    PlaceMazeMarks(g_rallyMap);
    Map *m = g_rallyMap;
    st = &g_rallyXStageList[g_rallyXStage];
    Car *p = &g_rallyXPlayer;
    short sx = m->startX;
    short sy = m->startY;
    short cell = sy * 32 + sx;
    p->x = sx * 384 + 192;
    p->y = sy * 384 + 192;
    p->m52 = p->m8;
    p->m32 = -1;
    p->cell = cell;
    p->dir = 2;
    p->alive = 1;
    p->m12 = 0;
    p->cx = sx;
    p->cy = sy;
    p->trail[0] = cell;
    p->trail[1] = cell;
    p->trail[2] = cell;
    p->trail[3] = cell;
    p->trail[4] = cell;
    p->trail[5] = cell;
    p->m30 = 0;
    p->m28 = 0;
    p->m40 = 0;
    p->m42 = 0;
    p->m36 = 0;
    p->m10 = 0;
    p->think = 0;
    for (int i = 0; i < st->enemies; i++) {
        Car *c = &g_rallyXEnemies[i];
        int w = 32;
        int pos = m->enemyStart[i];
        short cx = pos % w;
        short cy = pos / w;
        short ccell = cy * 32 + cx;
        c->m52 = c->m8;
        c->alive = 1;
        c->m30 = 0;
        c->m28 = 0;
        c->m32 = -1;
        c->dir = 2;
        c->m40 = 1;
        c->m42 = 0;
        c->m36 = 0;
        c->m10 = 0;
        c->m12 = 0;
        c->y = cy * 384 + 192;
        c->x = cx * 384 + 192;
        c->cell = ccell;
        c->cx = cx;
        c->cy = cy;
        c->trail[0] = ccell;
        c->trail[1] = ccell;
        c->trail[2] = ccell;
        c->trail[3] = ccell;
        c->trail[4] = ccell;
        c->trail[5] = ccell;
        c->think = g_rallyXDrivers[st->driver[i]];
        if (i == 5 || i == 6) {
            c->m30 = 2;
            c->m28 = 96;
        }
    }
    g_rallyXFlagsTaken = 0;
    RallyXResetRound();
}

/* @draft 0x02e664 us RallyXTitleEnter
   WHAT IT DOES: Enters the title state: clears the hidden code progress and the chosen stage,
   and selects the current mode's stages. */
void RallyXTitleEnter(void)
{
    signed char hidden = g_rallyXHiddenMode;
    g_rallyXCodeStep = 0;
    g_rallyXStageSelect = 0;
    g_rallyXStageMode = hidden;
    g_rallyXStage = 0;
    Stage *list = g_rallyXHiddenStages;
    if (!hidden)
        list = g_rallyXNormalStages;
    g_rallyXStageList = list;
}

/* @draft 0x02e6ac us RallyXDemoEnter
   WHAT IT DOES: Enters the demo state: in the hidden mode, starts a round of its fifth stage. */
void RallyXDemoEnter(void)
{
    signed char hidden = g_rallyXHiddenMode;
    if (hidden) {
        g_rallyXStageMode = hidden;
        g_rallyXStage = 0;
        Stage *list = g_rallyXHiddenStages;
        if (!g_rallyXStageMode)
            list = g_rallyXNormalStages;
        g_rallyXStageList = list;
        g_rallyXStage = 4;
        RallyXStartRound();
    }
}

/* @draft 0x02e704 us RallyXResetRound
   WHAT IT DOES: Resets the round after a start or a crash: every car back at its start cell
   facing the stage's directions, a full fuel gauge, the counters cleared, and the maze's
   display reset. */
void RallyXResetRound(void)
{
    Map *m = g_rallyMap;
    Stage *st = &g_rallyXStageList[g_rallyXStage];
    Car *p = &g_rallyXPlayer;
    short sx = m->startX;
    short sy = m->startY;
    short cell = sy * 32 + sx;
    p->x = sx * 384 + 192;
    p->y = sy * 384 + 192;
    p->trail[1] = cell;
    p->m32 = -1;
    p->alive = 1;
    p->cx = sx;
    p->cy = sy;
    p->trail[0] = cell;
    p->m30 = 0;
    p->m28 = 0;
    p->m42 = 0;
    p->m36 = 0;
    p->m10 = 0;
    p->m12 = 0;
    p->dir = st->dir;
    for (int i = 0; i < st->enemies; i++) {
        Car *c = &g_rallyXEnemies[i];
        int w = 32;
        int pos = m->enemyStart[i];
        short cx = pos % w;
        short cy = pos / w;
        short ccell = cy * 32 + cx;
        c->m30 = 0;
        c->m28 = 0;
        c->m32 = -1;
        c->m42 = 0;
        c->m36 = 0;
        c->alive = 1;
        c->m10 = 0;
        c->m12 = 0;
        c->x = cx * 384 + 192;
        c->y = cy * 384 + 192;
        c->trail[1] = ccell;
        c->cx = cx;
        c->cy = cy;
        c->trail[0] = ccell;
        c->dir = st->enemyDir;
        if (i == 5 || i == 6) {
            c->m30 = 2;
            c->m28 = 96;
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

/* @draft 0x02e8e8 us RallyXCountFuel
   WHAT IT DOES: Counts the fuel left into the score at the end of a round, 160 fuel units (8
   points) a frame. When asked to start, first remembers the gauge and the final score so the
   count can be skipped. Returns whether there was fuel left to count; with none, restores the
   remembered gauge and the final score.
   Remaining difference: entry block order. Retail sched1 puts counting = 0 ahead of the two %hi loads that ce2 (if-case-2) moves up from the start == 0 edge block, so dbr fills the beqz slot with lui t1; ours has the zero last (all three are priority-0 ties in sched1, picked last-LUID first), so the zero lands in the slot. Needs the zero after the hoisted %hi loads in the block, or a priority above 0; the source shape for that is not found. */
int RallyXCountFuel(int start)
{
    int counting = 0;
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
        counting = 1;
    } else {
        g_rallyXFuel = g_rallyXFuelBeforeCount;
        g_rallyXScore = g_rallyXScoreAfterCount;
    }
    return counting;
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
    return pad != g_rallyXTitleLastPad && pad != 0;
}

/* @draft 0x02ec38 us RallyXTitleUpdate
   WHAT IT DOES: The title state's update. Watches for the hidden code (Square, Up, Down, Down,
   Left, Right? pressed in turn) that unlocks stage select; L+R+Select toggles the hidden
   mode; in stage select, left and right choose the stage; Start begins the game. */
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
        g_rallyXStateFrames = 0;
        g_rallyXHiddenMode = !g_rallyXHiddenMode;
        g_rallyXContinueStage = 0;
        SelectStages();
    }
    if (g_rallyXStageSelect) {
        if (!(g_rallyXTitleLastPad & 4) && (pad & 4)) {
            int n = g_rallyXStageCount[g_rallyXStageMode];
            g_rallyXStage = (g_rallyXStage - 1) % n;
            if (g_rallyXStage < 0)
                g_rallyXStage = n - 1;
        }
        if (!(g_rallyXTitleLastPad & 8) && (pad & 8))
            g_rallyXStage = (g_rallyXStage + 1) % g_rallyXStageCount[g_rallyXStageMode];
    }
    g_rallyXTitleLastPad = pad;
    if (pad & 0x20) {
        if (pad & 0x10) {
            g_rallyXStageSelect = 1;
            g_rallyXStage = g_rallyXContinueStage;
        }
        RallyXSetState(2);
        RallyXStartRound();
    }
}

/* Queues a sound effect of the score board's voice table, if there is room. */
static inline void Sfx(int id)
{
    SoundQueue *b = &g_rallyXSounds;
    if (b->count < 11)
        b->queue[b->count++] = id;
}

/* Stops every voice of the board and empties the queue down to one effect. */
static inline void StopVoices(int id)
{
    SoundQueue *b = &g_rallyXSounds;
    for (int i = 0; i < 11; i++) {
        if (b->voice[i] != -1)
            SeBankStopChannel(SeBank(), b->voice[i]);
        b->voice[i] = -1;
        b->queue[i] = -1;
    }
    b->count = 1;
    b->queue[0] = id;
}

/* Starts a music cue of the RallyX_BGM package on channel 0, waiting for the stream. */
static inline void PlayBgmWait(const char *name)
{
    int arg = g_fileTable[FindFileIndex(name, "RallyX_BGM")].arg;
    while (StartStreamChannel(0, g_rallyXBgmPackage.FindFile(name), arg))
        sceDisplayWaitVblankStart();
}

/* @draft 0x02ef14 us RallyXPlayUpdate
   WHAT IT DOES: The play state's update, once a frame with the pad. Start toggles the pause
   (not in demo mode, not while the car is down). g_rallyXPhase holds the phase of the round: 1 the
   count in before the start (after two seconds the stage music starts and the voices are
   cleared), 4 game over (three seconds, then back to the title or the high score), 8 round
   over (one second, then the next stage), 0x10 fuel counted (clears when it is done), 0x20 all
   flags taken (2.5 seconds, then the fuel is counted into the score), 0x40 car lost (two
   seconds, then a new round or game over), 0x80 and 0x100 the fuel count of the last flag;
   with none of them the round is played: the pad steers the car (and Circle? uses the smoke
   boost), the engine voices follow the car's gear, a flag reached is taken and scored (the
   special flag asks for the fuel count), the fuel gauge drains and the cars spin when it is
   empty, the enemies drive after two seconds and a crash or ten flags ends the round.
   DRAFT: every path is transcribed, size 3284 vs 3388. Retail tests the sound slots with nor (~x == 0), keeps the flag loop's state test in an out of line block, and orders the if-chain on g_rallyXPhase with a leading zero test; the pause toggle, the music start, the flag scoring and the fuel logic match in effect but not in schedule and register use, so most words differ. */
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
    int fl = g_rallyXPhase;
    if (fl & 0x400)
        return;
    if (fl != 0) {
        if (fl & 1) {
            if (g_rallyXStateFrames > 120) {
                g_rallyXPhase = fl & ~1;
                FinishStreamChannel(0);
                g_rallyXStateFrames = 0;
                Stage *st = &g_rallyXStageList[g_rallyXStage];
                if (st->challenging == 1) {
                    const char *name = "BGM2";
                    int arg = g_fileTable[FindFileIndex(name, "RallyX_BGM")].arg;
                    StartStreamChannel(0, g_rallyXBgmPackage.FindFile(name), arg);
                } else {
                    PlayBgmWait("BGM1");
                }
                SetStreamChannelVolume(0, g_rallyXBgmVolume);
                SoundQueue *b = &g_rallyXSounds;
                for (int i = 0; i < 11; i++) {
                    b->voice[i] = -1;
                    b->queue[i] = -1;
                }
                b->count = 0;
                g_rallyXFuelWarned = 0;
                g_rallyXOutOfFuel = 0;
            }
            return;
        }
        if (fl & 4) {
            g_rallyXContinueStage = g_rallyXStage;
            if (g_rallyXStateFrames > 180) {
                if (g_rallyXDemo) {
                    g_rallyXGameEnded = 1;
                    g_rallyXStateFrames = 0;
                } else {
                    int next;
                    if (g_rallyXNewHighScore)
                        next = 5;
                    else
                        next = 0;
                    RallyXSetState(next);
                }
            }
            return;
        }
        if (fl & 8) {
            if (g_rallyXStateFrames > 60) {
                g_rallyXStage = (g_rallyXStage + 1) % g_rallyXStageCount[g_rallyXStageMode];
                RallyXStartRound();
                int next;
                if (g_rallyXStageList[g_rallyXStage].challenging == 1)
                    next = 3;
                else
                    next = 1;
                RallyXSetState(next);
            }
            return;
        }
        if (fl & 0x10) {
            if (RallyXCountFuel(0))
                return;
            SoundQueue *b = &g_rallyXSounds;
            int h = b->voice[5];
            if (h != -1) {
                SeBankStopChannel(SeBank(), h);
                b->voice[5] = -1;
            }
            g_rallyXStateFrames = 0;
            g_rallyXPhase |= 8;
            g_rallyXFuel = 0;
            return;
        }
        if (fl & 0x20) {
            if (g_rallyXStateFrames > 150) {
                g_rallyXStateFrames = 0;
                g_rallyXPhase = fl | 0x10;
                RallyXCountFuel(1);
                Sfx(5);
            }
            return;
        }
        if (fl & 0x40) {
            if (g_rallyXStateFrames > 120) {
                if (g_rallyXLives > 0) {
                    RallyXResetRound();
                } else {
                    g_rallyXPhase = fl | 4;
                    g_rallyXGameEnded = 1;
                    g_rallyXStateFrames = 0;
                }
            }
            return;
        }
        if (fl & 0x80) {
            if (RallyXCountFuel(0))
                return;
            g_rallyXPhase = 0;
            SoundQueue *b = &g_rallyXSounds;
            int h = b->voice[5];
            if (h != -1) {
                SeBankStopChannel(SeBank(), h);
                b->voice[5] = -1;
            }
            return;
        }
        if (fl & 0x100) {
            if (RallyXCountFuel(1))
                g_rallyXPhase = (g_rallyXPhase & ~0x100) | 0x80;
            else
                g_rallyXPhase = 0;
            return;
        }
    }
    Car *p = &g_rallyXPlayer;
    if (pad & 1) {
        p->m34 = p->m32 = 0;
    } else if (pad & 2) {
        p->m34 = p->m32 = 2;
    } else if (pad & 4) {
        p->m34 = p->m32 = 3;
    } else if (pad & 8) {
        p->m34 = p->m32 = 1;
    }
    if ((pad & 0x10) && !(g_rallyXLastPad & 0x10) && g_rallyXStageList[g_rallyXStage].challenging != 1)
        BuySmoke(p, &g_rallyXFuel);
    TakeTurn(p);
    MoveCar(p);
    LaySmoke(p);
    SoundQueue *b = &g_rallyXSounds;
    if (b->voice[1] == -1)
        Sfx(1);
    if (b->voice[0] == -1)
        Sfx(0);
    int gear = p->m30;
    if (gear != 0 && gear != 2) {
        if (b->voice[1] != -1)
            SeBankSetChannelVolume(SeBank(), b->voice[1], 0.0f);
        if (b->voice[0] != -1)
            SeBankSetChannelVolume(SeBank(), b->voice[0], 1.0f);
    } else {
        if (b->voice[0] != -1)
            SeBankSetChannelVolume(SeBank(), b->voice[0], 0.0f);
        if (b->voice[1] != -1)
            SeBankSetChannelVolume(SeBank(), b->voice[1], 1.0f);
    }
    Flag *f = g_rallyXFlags;
    for (int i = 0; i < g_rallyXFlagNum; i++, f++) {
        if (f->state != 0 && f->state < 4 && f->cx == p->cx && f->cy == p->cy) {
            g_rallyMap->cell[(short)p->m8] &= 0x80;
            if (f->state == 3 && g_rallyXFuel > 0) {
                g_rallyXPhase |= 0x100;
                Sfx(3);
                Sfx(5);
                if (b->voice[0] != -1) {
                    SeBankStopChannel(SeBank(), b->voice[0]);
                    b->voice[0] = -1;
                }
                if (b->voice[1] != -1) {
                    SeBankStopChannel(SeBank(), b->voice[1]);
                    b->voice[1] = -1;
                }
            } else if (f->state == 2) {
                g_rallyXSpecialTaken = 1;
                Sfx(4);
            } else {
                Sfx(3);
            }
            if (g_rallyXSpecialTaken)
                g_rallyXScore += (g_rallyXFlagStreak + 1) * 200;
            else
                g_rallyXScore += (g_rallyXFlagStreak + 1) * 100;
            f->state = g_rallyXFlagStreak + 4;
            g_rallyXFlagStreak++;
            g_rallyXFlagsTaken++;
            break;
        }
    }
    if ((g_rallyMap->cell[(short)p->m8] & 0x7f) == 17)
        g_rallyXCaught = 1;
    if (g_rallyXFuel > 0) {
        g_rallyXFuel -= 7;
        if (g_rallyXFuel <= 0 && !g_rallyXOutOfFuel) {
            p->dir -= 19;
            Stage *st = &g_rallyXStageList[g_rallyXStage];
            for (int i = 0; i < st->enemies; i++)
                g_rallyXEnemies[i].dir += 16;
            g_rallyXOutOfFuel = 1;
            g_rallyXFuel = 0;
        }
    }
    if ((g_rallyXFuel / 40 >> 4) < 11) {
        if (!g_rallyXFuelWarned) {
            Sfx(8);
            g_rallyXFuelWarned = 1;
        }
    }
    if (g_rallyXStateFrames >= 120) {
        for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
            Car *c = &g_rallyXEnemies[i];
            if (g_rallyXStageList[g_rallyXStage].challenging != 1 || g_rallyXFuel <= 0) {
                RunEnemyDriver(c, p);
                MoveCar(c);
            }
            if (IsWithinCatchRange(c, (unsigned short)p->x >> 4, (unsigned short)p->y >> 4))
                g_rallyXCaught = 1;
        }
    }
    if (g_rallyXCaught) {
        if (g_rallyXStageList[g_rallyXStage].challenging != 1) {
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
        g_rallyXStateFrames = 0;
        g_rallyXPhase |= 0x20;
        FinishStreamChannel(0);
        StopVoices(7);
    }
}

/* @draft 0x02fc50 us RallyXDemoUpdate
   WHAT IT DOES: The demo state's update: the player's car drives itself; a flag reached is
   taken (its cell cleared, numbered by the flags taken so far); a crash cell or an enemy
   catching the car (enemies move after two seconds) ends the demo. Start begins a game (round
   start state); once the demo has ended or ten flags are taken it returns to the title in
   three seconds, and before that Select returns at once.
   Remaining difference: retail tests the flag's state with its own branch to an out of line
   block (the < 4 test precomputed) and rebuilds the player car's address there; here the two
   tests are combined with sltu/and and the address is hoisted. The rest matches.
   Nesting `if (f->state != 0) { if (f->state < 4 && ...) }` splits the branches but keeps the
   body inline (beqz to the increment; 130 words, a word short): retail's bnez to an out of
   line block is a layout the nesting alone does not give. */
void RallyXDemoUpdate(int pad)
{
    AutopilotDrive(&g_rallyXPlayer, g_rallyXEnemies);
    MoveCar(&g_rallyXPlayer);
    LaySmoke(&g_rallyXPlayer);
    Flag *f = g_rallyXFlags;
    for (int i = 0; i < g_rallyXFlagNum; i++, f++) {
        if (f->state != 0 && f->state < 4 && f->cx == g_rallyXPlayer.cx && f->cy == g_rallyXPlayer.cy) {
            g_rallyMap->cell[(short)g_rallyXPlayer.m8] &= 0x80;
            f->state = g_rallyXFlagStreak + 4;
            g_rallyXFlagStreak++;
            break;
        }
    }
    Car *p = &g_rallyXPlayer;
    if ((g_rallyMap->cell[(short)p->m8] & 0x7f) == 17)
        g_rallyXCaught = 1;
    if (g_rallyXStateFrames >= 120) {
        for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
            Car *c = &g_rallyXEnemies[i];
            RunEnemyDriver(c, p);
            MoveCar(c);
            if (IsWithinCatchRange(c, (unsigned short)g_rallyXPlayer.x >> 4, (unsigned short)p->y >> 4))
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
   blue, the copyright lines at the bottom. */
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
   WHAT IT DOES: Draws the new high score screen (state 5): clears the area to dark red and
   writes "YOU DID IT !!" and "THE HIGH SCORE OF THE DAY." in blue; the score itself
   blinks (shown for 30 ticks of every 61), right aligned as glyph digits behind a marker
   glyph; below it "GO FOR THE WORLD RECORD NOW !!" in yellow. */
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

/* @draft 0x031094 us RallyXDrawMaze
   WHAT IT DOES: Draws the maze (play and demo states): clears the 224 x 224 area in the
   mode's colour, scrolls the view to the player's car (the 12 x 12 cells around it, 24 units
   a cell, each wall tile in the maze's colour, the rest white), draws the flags in view
   (taken flags that have scrolled out of view are cleared), then the enemy cars, and the
   player's car in the middle of the view (the crash picture after a crash). Over the maze it
   writes GAME OVER when the game is over, or the blinking PAUSE when paused.
   DRAFT: size 1184 vs 1196. The maze loops match in structure; retail loads the car's m12 first and the flag test as a plain lb with an out of line block (the window test written as one chain with the state reloaded), keeps the inner loop's guard in a stack slot, and builds the player's crash picture arguments in registers; here they go through the stack. */
void RallyXDrawMaze(void)
{
    AppendRect(0, 0, 224, 224);
    AppendTextureEnable(0);
    AppendSpriteColour(g_rallyXHiddenMode ? 0xffa0a0a0u : 0xff4797ffu);
    SetSpriteSize(224, 224);
    DrawSprite(0, 0, 0, 0);
    Car *p = &g_rallyXPlayer;
    unsigned short sx = ((unsigned short)p->x + p->m10) >> 4;
    unsigned short sy = ((unsigned short)p->y + p->m12) >> 4;
    unsigned short col = sx / 24;
    unsigned short row = sy / 24;
    int ox = sx - 100;
    int oy = sy - 100;
    short x0 = -32 - (sx - col * 24);
    short y0 = -32 - (sy - row * 24);
    AppendTextureEnable(1);
    SetSpriteSize(24, 24);
    short y = y0;
    for (int r = row - 6; r < row + 6; r++) {
        short x = x0;
        for (int c = col - 6; c < col + 6; c++) {
            int t = GetMazeCellKind(c, r);
            if ((unsigned)(t - 1) < 19) {
                unsigned int color = 0xffffffffu;
                if ((unsigned)(t - 1) < 16) {
                    color = 0xff808080u;
                    if (!g_rallyXHiddenMode) {
                        unsigned int w = 0;
                        if (g_rallyMap)
                            w = g_rallyMap->wallColor;
                        color = w;
                    }
                }
                AppendSpriteColour(color);
                int u, v;
                GetHudSlotPosition(t, &u, &v);
                DrawSprite(x, y, u, v);
            }
            x += 24;
        }
        y += 24;
    }
    AppendSpriteColour(0xffffffffu);
    Flag *f = g_rallyXFlags;
    for (int i = 0; i < g_rallyXFlagNum; i++, f++) {
        if (f->state == 0)
            continue;
        if (f->cx < col - 6 || col + 6 < f->cx || f->cy < row - 6 || row + 6 < f->cy) {
            if (f->state >= 4)
                f->state = 0;
        } else {
            DrawFlagIcon(f->cx * 24 - ox + 12, f->cy * 24 - oy + 12, f->state, g_rallyXSpecialTaken);
        }
    }
    for (int i = 0; i < g_rallyXStageList[g_rallyXStage].enemies; i++) {
        Car *c = &g_rallyXEnemies[i];
        int u, v;
        GetEnemyCarSpriteCell(c->m28 >> 4, &u, &v, g_rallyXHiddenMode);
        DrawSprite((unsigned short)c->x / 16 - ox, (unsigned short)c->y / 16 - oy, u, v);
    }
    int u, v;
    if (g_rallyXCaught) {
        u = 192;
        v = 96;
    } else {
        GetPlayerCarSpriteCell(p->m28 >> 4, &u, &v);
    }
    DrawSprite(100, 100, u, v);
    if (g_rallyXPhase & 4) {
        DrawGlyphText(96, 104, D_game, 4, 0xffffffffu);
        DrawGlyphText(96, 112, D_over, 4, 0xffffffffu);
    } else if (g_rallyXPhase & 0x400) {
        if (SpriteCounterHigh()) {
            DrawGlyphText(92, 108, D_pause, 5, 0xffffffffu);
        }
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

/* @draft 0x031634 us RallyXDrawPlayPanel
   WHAT IT DOES: Draws the side panel of the play states: clears the 64 x 224 strip, draws the
   radar (a 64 x 112 box with a blue dot for each enemy car, a blinking yellow dot for the
   player's car, a yellow dot for each flag waiting and a blinking one for the special flag),
   the fuel gauge (a bar that is blue when low) and the texts "HI-SCORE" with the high score,
   "SCORE" with the score (rounded down to tens), "ROUND" with the stage number, the spare
   cars, and GAME OVER over the strip when the game is over.
   DRAFT: size 1112 vs 1120. Retail picks the fuel bar colour with a branch (lui/ori in the slot) and the special flag's blink colour as (cond & k) - k with the opposite sense, saves five registers (s0 to s4) where this form uses s5 too, and steps the flag loop's index after reloading the flag count. */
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
    Flag *f = g_rallyXFlags;
    for (int i = 0; i < g_rallyXFlagNum; i++, f++) {
        if (f->state == 0)
            continue;
        if (f->state >= 4)
            continue;
        unsigned int color = 0xff00ffffu;
        if (f->state == 2)
            color = SpriteCounterHigh() ? 0u : 0xff00ffffu;
        AppendSpriteColour(color);
        DrawSprite(f->cx * 2 + 224, f->cy * 2 + 80, 0, 0);
    }
    AppendTextureEnable(1);
    AppendSpriteColour(0xffffffffu);
    SetSpriteSize(64, 8);
    DrawSprite(224, 57, 129, 248);
    int level = g_rallyXFuel / 40 >> 4;
    AppendTextureEnable(0);
    AppendSpriteColour(level < 11 ? 0xff0000ffu : 0xff00ffffu);
    SetSpriteSize(level, 6);
    DrawSprite(286 - level, 66, 0, 0);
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
