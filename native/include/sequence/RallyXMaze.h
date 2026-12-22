/* RallyXMaze.h: the mazes of the Rally-X game and what lies in them. */
#ifndef SEQUENCE_RALLYXMAZE_H
#define SEQUENCE_RALLYXMAZE_H

#include "rr/rr_types.h"

enum { RALLY_MAZE_WIDTH = 32, RALLY_MAZE_HEIGHT = 56 };

/* A maze as it is in the file "Map1" to "Map6" of the game's package. */
typedef struct RallyXMap {
    int16_t unk_00[2];
    int16_t startX, startY;     /* the player's cell */
    int16_t flagCell[16];       /* where flags may lie, y * 32 + x */
    int16_t crashCell[12];      /* where rocks may lie */
    int16_t enemyStart[8];
    uint32_t wallColor;
    int16_t unk_54[2];
    uint8_t cell[RALLY_MAZE_WIDTH * RALLY_MAZE_HEIGHT]; /* the kind, and in bit 7 an enemy's car */
} RallyXMap;
RR_SIZE32(RallyXMap, 0x758);
RR_OFF32(RallyXMap, flagCell, 0x8);
RR_OFF32(RallyXMap, wallColor, 0x50);
RR_OFF32(RallyXMap, cell, 0x58);

typedef struct RallyXStage {
    int16_t edgeColumn;         /* the column of tiles drawn beyond the maze's edge */
    int16_t map;
    int16_t challenging;        /* a challenging stage: the enemies wait until the fuel runs out */
    int16_t speed;              /* the player's */
    int16_t enemySpeed;
    int16_t rocks;
    int16_t enemies;
    int16_t driver[7];          /* index in g_rallyXDrivers */
} RallyXStage;
RR_SIZE32(RallyXStage, 0x1c);

typedef struct RallyXFlag {
    int8_t state;
    int16_t cell;
    int16_t cx, cy;
} RallyXFlag;
RR_SIZE32(RallyXFlag, 0x8);

extern const RallyXStage g_rallyXNormalStages[31] RR_DATA(0x1d55ac);
extern const RallyXStage g_rallyXHiddenStages[13] RR_DATA(0x1d5910);
extern const uint8_t g_rallyXStageCount[2] RR_DATA(0x1d55a8);   /* of the two lists: 31, 13 */
extern const RallyXStage *g_rallyXStageList;    /* starts as g_rallyXNormalStages */
extern int8_t g_rallyXStage;                    /* index in the list */
extern int8_t g_rallyXStageMode;                /* which list */

extern RallyXMap *g_rallyXMaps[6];
extern RallyXMap *g_rallyMap;                   /* the current stage's */
extern int32_t g_rallyXFlagNum;                 /* starts as 10 */
extern RallyXFlag g_rallyXFlags[16];
extern int32_t g_rallyXRandomSeed;

/* Clears the smoke and the enemies' marks from the maze. */
void ClearMazeMarks(void);
/* Lays the flags and rocks of a new stage, at random. */
void PlaceMazeMarks(void);
uint8_t GetMazeCellKind(int x, int y);          /* without the enemy bit */
uint8_t GetMazeCellRaw(int x, int y);

/* Where pictures lie in the texture: of a kind of cell, of the player's car and of an enemy's by
   heading (0 to 11), the enemies' in two kinds. */
void GetHudSlotPosition(int n, int32_t *px, int32_t *py);
void GetPlayerCarSpriteCell(int n, int32_t *px, int32_t *py);
void GetEnemyCarSpriteCell(int n, int32_t *px, int32_t *py, int flag);

#endif
