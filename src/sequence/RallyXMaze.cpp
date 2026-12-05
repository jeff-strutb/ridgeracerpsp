/* The Rally-X maze helpers (retail 0x0e821c to 0x0e8840): the HUD slot positions of the
   stage markers and the score digits, the maze cell lookups the cars use, the smoke clearing,
   and the maze generator that places the flags and the fuel cells on the 32 x 56 grid. */

struct Stage {
    short m0;
    short map;
    short m4;
    short dir;
    short enemyDir;
    short m10;
    short enemies;
    short driver[7];
};

/* A maze: its header, then the cell kinds from offset 88 on (32 cells per row, 56 rows). */
struct Map {
    short m0[4];
    short m8[40];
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
extern Stage *D_1d5a7c;
extern signed char D_27ec74;
extern int D_1d5584;
extern Flag D_27ebf4[];
extern int D_27ebd4;
}

extern "C" {

/* @draft 0x0e821c us GetHudSlotPosition
   WHAT IT DOES: Gives the slot position of a number n on the 19-slot HUD row: slot 19 is the
   current stage's marker (its start column, row 120); any other slot is laid out as a 10-wide
   grid of 24-unit cells from row 72.
   The remainder is written before the quotient (retail's 'move a0,a1; subu a1,v1,v0': the
   % expansion's quotient pseudo is then copied for q and its register reused for r):
   41 -> 27 words.
   Remaining difference: px's copy (t1, set in the beq slot) and the sign word (t0) swap
   registers, and the slot-19 path differs: retail indexes as idx*28 + base into v0, loads
   s->m0 into a0 and sets the 120 first, ending with its own jr ra (one word shorter). */
void GetHudSlotPosition(int n, int *px, int *py)
{
    int v = n - 1;
    if (n == 19) {
        Stage *s = &D_1d5a7c[D_27ec74];
        *px = 24 * s->m0;
        *py = 120;
        return;
    }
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

/* @draft 0x0e842c us GetMazeCellKind
   WHAT IT DOES: The maze cell kind at (x, y) with bit 7 masked off (the car-occupied mark);
   a point off the 32 x 56 grid is the maze edge, kind 19. */
unsigned char GetMazeCellKind(int x, int y)
{
    unsigned char r;
    r = 19;
    if (x >= 0) {
        if (x < 32) {
            if (y >= 0) {
                if (y < 56) {
                    r = g_rallyMap->cell[y * 32 + x] & 0x7f;
                }
            }
        }
    }
    return r;
}

/* @draft 0x0e8470 us GetMazeCellByte
   WHAT IT DOES: The maze cell byte at (x, y) as stored, with its car-occupied bit; a point off
   the grid is the maze edge, kind 19. */
unsigned char GetMazeCellByte(int x, int y) throw()
{
    unsigned char r = 19;
    if (x >= 0) {
        if (x < 32) {
            if (y >= 0) {
                if (y < 56) {
                    r = g_rallyMap->cell[y * 32 + x];
                }
            }
        }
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

static inline unsigned UMod(unsigned x, unsigned n) { return x % n; }
static inline int Col(int c, int w) { return c % w; }
static inline int Row(int c, int w) { return c / w; }

/* @draft 0x0e84fc us PlaceMazeMarks
   WHAT IT DOES: Builds a new maze's cell marks: clears the bit 7 mark of the sixteen start
   cells, then places the round's flags on random free start cells (each flag's cell, column
   and row; the first two get states 2 and 3, the rest 1) and marks their cells, then places
   the enemy crash marks from the twelve enemy start cells of the stage.
   Now 832 against 836 bytes with retail's shape (w27, 2026-12-04): the divisor 32 is a pseudo at
   expansion time (Col/Row inline helpers taking the width, which gives `div` with a zero check
   and (cy * 32 + cx) for the cell, as retail), cells are addressed through `cell + c` pointers
   (the `cell[c] &= x` form splits 88 into 80 + 8), the flag states are D_27ebf4[0], [1], [k]
   (so the offset k * 8 is computed per branch), the loop bounds re-read D_1d5584, and `% 16`
   and `% 12` are signed on (int)(s >> 1) (known non-negative, giving retail's srl/sll/subu).
   Remaining: register numbering (k in t0, offset t2, divisor t1 in retail) and the seed store,
   which retail schedules before the used[r] load (so the base reload fills the delay slot);
   cause not named.
*/
void PlaceMazeMarks(void *map)
{
    int used[16];
    for (int i = 0; i < 16; i++) {
        short c = g_rallyMap->m8[i];
        { unsigned char *q = g_rallyMap->cell + c; *q &= 0x80; }
        used[i] = 1;
    }
    if (D_1d5584 > 0) {
        for (int k = 0; k < D_1d5584; k++) {
            if (k == 0) {
                D_27ebf4[0].state = 2;
            } else if (k == 1) {
                D_27ebf4[1].state = 3;
            } else {
                D_27ebf4[k].state = 1;
            }
            unsigned int s = (unsigned int)D_27ebd4 * 0x19660d + 0x3c6ef35f;
            int r = (int)(s >> 1) % 16;
            D_27ebd4 = (int)s;
            while (used[r] == 0) {
                r = (r + 1) % 16;
            }
            short c = g_rallyMap->m8[r];
            D_27ebf4[k].cell = c;
            int cy = Row(c, 32);
            int cx = Col(c, 32);
            D_27ebf4[k].cx = cx;
            D_27ebf4[k].cy = cy;
            { unsigned char *q = g_rallyMap->cell + (cy * 32 + cx); *q = (*q & 0x80) | 0x14; }
            used[r] = 0;
        }
    }
    for (int i = 0; i < 12; i++) {
        short c = g_rallyMap->m8[16 + i];
        { unsigned char *q = g_rallyMap->cell + c; *q &= 0x80; }
        used[i] = 1;
    }
    for (int k = 0; k < D_1d5a7c[D_27ec74].m10; k++) {
        unsigned int s = (unsigned int)D_27ebd4 * 0x19660d + 0x3c6ef35f;
        int r = (int)(s >> 1) % 12;
        D_27ebd4 = (int)s;
        while (used[r] == 0) {
            r = (r + 1) % 12;
        }
        short c = g_rallyMap->m8[16 + r];
        int cy = Row(c, 32);
        int cx = Col(c, 32);
        { unsigned char *q = g_rallyMap->cell + (cy * 32 + cx); *q = (*q & 0x80) | 0x11; }
        used[r] = 0;
    }
}

}
