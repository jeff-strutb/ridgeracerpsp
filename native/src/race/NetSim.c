/* NetSim.c: the race of a network game: the cars that count, going back when a guess was wrong, and the cars that are
 * shown after them. */
#include "race/NetSim.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "net/NetSession.h"
#include "race/CarCollision.h"
#include "race/CarGroupUpdate.h"
#include "race/CarPhysics.h"
#include "race/MapManager.h"
#include "race/RaceRandom.h"
#include "race/SlotResetChain.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "sequence/InfoLaps.h"

_Static_assert((int)SIM_CARS == (int)NET_PLAYERS, "a car for every player");

enum {
    TICK = 50,                  /* of the race's clock */
    KEPT = 64,                  /* ticks that can be driven again */
    MOST_AHEAD = KEPT - 4,      /* the furthest the race goes on guesses */
    JUMP = 4,                   /* this many ticks away from where the race should be, */
    CATCH_UP = 6,               /* it goes on by up to this many at once */
    HASH_EVERY = 32,
    TIME_AFTER_FIRST = 10 * 3000,
    NOT_YET = -1
};

/* A moment of the race. */
typedef struct State {
    int tick;                   /* the next one to drive */
    int32_t clock;
    int32_t first;              /* when the first car was home */
    CRidgeMycar car[SIM_CARS];
    SimLaps laps[SIM_CARS];
} State;

/* Where a car is drawn away from its place, on its way back to it. */
typedef struct Offset {
    Vec3 at;
    float turn;
} Offset;

static struct {
    bool running;
    bool entered[SIM_CARS];     /* was on the grid */
    int me, laps, sectorCount, catchUp;
    float sectorEnd[SIM_SECTORS];
    CRidgeCar *shown[SIM_CARS];
    Offset offset[SIM_CARS];
    State now;
    State *kept;                /* KEPT moments, each at its tick's place */
    uint32_t used[SIM_CARS][KEPT];      /* the controls each tick was driven with */
    int certain;                /* the ticks before this one can not change */
    SimLaps certainLaps[SIM_CARS];
    bool certainGone[SIM_CARS];
    bool over, waiting, handsOff;
    int hashTick;               /* the last one that was compared */
    int differ;
} s_sim;

/* ---- the steps ---- */
static inline const CCarBufferPSPVtbl *Vt(const CRidgeCar *c) { return c->base.vt; }

static float Progress(const CRidgeCar *c) { return (float)c->base.course.lap * g_fullTurn + c->base.course.courseT; }

/* The further a car is behind the first of the others the faster its time runs, when the host wants that. */
static void HelpThoseBehind(State *s)
{
    float at[SIM_CARS];

    for (int i = 0; i < SIM_CARS; i++)
        at[i] = Progress(&s->car[i].base);
    for (int i = 0; i < SIM_CARS; i++) {
        float best = -1000000.0f;
        bool others = false;

        if (!s->car[i].base.base.active)
            continue;
        for (int k = 0; k < SIM_CARS; k++)
            if (k != i && s->car[k].base.base.active) {
                others = true;
                best = rr_maxf(best, at[k]);
            }
        if (others)
            RubberBandCar(&s->car[i].base, s_sim.catchUp, best);
        else
            s->car[i].base.timeScaleBase = 1.0f;
    }
}

/* The cars' step: that of race/CarJobCtrl.c for cars that are all the player's. */
static void StepCars(State *s, const uint32_t input[SIM_CARS])
{
    CRidgeCar *cars[SIM_CARS];
    int n = 0;

    for (int i = 0; i < SIM_CARS; i++) {
        CRidgeCar *c = &s->car[i].base;

        if (input[i] & NET_GONE)
            c->base.active = 0;
        if (c->base.active)
            cars[n++] = c;
    }
    HelpThoseBehind(s);
    for (int i = 0; i < SIM_CARS; i++) {
        CRidgeCar *c = &s->car[i].base;

        if (!c->base.active)
            continue;
        c->input.word = input[i];
        if (s->laps[i].finish == FINISH_NOT_STARTED)
            c->input.nitro = 0;
        RidgeCarSetReplayState(c, s->laps[i].finish, 0);
        Vt(c)->Step(&c->base);
    }
    if (!n)
        return;
    StepCarGroupPhysics(n, cars);
    CollideCars(n, cars);
    for (int i = 0; i < n; i++)
        if (Vt(cars[i])->GetHitFlag(&cars[i]->base))
            Vt(cars[i])->Move(&cars[i]->base);
    for (int i = 0; i < n; i++)
        if (Vt(cars[i])->BuildDirections(&cars[i]->base))
            Vt(cars[i])->TrackPeakSpeed(&cars[i]->base);
    FinishCarGroupStep(n, cars);
    for (int i = 0; i < n; i++)
        Vt(cars[i])->PlaceWheelsUnlessType1(&cars[i]->base);
}

