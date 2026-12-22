/* The cars of the Rally-X game: turning at the middle of a cell, driving and drifting along the walls, the smoke,
 * the demo's driver, and the enemies' drivers, which make for a cell near the player: his own, or one ahead of
 * or behind him on his trail. Places are in steps of 1/16; a cell is 24 whole steps, 384. */
#include "sequence/RallyXCar.h"

#include "sequence/RallyXMaze.h"
#include "sound/SeBank.h"

enum { CELL_ROCK = 17, CELL_SMOKE = 18, CELL_EDGE = 19, CELL_ENEMY = 0x80 };

/* A place in whole steps, 0 at the maze's edge. */
static int Steps(int16_t place)
{
    return (uint16_t)place >> 4;
}
static int16_t CentreOf(int cell)
{
    return (int16_t)(cell * 384 + 192);
}
static int IsWall(int kind)
{
    return kind >= 1 && kind <= 16;
}

/* @from 0x0e8840 */
void TakeTurn(RallyXCar *c)
{
    int want = c->want;

    if (c->dir == want || c->moved) {
        c->want = -1;
        return;
    }
    if (want == -1 || !IsAtTurnPoint(c))
        return;
    if (!CanEnterCell(c, c->cx + g_rallyStepX[want], c->cy + g_rallyStepY[want]))
        return;
    if (want & 1)
        c->x = CentreOf(c->cx);
    else
        c->y = CentreOf(c->cy);
    c->dir = (int16_t)want;
    c->want = -1;
}

/* @from 0x0e8930
   Steps 9 to 13 of the cell on the way up or left, 11 to 15 down or right. */
int IsAtTurnPoint(RallyXCar *c)
{
    int p = Steps(c->dir & 1 ? c->x : c->y) % 24;

    if (c->dir == (c->dir & 1 ? RALLY_LEFT : RALLY_UP))
        return p >= 9 && p <= 13;
    return p >= 11 && p <= 15;
}

/* @from 0x0e89f4 */
void BuySmoke(RallyXCar *c, int32_t *fuel)
{
    if (c->smoke == 0 && *fuel > 640) {
        c->smoke = 3;
        *fuel -= 640;
    }
}

/* @from 0x0e8a24
   Nobody drives into a wall or off the maze; an enemy neither into another nor onto a rock. */
int CanEnterCell(RallyXCar *c, int x, int y)
{
    int k = GetMazeCellRaw(x, y);

    if (!c->enemy)
        return !IsWall(k) && k != CELL_EDGE;
    if (k & CELL_ENEMY)
        return 0;
    return !IsWall(k) && k != CELL_EDGE && k != CELL_ROCK;
}

/* @from 0x0e8ac8
   0 when the cell ahead is open, else what it holds, with the enemy bit. */
int CheckAheadCell(RallyXCar *c)
{
    int cx = c->cx, cy = c->cy;
    int inX = Steps(c->x) % 24 - 12, inY = Steps(c->y) % 24 - 12;      /* from the cell's middle */
    int pastX = Steps(c->x) / 12 & 1, pastY = Steps(c->y) / 12 & 1;

    if (inX != 0) {
        if (c->dir == RALLY_UP || c->dir == RALLY_DOWN)
            c->x = (int16_t)(c->x - inX * 16);
        else if (!pastX)
            cx -= c->dir == RALLY_LEFT;
        else
            cx += c->dir == RALLY_RIGHT;
    }
    if (inY != 0) {
        if (c->dir == RALLY_LEFT || c->dir == RALLY_RIGHT)
            c->y = (int16_t)(c->y - inY * 16);
        else if (!pastY)
            cy -= c->dir == RALLY_UP;
        else
            cy += c->dir == RALLY_DOWN;
    }
    return CanEnterCell(c, cx, cy) ? 0 : GetMazeCellRaw(cx, cy);
}

/* @from 0x0e8c58
   To the right if that way is open, else to the left, else back. */
void TurnBlockedCar(RallyXCar *c)
{
    static const int turn[2] = { 1, 2 };

    for (int i = 0; i < 2; i++) {
        c->dir = (int16_t)((c->dir + turn[i]) % 4);
        if (CanEnterCell(c, c->cx + g_rallyStepX[c->dir], c->cy + g_rallyStepY[c->dir]))
            return;
    }
    c->dir = (int16_t)((c->dir + 3) % 4);
}

/* @from 0x0e8d78 */
int IsWithinCatchRange(RallyXCar *c, int x, int y)
{
    int dx = Steps(c->x) - x;
    int dy = Steps(c->y) - y;

    return (dx < 0 ? -dx : dx) < 12 && (dy < 0 ? -dy : dy) < 12;
}

/* The drift across the way, to 4 steps either side while the steering is held, else back to the middle. */
static int16_t Drift(int slide, int lower, int higher)
{
    if (lower)
        return (int16_t)(slide - 4 < -64 ? -64 : slide - 4);
    if (higher)
        return (int16_t)(slide + 4 > 64 ? 64 : slide + 4);
    if (slide < 0)
        return (int16_t)(slide + 4 > 0 ? 0 : slide + 4);
    if (slide > 0)
        return (int16_t)(slide - 4 < 0 ? 0 : slide - 4);
    return 0;
}

