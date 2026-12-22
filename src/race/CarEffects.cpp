/* The car effects object file (retail 0x032e14 to 0x034c0c): sparks thrown from under the
   cars, exhaust backfire flashes and nitro flames. Each car has an effect record: the
   transformed exhaust pipe positions and directions, a ring of spark bursts, the backfire
   animation frame and a pool of eighteen flame particles per pipe. The textures are the
   Spark, BackFireTex and NitroTex entries of the race texture pack; everything fades out
   with distance from the camera. A seeded random generator spreads the sparks and flames. */

struct Matrix;
void LoadTransform(const Matrix *);

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct Matrix {
    Vec4 r[4];
};

struct CInfo;

extern "C" {
void *memalign(unsigned int align, unsigned int size);
void free(void *p);
CInfo *FindTextureInfo(unsigned int id);
unsigned int *WriteTextureSelect(CInfo *info, unsigned int *p);
char *AllocFrameData(unsigned int size) __asm__("_Z14AllocFrameDataj");
void GetViewRotationTranspose(Matrix *m) __asm__("_Z24GetViewRotationTransposeP6Matrix");
Vec4 *Vec3Add(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3Sub(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3Scale(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec3TransformPoint(Vec4 *d, const Vec4 *a);
Vec4 *Vec3TransformDirection(Vec4 *d, const Vec4 *a);
}

extern float g_sparkDrag;
extern float g_sparkGravity;
extern float g_sparkSpread;

/* The car model data: the exhaust pipes in model space (their fourth words hold the flame
   quad's half width and half height) and how many pipes the car has. */
struct CarModelInfo {
    char p0[96];
    Vec4 pipe[2];
    char p128[19];
    signed char npipes;
};

/* The parts of a race car this file reads. */
struct RaceCar {
    char p0[144];
    Vec4 pos;
    char p160[192];
    Vec4 wheelL;
    Vec4 wheelR;
    char p384[192];
    Matrix mtx;
    char p640[1484];
    unsigned int flags;
    char p2128[1200];
    CarModelInfo *info;
    char p3332[68];
    float dist;
    char p3404[2363];
    char hidden;
};

/* The camera: its position, and the distance the effects fade over. */
struct View {
    Vec4 pos;
    char p16[480];
    float lensScale;
};

/* One burst of four sparks. */
struct Spark {
    Vec4 pos[4];
    Vec4 prev[4];
    Vec4 vel[4];
    float ground;
    unsigned char age;
};

struct SparkRing {
    int cap;
    int head;
    int tail;
    Spark *buf;

    /* The slot after slot i, wrapping at the end of the ring. */
    int Next(int i)
    {
        int n = i + 1;
        if (n >= cap)
            return n - cap;
        return n;
    }
    Spark *At(int i) { return &buf[i]; }
    /* Drops the oldest burst. */
    void DropHead() { head = Next(head); }
};

/* One car's effects. */
struct CarFx {
    Vec4 pipe[2];
    Vec4 flamePos[2][18];
    Vec4 flameVel[2][18];
    Vec4 pipeDir[2];
    SparkRing ring;
    char faded;
    RaceCar *car;
    float nitro;
    int backfire;
    signed char flame[18];
    float fade;
    unsigned char alpha;
    unsigned char clearedAtNitroOn1273;
    unsigned char nitroOn;
    unsigned char nitroEverOn;
    unsigned char flameIdx;
};

struct CarFxMgr {
    int nsparks;
    int clearedAtStart4;
    int clearedAtStart8;
    void *sparks;
    CarFx *cars;
    int step;
    int ncars;
};

/* The effects' random generator. */
struct CRand {
    unsigned int seed;
    CRand() { seed = 0; }
    int Get()
    {
        seed = seed * 0x19660d + 0x3c6ef35f;
        return seed >> 8;
    }
};

CRand g_carEffectsRandom;
CInfo *g_sparkTexture;
CInfo *g_backfireTexture;
CInfo *g_nitroFlameTexture;

/* Vertex of a spark streak: colour then position. */
struct LineVtx {
    unsigned int color;
    float x, y, z;
} __attribute__((packed));

/* Vertex of a flame or flash quad: texture coordinates then position. */
struct QuadVtx {
    float u, v;
    float x, y, z;
} __attribute__((packed));

extern "C" void MoveSparks(CarFxMgr *m, Spark *s);
extern "C" unsigned int *DrawSparks(CarFxMgr *m, CarFx *e, Spark *s, unsigned int *dl);
extern "C" unsigned int *DrawBackfire(CarFxMgr *m, CarFx *const e, View *view, unsigned int *dl);
extern "C" unsigned int *DrawNitroFlames(CarFxMgr *const m, CarFx *const e, View *view, unsigned int *dl);

/* @implements 0x032e14 us CarEffectsStart
   WHAT IT DOES: Sets up the effects for the given number of cars with room for the given
   number of sparks: one 64 byte aligned spark buffer, the car records (each with a ring of ten
   spark bursts, no backfire, no flames), and the three textures. Returns the bytes used. */
extern "C" int CarEffectsStart(CarFxMgr *const m, int ncars, int nsparks)
{
    int i, j;
    int sparkBytes = nsparks * 80;
    int carBytes, bytes;

    m->sparks = memalign(64, sparkBytes);
    m->nsparks = nsparks;
    m->clearedAtStart4 = 0;
    m->clearedAtStart8 = 0;
    bytes = sparkBytes;
    carBytes = ncars * (int)sizeof(CarFx);
    m->cars = (CarFx *)memalign(16, carBytes);
    bytes += carBytes;
    for (i = 0; i < ncars; i++) {
        SparkRing *r;
        m->cars[i].backfire = 9;
        m->cars[i].car = 0;
        m->cars[i].nitroOn = 0;
        m->cars[i].nitroEverOn = 0;
        m->cars[i].flameIdx = 0;
        for (j = 0; j < 18; j++)
            m->cars[i].flame[j] = 0;
        r = &m->cars[i].ring;
        r->buf = (Spark *)memalign(64, 10 * sizeof(Spark));
        r->cap = 10;
        r->head = 0;
        r->tail = 0;
    }
    m->ncars = ncars;
    m->step = 0;
    g_sparkTexture = FindTextureInfo(0xa000001);
    g_backfireTexture = FindTextureInfo(0xa000002);
    g_nitroFlameTexture = FindTextureInfo(0xa000007);
    return bytes;
}

/* @implements 0x032f9c us CarEffectsStop
   WHAT IT DOES: Frees every car's spark ring, then the spark buffer and the car records. */
extern "C" void CarEffectsStop(CarFxMgr *m)
{
    int i;

    for (i = 0; i < m->ncars; i++) {
        SparkRing *r = &m->cars[i].ring;
        free(r->buf);
        r->buf = 0;
    }
    free(m->sparks);
    m->sparks = 0;
    free(m->cars);
    m->cars = 0;
}

/* @implements 0x033028 us CarEffectsEnableStep
   WHAT IT DOES: Lets the effects animate on the next draw (they advance only on frames where
   the race has stepped). */
extern "C" void CarEffectsEnableStep(CarFxMgr *m)
{
    m->step = 1;
}

static inline void SetDirection(Vec4 *d, float x, float y, float z)
{
    d->x = x;
    d->y = y;
    d->z = z;
}

/* How far x has gone from the start of a range of the given length: 0 at the start, 1 at the end;
   kept between the two when asked to. */
static inline float cfx01Fraction(float x, float from, float range, bool limit = false)
{
    float f = (x - from) / range;
    if (limit) {
        if (f < 0)
            f = 0;
        else if (f > 1.0f)
            f = 1.0f;
    }
    return f;
}

/* @implements 0x033034 us CarEffectsDraw
   WHAT IT DOES: Draws all car effects. First, for each shown car, works out how far it is
   faded with distance from the camera and, if it has a backfire or flame running, moves its
   exhaust pipes into world space with their directions (straight back, or splayed for cars
   with twin pipes). Then draws, with the camera's rotation as world matrix, every car's spark
   bursts (advancing and retiring them when the race has stepped), the backfire flashes and the
   nitro flames, and finally restores the drawing state.
   HOW: four loops over the cars: distances and pipes, sparks, backfires, flames. The fade's range
   and its whole are locals set before the hidden test, so 1.0f's high half is formed on every
   round and leaves the loop; the fraction helper's optional limit, off here, keeps the f > 1.0f
   test from sharing the local. The start of the range is a variable: retail subtracts -0.0f.
   That limit is our reading: the bytes show a test folded away at that place, not what it tested.
   WAITS: no
   entry: m = the effects, view = the camera, dl = display list; exit: the list's new end. */
extern "C" unsigned int *CarEffectsDraw(CarFxMgr *const m, View *view, unsigned int *dl)
{
    Matrix rot;
    Vec4 dir;
    int first;

    GetViewRotationTranspose(&rot);
    for (int i = 0; i < m->ncars; i++) {
        CarFx *e = &m->cars[i];
        RaceCar *car = e->car;
        float from = -0.0f;
        float range = -80000.0f;
        float full = 1.0f;
        if (car->hidden)
            continue;
        float f = cfx01Fraction(car->dist / view->lensScale, from, range);
        e->faded = 1;
        e->fade = f;
        if (f < 0)
            e->fade = 0;
        else if (f > 1.0f)
            e->fade = 1.0f;
        else
            e->faded = 0;
        e->fade = full - e->fade;
        e->alpha = (unsigned int)(e->fade * 115.0f);
        if (e->backfire >= 10 && !e->nitroOn)
            continue;
        LoadTransform(&car->mtx);
        for (int k = 0; k < e->car->info->npipes; k++) {
            const Vec4 *pipes = e->car->info->pipe;
            Vec3TransformPoint(&e->pipe[k], pipes + k);
            if (e->car->flags & 4) {
                if (k == 0)
                    SetDirection(&dir, -0.5f, 0, 0.5f);
                else
                    SetDirection(&dir, 0.5f, 0, 0.5f);
            } else if (e->car->flags & 8) {
                if (k == 0)
                    SetDirection(&dir, -0.2f, 0, 0.85f);
                else
                    SetDirection(&dir, 0.2f, 0, 0.85f);
            } else {
                dir.x = 0;
                dir.y = 0;
                dir.z = 1.0f;
            }
            Vec3TransformDirection(&e->pipeDir[k], &dir);
        }
    }
    *dl++ = 0x1200019c;
    *dl++ = 0xe7000001;
    *dl++ = 0x1e000000;
    *dl++ = 0x17000000;
    *dl++ = 0x1f000000;
    *dl++ = 0x1d000000;
    *dl++ = 0xdf0000a2;
    *dl++ = 0xe1ffffff;
    *dl++ = 0x21000001;
    *dl++ = 0xc9000100;
    *dl++ = 0x47470002;
    *dl++ = 0x3a000000;
    *dl++ = 0x3b3f8000;
    *dl++ = 0x3b000000;
    *dl++ = 0x3b000000;
    *dl++ = 0x3b000000;
    *dl++ = 0x3b3f8000;
    *dl++ = 0x3b000000;
    *dl++ = 0x3b000000;
    *dl++ = 0x3b000000;
    *dl++ = 0x3b3f8000;
    for (int i = 0; i < m->ncars; i++) {
        CarFx *e = &m->cars[i];
        if (e->car->hidden)
            continue;
        first = 1;
        for (int s = e->ring.head; s != e->ring.tail; s = e->ring.Next(s)) {
            Spark *p = e->ring.At(s);
            if (m->step) {
                if (p->age < 16) {
                    MoveSparks(m, p);
                    p->age++;
                } else {
                    if (s == e->ring.head)
                        e->ring.DropHead();
                    continue;
                }
            }
            if (e->faded)
                continue;
            if (first) {
                unsigned int *t;
                *dl++ = 0x3a000009;
                t = (unsigned int *)&e->car->pos;
                *dl++ = ((t[0] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((t[1] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((t[2] >> 8) & 0xffffff) | 0x3b000000;
            }
            dl = DrawSparks(m, e, p, dl);
            first = 0;
        }
    }
    {
        unsigned int *t = (unsigned int *)&rot;
        *dl++ = 0x3a000000;
        *dl++ = (t[0] >> 8) | 0x3b000000;
        *dl++ = (t[1] >> 8) | 0x3b000000;
        *dl++ = (t[2] >> 8) | 0x3b000000;
        *dl++ = (t[4] >> 8) | 0x3b000000;
        *dl++ = (t[5] >> 8) | 0x3b000000;
        *dl++ = (t[6] >> 8) | 0x3b000000;
        *dl++ = (t[8] >> 8) | 0x3b000000;
        *dl++ = (t[9] >> 8) | 0x3b000000;
        *dl++ = (t[10] >> 8) | 0x3b000000;
    }
    *dl++ = 0x3c000009;
    *dl++ = 0x3d000000;
    *dl++ = 0x3d000000;
    *dl++ = 0x3d000000;
    *dl++ = 0x1e000001;
    *dl++ = 0x12000183;
    *dl++ = 0x55ffffff;
    first = 1;
    for (int i = 0; i < m->ncars; i++) {
        CarFx *e = &m->cars[i];
        if (e->backfire >= 10)
            continue;
        if (e->car->hidden || e->faded) {
            if (m->step)
                e->backfire++;
            continue;
        }
        if (first)
            dl = WriteTextureSelect(g_backfireTexture, dl);
        first = 0;
        if (e->backfire < 9) {
            dl = DrawBackfire(m, e, view, dl);
            if (m->step)
                e->backfire++;
        }
    }
    first = 1;
    for (int i = 0; i < m->ncars; i++) {
        CarFx *e = &m->cars[i];
        if (!e->nitroOn)
            continue;
        if (e->car->hidden || e->faded)
            continue;
        if (first)
            dl = WriteTextureSelect(g_nitroFlameTexture, dl);
        first = 0;
        dl = DrawNitroFlames(m, e, view, dl);
    }
    *dl++ = 0xe7000000;
    *dl++ = 0xdf000032;
    *dl++ = 0x47470000;
    m->step = 0;
    return dl;
}

/* @implements 0x033834 us MoveSparks
   WHAT IT DOES: Moves a burst's four sparks one step: drag on the velocity, gravity, the old
   position kept for the streak, and a bounce (velocity reversed) off the ground height. */
extern "C" void MoveSparks(CarFxMgr *m, Spark *s)
{
    int k;

    for (k = 0; k < 4; k++) {
        Vec3Scale(&s->vel[k], &s->vel[k], g_sparkDrag);
        s->vel[k].y -= g_sparkGravity;
        s->prev[k] = s->pos[k];
        Vec3Add(&s->pos[k], &s->pos[k], &s->vel[k]);
        if (s->ground > s->pos[k].y) {
            s->vel[k].y = -s->vel[k].y;
            s->pos[k].y = s->ground;
        }
    }
}

/* @implements 0x033918 us CarEffectsThrowSparks
   WHAT IT DOES: Throws a new burst of sparks from a car, at the given fraction of the way
   between its two rear contact points: four sparks fly along the car's heading, lifted, at
   random spreads, with the ground at the start height. The oldest burst is dropped when the
   ring is full.
   HOW: takes the ring's tail slot, works out the start point relative to the car, then gives
   each spark the heading at 600 plus a random part of up to 750 times the spread.
   WAITS: no
   entry: m = the effects, i = the car's index, t = 0 at the left wheel, 1 at the right;
   exit: nothing. */
extern "C" void CarEffectsThrowSparks(CarFxMgr *m, int i, float t)
{
    CarFx *e = &m->cars[i];
    SparkRing *r = &e->ring;
    Spark *s = r->At(r->tail);
    RaceCar *car;
    const Vec4 *right, *left;
    const float *mtx;
    float u, x, y, z;
    int k;

    r->tail = r->Next(r->tail);
    if (r->tail == r->head)
        r->DropHead();
    s->age = 0;
    car = e->car;
    right = &car->wheelR;
    left = &car->wheelL;
    u = 1.0f - t;
    x = (right->x * t + left->x * u) - car->pos.x;
    y = (right->y * t + left->y * u) - car->pos.y;
    z = (right->z * t + left->z * u) - car->pos.z;
    s->ground = y;
    Vec4 v = { 0, 0, 0, 0 };
    /* The heading is the matrix's third row. */
    mtx = (const float *)&car->mtx;
    v.x = mtx[8] + 0.0f;
    v.y = mtx[9] + 0.5f;
    v.z = mtx[10] + 0.0f;
    for (k = 0; k < 4; k++) {
        float dx, dy, dz;
        s->pos[k].x = x;
        s->pos[k].y = y;
        s->pos[k].z = z;
        dx = ((float)g_carEffectsRandom.Get() * 5.9604645e-08f - 0.5f) * g_sparkSpread;
        dy = ((float)g_carEffectsRandom.Get() * 5.9604645e-08f - 0.5f) * g_sparkSpread;
        dz = ((float)g_carEffectsRandom.Get() * 5.9604645e-08f - 0.5f) * g_sparkSpread;
        Vec3Scale(&s->vel[k], &v, 600.0f);
        s->vel[k].x += dx * 750.0f;
        s->vel[k].y += dy * 750.0f;
        s->vel[k].z += dz * 750.0f;
    }
}

static inline void PutLineEnd(LineVtx *v, unsigned int color, const Vec4 *p)
{
    v->color = color;
    v->x = p->x;
    v->y = p->y;
    v->z = p->z;
}

/* @implements 0x033be0 us DrawSparks
   WHAT IT DOES: Draws a burst's four sparks as streaks from their old to their new position,
   bright orange fading to dark red, each drawn five times with small screen offsets to make it
   thicker. */
extern "C" unsigned int *DrawSparks(CarFxMgr *m, CarFx *e, Spark *s, unsigned int *dl)
{
    static const unsigned int ox[5] = { 0x70f0, 0x7100, 0x7110, 0x7100, 0x7100 };
    static const unsigned int oy[5] = { 0x7780, 0x7770, 0x7780, 0x7790, 0x7780 };
    /* Not used: retail's frame keeps 32 bytes that nothing reads or writes. */
    Vec4 from, to;
    int k, l;

    for (k = 0; k < 4; k++) {
        LineVtx *v = (LineVtx *)AllocFrameData(2 * sizeof(LineVtx));
        unsigned int base = 0x10000000 | ((((unsigned int)v >> 24) & 0xf) << 16);
        PutLineEnd(&v[0], (e->alpha << 24) | 0x236bff, &s->pos[k]);
        PutLineEnd(&v[1], 0x002593ff, &s->prev[k]);
        *dl++ = base;
        for (l = 0; l < 5; l++) {
            *dl++ = ox[l] | 0x4c000000;
            *dl++ = oy[l] | 0x4d000000;
            *dl++ = ((unsigned int)v & 0xffffff) | 0x01000000;
            *dl++ = 0x04020002;
        }
    }
    return dl;
}

/* @implements 0x033e18 us CarEffectsBackfire
   WHAT IT DOES: Fires a backfire flash on a car (restarts its animation) unless its nitro is
   burning. */
extern "C" void CarEffectsBackfire(CarFxMgr *m, int i)
{
    CarFx *e = (CarFx *)(i * (int)sizeof(CarFx) + (int)m->cars);
    if (!e->nitroOn)
        e->backfire = 0;
}

/* A corner of a camera facing quad, on the plane through the pipe's end. */
static inline void SetCorner(Vec4 *c, float x, float y)
{
    c->z = 0;
    c->w = 0;
    c->x = x;
    c->y = y;
}

/* @implements 0x033e40 us DrawBackfire
   WHAT IT DOES: Draws a car's backfire flash at each exhaust pipe: a camera facing quad
   showing the animation frame (nine frames on a three by three sheet), faded with distance.
   HOW: the quad's half width and half height are the fourth words of the two pipes. Each pipe
   writes its place relative to the camera as the world translation, then four vertices.
   WAITS: no
   entry: m = the effects, e = the car's effects, view = the camera, dl = display list;
   exit: the list's new end. */
extern "C" unsigned int *DrawBackfire(CarFxMgr *m, CarFx *const e, View *view, unsigned int *dl)
{
    Vec4 c[4];
    CarModelInfo *info = e->car->info;
    float w = info->pipe[0].w;
    float h = info->pipe[1].w;
    int k;

    SetCorner(&c[0], -w, h);
    SetCorner(&c[1], w, h);
    SetCorner(&c[2], -w, -h);
    SetCorner(&c[3], w, -h);
    *dl++ = ((unsigned int)(e->fade * 255.0f) & 0xff) | 0x58000000;
    for (k = 0; k < e->car->info->npipes; k++) {
        Vec4 *p = &e->pipe[k];
        float dx, dy, dz;
        int f, q, r;
        float u, v0;
        QuadVtx *v;

        dx = p->x - view->pos.x;
        dy = p->y - view->pos.y;
        dz = p->z - view->pos.z;
        *dl++ = 0x3a000009;
        *dl++ = ((*(unsigned int *)&dx >> 8) & 0xffffff) | 0x3b000000;
        *dl++ = ((*(unsigned int *)&dy >> 8) & 0xffffff) | 0x3b000000;
        *dl++ = ((*(unsigned int *)&dz >> 8) & 0xffffff) | 0x3b000000;
        f = e->backfire;
        q = f / 3;
        r = f - q * 3;
        u = (float)r * (1.0f / 3.0f);
        v0 = (float)q * (1.0f / 3.0f);
        v = (QuadVtx *)AllocFrameData(80);
        QuadVtx *quad = v;
        float u1 = u + (1.0f / 3.0f);
        float v1 = v0 + (1.0f / 3.0f);
        v->x = c[0].x;
        v->y = c[0].y;
        v->z = c[0].z;
        v->u = u;
        v->v = v0;
        v++;
        v->x = c[1].x;
        v->y = c[1].y;
        v->z = c[1].z;
        v->u = u1;
        v->v = v0;
        v++;
        v->x = c[2].x;
        v->y = c[2].y;
        v->z = c[2].z;
        v->u = u;
        v->v = v1;
        v++;
        v->x = c[3].x;
        v->y = c[3].y;
        v->z = c[3].z;
        v->u = u1;
        v->v = v1;
        *dl++ = 0x10000000 | ((((unsigned int)quad >> 24) & 0xf) << 16);
        *dl++ = ((unsigned int)quad & 0xffffff) | 0x01000000;
        *dl++ = 0x04040004;
    }
    return dl;
}

/* @implements 0x034380 us CarEffectsNitroOn
   WHAT IT DOES: Turns a car's nitro flames on at full size; when they were off, clears its
   flame particles and stops any backfire. */
extern "C" void CarEffectsNitroOn(CarFxMgr *m, int i)
{
    CarFx *cars = m->cars;
    CarFx *e = (CarFx *)(i * (int)sizeof(CarFx) + (int)cars);
    int j;

    e->nitro = 1.0f;
    if (!e->nitroOn) {
        e->nitroOn = 1;
        e->backfire = 9;
        m->cars[i].nitroEverOn = 1;
        m->cars[i].flameIdx = 0;
        m->cars[i].clearedAtNitroOn1273 = 0;
        for (j = 0; j < 18; j++)
            m->cars[i].flame[j] = -1;
    }
}

/* @implements 0x034410 us CarEffectsSetNitroSize
   WHAT IT DOES: Sets the size of a car's nitro flames. */
extern "C" void CarEffectsSetNitroSize(CarFxMgr *m, int i, float s)
{
    m->cars[i].nitro = s;
}

/* @implements 0x03442c us CarEffectsNitroOff
   WHAT IT DOES: Turns a car's nitro flames off. */
extern "C" void CarEffectsNitroOff(CarFxMgr *m, int i)
{
    m->cars[i].nitroOn = 0;
}

/* @implements 0x034448 us DrawNitroFlames
   WHAT IT DOES: Draws a car's nitro flames. When the race has stepped, a new flame particle
   leaves each pipe along the pipe's direction at a random speed scaled by the nitro size, and
   every live particle slows and moves on and ages one frame (eighteen frames, two per picture
   of a three by three sheet). Each live particle is drawn as a camera facing quad at its pipe,
   faded with distance and scaled by the nitro size.
   HOW: the pool is a ring; the walk starts at the newest slot. Both pipes share the frame
   counters, so only the first pipe's pass ages them.
   WAITS: no
   entry: m = the effects, e = the car's effects, view = the camera, dl = display list;
   exit: the list's new end. */
extern "C" unsigned int *DrawNitroFlames(CarFxMgr *const m, CarFx *const e, View *view, unsigned int *dl)
{
    Vec4 c[4];
    Vec4 tmp;
    CarModelInfo *info;
    unsigned char idx = (e->flameIdx + 1) % 18;
    float w, h;
    int k, j;

    info = e->car->info;
    w = info->pipe[0].w;
    h = info->pipe[1].w;
    SetCorner(&c[0], -w, h);
    SetCorner(&c[1], w, h);
    SetCorner(&c[2], -w, -h);
    SetCorner(&c[3], w, -h);
    if (m->step) {
        e->flame[idx] = 0;
        e->flameIdx = idx;
    }
    for (k = 0; k < e->car->info->npipes; k++) {
        if (m->step) {
            float sp = ((float)g_carEffectsRandom.Get() * 5.9604645e-08f + 0.2f) * 160.0f * e->nitro;
            e->flamePos[k][idx].x = 0;
            e->flamePos[k][idx].y = 0;
            e->flamePos[k][idx].z = 0;
            Vec3Scale(&e->flameVel[k][idx], &e->pipeDir[k], sp);
        }
        for (j = 0; j < 18; j++) {
            int n = (j + idx) % 18;
            int f, q, r;
            float u, v0;
            QuadVtx *v;

            if (e->flame[n] < 0)
                continue;
            Vec4 *vel = &e->flameVel[k][n];
            Vec4 *pos = &e->flamePos[k][n];
            Vec3Add(&tmp, pos, &e->pipe[k]);
            Vec3Sub(&tmp, &tmp, &view->pos);
            unsigned int *t = (unsigned int *)&tmp;
            *dl++ = 0x3a000009;
            *dl++ = ((t[0] >> 8) & 0xffffff) | 0x3b000000;
            *dl++ = ((t[1] >> 8) & 0xffffff) | 0x3b000000;
            *dl++ = ((t[2] >> 8) & 0xffffff) | 0x3b000000;
            *dl++ = ((unsigned int)(e->nitro * 255.0f * e->fade) & 0xff) | 0x58000000;
            f = e->flame[n] / 2;
            q = f / 3;
            r = f - q * 3;
            u = (float)r * (1.0f / 3.0f);
            v0 = (float)q * (1.0f / 3.0f);
            v = (QuadVtx *)AllocFrameData(80);
            QuadVtx *quad = v;
            float u1 = u + (1.0f / 3.0f);
            float v1 = v0 + (1.0f / 3.0f);
            v->x = c[0].x;
            v->y = c[0].y;
            v->z = c[0].z;
            v->u = u;
            v->v = v0;
            v++;
            v->x = c[1].x;
            v->y = c[1].y;
            v->z = c[1].z;
            v->u = u1;
            v->v = v0;
            v++;
            v->x = c[2].x;
            v->y = c[2].y;
            v->z = c[2].z;
            v->u = u;
            v->v = v1;
            v++;
            v->x = c[3].x;
            v->y = c[3].y;
            v->z = c[3].z;
            v->u = u1;
            v->v = v1;
            *dl++ = 0x10000000 | ((((unsigned int)quad >> 24) & 0xf) << 16);
            *dl++ = ((unsigned int)quad & 0xffffff) | 0x01000000;
            *dl++ = 0x04040004;
            if (m->step && k == 0)
                e->flame[n]++;
            if (m->step) {
                Vec3Scale(vel, vel, 0.9f);
                Vec3Add(pos, pos, vel);
            }
        }
    }
    return dl;
}

/* @implements 0x034bc4 us __static_initialization_and_destruction_0
   WHAT IT DOES: Seeds the effects' random generator with 0 at start up. */
/* @implements 0x034bec us _GLOBAL__I
   WHAT IT DOES: Runs the start up half of the above. */