/* When in this tick the car crossed a place of the course, by the race's clock; below -2 of it: it did not. */
static int CrossedAt(CRidgeCar *c, float place, int32_t clock)
{
    return CrossingStep(&c->base.course, &place, TICK, 3, clock % 3);
}

static void StepLaps(State *s, int i)
{
    CRidgeCar *c = &s->car[i].base;
    SimLaps *l = &s->laps[i];
    int at, lap = c->base.course.lap;

    l->distance = (float)lap * (float)g_courseAreas.n + c->base.course.courseT;
    if (l->finish != FINISH_NONE)
        return;
    at = CrossedAt(c, 0.0f, s->clock);
    if (at >= -2 && lap > l->laps && lap <= s_sim.laps) {
        l->laps = lap;
        l->line[lap] = s->clock + at;
        l->sector = 0;
        if (lap > 0)
            l->sectors[lap - 1][s_sim.sectorCount - 1] = s->clock + at;
        if (lap == s_sim.laps) {
            l->finish = FINISH_DONE;
            if (s->first == NOT_YET || l->line[lap] < s->first)
                s->first = l->line[lap];
        }
        return;
    }
    if (l->laps >= 0 && lap == l->laps && l->sector < s_sim.sectorCount - 1) {
        at = CrossedAt(c, s_sim.sectorEnd[l->sector], s->clock);
        if (at >= -2)
            l->sectors[l->laps][l->sector++] = s->clock + at;
    }
}

/* A tick of the whole race. */
static void Drive(State *s, const uint32_t input[SIM_CARS])
{
    StepCars(s, input);
    if (s->clock < 0) {
        s->clock += TICK;
        if (s->clock >= 0)
            for (int i = 0; i < SIM_CARS; i++)
                s->laps[i].finish = FINISH_NONE;
    } else {
        for (int i = 0; i < SIM_CARS; i++)
            if (s->car[i].base.base.active)
                StepLaps(s, i);
        s->clock += TICK;
        if (s->first != NOT_YET && s->clock - s->first >= TIME_AFTER_FIRST)
            for (int i = 0; i < SIM_CARS; i++)
                if (s->laps[i].finish == FINISH_NONE)
                    s->laps[i].finish = FINISH_TIME_UP;
    }
    s->tick++;
}

/* The next tick, by what is known of everybody's controls now; it is remembered as it began. */
static void DriveNext(void)
{
    int tick = s_sim.now.tick;
    uint32_t input[SIM_CARS];

    memcpy(&s_sim.kept[tick % KEPT], &s_sim.now, sizeof(State));
    for (int i = 0; i < SIM_CARS; i++)
        s_sim.used[i][tick % KEPT] = input[i] = NetInput_Get(i, tick);
    Drive(&s_sim.now, input);
}

/* ---- drawing over a correction ---- */
/* The way the car's nose points, about the axis that stands up. */
static float Heading(const CRidgeCar *c) { return Atan2Poly(c->base.world[0].m[2][0], c->base.world[0].m[2][2]); }

typedef struct Place {
    Vec4 at;
    float heading;
} Place;

static void NotePlaces(Place p[SIM_CARS])
{
    for (int i = 0; i < SIM_CARS; i++)
        p[i] = (Place){ s_sim.now.car[i].base.base.pos, Heading(&s_sim.now.car[i].base) };
}

