/* The exhaust and smoke particles object file (retail 0x032070 to 0x032e14). Two ring buffers
   of 64 byte particles: short lived exhaust and spark particles (40 frames) and longer lived
   smoke puffs (60 frames). Every frame each live particle is moved (its velocity decays), put
   through the view, and sorted into one of 256 depth buckets; the buckets are then drawn back
   to front as small textured sprites whose size, opacity and texture cell follow the
   particle's age along a cubic curve tabulated at startup. */

#include <stdlib.h>

struct Matrix;
void PushTransform();
void PopTransform();
void LoadTransform(const Matrix *);

struct Vec4 {
    float x, y, z, w;
};

struct View {
    char m0[288];
    float viewMatrix[16];
    char m352[136];
    float nearPlane;
};

struct CInfo;

extern "C" {
void *memalign(unsigned int align, unsigned int size);
CInfo *FindTextureInfo(unsigned int id);
unsigned int *WriteTextureSelect(CInfo *info, unsigned int *p);
unsigned int *WriteViewMatrix(unsigned int *p);
int ViewInSphere(View *view, Vec4 *pos, float range) __asm__("_ZN5CView8InSphereEPK4Vec4f");
Vec4 *Vec3Add(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3Scale(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec3TransformPoint(Vec4 *d, const Vec4 *a);
char *AllocFrameDataCall(unsigned int size) __asm__("_Z14AllocFrameDataj");
}

/* One particle. */
struct Particle {
    Particle *Next()
    {
        return next;
    }

    Particle *next;      /* next in its depth bucket */
    int color;
    unsigned char type;  /* which age table */
    char m9;
    unsigned char scale; /* opacity scale */
    char m11;
    unsigned short age;
    char m14[2];
    Vec4 pos;
    Vec4 vel;
    Vec4 screen;         /* the position in view space */
};

/* A ring buffer that drops its oldest entry when full. */
template <class T> struct Ring {
    void Init(int n)
    {
        buf = (T *)memalign(64, n * sizeof(T));
        tail = head = 0;
        size = n;
    }
    void Free()
    {
        free(buf);
        buf = 0;
    }
    int Next(int i)
    {
        i++;
        if (i >= size)
            return i - size;
        return i;
    }
    int Count()
    {
        int n = tail - head;
        if (tail < head)
            n += size;
        return n;
    }
    T *At(int i)
    {
        return &buf[i];
    }
    void Pop()
    {
        head = Next(head);
    }
    T *Push()
    {
        T *e = &buf[tail];
        tail = Next(tail);
        if (tail == head)
            head = Next(head);
        return e;
    }

    int size;
    int head;
    int tail;
    T *buf;
};

/* The depth buckets: singly linked lists of particles. */
struct Buckets {
    void Clear()
    {
        for (int i = 0; i < count; i++)
            list[i] = 0;
    }

    void Init(int n)
    {
        count = n;
        list = (Particle **)malloc(n * sizeof(Particle *));
    }
    void Free()
    {
        free(list);
        list = 0;
    }
    Particle *Get(int k)
    {
        return list[k];
    }
    void Add(int k, Particle *e)
    {
        e->next = list[k];
        list[k] = e;
    }

    int count;
    Particle **list;
};

/* One age step of a particle's look: its texture cell, opacity and half size. */
struct Cell {
    unsigned char u0, v0, u1, v1;
    unsigned char alpha;
    unsigned char size;
};

/* One sprite vertex: texture coordinates and a position in signed bytes. */
struct Vtx {
    unsigned char u, v;
    signed char x, y, z;
};

/* A cubic curve of opacity and size over a particle's life: four control values each. */
struct Curve {
    int alpha[4];
    int size[4];
    int end;
};

class CParticles {
public:
    int Start(int n);
    Particle *EmitExhaust(int type, const Vec4 *pos, const Vec4 *vel);
    void EmitSmoke(const Vec4 *pos, int color);
    void EnableStep();
    unsigned int *DrawView(View *view, unsigned int *p);
    void MoveParticle(View *view, Particle *e);
    void Stop();
    unsigned int *DrawParticle(Particle *e, unsigned int *p);

    int step;
    Ring<Particle> fire;
    Ring<Particle> smoke;
    Buckets depth;
};

extern "C" void BuildLooks(void);
extern "C" void EvalLookCurve(int curve, int *alpha, int *size, float t);

CInfo *g_exhaustTexture;
CInfo *g_smokeTexture;
Cell g_exhaustCells[40];
Cell g_smokeCells[60];
float g_particleDecay = 0.898f;
float g_particleFarDepth = -200000.0f;
Cell *g_particleCellTables[2] = { g_exhaustCells, g_smokeCells };
Curve g_particleCurves[3] = {
    { { 95, 231, 201, 0 }, { 20, 60, 80, 128 }, -1 },
    { { 255, 215, 117, 0 }, { 40, 70, 105, 127 }, -1 },
    { { 255, 255, 255, 0 }, { 50, 255, 255, 255 }, -1 },
};

/* @implements 0x032070 us _ZN10CParticles5StartEi
   WHAT IT DOES: Starts the particles: n exhaust particles, 64 smoke puffs, 256 depth buckets,
   the two particle textures and the age tables. Returns the size of the smoke buffer. */
int CParticles::Start(int n)
{
    fire.Init(n);
    depth.Init(256);
    smoke.Init(64);
    step = 0;
    g_exhaustTexture = FindTextureInfo(0xa000000);
    g_smokeTexture = FindTextureInfo(0xa000006);
    BuildLooks();
    return 4096;
}

/* @implements 0x032138 us _ZN10CParticles11EmitExhaustEiPK4Vec4S2_
   WHAT IT DOES: Emits an exhaust or spark particle of the given type at a position with a
   velocity (the oldest one is dropped when all are in use). */
Particle *CParticles::EmitExhaust(int type, const Vec4 *pos, const Vec4 *vel)
{
    Particle *e = fire.Push();
    e->type = type;
    e->pos = *pos;
    e->color = 0xffffff;
    e->age = 0;
    e->vel = *vel;
    return e;
}

/* @draft 0x0321ec us _ZN10CParticles9EmitSmokeEPK4Vec4i
   WHAT IT DOES: Emits a still smoke puff of the given colour at a position.
   Remaining difference (9 of 40 words, worked from the sched/sched2 dumps): the registers of
   the position copy and of the 0xff. sched1 here moves both constants (type 1, scale 0xff)
   from the store block up into the first block (region of 7 blocks, interblock motion); they
   then cross blocks, get no register and reload rebuilds each at its store, the 0xff in v0
   after z's store (the copy alternates v0/v1). Retail holds the 0xff in v0 from before z's
   load and copies w through a0, so its 0xff was a local of the store block and w's
   temporary overlapped z's. What keeps retail's constant in its block is not found. */
void CParticles::EmitSmoke(const Vec4 *pos, int color)
{
    Particle *e = smoke.Push();
    e->type = 1;
    e->color = color;
    e->pos = *pos;
    e->age = 0;
    e->vel.x = 0;
    e->vel.y = 0;
    e->vel.z = 0;
    e->scale = 0xff;
}

/* @implements 0x03228c us _ZN10CParticles10EnableStepEv
   WHAT IT DOES: Lets the particles move and age on the next draw. */
void CParticles::EnableStep()
{
    step = 1;
}

/* @draft 0x032298 us _ZN10CParticles8DrawViewEP4ViewPj
   WHAT IT DOES: Draws the particles of one view: sets up the sprite render state, moves and
   ages every live particle (retiring the expired ones), sorts them by depth and draws them
   back to front.
   Remaining difference: in both Pop()s retail has head+1 in v0 and the slt in v1; here the
   other way. lreg: Next's i (head+1) lives into the `return i` arm, so global-alloc takes it
   after local-alloc has given the block-local slt result v0. Retail's i must be block-local
   (born first) or the slt global; the Next/Pop spelling that does this is not yet found. */
unsigned int *CParticles::DrawView(View *view, unsigned int *p)
{
    if (smoke.Count() == 0 && fire.Count() == 0)
        return p;
    *p++ = 0xdf000032;
    *p++ = 0x21000001;
    *p++ = 0x1e000001;
    *p++ = 0x22000001;
    *p++ = 0x17000000;
    *p++ = 0x1d000000;
    *p++ = 0x55ffffff;
    *p++ = 0xc9000100;
    *p++ = 0xdbff0106;
    *p++ = 0xc6000101;
    *p++ = 0x1f000001;
    *p++ = 0x12000081;
    *p++ = 0x3a000000;
    *p++ = 0x3b457a00;
    *p++ = 0x3b000000;
    *p++ = 0x3b000000;
    *p++ = 0x3b000000;
    *p++ = 0x3b455ac0;
    *p++ = 0x3b000000;
    *p++ = 0x3b000000;
    *p++ = 0x3b000000;
    *p++ = 0x3b3f8000;
    *p++ = 0x3b000000;
    *p++ = 0x3b000000;
    *p++ = 0x3b000000;
    *p++ = 0x3c000000;
    *p++ = 0x3d3f8000;
    *p++ = 0x3d000000;
    *p++ = 0x3d000000;
    *p++ = 0x3d000000;
    *p++ = 0x3d3f8000;
    *p++ = 0x3d000000;
    *p++ = 0x3d000000;
    *p++ = 0x3d000000;
    *p++ = 0x3d3f8000;
    *p++ = 0x3d000000;
    *p++ = 0x3d000000;
    *p++ = 0x3d000000;
    p = WriteTextureSelect(g_exhaustTexture, p);
    PushTransform();
    LoadTransform((const Matrix *)view->viewMatrix);
    depth.Clear();
    if (smoke.Count() > 0) {
        for (int i = smoke.head; i != smoke.tail; i = smoke.Next(i)) {
            Particle *e = smoke.At(i);
            if (e->age < 59) {
                MoveParticle(view, e);
                if (step)
                    e->age++;
            } else if (i == smoke.head) {
                smoke.Pop();
            }
        }
    }
    if (fire.Count() > 0) {
        *p++ = 0xe7000001;
        for (int i = fire.head; i != fire.tail; i = fire.Next(i)) {
            Particle *e = fire.At(i);
            if (e->age < 39) {
                MoveParticle(view, e);
                if (step)
                    e->age++;
            } else if (i == fire.head) {
                fire.Pop();
            }
        }
    }
    for (int i = depth.count - 1; i > 0; i--) {
        Particle *e = depth.Get(i);
        while (e) {
            p = DrawParticle(e, p);
            if (!e->next)
                break;
            e = e->next;
        }
    }
    p = WriteViewMatrix(p);
    PopTransform();
    *p++ = 0xdbff0006;
    *p++ = 0xe7000000;
    *p++ = 0xc6000101;
    step = 0;
    return p;
}

/* @implements 0x032780 us _ZN10CParticles12MoveParticleEP4ViewP8Particle
   WHAT IT DOES: Moves one particle (its velocity decays by 0.898 a frame) when stepping, then,
   if it is within 1000 units of the view, puts it in the depth bucket for its view depth
   (between the near plane and 200000 units). */
void CParticles::MoveParticle(View *view, Particle *e)
{
    if (step) {
        Vec3Scale(&e->vel, &e->vel, g_particleDecay);
        Vec3Add(&e->pos, &e->pos, &e->vel);
    }
    if (!ViewInSphere(view, &e->pos, 1000.0f))
        return;
    Vec3TransformPoint(&e->screen, &e->pos);
    float z = e->screen.z;
    if (z < g_particleFarDepth)
        return;
    float near = view->nearPlane;
    if (near <= z)
        return;
    Buckets *d = &depth;
    int k = (int)((z - near) / (g_particleFarDepth - near) * 500.0f);
    int n = d->count;
    if (k >= n)
        k = n - 1;
    else if (k < 0)
        k = 0;
    d->Add(k, e);
}

/* @implements 0x0328b0 us _ZN10CParticles4StopEv
   WHAT IT DOES: Stops the particles and frees their buffers. */
void CParticles::Stop()
{
    fire.Free();
    depth.Free();
    smoke.Free();
    g_exhaustTexture = 0;
}

/* @draft 0x032918 us BuildLooks
   WHAT IT DOES: Tabulates the particles' looks over their lives: for the 40 frames of an exhaust
   particle, opacity and size from curve 0 and one of 20 cells of a 4 x 5 grid of 32 x 16
   texels; for the 60 frames of a smoke puff, curve 1 and one fixed cell.
   Remaining difference: alpha read into an unsigned char local before the clamp (retail's lbu)
   gives retail's store order; left: the lbu of alpha comes after the loop's slti instead of
   before it (2 words), and loop 2 sets 32 before 127 (s5/s6 swapped). */
void BuildLooks(void)
{
    int alpha, size;
    Cell *c = g_exhaustCells;
    for (int i = 0; i < 40; i++, c++) {
        float t = (float)i / 39.0f;
        EvalLookCurve(0, &alpha, &size, t * 255.0f);
        int k = (int)(t * 19.0f);
        int u = (k % 4) * 32;
        int v = (k / 4) * 16;
        unsigned char al = alpha;
        if (size > 128)
            size = 127;
        c->u0 = u;
        c->v0 = v;
        c->u1 = u + 31;
        c->v1 = v + 15;
        c->alpha = al;
        c->size = size;
    }
    c = g_smokeCells;
    for (int i = 0; i < 60; i++, c++) {
        EvalLookCurve(1, &alpha, &size, (float)i / 59.0f * 255.0f);
        unsigned char al = alpha;
        int u = 32;
        if (size > 128)
            size = 127;
        c->alpha = al;
        c->u0 = u;
        c->v0 = 80;
        c->u1 = 63;
        c->v1 = 103;
        c->size = size;
    }
}

/* @implements 0x032ad0 us EvalLookCurve
   WHAT IT DOES: Evaluates a particle curve at t (0 to 255) as a cubic Bezier in fixed point:
   the opacity (at most 255) and the half size (at most 127). */
void EvalLookCurve(int curve, int *alpha, int *size, float t)
{
    if (t > 255.0f)
        t = 255.0f;
    Curve *c = &g_particleCurves[curve];
    int i = (int)t;
    int u = 255 - i;
    int uu = (u * u) >> 8;
    int ii = (i * i) >> 8;
    int b1 = (uu * i * 3) >> 8;
    int b2 = (u * ii * 3) >> 8;
    int b3 = (ii * i) >> 8;
    int b0 = (uu * u) >> 8;
    *alpha = (b0 * c->alpha[0] + b1 * c->alpha[1] + b2 * c->alpha[2] + b3 * c->alpha[3]) >> 8;
    *size = (b0 * c->size[0] + b1 * c->size[1] + b2 * c->size[2] + b3 * c->size[3]) >> 8;
    if (*alpha > 255)
        *alpha = 255;
    if (*size > 127)
        *size = 127;
}

static inline unsigned int Bits(float f)
{
    union {
        float f;
        unsigned int u;
    } x;
    x.f = f;
    return x.u;
}

/* @draft 0x032c20 us _ZN10CParticles12DrawParticleEP8ParticlePj
   WHAT IT DOES: Draws one particle as a sprite: places it at its view position, takes its look
   for its age, and writes a four vertex strip with its colour and opacity.
   HOW: the position goes into the world matrix's last row as 24 bit floats. The cell of the
   particle's age gives the texture corners, the opacity and the half size, all read before
   the vertices are allocated. The address mask is an ordinary variable set before that call:
   ten values live across it and there are nine saved registers, so the mask, a constant built
   in two steps, is the one that goes to the stack.
   WAITS: no
   entry: the particle and the display list; exit: the display list's new end
   Remaining difference (6 of 125 words): the left texture column and the lower row have s7 and
   s8 swapped; the order in which the two are declared does not change it. */
unsigned int *CParticles::DrawParticle(Particle *e, unsigned int *p)
{
    *p++ = 0x3a000009;
    const Vec4 *w = &e->screen;
    *p++ = (*(unsigned int *)&w->x >> 8) | 0x3b000000;
    *p++ = (*(unsigned int *)&w->y >> 8) | 0x3b000000;
    *p++ = (*(unsigned int *)&w->z >> 8) | 0x3b000000;
    Cell *c = &g_particleCellTables[e->type][e->age];
    unsigned int mask = 0xffffff;
    int alpha = c->alpha * e->scale;
    signed char s = c->size;
    signed char ns = -c->size;
    unsigned char u0 = c->u0;
    unsigned char v0 = c->v0;
    unsigned char u1 = c->u1;
    unsigned char v1 = c->v1;
    Vtx *q = (Vtx *)AllocFrameDataCall(4 * sizeof(Vtx));
    Vtx *v = q;
    q->u = u0;
    q->v = v0;
    q->x = s;
    q->y = s;
    q->z = 0;
    q++;
    q->u = u1;
    q->v = v0;
    q->x = ns;
    q->y = s;
    q->z = 0;
    q++;
    q->u = u0;
    q->v = v1;
    q->x = s;
    q->y = 0;
    q->z = 0;
    q++;
    q->u = u1;
    q->v = v1;
    q->x = ns;
    q->y = 0;
    q->z = 0;
    *p++ = e->color | 0x55000000;
    *p++ = (alpha >> 8) | 0x58000000;
    *p++ = ((((unsigned int)v >> 24) & 0xf) << 16) | 0x10000000;
    *p++ = ((unsigned int)v & mask) | 0x01000000;
    *p++ = 0x04040004;
    return p;
}
