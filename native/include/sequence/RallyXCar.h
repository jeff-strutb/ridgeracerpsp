/* RallyXCar.h: the cars of the Rally-X game: their driving and the enemies' drivers. */
#ifndef SEQUENCE_RALLYXCAR_H
#define SEQUENCE_RALLYXCAR_H

#include "rr/rr_types.h"

/* The headings: RallyXCar.dir, want and turn. */
enum { RALLY_UP = 0, RALLY_RIGHT = 1, RALLY_DOWN = 2, RALLY_LEFT = 3 };

typedef struct RallyXCar RallyXCar;
/* An enemy's driver: heads self for the target's car. */
typedef void (*RallyXDriver)(RallyXCar *target, RallyXCar *self);

struct RallyXCar {
    int16_t x, y;               /* position in the maze, 384 a cell */
    int16_t cx, cy;             /* the cell */
    int16_t cell;               /* cy * 32 + cx */
    int16_t slideX;             /* drift while driving up or down */
    int16_t slideY;             /* drift while driving left or right */
    int16_t trail[7];           /* the cells last visited, the newest first */
    int16_t angle;              /* the heading drawn, 48 per direction, 192 a full turn */
    int16_t dir;
    int16_t want;               /* the turn asked for, -1 none */
    int16_t turn;               /* the steering held this frame, -1 none */
    int16_t smoke;              /* smoke screens left */
    int16_t speed;
    int16_t enemy;
    int16_t spin;               /* frames spun out after a crash or in smoke */
    int8_t moved;               /* came into a new cell this frame */
    uint8_t pad_2d[3];
    RallyXDriver think;
    uint16_t thought;           /* the cell the driver last ran in */
    int16_t unk_36;
};
RR_SIZE32(RallyXCar, 0x38);
RR_OFF32(RallyXCar, trail, 0xe);
RR_OFF32(RallyXCar, angle, 0x1c);
RR_OFF32(RallyXCar, moved, 0x2c);
RR_OFF32(RallyXCar, think, 0x30);

/* By heading, a step to the next cell. */
extern const int32_t g_rallyStepX[4] RR_DATA(0x1d5588);
extern const int32_t g_rallyStepY[4] RR_DATA(0x1d5598);

void MoveCar(RallyXCar *c);
/* Takes the turn asked for once the car is at its cell's centre and the next cell is open. */
void TakeTurn(RallyXCar *c);
int  IsAtTurnPoint(RallyXCar *c);
int  CanEnterCell(RallyXCar *c, int x, int y);
/* Lines the car up across its heading, and looks at the cell ahead. */
int  CheckAheadCell(RallyXCar *c);
void TurnBlockedCar(RallyXCar *c);
/* Within 12 steps on both axes: a catch. */
int  IsWithinCatchRange(RallyXCar *c, int x, int y);
/* Three smoke screens for 640 of the fuel, once the car has none. */
void BuySmoke(RallyXCar *c, int32_t *fuel);
void LaySmoke(RallyXCar *c);
/* Runs an enemy's driver once a cell, where the car can turn. */
void RunEnemyDriver(RallyXCar *c, RallyXCar *player);

/* The drivers: for the player's own cell, */
void TargetPlayerCell(RallyXCar *t, RallyXCar *c);
/* five cells ahead of where the player was two cells ago, */
void TargetAheadOfTrail(RallyXCar *t, RallyXCar *c);
/* three behind it, */
void TargetBehindTrail(RallyXCar *t, RallyXCar *c);
/* where the player was three cells ago, */
void TargetOldTrail(RallyXCar *t, RallyXCar *c);
/* and one behind where he was two cells ago. */
void TargetNearTrail(RallyXCar *t, RallyXCar *c);
/* Steers c where three or more ways are open: towards (bx, by), or towards the player's own cell
   (ax, ay) when that is near a T junction; t is the player's car. */
void EnemyJunctionSteer(RallyXCar *t, int ax, int ay, int bx, int by, RallyXCar *c);

/* The demo's driver of the player's car; enemies: the seven of them. */
void AutopilotDrive(RallyXCar *c, RallyXCar *enemies);
void AutopilotJunctionSteer(RallyXCar *c, int16_t tx, int16_t ty);

#endif