/* The cars were driven again: what that moved them by is added to where they are drawn. Further than twelve metres
   they jump. */
static void TakeUpMoves(const Place before[SIM_CARS])
{
    for (int i = 0; i < SIM_CARS; i++) {
        const CRidgeCar *c = &s_sim.now.car[i].base;
        Offset *o = &s_sim.offset[i];

        o->at.x += before[i].at.x - c->base.pos.x;
        o->at.y += before[i].at.y - c->base.pos.y;
        o->at.z += before[i].at.z - c->base.pos.z;
        o->turn = AngleDifference(o->turn + AngleDifference(before[i].heading, Heading(c)), 0.0f);
        if (o->at.x * o->at.x + o->at.y * o->at.y + o->at.z * o->at.z > 12000.0f * 12000.0f) {
            *o = (Offset){ 0 };
            if (s_sim.shown[i])
                gfx_object_cut(&s_sim.shown[i]->base.model);
        }
    }
}

static void FadeOffsets(void)
{
    for (int i = 0; i < SIM_CARS; i++) {
        Offset *o = &s_sim.offset[i];

        o->at.x *= 0.88f;
        o->at.y *= 0.88f;
        o->at.z *= 0.88f;
        o->turn *= 0.88f;
    }
}

/* Turns a way about the upright axis. */
static void TurnBy(float *x, float *z, float sine, float cosine)
{
    float a = *x * cosine + *z * sine;

    *z = *z * cosine - *x * sine;
    *x = a;
}

/* Moves the drawn car by its offset, and turns it about its own place. */
static void MoveShown(CRidgeCar *c, const Offset *o)
{
    CCarBufferPSP *b = &c->base;
    float sine = rr_sinf(o->turn), cosine = rr_cosf(o->turn);
    float s2 = rr_sinf(o->turn * 0.5f), c2 = rr_cosf(o->turn * 0.5f);
    Vec4 middle = b->pos;
    Quat q = b->rot;
    Mat44 *mat[2] = { &b->world[0], &b->bodyMat[0] };

    for (int k = 0; k < 2; k++) {
        Mat44 *m = mat[k];

        for (int r = 0; r < 3; r++)
            TurnBy(&m->m[r][0], &m->m[r][2], sine, cosine);
        m->m[3][0] -= middle.x;
        m->m[3][2] -= middle.z;
        TurnBy(&m->m[3][0], &m->m[3][2], sine, cosine);
        m->m[3][0] += middle.x + o->at.x;
        m->m[3][1] += o->at.y;
        m->m[3][2] += middle.z + o->at.z;
    }
    for (int i = 0; i < 4; i++) {
        Vec4 *w = &b->wheelWorld[i];

        w->x -= middle.x;
        w->z -= middle.z;
        TurnBy(&w->x, &w->z, sine, cosine);
        w->x += middle.x + o->at.x;
        w->y += o->at.y;
        w->z += middle.z + o->at.z;
    }
    b->rot = (Quat){ c2 * q.x + s2 * q.z, c2 * q.y + s2 * q.w, c2 * q.z - s2 * q.x, c2 * q.w - s2 * q.y };
    b->pos.x += o->at.x;
    b->pos.y += o->at.y;
    b->pos.z += o->at.z;
}

/* A shown car becomes the one that counts, but for what makes it this car: its files and paint, what its wheels'
   smoke remembers, and who it is to the display. */
