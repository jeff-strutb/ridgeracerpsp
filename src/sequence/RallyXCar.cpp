/* The Rally-X mini game's cars (retail 0x0e8840 to 0x0e9dc0): turning at cell centres,
   driving and sliding along walls, the smoke screen, the player's autopilot that runs from
   the nearest enemy, and the enemy drivers, which steer towards a cell near the player (its
   own cell, or a cell ahead of or behind it on its trail). Directions are 0 up, 1 right,
   2 down, 3 left; positions are in maze units, 384 (24 steps of 16) per cell. The maze cell
   kinds: 1 to 16 walls, 17 a crash cell, 18 smoke, 19 the maze edge; bit 7 marks a cell an
   enemy car is in. */

struct Car;

extern "C" {
unsigned char GetMazeCellRaw(int x, int y) throw() __attribute__((pure));
unsigned char GetMazeCellKind(int x, int y);
void *SeBankGetInstance(void) __asm__("_ZN7CSeBank11GetInstanceEv");
int SeBankPlay(void *snd, int se) __asm__("_ZN7CSeBank4PlayEi");

void TakeTurn(Car *c);
int IsAtTurnPoint(Car *c);
void BuySmoke(Car *c, int *score);
int CanEnterCell(Car *c, int x, int y);
int CheckAheadCell(Car *c);
void TurnBlockedCar(Car *c);
int IsWithinCatchRange(Car *c, int x, int y);
void MoveCar(Car *c);
void LaySmoke(Car *c);
void RunEnemyDriver(Car *c, Car *player);
void TargetPlayerCell(Car *t, Car *c);
void TargetAheadOfTrail(Car *t, Car *c);
void TargetBehindTrail(Car *t, Car *c);
void TargetOldTrail(Car *t, Car *c);
void TargetNearTrail(Car *t, Car *c);
void AutopilotDrive(Car *c, Car *enemy);
void EnemyJunctionSteer(Car *t, int ax, int ay, int bx, int by, Car *c);
void AutopilotJunctionSteer(Car *c, short tx, short ty);
}

/* A car in the maze (56 bytes). */
struct Car {
    short x, y;          /* position in maze units */
    short cx, cy;        /* cell */
    short cell;          /* cy * 32 + cx */
    short slideX;        /* drift while driving vertically */
    short slideY;        /* drift while driving horizontally */
    short trail[7];      /* the cells last visited, newest first */
    short angle;         /* drawn heading, 16 per step, 192 a full turn */
    short dir;
    short want;          /* the turn asked for, -1 none */
    short turn;          /* the steering held this frame, -1 none */
    short smoke;         /* smoke screens left */
    short speed;
    short enemy;
    short spin;          /* frames spun out after a crash or smoke */
    char moved;          /* entered a new cell this frame */
    char p45[3];
    void (*think)(Car *target, Car *self);
    short thought;       /* the cell the driver last ran in */
    short p54;
};

/* A maze: its cells' kinds after the header. */
struct Map {
    short m0[4];
    short m8[40];
    unsigned char cell[1792];
};

extern int g_rallyStepX[4];  /* each direction's cell step in x */
extern int g_rallyStepY[4];  /* and in y */
extern Map *g_rallyMap;

/* @implements 0x0e8840 us TakeTurn
   WHAT IT DOES: Takes the turn asked for once the car is at its cell centre and the next
   cell that way is open, lining the car up on the new axis; a turn back to the same
   direction, or asked while the car is entering a cell, is dropped.
   DRAFT: block order differs: retail keeps the want = -1 return on the fall-through and the turn path out of line; three spellings tried, all laid out the same way.
   MATCHED: source stores dir before want (sched1 issues them want, dir), so the turn tail no
   longer ends in a want = -1 store that crossjump merged with the early returns. */