/* Turns the heading that is drawn towards the car's own, 3 a frame. */
static void TurnPicture(RallyXCar *c)
{
    int heading = c->angle >> 4;
    int want = c->dir * 3;
    int d = want - heading;

    if (d == 0) {
        c->angle = (int16_t)(want * 16);
        return;
    }
    c->angle += (d > 0 ? d < 7 : d < -5) ? 3 : -3;
    if (c->angle < 0)
        c->angle += 192;
    if (c->angle > 192)
        c->angle -= 192;
}

/* @from 0x0e8db0
   After a crash or in smoke a car turns on the spot for 70 frames. Across the screen cars drive at 7/8 of their
   speed. An enemy marks the cell it is in. */
void MoveCar(RallyXCar *c)
{
    int hit, cell;

    if (c->enemy)
        g_rallyMap->cell[c->cell] &= 0x7f;
    if (c->spin > 70) {
        c->angle = c->dir * 48;
        if (c->moved)
            c->spin = 0;
    } else if (c->spin > 0) {
        c->angle += 5;
        c->spin++;
        g_rallyMap->cell[c->cell] |= CELL_ENEMY;
        return;
    }
    TurnPicture(c);

    if (c->dir == RALLY_UP || c->dir == RALLY_DOWN) {
        int from = Steps(c->y) / 24;

        c->y += c->dir == RALLY_UP ? -c->speed : c->speed;
        c->slideX = Drift(c->slideX, c->turn == RALLY_LEFT, c->turn == RALLY_RIGHT);
        hit = CheckAheadCell(c);
        if (hit)
            c->y = CentreOf(from);
        c->cy = (int16_t)(Steps(c->y) / 24);
    } else {
        int from = Steps(c->x) / 24;
        int speed = c->speed - (c->speed >> 3);

        c->x += c->dir == RALLY_LEFT ? -speed : speed;
        c->slideY = Drift(c->slideY, c->turn == RALLY_UP, c->turn == RALLY_DOWN);
        hit = CheckAheadCell(c);
        if (hit)
            c->x = CentreOf(from);
        c->cx = (int16_t)(Steps(c->x) / 24);
    }
    if (hit)
        TurnBlockedCar(c);
    c->cy = (int16_t)(Steps(c->y) / 24);
    c->cx = (int16_t)(Steps(c->x) / 24);
    c->turn = -1;
    cell = c->cy * 32 + c->cx;
    c->cell = (int16_t)cell;
    c->moved = c->trail[0] != cell;
    if (c->moved) {
        for (int i = 6; i > 0; i--)
            c->trail[i] = c->trail[i - 1];
        c->trail[0] = (int16_t)cell;
    }
    if (c->enemy) {
        if (c->spin <= 0 && (g_rallyMap->cell[cell] & 0x7f) == CELL_SMOKE)
            c->spin = 1;
        if (hit == CELL_ROCK || (hit & CELL_ENEMY))
            c->spin = 1;
        g_rallyMap->cell[cell] |= CELL_ENEMY;
    }
}

/* Smoke in this cell is gone. */
static void ClearSmoke(int x, int y)
{
    if (GetMazeCellKind(x, y) == CELL_SMOKE)
        g_rallyMap->cell[y * 32 + x] &= CELL_ENEMY;
}

/* @from 0x0e930c
   Smoke goes at the edge of the 12 x 12 cells around the car. A screen is laid in the cell behind it, if that is
   empty. */
void LaySmoke(RallyXCar *c)
{
    int x = c->cx - 6, y = c->cy - 6;

    for (int i = 0; i < 12; i++) {
        ClearSmoke(x + i, y);
        ClearSmoke(x + i, y + 12);
        ClearSmoke(x, y + i);
        ClearSmoke(x + 12, y + i);
    }
    if (c->smoke > 0) {
        uint8_t *cell = &g_rallyMap->cell[c->trail[1]];

        if ((*cell & 0x7f) == 0) {
            *cell |= CELL_SMOKE;
            c->smoke--;
            CSeBank_Play(CSeBank_GetInstance(), 2);
        }
    }
}

/* @from 0x0e9564 */
void RunEnemyDriver(RallyXCar *c, RallyXCar *player)
{
    if (IsAtTurnPoint(c) && c->thought != (uint16_t)c->cell) {
        c->think(player, c);
        c->thought = (uint16_t)c->cell;
    }
}

/* Steers for the cell n ahead of where the player was two cells ago. */
static void SteerAhead(RallyXCar *t, RallyXCar *c, int n)
{
    int dir = t->dir;
    int dx = dir == RALLY_LEFT ? -n : dir == RALLY_RIGHT ? n : 0;
    int dy = dir == RALLY_UP ? -n : dir == RALLY_DOWN ? n : 0;

    EnemyJunctionSteer(t, t->cx, t->cy, t->trail[2] % 32 + dx, t->trail[2] / 32 + dy, c);
}