static void ShowCar(int i)
{
    static CRidgeCar was;
    CRidgeCar *c = s_sim.shown[i];
    CCarBufferPSP *b, *old = &was.base;

    if (!c)
        return;
    was = *c;
    *c = s_sim.now.car[i].base;
    b = &c->base;
    b->vt = old->vt;
    memcpy(b->slide, old->slide, offsetof(CCarBufferPSP, active) - offsetof(CCarBufferPSP, slide));
    b->carType = old->carType;
    b->ownCar = old->ownCar;
    b->randomValue = old->randomValue;
    b->name = old->name;
    b->linkId = old->linkId;
    memcpy(b->linkAddress, old->linkAddress, sizeof b->linkAddress);
    memcpy(b->playerName, old->playerName, sizeof b->playerName);
    b->finishRecorded = s_sim.now.laps[i].finish;
    if (i != s_sim.me && b->finishRecorded != FINISH_DONE)
        b->finishRecorded = FINISH_NONE;
    b->hidden = 0;
    b->mdl = old->mdl;
    b->clut = old->clut;
    b->dyn = old->dyn;
    b->model = old->model;
    b->colour = old->colour;
    b->light = old->light;
    c->inputProxy = was.inputProxy;
    b->dynamics.notPlayerCar = i != s_sim.me;
    MoveShown(c, &s_sim.offset[i]);
    memcpy(b->prevWheelPos, old->wheelWorld, sizeof b->prevWheelPos);
}

static void ShowCars(void)
{
    for (int i = 0; i < SIM_CARS; i++)
        ShowCar(i);
}

/* ---- the same race everywhere ---- */
static uint32_t Mix(uint32_t h, const void *p, size_t n)
{
    const uint8_t *b = p;

    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}

/* How the cars stand, as a number. */
static uint32_t HashOf(const State *s)
{
    uint32_t h = 2166136261u;

    h = Mix(h, &s->clock, sizeof s->clock);
    for (int i = 0; i < SIM_CARS; i++) {
        const CRidgeCar *c = &s->car[i].base;
        const CCarDyn *d = &c->base.dynamics;

        if (!c->base.active)
            continue;
        h = Mix(h, &d->pos, 3 * sizeof(float));
        h = Mix(h, &d->vel, 3 * sizeof(float));
        h = Mix(h, &d->rot, 3 * sizeof(float));
        h = Mix(h, &c->boostCharge, sizeof c->boostCharge);
        h = Mix(h, &c->engine.rpm, sizeof c->engine.rpm);
        h = Mix(h, s->laps[i].line, sizeof s->laps[i].line);
    }
    return h;
}

/* A car's record as it is sent: whole, but for the model, which only shown cars have. Addresses mean nothing to
   another machine: it keeps its own. Those of the ground's cells go as numbers. */
#define MODEL_FROM offsetof(CRidgeMycar, base.base.model)
#define MODEL_TO   offsetof(CRidgeMycar, base.base.colour)
enum { CELLS = 5 };
typedef struct StateHead {
    int32_t tick, clock, first;
    SimLaps laps[SIM_CARS];
    int32_t cell[SIM_CARS][CELLS];
} StateHead;
#define CAR_BYTES   (sizeof(CRidgeMycar) - (MODEL_TO - MODEL_FROM))
#define STATE_BYTES (sizeof(StateHead) + SIM_CARS * CAR_BYTES)

static const PolySetCell **CellOf(CarPhys *p, int k) { return k < 4 ? &p->polyRec[k] : &p->probeRec; }

/* Gives a car's addresses to another record of it. */
static void KeepAddresses(CRidgeMycar *to, const CRidgeMycar *from)
{
    CCarBufferPSP *t = &to->base.base;
    const CCarBufferPSP *f = &from->base.base;

    t->vt = f->vt;
    t->name = f->name;
    t->hit = f->hit;
    t->hitState = f->hitState;
    t->mdl = f->mdl;
    t->clut = f->clut;
    t->dyn = f->dyn;
    memcpy(t->dynamics.ahead, f->dynamics.ahead, sizeof t->dynamics.ahead);
    memcpy(t->dynamics.behind, f->dynamics.behind, sizeof t->dynamics.behind);
    t->dynamics.spec = f->dynamics.spec;
    t->dynamics.drive.my.tuning = f->dynamics.drive.my.tuning;
    to->base.spec = from->base.spec;
    to->base.engine.spec = from->base.engine.spec;
    to->base.limits.tuning = from->base.limits.tuning;
    to->base.inputProxy = from->base.inputProxy;
}