void TakeTurn(Car *c)
{
    if (c->dir == c->want) {
        c->want = -1;
        return;
    }
    if (c->moved) {
        c->want = -1;
        return;
    }
    if (c->want == -1)
        return;
    if (!IsAtTurnPoint(c))
        return;
    if (!CanEnterCell(c, c->cx + g_rallyStepX[c->want], c->cy + g_rallyStepY[c->want]))
        return;
    unsigned short w = c->want;
    if (w & 1)
        c->x = c->cx * 384 + 192;
    else
        c->y = c->cy * 384 + 192;
    c->dir = w;
    c->want = -1;
}

/* @implements 0x0e8930 us IsAtTurnPoint
   WHAT IT DOES: Whether the car is near enough its cell's centre across its direction of
   travel to turn (steps 9 to 13 heading up or left, 11 to 15 heading down or right). */
int IsAtTurnPoint(Car *c)
{
    int lo = 11;
    int hi = 13;
    unsigned short p;

    if (c->dir & 1) {
        p = ((unsigned short)c->x >> 4) % 24;
        if (c->dir == 3)
            lo = 9;
        else
            hi = 15;
        return (p >= lo) & (p <= hi);
    }
    unsigned short q = ((unsigned short)c->y >> 4) % 24;
    if (c->dir == 0)
        lo = 9;
    else
        hi = 15;
    return (q >= lo) & (q <= hi);
}

/* @implements 0x0e89f4 us BuySmoke
   WHAT IT DOES: Buys three smoke screens for 640 points once the car has none left. */
void BuySmoke(Car *c, int *score)
{
    if (c->smoke == 0 && *score > 640) {
        c->smoke = 3;
        *score -= 640;
    }
}

/* @draft 0x0e8a24 us CanEnterCell
   WHAT IT DOES: Whether the car may drive into a cell: never a wall or the maze edge, and
   for an enemy not a cell another enemy is in, nor a crash cell.
   HOW: the result is cleared at the start of each arm and set in the innermost test, so the
   tests stay branches; the kind is masked into an int, the byte itself tests bit 7.
   REMAINING DIFFERENCE: 14 words: the last pair of tests. Retail forms both tests as sltiu 1
   joined by or; here fold turns them into sltu joined by and. */
int CanEnterCell(Car *c, int x, int y)
{
    unsigned char k = GetMazeCellRaw(x, y);
    int r;

    if (c->enemy) {
        r = 0;
        int kind = k & 0x7f;
        if ((signed char)k >= 0) {
            if (!(kind >= 1 && kind <= 16)) {
                if (!(kind == 19 || kind == 17))
                    r = 1;
            }
        }
    } else {
        r = 0;
        if (!(k >= 1 && k <= 16)) {
            if (k != 19)
                r = 1;
        }
    }
    return r;
}

/* @draft 0x0e8ac8 us CheckAheadCell
   WHAT IT DOES: Centres the car across its direction of travel and looks at the cell it is
   driving into: 0 if it may enter it, otherwise that cell's kind.
   REMAINING DIFFERENCE: 392 against 400 bytes: retail steps the cell in four branch arms (addiu
   1 or -1); here the comparisons are turned into set and subtract. x and y also swap s0 and s1.
   */
int CheckAheadCell(Car *c)
{
    int cx = c->cx;
    int cy = c->cy;
    int hx = ((unsigned short)c->x >> 4) / 12 & 1;
    int hy = ((unsigned short)c->y >> 4) / 12 & 1;
    int r;

    r = (unsigned short)(((unsigned short)c->x >> 4) % 24) - 12;
    if (r != 0) {
        if (c->dir == 0 || c->dir == 2)
            c->x = c->x - r * 16;
        else if (hx)
            cx += c->dir == 1;
        else if (c->dir == 3)
            cx--;
    }
    r = (unsigned short)(((unsigned short)c->y >> 4) % 24) - 12;
    if (r != 0) {
        if (c->dir == 3 || c->dir == 1)
            c->y = c->y - r * 16;
        else if (hy)
            cy += c->dir == 2;
        else if (c->dir == 0)
            cy--;
    }
    int kind = 0;
    if (!CanEnterCell(c, cx, cy))
        kind = GetMazeCellRaw(cx, cy);
    return kind;
}

