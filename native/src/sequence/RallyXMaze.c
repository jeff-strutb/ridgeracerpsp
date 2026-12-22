/* The mazes of the Rally-X game: where pictures lie in the texture, the cells, and the laying of flags and rocks. */
#include "sequence/RallyXMaze.h"

const RallyXStage *g_rallyXStageList = g_rallyXNormalStages;
int8_t g_rallyXStage;
int8_t g_rallyXStageMode;
RallyXMap *g_rallyXMaps[6];
RallyXMap *g_rallyMap;
int32_t g_rallyXFlagNum = 10;
RallyXFlag g_rallyXFlags[16];
int32_t g_rallyXRandomSeed;

/* @from 0x0e821c
   Kind 19, beyond the maze's edge, is the stage's own tile. */
void GetHudSlotPosition(int n, int32_t *px, int32_t *py)
{
    if (n == 19) {
        *px = 24 * g_rallyXStageList[g_rallyXStage].edgeColumn;
        *py = 120;
        return;
    }
    n--;
    *px = 24 * (n % 10);
    *py = 24 * (n / 10) + 72;
}

/* @from 0x0e82c4 */
void GetPlayerCarSpriteCell(int n, int32_t *px, int32_t *py)
{
    n %= 12;
    *px = 24 * (n % 10);
    *py = 24 * (n / 10);
}

/* @from 0x0e8344 */
void GetEnemyCarSpriteCell(int n, int32_t *px, int32_t *py, int flag)
{
    n %= 12;
    if (flag) {
        *px = 24 * (n % 10);
        *py = 24 * (n / 10) + 168;
    } else {
        *px = 24 * ((n + 2) % 10);
        *py = 24 * (n / 8) + 24;
    }
}

/* @from 0x0e842c */
uint8_t GetMazeCellKind(int x, int y)
{
    if (x < 0 || x >= RALLY_MAZE_WIDTH || y < 0 || y >= RALLY_MAZE_HEIGHT)
        return 19;
    return g_rallyMap->cell[y * 32 + x] & 0x7f;
}

/* @from 0x0e8470 */
uint8_t GetMazeCellRaw(int x, int y)
{
    if (x < 0 || x >= RALLY_MAZE_WIDTH || y < 0 || y >= RALLY_MAZE_HEIGHT)
        return 19;
    return g_rallyMap->cell[y * 32 + x];
}

/* @from 0x0e84b0 */
void ClearMazeMarks(void)
{
    for (int i = 0; i < RR_COUNT(g_rallyMap->cell); i++)
        if ((g_rallyMap->cell[i] & 0x7f) == 18 || g_rallyMap->cell[i] & 0x80)
            g_rallyMap->cell[i] = 0;
}

static int Random(void)
{
    uint32_t seed = (uint32_t)g_rallyXRandomSeed * 0x19660d + 0x3c6ef35f;

    g_rallyXRandomSeed = (int32_t)seed;
    return (int)(seed >> 1);
}

/* Empties n places, which all become free. */
static void ClearPlaces(const int16_t *place, int32_t *isFree, int n)
{
    for (int i = 0; i < n; i++) {
        g_rallyMap->cell[place[i]] &= 0x80;
        isFree[i] = 1;
    }
}

/* Puts a kind of cell on a free place, picked at random, and gives the place's cell. */
static int TakePlace(const int16_t *place, int32_t *isFree, int n, int kind)
{
    int r = Random() % n;
    uint8_t *cell;

    while (!isFree[r])
        r = (r + 1) % n;
    isFree[r] = 0;
    cell = &g_rallyMap->cell[place[r]];
    *cell = (uint8_t)((*cell & 0x80) | kind);
    return place[r];
}

/* @from 0x0e84fc
   The first flag doubles the points, the second counts the fuel left into them, the others are plain. */
void PlaceMazeMarks(void)
{
    int32_t isFree[16];

    ClearPlaces(g_rallyMap->flagCell, isFree, 16);
    for (int k = 0; k < g_rallyXFlagNum; k++) {
        RallyXFlag *f = &g_rallyXFlags[k];

        f->state = k == 0 ? 2 : k == 1 ? 3 : 1;
        f->cell = (int16_t)TakePlace(g_rallyMap->flagCell, isFree, 16, 20);
        f->cx = f->cell % 32;
        f->cy = f->cell / 32;
    }
    ClearPlaces(g_rallyMap->crashCell, isFree, 12);
    for (int k = 0; k < g_rallyXStageList[g_rallyXStage].rocks; k++)
        TakePlace(g_rallyMap->crashCell, isFree, 12, 17);
}
