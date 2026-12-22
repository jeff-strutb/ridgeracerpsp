/* The Rally-X maze helpers (retail 0x0e821c to 0x0e8840): the HUD slot positions of the
   stage markers and the score digits, the maze cell lookups the cars use, the smoke clearing,
   and the maze generator that places the flags and the fuel cells on the 32 x 56 grid. */

/* A stage: its maze, the cars' speeds and the enemy drivers (RallyX.cpp). */
struct Stage {
    short edgeColumn;
    short map;
    short challenging;
    short speed;
    short enemySpeed;
    short rocks;
    short enemies;
    short driver[7];
};

/* A maze: its header, then the cell kinds from offset 88 on (32 cells per row, 56 rows). */
struct Map {
    short m0[4];
    short markCells[40];  /* 16 cells for flags, 12 for rocks, then the enemies' starts */
    unsigned char cell[1792];
};

/* A flag in the maze: its state, its cell and the cell's column and row. */
struct Flag {
    signed char state;
    char m1;
    short cell;
    short cx, cy;
};

extern "C" {
extern Map *g_rallyMap;
extern Stage *g_rallyXStageList;
extern signed char g_rallyXStage;
extern int g_rallyXFlagNum;
extern Flag g_rallyXFlags[];
extern int g_rallyXRandomSeed;
}