/* @draft 0x0e8c58 us TurnBlockedCar
   WHAT IT DOES: Turns a blocked car: right if that way is open, else left, else back.
   HOW: each new direction is stored first and read back into a short, so the store takes the
   unextended value and the table index the extended one; both steps are read before the cell
   they lead to is formed.
   WAITS: no
   entry: a0 car; exit: the car's direction changed */
void TurnBlockedCar(Car *c)
{
    short cx = c->cx;
    short cy = c->cy;

    c->dir = (c->dir + 1) % 4;
    short right = c->dir;
    int stepX = g_rallyStepX[right];
    int stepY = g_rallyStepY[right];
    if (CanEnterCell(c, cx + stepX, cy + stepY))
        return;

    c->dir = (right + 2) % 4;
    short left = c->dir;
    int leftX = g_rallyStepX[left];
    int leftY = g_rallyStepY[left];
    if (CanEnterCell(c, cx + leftX, cy + leftY))
        return;

    c->dir = (left + 3) % 4;
}

/* @implements 0x0e8d78 us IsWithinCatchRange
   WHAT IT DOES: Whether the car is within 12 steps of a point on both axes (a catch). */
int IsWithinCatchRange(Car *c, int x, int y)
{
    int dx = ((unsigned short)c->x >> 4) - x;
    int dy = ((unsigned short)c->y >> 4) - y;

    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;
    return dx < 12 && dy < 12;
}

/* @draft 0x0e8db0 us MoveCar
   WHAT IT DOES: Moves a car one frame: a spun out car turns on the spot for 70 frames;
   otherwise its drawn heading turns towards its direction, it drives (7/8 speed across),
   drifts with the steering held, centres itself and turns away from a blocked cell, and
   updates its cell and trail. An enemy marks the cell it is in and spins out on smoke or a
   crash cell.
   REMAINING DIFFERENCE: 1364 against 1372 bytes: the drift back to the lane centre (retail keeps
   the difference in a register, sign extends it for each test and stores in both arms) and the x
   and y load's sign. */
void MoveCar(Car *c)
{
    short hit;

    if (c->enemy)
        g_rallyMap->cell[c->cell] &= 0x7f;
    if (c->spin > 0) {
        if (c->spin >= 71) {
            c->angle = c->dir * 48;
            if (c->moved)
                c->spin = 0;
        } else {
            c->angle += 5;
            c->spin++;
            g_rallyMap->cell[c->cell] |= 0x80;
            return;
        }
    }
    short a = c->dir * 3;
    if (a == c->angle >> 4) {
        c->angle = a * 16;
    } else {
        short d = a - (c->angle >> 4);
        c->angle = (d > 0 ? d < 7 : d < -5) ? c->angle + 3 : c->angle - 3;
        if (c->angle < 0)
            c->angle += 192;
        if (c->angle > 192)
            c->angle -= 192;
    }

    int px = (unsigned short)c->x;
    int py = (unsigned short)c->y;
    if (c->dir == 0 || c->dir == 2) {
        c->y = c->dir == 0 ? c->y - c->speed : c->y + c->speed;
        if (c->turn == 3) {
            c->slideX -= 4;
            if (c->slideX < -64)
                c->slideX = -64;
        } else if (c->turn == 1) {
            c->slideX += 4;
            if (c->slideX > 64)
                c->slideX = 64;
        } else if (c->slideX != 0) {
            if (c->slideX < 0) {
                c->slideX += 4;
                if (c->slideX > 0)
                    c->slideX = 0;
            } else {
                c->slideX -= 4;
                if (c->slideX < 0)
                    c->slideX = 0;
            }
        }
        hit = CheckAheadCell(c);
        if (hit) {
            c->y = (py >> 4) / 24 * 384 + 192;
            c->cy = ((unsigned short)c->y >> 4) / 24;
            TurnBlockedCar(c);
        } else {
            c->cy = ((unsigned short)c->y >> 4) / 24;
        }
    } else {
        if (c->dir == 3)
            c->x -= c->speed - (c->speed >> 3);
        else
            c->x += c->speed - (c->speed >> 3);
        if (c->turn == 0) {
            c->slideY -= 4;
            if (c->slideY < -64)
                c->slideY = -64;
        } else if (c->turn == 2) {
            c->slideY += 4;
            if (c->slideY > 64)
                c->slideY = 64;
        } else if (c->slideY != 0) {
            if (c->slideY < 0) {
                c->slideY += 4;
                if (c->slideY > 0)
                    c->slideY = 0;
            } else {
                c->slideY -= 4;
                if (c->slideY < 0)
                    c->slideY = 0;
            }
        }
        hit = CheckAheadCell(c);
        if (hit) {
            c->x = (px >> 4) / 24 * 384 + 192;
            c->cx = ((unsigned short)c->x >> 4) / 24;
            TurnBlockedCar(c);
        } else {
            c->cx = ((unsigned short)c->x >> 4) / 24;
        }
    }
    c->cy = ((unsigned short)c->y >> 4) / 24;
    c->cx = ((unsigned short)c->x >> 4) / 24;
    c->turn = -1;
    int cell = c->cy * 32 + c->cx;
    c->cell = cell;
    if (c->trail[0] != cell) {
        c->trail[6] = c->trail[5];
        c->trail[5] = c->trail[4];
        c->trail[4] = c->trail[3];
        c->trail[3] = c->trail[2];
        c->trail[2] = c->trail[1];
        c->trail[1] = c->trail[0];
        c->trail[0] = cell;
        c->moved = 1;
    } else {
        c->moved = 0;
    }
    if (c->enemy) {
        if (c->spin <= 0 && (g_rallyMap->cell[c->cell] & 0x7f) == 18)
            c->spin = 1;
        if (hit == 17 || (hit & 0x80))
            c->spin = 1;
        g_rallyMap->cell[c->cell] |= 0x80;
    }
}