static void GiveState(const State *s)
{
    static uint8_t out[STATE_BYTES];
    static CRidgeMycar car;
    static const CRidgeMycar none;
    StateHead head = { .tick = s->tick, .clock = s->clock, .first = s->first };
    uint8_t *p = out + sizeof head;

    memcpy(head.laps, s->laps, sizeof head.laps);
    for (int i = 0; i < SIM_CARS; i++) {
        car = s->car[i];
        for (int k = 0; k < CELLS; k++) {
            head.cell[i][k] = CarPhysCellNumber(*CellOf(&car.base.base.course, k));
            *CellOf(&car.base.base.course, k) = NULL;
        }
        KeepAddresses(&car, &none);
        memcpy(p, &car, MODEL_FROM);
        memcpy(p + MODEL_FROM, (uint8_t *)&car + MODEL_TO, sizeof car - MODEL_TO);
        p += CAR_BYTES;
    }
    memcpy(out, &head, sizeof head);
    NetRace_GiveState(s->tick, out, (int)sizeof out);
}

/* Takes the host's cars, at a tick that is past and certain. */
static bool TakeState(void)
{
    const void *data;
    const uint8_t *p;
    StateHead head;
    int size;
    static CRidgeMycar car;

    if (NetRace_TakeState(&data, &size) < 0 || size != (int)STATE_BYTES)
        return false;
    memcpy(&head, data, sizeof head);
    if (head.tick > s_sim.now.tick || head.tick > NetInput_Certain() || head.tick < s_sim.now.tick - NET_INPUTS / 2) {
        s_sim.differ = 0;               /* it asks again */
        return false;
    }
    p = (const uint8_t *)data + sizeof head;
    s_sim.now.tick = head.tick;
    s_sim.now.clock = head.clock;
    s_sim.now.first = head.first;
    memcpy(s_sim.now.laps, head.laps, sizeof head.laps);
    for (int i = 0; i < SIM_CARS; i++) {
        CRidgeMycar *mine = &s_sim.now.car[i];

        car = *mine;
        memcpy(&car, p, MODEL_FROM);
        memcpy((uint8_t *)&car + MODEL_TO, p + MODEL_FROM, sizeof car - MODEL_TO);
        KeepAddresses(&car, mine);
        for (int k = 0; k < CELLS; k++)
            *CellOf(&car.base.base.course, k) = CarPhysCell(head.cell[i][k]);
        *mine = car;
        p += CAR_BYTES;
    }
    return true;
}

/* A tick has become certain: s is how it began. */
static void TakeCertain(const State *s)
{
    bool over = s->clock >= 0;

    memcpy(s_sim.certainLaps, s->laps, sizeof s_sim.certainLaps);
    for (int i = 0; i < SIM_CARS; i++) {
        s_sim.certainGone[i] = !s->car[i].base.base.active;
        if (!s_sim.certainGone[i] && (s->laps[i].finish == FINISH_NONE || s->laps[i].finish == FINISH_NOT_STARTED))
            over = false;
    }
    s_sim.over = over;
    if (s->tick % HASH_EVERY == 0) {
        uint32_t hash = HashOf(s), right;

        if (g_net.host) {
            NetRace_SetHash(s->tick, hash);
            if (NetRace_StateAsked())
                GiveState(s);
        } else if (NetRace_HostHash(s->tick, &right)) {
            s_sim.hashTick = s->tick;
            s_sim.differ = right != hash;
        }
    }
}

/* The host's number for a tick may come after the tick has become certain here. */
static void CompareWithHost(void)
{
    if (g_net.host)
        return;
    for (int tick = (s_sim.certain - 1) / HASH_EVERY * HASH_EVERY; tick > s_sim.hashTick && tick > s_sim.now.tick - KEPT;
         tick -= HASH_EVERY) {
        uint32_t right;

        if (s_sim.kept[tick % KEPT].tick == tick && NetRace_HostHash(tick, &right)) {
            s_sim.hashTick = tick;
            s_sim.differ = right != HashOf(&s_sim.kept[tick % KEPT]);
            break;
        }
    }
    if (s_sim.differ)
        NetRace_AskState();
}