/* @from 0x0e95c4 */
void TargetPlayerCell(RallyXCar *t, RallyXCar *c)
{
    EnemyJunctionSteer(t, t->cx, t->cy, t->cx, t->cy, c);
}

/* @from 0x0e9604 */
void TargetAheadOfTrail(RallyXCar *t, RallyXCar *c)
{
    SteerAhead(t, c, 5);
}

/* @from 0x0e96a0 */
void TargetBehindTrail(RallyXCar *t, RallyXCar *c)
{
    SteerAhead(t, c, -3);
}

/* @from 0x0e973c */
void TargetOldTrail(RallyXCar *t, RallyXCar *c)
{
    EnemyJunctionSteer(t, t->cx, t->cy, t->trail[3] % 32, t->trail[3] / 32, c);
}

/* @from 0x0e9784 */
void TargetNearTrail(RallyXCar *t, RallyXCar *c)
{
    SteerAhead(t, c, -1);
}

/* @from 0x0e9820
   Away from the first enemy, or towards it across the screen while it is more than ten cells off; smoke when it is
   within three. The smoke costs the demo nothing. */
void AutopilotDrive(RallyXCar *c, RallyXCar *e)
{
    int dx = c->cx - e->cx;
    int dy = c->cy - e->cy;

    if (dx > 10 || dx < -10)
        dx = -dx;
    AutopilotJunctionSteer(c, (int16_t)(c->cx + dx), (int16_t)(c->cy + dy));
    dx = c->cx - e->cx;
    dy = c->cy - e->cy;
    if (dy * dy + dx * dx < 9) {
        int32_t fuel = 0x9600;

        BuySmoke(c, &fuel);
    }
    TakeTurn(c);
}

/* The ways that are open from a car's cell, by heading, and how many. */
static int OpenWays(RallyXCar *c, int open[4])
{
    int n = 0;

    for (int i = 0; i < 4; i++) {
        open[i] = CanEnterCell(c, c->cx + g_rallyStepX[i], c->cy + g_rallyStepY[i]);
        n += open[i];
    }
    return n;
}

/* The heading for a cell x, y away: along the axis on which it is farther, if that way is open. */
static int HeadFor(int x, int y, const int open[4], int dir)
{
    if (y * y > x * x) {
        if (y <= 0 && open[RALLY_UP])
            dir = RALLY_UP;
        if (y >= 0 && open[RALLY_DOWN])
            dir = RALLY_DOWN;
    } else {
        if (x <= 0 && open[RALLY_LEFT])
            dir = RALLY_LEFT;
        if (x >= 0 && open[RALLY_RIGHT])
            dir = RALLY_RIGHT;
    }
    return dir;
}

/* Asks for a turn; never straight back. */
static void AskTurn(RallyXCar *c, int dir)
{
    if (dir != -1 && dir != c->dir && (dir + 2) % 4 != c->dir)
        c->turn = c->want = (int16_t)dir;
}

/* @from 0x0e98e8
   On an axis on which the target and the player lie on opposite sides the player's side counts. With him close
   behind in its own row or column the enemy turns aside. */
void EnemyJunctionSteer(RallyXCar *t, int ax, int ay, int bx, int by, RallyXCar *c)
{
    int open[4];
    int n = OpenWays(c, open);

    (void)t;
    if (n >= 3) {
        int x = (int16_t)bx - c->cx, y = (int16_t)by - c->cy;
        int dx = (int16_t)ax - c->cx, dy = (int16_t)ay - c->cy;
        int dir = c->dir;
        int upright = dir == RALLY_UP || dir == RALLY_DOWN;
        int steer = 1;

        if (dx * x <= 0) {
            if (dy == y)
                steer = 0;
            else
                x = dx;
        }
        if (steer && dy * y <= 0) {
            if (dx == x)
                steer = 0;
            else
                y = dy;
        }
        if (steer) {
            if (n == 3 && y * y + x * x < 25) {
                x = dx;
                y = dy;
            }
            dir = HeadFor(x, y, open, dir);
        }
        if (upright && dx >= -1 && dx <= 1) {
            if (c->dir == RALLY_UP ? dy > 0 : dy < 0)
                dir = open[RALLY_RIGHT] ? RALLY_RIGHT : RALLY_LEFT;
        } else if (dy >= -1 && dy <= 1) {
            if ((c->dir == RALLY_LEFT && dx > 0) || (c->dir == RALLY_RIGHT && dx < 0))
                dir = open[RALLY_DOWN] ? RALLY_DOWN : RALLY_UP;
        }
        AskTurn(c, dir);
    }
    TakeTurn(c);
}

/* @from 0x0e9bf0 */
void AutopilotJunctionSteer(RallyXCar *c, int16_t tx, int16_t ty)
{
    int open[4];

    if (OpenWays(c, open) >= 3)
        AskTurn(c, HeadFor(tx - c->cx, ty - c->cy, open, c->dir));
    TakeTurn(c);
}