extern "C" {

/* @implements 0x0e821c us GetHudSlotPosition
   WHAT IT DOES: Gives the slot position of a number n on the 19-slot HUD row: slot 19 is the
   current stage's marker (its start column, row 120); any other slot is laid out as a 10-wide
   grid of 24-unit cells from row 72.
   HOW: the remainder is written before the quotient, so the % expansion's quotient pseudo is
   copied for q and its register reused for r. The zero based slot is worked out after the test for
   slot 19, not before it. */
void GetHudSlotPosition(int n, int *px, int *py)
{
    if (n == 19) {
        *px = 24 * g_rallyXStageList[g_rallyXStage].edgeColumn;
        *py = 120;
        return;
    }
    int v = n - 1;
    int r = v % 10;
    int q = v / 10;
    *px = 24 * r;
    *py = 24 * q + 72;
}

/* @implements 0x0e82c4 us GetPlayerCarSpriteCell
   WHAT IT DOES: Lays out a count n in a 12-slot ring: the remainder after dividing by 3
   twelve at a time, then the tens of that remainder, each as a 24-unit step, the first for x
   and the second for y.
   HOW: 'n %= 12' in place keeps n in a0; the remainder of 10 is written before the quotient,
   so the % expansion's quotient pseudo is copied for q and its register reused for r.
   WAITS: no
   entry: a0 n, a1 px, a2 py; exit: *px, *py written */
void GetPlayerCarSpriteCell(int n, int *px, int *py)
{
    n %= 12;
    int r = n % 10;
    int q = n / 10;
    *px = 24 * r;
    *py = 24 * q;
}

/* @implements 0x0e8344 us GetEnemyCarSpriteCell
   WHAT IT DOES: The same slot layout as GetPlayerCarSpriteCell with two variants: when flag is set, x is the
   remainder of the tens and y is the tens plus 168; when clear, x is the remainder of the
   tens of n + 2 and y is the eighths plus 24.
   HOW: n %= 12 in place; each remainder is written before its quotient (the % expansion's
   quotient pseudo is copied for q, its register reused for r).
   WAITS: no
   entry: a0 n, a1 px, a2 py, a3 flag; exit: *px, *py written */
void GetEnemyCarSpriteCell(int n, int *px, int *py, int flag)
{
    n %= 12;
    if (flag) {
        int r = n % 10;
        int q = n / 10;
        *px = 24 * r;
        *py = 24 * q + 168;
    } else {
        int u = n + 2;
        int r = u % 10;
        int q = u / 10;
        *px = 24 * r;
        *py = 24 * (n / 8) + 24;
    }
}

/* @implements 0x0e842c us GetMazeCellKind
   WHAT IT DOES: The maze cell kind at (x, y) with bit 7 masked off (the car-occupied mark);
   a point off the 32 x 56 grid is the maze edge, kind 19.
   HOW: the upper bound is tested into a flag ahead of the lower bound's branch. */
unsigned char GetMazeCellKind(int x, int y)
{
    unsigned char r = 19;
    bool inColumns = x < 32;
    if (x >= 0 && inColumns) {
        bool inRows = y < 56;
        if (y >= 0 && inRows)
            r = g_rallyMap->cell[y * 32 + x] & 0x7f;
    }
    return r;
}

/* @implements 0x0e8470 us GetMazeCellRaw
   WHAT IT DOES: The maze cell byte at (x, y) as stored, with its car-occupied bit; a point off
   the grid is the maze edge, kind 19.
   HOW: as GetMazeCellKind. */
unsigned char GetMazeCellRaw(int x, int y) throw()
{
    unsigned char r = 19;
    bool inColumns = x < 32;
    if (x >= 0 && inColumns) {
        bool inRows = y < 56;
        if (y >= 0 && inRows)
            r = g_rallyMap->cell[y * 32 + x];
    }
    return r;
}

/* @implements 0x0e84b0 us ClearMazeMarks
   WHAT IT DOES: Clears the cells that hold a smoke screen (kind 18) or a set car-occupied bit
   (bit 7) across the whole 32 x 56 grid, so no stale smoke or car mark survives a new maze. */
void ClearMazeMarks(void)
{
    for (int i = 0; i < 1792; i++) {
        if ((g_rallyMap->cell[i] & 0x7f) == 18) {
            g_rallyMap->cell[i] = 0;
        } else if ((signed char)g_rallyMap->cell[i] < 0) {
            g_rallyMap->cell[i] = 0;
        }
    }
}

/* Steps the random seed and gives its top 31 bits. */
static inline int Random()
{
    g_rallyXRandomSeed = g_rallyXRandomSeed * 0x19660d + 0x3c6ef35f;
    return (unsigned int)g_rallyXRandomSeed >> 1;
}
static inline int Col(int c, int w) { return c % w; }
static inline int Row(int c, int w) { return c / w; }

/* @draft 0x0e84fc us PlaceMazeMarks
   WHAT IT DOES: Builds a new maze's cell marks: clears the kinds of the sixteen flag cells (bit 7,
   an enemy's mark, is kept), then places the round's flags on random free ones (each flag's cell,
   column and row; the first two get states 2 and 3, the rest 1) and marks their cells, then clears
   the twelve rock cells and places the stage's rocks on random free ones.
   HOW: the divisor 32 is a pseudo at expansion (Col and Row take the width), the column is formed
   before the row, cells are addressed through `cell + c` pointers, and the flag states are set
   through g_rallyXFlags[0], [1] and [k].
   WAITS: no
   entry: none (the maze is read through g_rallyMap); exit: none
   The search for a free cell goes through a pointer to the cell's entry.
   REMAINING DIFFERENCE: 87 words, same size: registers, from one cause. Retail reads the free table at
   used[r] in both tests (address v0, value v1, each local to its block) and still stores the seed ahead
   of the first test. Plain `used[r]`, in a while, for or do loop or an inline search, gives retail's v0,
   v1, a2, a3 but lets the seed's store sink into the branch's delay slot (4 bytes short); the pointer
   u holds the store back, but it is one register over both blocks and shifts all the others. */
void PlaceMazeMarks(void)
{
    int used[16];
    for (int i = 0; i < 16; i++) {
        short c = g_rallyMap->markCells[i];
        unsigned char *q = g_rallyMap->cell + c;
        *q &= 0x80;
        used[i] = 1;
    }
    for (int k = 0; k < g_rallyXFlagNum; k++) {
        if (k == 0) {
            g_rallyXFlags[0].state = 2;
        } else if (k == 1) {
            g_rallyXFlags[1].state = 3;
        } else {
            g_rallyXFlags[k].state = 1;
        }
        int r = Random() % 16;
        int *u = &used[r];
        while (*u == 0) {
            r = (r + 1) % 16;
            u = &used[r];
        }
        short c = g_rallyMap->markCells[r];
        g_rallyXFlags[k].cell = c;
        g_rallyXFlags[k].cx = Col(c, 32);
        g_rallyXFlags[k].cy = Row(c, 32);
        unsigned char *q = g_rallyMap->cell + (Row(c, 32) * 32 + Col(c, 32));
        *q = (*q & 0x80) | 0x14;
        used[r] = 0;
    }
    for (int i = 0; i < 12; i++) {
        short c = g_rallyMap->markCells[16 + i];
        unsigned char *q = g_rallyMap->cell + c;
        *q &= 0x80;
        used[i] = 1;
    }
    for (int k = 0; k < g_rallyXStageList[g_rallyXStage].rocks; k++) {
        int r = Random() % 12;
        int *u = &used[r];
        while (*u == 0) {
            r = (r + 1) % 12;
            u = &used[r];
        }
        short c = g_rallyMap->markCells[16 + r];
        int cx = Col(c, 32);
        int cy = Row(c, 32);
        unsigned char *q = g_rallyMap->cell + (cy * 32 + cx);
        *q = (*q & 0x80) | 0x11;
        used[r] = 0;
    }
}

}