/* ---- the tick ---- */
/* Finds the first tick that was driven with controls that are known better now, and drives on from there again. */
static void Correct(void)
{
    int now = s_sim.now.tick, certain = NetInput_Certain(), from = now;
    Place before[SIM_CARS];

    NotePlaces(before);
    if (!g_net.host && TakeState()) {
        s_sim.differ = 0;
        s_sim.hashTick = s_sim.now.tick;
        s_sim.certain = s_sim.now.tick;
        while (s_sim.now.tick < now) {
            DriveNext();
            if (s_sim.now.tick <= certain) {
                s_sim.certain = s_sim.now.tick;
                TakeCertain(&s_sim.now);
            }
        }
        TakeUpMoves(before);
    }
    for (int tick = s_sim.certain; tick < now && from == now; tick++)
        for (int i = 0; i < SIM_CARS; i++)
            if (s_sim.used[i][tick % KEPT] != NetInput_Get(i, tick)) {
                from = tick;
                break;
            }
    if (from < now) {
        memcpy(&s_sim.now, &s_sim.kept[from % KEPT], sizeof(State));
        while (s_sim.now.tick < now)
            DriveNext();
        TakeUpMoves(before);
    }
    if (certain > now)
        certain = now;
    while (s_sim.certain < certain) {
        int tick = ++s_sim.certain;
        TakeCertain(tick == now ? &s_sim.now : &s_sim.kept[tick % KEPT]);
    }
    CompareWithHost();
}

/* How many ticks to go on by, so that the race is where the host's is. A guest's own ticks are made a little
   longer or shorter for that, which nobody sees; only when it is far off it drives several, or waits. */
static int TicksToGo(void)
{
    double now, off;

    if (g_net.host)
        return 1;
    now = NetRace_Now();
    if (now < 0.0)
        return 0;
    off = now - (s_sim.now.tick + 1);
    os_frame_follow(1, rr_clampf((float)(-off * 0.05), -0.05f, 0.05f));
    if (off > JUMP)
        return rr_clampi((int)off, 1, CATCH_UP);
    return off < -JUMP ? 0 : 1;
}

void NetSim_Step(uint32_t input, bool go)
{
    if (!s_sim.running)
        return;
    if (s_sim.handsOff)
        input = 0;
    FadeOffsets();
    Correct();
    if (go) {
        int n = TicksToGo();

        s_sim.waiting = false;
        if (s_sim.now.tick - NetInput_Certain() >= MOST_AHEAD) {
            s_sim.waiting = true;
            n = 0;
        }
        if (n > 0)
            NetInput_Put(s_sim.now.tick + n - 1, input);
        while (n-- > 0 && s_sim.now.tick - s_sim.certain < MOST_AHEAD)
            DriveNext();
        if (g_net.host)
            NetRace_SetTick(s_sim.now.tick);
        NetRace_Send();
    }
    ShowCars();
}

/* ---- its life ---- */
void NetSim_Begin(const SimCar car[SIM_CARS], int me, uint32_t seed, const char *course, int catchUp)
{
    State *kept = s_sim.kept ? s_sim.kept : malloc(KEPT * sizeof *kept);
    CRidgeCar *cars[SIM_CARS];
    CRidgeMycar *all = s_sim.now.car;

    memset(&s_sim, 0, sizeof s_sim);
    if (!kept)
        abort();
    memset(kept, 0, KEPT * sizeof *kept);
    s_sim.kept = kept;
    s_sim.me = me;
    s_sim.catchUp = catchUp;
    s_sim.now.first = NOT_YET;
    g_bodyRecord = &g_bodyRecordStorage.rec;
    for (int i = 0; i < SIM_CARS; i++) {
        CRidgeCar *c = &all[i].base;
        const CRidgeCar *shown = car[i].shown;
        SimLaps *l = &s_sim.now.laps[i];

        seed = seed * 0x19660du + 0x3c6ef35fu;
        CRidgeMycar_Init(&all[i]);
        cars[i] = c;
        s_sim.used[i][0] = 0;
        l->finish = FINISH_NOT_STARTED;
        l->laps = -1;
        memset(l->line, -1, sizeof l->line);
        memset(l->sectors, -1, sizeof l->sectors);
        if (!car[i].present)
            continue;
        s_sim.entered[i] = true;
        s_sim.shown[i] = car[i].shown;
        RidgeCarSetupRace(c, CAR_NET_PLAYER, 1, shown->base.name, (int)(seed >> 1), car[i].along, car[i].side, -1);
        c->base.mdl = shown->base.mdl;
        c->base.hit = shown->base.hit;
        c->base.dyn = shown->base.dyn;
        CRidgeMycar_LoadSpec(&all[i], c->base.dyn);
        RidgeCarPlaceAtStart(c);
        c->engine.manual = car[i].manual;
        c->nitroSupply = NITRO_LIMITED;
        RidgeCarLoadPointLists(c, course);
        RidgeCarSetReplayState(c, CAR_HELD, 0);
        Vt(c)->Start(&c->base);
    }
    SettleCarGroup(SIM_CARS, cars, SIM_CARS, all, 0, NULL);
    s_sim.running = true;
    ShowCars();
    for (int i = 0; i < SIM_CARS; i++)
        if (s_sim.shown[i])
            gfx_object_cut(&s_sim.shown[i]->base.model);
}