/* Clears a cell's kind, keeping the car mark. */
static inline void ClearMark(int idx)
{
    unsigned char *q = g_rallyMap->cell + idx;
    *q &= 0x80;
}

/* @draft 0x0e930c us LaySmoke
   WHAT IT DOES: Clears the smoke on the edges of the 12 x 12 cells around the car, and
   lays a smoke screen in the cell behind it when it has one left and that cell is empty
   (with its sound effect).
   HOW: one x and one y are the window's corner for all four edges. The cell's kind is taken as
   a byte and its enemy mark as an int, so the cell is read again for the mark.
   WAITS: no
   entry: a0 car; exit: none */
void LaySmoke(Car *c)
{
    short x = c->cx - 6;
    short y = c->cy - 6;
    for (int i = x; i < x + 12; i++)
        if (GetMazeCellKind(i, y) == 18)
            ClearMark(y * 32 + i);
    y = c->cy + 6;
    for (int i = x; i < x + 12; i++)
        if (GetMazeCellKind(i, y) == 18)
            ClearMark(y * 32 + i);
    y = c->cy - 6;
    x = c->cx - 6;
    for (int i = y; i < y + 12; i++)
        if (GetMazeCellKind(x, i) == 18)
            ClearMark(i * 32 + x);
    x = c->cx + 6;
    for (int i = y; i < y + 12; i++)
        if (GetMazeCellKind(x, i) == 18)
            ClearMark(i * 32 + x);

    if (c->smoke > 0) {
        unsigned char kind = g_rallyMap->cell[c->trail[1]] & 0x7f;
        if (kind == 0) {
            int mark = g_rallyMap->cell[c->trail[1]] & 0x80;
            g_rallyMap->cell[c->trail[1]] = mark | 18;
            c->smoke--;
            SeBankPlay(SeBankGetInstance(), 2);
        }
    }
}

/* @implements 0x0e9564 us RunEnemyDriver
   WHAT IT DOES: Runs an enemy's driver once per cell, when the car can turn. The cell is
   copied through a short local, which is promoted to a sign-extended register (retail's lh). */
void RunEnemyDriver(Car *c, Car *player)
{
    if (IsAtTurnPoint(c) && c->thought != c->cell) {
        c->think(player, c);
        short cell = c->cell;
        c->thought = cell;
    }
}

/* @implements 0x0e95c4 us TargetPlayerCell
   WHAT IT DOES: The driver that heads for the player's own cell. */
void TargetPlayerCell(Car *t, Car *c)
{
    int w = 32;
    int h = 32;
    int x = t->cell % h;
    int y = t->cell / w;
    EnemyJunctionSteer(t, t->cx, t->cy, t->cx, t->cy, c);
}

/* @implements 0x0e9604 us TargetAheadOfTrail
   WHAT IT DOES: The driver that heads five cells ahead of where the player was two cells
   ago. */
void TargetAheadOfTrail(Car *t, Car *c)
{
    int dx = 0;
    int dy = 0;

    if (t->dir == 0)
        dy = -5;
    else if (t->dir == 2)
        dy = 5;
    else if (t->dir == 3)
        dx = -5;
    else if (t->dir == 1)
        dx = 5;
    int w = 32;
    int x = t->trail[2] % w + dx;
    short y = t->trail[2] / w + dy;
    EnemyJunctionSteer(t, t->cx, t->cy, x, y, c);
}

/* @implements 0x0e96a0 us TargetBehindTrail
   WHAT IT DOES: The driver that heads three cells behind where the player was two cells
   ago. */
void TargetBehindTrail(Car *t, Car *c)
{
    int dx = 0;
    int dy = 0;

    if (t->dir == 0)
        dy = -3;
    else if (t->dir == 2)
        dy = 3;
    else if (t->dir == 3)
        dx = -3;
    else if (t->dir == 1)
        dx = 3;
    int w = 32;
    int x = t->trail[2] % w - dx;
    short y = t->trail[2] / w - dy;
    EnemyJunctionSteer(t, t->cx, t->cy, x, y, c);
}

/* @implements 0x0e973c us TargetOldTrail
   WHAT IT DOES: The driver that heads for where the player was three cells ago. */
void TargetOldTrail(Car *t, Car *c)
{
    int w = 32;
    int h = 32;
    int x = t->trail[3] % h;
    int y = t->trail[3] / w;
    EnemyJunctionSteer(t, t->cx, t->cy, x, y, c);
}

/* @implements 0x0e9784 us TargetNearTrail
   WHAT IT DOES: The driver that heads one cell behind where the player was two cells
   ago. */
void TargetNearTrail(Car *t, Car *c)
{
    int dx = 0;
    int dy = 0;

    if (t->dir == 0)
        dy = -1;
    else if (t->dir == 2)
        dy = 1;
    else if (t->dir == 3)
        dx = -1;
    else if (t->dir == 1)
        dx = 1;
    int w = 32;
    int x = t->trail[2] % w - dx;
    short y = t->trail[2] / w - dy;
    EnemyJunctionSteer(t, t->cx, t->cy, x, y, c);
}

/* @draft 0x0e9820 us AutopilotDrive
   WHAT IT DOES: The player's autopilot (demo): steers away from the enemy (towards it
   across x when it is more than ten cells off), buys smoke when the enemy is within three
   cells, and takes the turn chosen.
   DRAFT: dx and dy swap registers (a3/v1) in both blocks; four orderings tried.
   2026-11-16 (greg): dy (pseudo 189, allocated first) conflicts with v1 through the block-2
   cx-load locals, so it takes a3 and dx takes its v1 preference. Tried fresh locals for the
   block-2 dy/dx (splits the live ranges): 17 -> 23 words, every local moves; reverted. */
void AutopilotDrive(Car *c, Car *e)
{
    int ex = e->cx;
    int cx = c->cx;
    int cy = c->cy;
    int dy, dx;
    dx = cx - ex;
    int ax = dx < 0 ? -dx : dx;
    dy = cy - e->cy;
    if (ax > 10)
        dx = -dx;
    AutopilotJunctionSteer(c, cx + dx, cy + dy);
    dy = c->cy - e->cy;
    dx = c->cx - e->cx;
    if (dy * dy + dx * dx < 9) {
        int score = 0x9600;
        BuySmoke(c, &score);
    }
    TakeTurn(c);
}