void NetSim_SetRace(int32_t clock, int laps, int sectorCount, const float *sectorEnd)
{
    s_sim.now.clock = clock;
    s_sim.laps = rr_clampi(laps, 1, SIM_LAPS);
    s_sim.sectorCount = rr_clampi(sectorCount, 1, SIM_SECTORS);
    memcpy(s_sim.sectorEnd, sectorEnd, (size_t)s_sim.sectorCount * sizeof *sectorEnd);
}

void NetSim_End(void)
{
    if (!s_sim.running)
        return;
    s_sim.running = false;
    os_frame_follow(0, 0.0);
    for (int i = 0; i < SIM_CARS; i++) {
        s_sim.shown[i] = NULL;
        CRidgeMycar_Fini(&s_sim.now.car[i]);
    }
    free(s_sim.kept);
    s_sim.kept = NULL;
}

bool NetSim_Running(void) { return s_sim.running; }
bool NetSim_Waiting(void) { return s_sim.waiting; }
void NetSim_SetHandsOff(bool off) { s_sim.handsOff = off; }
bool NetSim_HandsOff(void) { return s_sim.running && s_sim.handsOff; }
int32_t NetSim_Clock(void) { return s_sim.now.clock; }
const SimLaps *NetSim_Laps(int player) { return &s_sim.now.laps[player]; }
const SimLaps *NetSim_CertainLaps(int player) { return &s_sim.certainLaps[player]; }
bool NetSim_Present(int player) { return s_sim.now.car[player].base.base.active != 0; }
bool NetSim_Over(void) { return s_sim.over; }

int32_t NetSim_TimeLeft(void)
{
    if (s_sim.now.first == NOT_YET)
        return 60 * 60 * 3000;          /* an hour */
    return rr_clampi(s_sim.now.first + TIME_AFTER_FIRST - s_sim.now.clock, 0, TIME_AFTER_FIRST);
}

/* Whether a is before b: home before one that is not, then the sooner, or the one that came further. */
static bool Before(int a, int b)
{
    const SimLaps *p = &s_sim.certainLaps[a], *q = &s_sim.certainLaps[b];

    if (s_sim.certainGone[a] != s_sim.certainGone[b])
        return s_sim.certainGone[b];
    if ((p->finish == FINISH_DONE) != (q->finish == FINISH_DONE))
        return p->finish == FINISH_DONE;
    if (p->finish == FINISH_DONE)
        return p->line[p->laps] < q->line[q->laps];
    return p->distance > q->distance;
}

int NetSim_Order(int order[SIM_CARS])
{
    int n = 0;

    for (int i = 0; i < SIM_CARS; i++) {
        int k = n;

        if (!s_sim.entered[i])
            continue;
        while (k > 0 && Before(i, order[k - 1])) {
            order[k] = order[k - 1];
            k--;
        }
        order[k] = i;
        n++;
    }
    return n;
}

uint32_t NetSim_Kind(void) { return (uint32_t)STATE_BYTES; }