/* @draft 0x0e98e8 us EnemyJunctionSteer
   WHAT IT DOES: An enemy's steering at a junction (three or more open ways): towards the
   target cell (b), or the player's own cell (a) when the target is within five cells of a
   T junction, taking the player's side on an axis where the two lie on opposite sides; and
   it turns aside when the player is just behind it in its own row or column. Then takes the
   turn chosen.
   REMAINING DIFFERENCE: registers from the first product on, and the layout of the two-target
   choice. Retail tests the direction by branches and the sideways distance as one range; here
   the pairs become setcc ORs. Splitting them into nested ifs graded worse (772 bytes, 117
   words). */
void EnemyJunctionSteer(Car *t, int ax0, int ay0, int bx0, int by0, Car *c)
{
    short ax = ax0;
    short ay = ay0;
    short bx = bx0;
    short by = by0;
    short px = c->cx;
    short py = c->cy;
    int l = 0, r = 0, u = 0, d = 0;
    int n = 0;

    if (CanEnterCell(c, px - 1, py)) {
        l = 1;
        n = 1;
    }
    if (CanEnterCell(c, px + 1, py)) {
        r = 1;
        n++;
    }
    if (CanEnterCell(c, px, py - 1)) {
        u = 1;
        n++;
    }
    if (CanEnterCell(c, px, py + 1)) {
        d = 1;
        n++;
    }
    if (n >= 3) {
        int dxa = ax - px;
        int dxb = bx - px;
        int dya = ay - py;
        int dyb = by - py;
        int x = dxb;
        int y = dyb;
        short nd = c->dir;

        if (dxa * dxb <= 0) {
            if (dya == dyb)
                goto aside;
            x = dxa;
        }
        if (dya * dyb <= 0) {
            if (dxa == x)
                goto aside;
            y = dya;
        }
        if (n == 3 && x * x + y * y < 25) {
            x = dxa;
            y = dya;
        }
        if (x * x < y * y) {
            if (y <= 0 && u)
                nd = 0;
            if (d && y >= 0)
                nd = 2;
        } else {
            if (x <= 0 && l)
                nd = 3;
            if (r && x >= 0)
                nd = 1;
        }
    aside:
        if ((c->dir == 0 || c->dir == 2) && dxa >= -1 && dxa <= 1) {
            if ((c->dir == 0 && dya > 0) || (c->dir == 2 && dya < 0))
                nd = r ? 1 : 3;
        } else if (dya >= -1 && dya <= 1) {
            if ((c->dir == 3 && dxa > 0) || (c->dir == 1 && dxa < 0))
                nd = d ? 2 : 0;
        }
        if (nd != -1 && nd != c->dir && (nd + 2) % 4 != c->dir)
            c->turn = c->want = nd;
    }
    TakeTurn(c);
}

/* @implements 0x0e9bf0 us AutopilotJunctionSteer
   WHAT IT DOES: The autopilot's steering at a junction: along the axis on which the target
   is farther, towards it, never straight back; then takes the turn chosen. */
void AutopilotJunctionSteer(Car *c, short tx, short ty)
{
    short px = c->cx;
    short py = c->cy;
    int l = 0, r = 0, u = 0, d = 0;
    int n = 0;

    if (CanEnterCell(c, px - 1, py)) {
        l = 1;
        n = 1;
    }
    if (CanEnterCell(c, px + 1, py)) {
        r = 1;
        n++;
    }
    if (CanEnterCell(c, px, py - 1)) {
        u = 1;
        n++;
    }
    if (CanEnterCell(c, px, py + 1)) {
        d = 1;
        n++;
    }
    if (n >= 3) {
        int x = tx - px;
        int y = ty - py;
        short nd = c->dir;

        if (y * y > x * x) {
            if (y <= 0 && u)
                nd = 0;
            if (d && y >= 0)
                nd = 2;
        } else {
            if (x <= 0 && l)
                nd = 3;
            if (r && x >= 0)
                nd = 1;
        }
        int back = (nd + 2) % 4;
        if (nd != -1 && nd != c->dir && back != c->dir)
            c->turn = c->want = nd;
    }
    TakeTurn(c);
}
