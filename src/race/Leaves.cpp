/* The blown leaves object file (retail 0x035ef0 to 0x03680c, the "Leaf" texture). A ring
   buffer of 96 byte leaves: each is thrown up with a velocity, falls under gravity while a
   gust that changes now and then pushes it about, spins about two axes, and is retired when
   it reaches the ground or after 600 frames. Each live leaf is drawn as one textured quad. */

#include <stdlib.h>

struct Matrix;
void StoreTransform(Matrix *);
void PushTransform();
void PopTransform();

/* The vector unit code is written in assembly with the assembler's reordering off, so it never
   moves an instruction into a following delay slot. */
#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct Matrix {
    unsigned int m[16];
} __attribute__((aligned(16)));

struct CInfo;

extern "C" {
void *memalign(unsigned int align, unsigned int size);
CInfo *FindTextureInfo(unsigned int id);
unsigned int *WriteTextureSelect(CInfo *info, unsigned int *p);
void SetIdentityTransform(void);
void RotateX(float a);
void RotateZ(float a);
void SetTranslation(float x, float y, float z);
void Scale(float x, float y, float z);
Vec4 *Vec3Add(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3Scale(Vec4 *d, const Vec4 *a, float s);
union Angle;
Angle *WrapAngle(Angle *a);
}

/* An angle in radians. */
union Angle {
    float a;
};

/* One leaf. */
struct Leaf {
    Vec4 pos;
    Vec4 vel;
    Vec4 gust;            /* the push of the current gust */
    float t;              /* how far through the gust (from 0 to 1) */
    float dt;             /* how fast the gust passes */
    Angle rx;             /* spin angles */
    Angle rz;
    int m64;
    float ground;         /* the height it lands at */
    int age;
    unsigned int color;
    unsigned char *count; /* the thrower's count of live leaves */
    int m84[3];
};

/* One quad vertex: texture coordinates and a position in signed bytes. */
struct Vtx {
    unsigned char u, v;
    signed char x, y, z;
};

/* The random number generator of the leaves. */
struct CRand {
    CRand() : seed(0) {}
    unsigned int seed;
};

extern float g_leafDrag;
extern float g_leafGravity;
extern float g_leafGustStrength;
CInfo *g_leafTexture;
CRand g_leafRandom;
Vtx g_leafQuad[4];

/* A random number from 0 to 1. */
static inline float Rand()
{
    g_leafRandom.seed = g_leafRandom.seed * 0x19660d + 0x3c6ef35f;
    return (int)(g_leafRandom.seed >> 8) * 5.96046448e-08f;
}

static const float D_1a20ec = 1.5f;

class CLeaves {
public:
    int Start(int n);
    void Free();
    void Step();
    unsigned int *Draw(unsigned int *p);
    Leaf *Throw(const Vec4 *pos, const Vec4 *vel, unsigned char *count, float ground);

    int Next(int i)
    {
        i++;
        if (i >= size)
            return i - size;
        return i;
    }

    int size;
    int head;
    int tail;
    Leaf *buf;
    int step;
};

/* @draft 0x035ef0 us _ZN7CLeaves5StartEi
   WHAT IT DOES: Starts the leaves: room for n of them, the four corners of the leaf quad (a
   flat square on the ground plane, its far edge in front) and the leaf texture.
   Remaining difference: retail keeps the texture record in a0 (move a0,v0) and stores it after
   setting the zero result; here it is stored from v0 first (retail is 1 word longer). The sched1
   dump issues the store right after its lui and only then v0 = 0; retail's sched1 must have put
   v0 = 0 first (its pseudo then conflicts with v0 and takes a0). Cause not found. */
int CLeaves::Start(int n)
{
    Leaf *b = (Leaf *)memalign(64, n * sizeof(Leaf));
    step = 1;
    buf = b;
    size = n;
    head = tail = 0;
    g_leafQuad[0].x = -63;
    g_leafQuad[0].y = 0;
    g_leafQuad[0].z = 0;
    g_leafQuad[1].x = 63;
    g_leafQuad[1].y = 0;
    g_leafQuad[1].z = 0;
    g_leafQuad[2].x = -63;
    g_leafQuad[2].y = 0;
    g_leafQuad[2].z = -127;
    g_leafQuad[3].x = 63;
    g_leafQuad[3].y = 0;
    g_leafQuad[3].z = -127;
    g_leafQuad[0].u = 0;
    g_leafQuad[0].v = 0;
    g_leafQuad[1].u = 128;
    g_leafQuad[1].v = 0;
    g_leafQuad[2].u = 0;
    g_leafQuad[2].v = 128;
    g_leafQuad[3].u = 128;
    g_leafQuad[3].v = 128;
    g_leafTexture = FindTextureInfo(0xa000003);
    return 0;
}

/* @implements 0x035fcc us _ZN7CLeaves4FreeEv
   WHAT IT DOES: Frees the leaves. */
void CLeaves::Free()
{
    free(buf);
    buf = 0;
}

/* @draft 0x035ff8 us _ZN7CLeaves4StepEv
   WHAT IT DOES: Moves every live leaf one frame. A leaf that has reached the ground or is older
   than 600 frames is retired (and its thrower's count lowered). Otherwise it is pushed by its
   gust (a new random gust starts when the old one has passed), falls under gravity, slows
   down by a slightly random drag, moves, and spins.
   HOW: the random gust length is drawn before the gust is flattened, which settles the order
   of the constants. The retire path stands inside the ground test and the age test, on the
   live path, jumps back to it: nothing predicts the ground test, so the retire path stays
   behind it and the live path goes to the end.
   DIFFERS: one word short: the age test's branch back to the retire path is a beqzl filled from
   its target in retail, ours fills its slot from the path below (the goto is guessed not taken);
   and f23 and f24, the two spin steps, are swapped. The retire path written out in both tests
   (an inline function, then continue) joins again and gives the beqzl and the right size, but
   the next index then sits in a2 for a1 and the arguments of Vec3Add change order (14 words).
   entry: this; exit: nothing */
void CLeaves::Step()
{
    float gravity;
    float drag;

    drag = g_leafDrag * 0.25f;
    gravity = g_leafGravity;

    for (int i = head; i != tail; i = Next(i)) {
        Leaf *e = &buf[i];
        e->age++;
        if (e->pos.y <= e->ground + 1.0f) {
        retire:
            if (i == head)
                head = Next(i);
            if (e->count)
                (*e->count)--;
            continue;
        }
        {
            if (e->age > 600)
                goto retire;
            Vec4 r;
            __asm__ volatile(VFPU_BEGIN "vrndf1.t C010\n\tlv.s S000, %1\n\t.word 0xdd0000c0\n\t"
                             "vsub.t C020, C010, C000\n\tsv.q C020, %0" VFPU_END
                             : "=m"(r) : "m"(D_1a20ec));
            if (1.0f <= e->t) {
                Vec3Scale(&e->gust, &r, g_leafGustStrength);
                e->t = 0;
                e->dt = Rand() * 0.1f;
                e->gust.y *= 0.7f;
            } else {
                __asm__ volatile(VFPU_BEGIN "lv.q C400, %0\n\tlv.q C410, %1\n\tlv.s S420, %2\n\t"
                                 "vscl.t C430, C410, S420\n\tvadd.t C410, C430, C400\n\tsv.q C410, %0" VFPU_END
                                 : "+m"(e->vel) : "m"(e->gust), "m"(e->t));
                e->t += e->dt;
            }
            e->vel.y -= gravity;
            Vec3Scale(&e->vel, &e->vel, g_leafDrag + r.x * drag);
            Vec3Add(&e->pos, &e->pos, &e->vel);
            e->rx.a += 0.147259027f;
            WrapAngle(&e->rx);
            e->rz.a += 0.392699082f;
            WrapAngle(&e->rz);
        }
    }
    step = 0;
}

/* @draft 0x0362a8 us _ZN7CLeaves4DrawEPj
   WHAT IT DOES: Draws the leaves: sets the render state for the leaf texture, then for every
   leaf above the ground loads a transform (spun, stretched to 190 by 532, placed at the leaf)
   and draws the leaf quad in the leaf's colour.
   Remaining difference: the hoisted high halves of the 190 and 532 constants swap s7 and s8
   (2 words); everything else matches. global-alloc gives s7 to the higher-priority HIGH; equal
   refs, so the shorter live range wins, i.e. the one whose f12/f14 load comes first in sched1's
   output. Retail's needs the f14 (532) load first: the reversed-argument order also seen in
   RaceEffects f_031c40 and DjEvent f_08d484. greg: the two HIGHs (190 = lower pseudo, 532)
   tie on priority, so the lower allocno takes s7. `float h = 532.0f;` before the call (to
   create 532's pseudo first) wrecks the function (size 848); not the source. */
unsigned int *CLeaves::Draw(unsigned int *p)
{
    p = WriteTextureSelect(g_leafTexture, p);
    PushTransform();
    *p++ = 0x1d000000;
    *p++ = 0x21000001;
    *p++ = 0xdf000032;
    *p++ = 0x1f000001;
    *p++ = 0x1e000001;
    *p++ = 0x17000000;
    *p++ = 0x12000081;
    *p++ = (((unsigned int)g_leafQuad >> 24) & 0xf) << 16 | 0x10000000;
    *p++ = 0x580000ff;
    for (int i = head; i != tail; i = Next(i)) {
        Leaf *e = &buf[i];
        if (e->pos.y <= e->ground + 1.0f)
            continue;
        {
            Matrix m;
            SetIdentityTransform();
            RotateX(e->rx.a);
            RotateZ(e->rz.a);
            Scale(190.0f, 1.0f, 532.0f);
            SetTranslation(e->pos.x, e->pos.y, e->pos.z);
            StoreTransform(&m);
            *p++ = 0x3a000000;
            *p++ = ((m.m[0] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[1] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[2] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[4] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[5] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[6] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[8] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[9] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[10] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[12] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[13] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = ((m.m[14] >> 8) & 0xffffff) | 0x3b000000;
            *p++ = e->color | 0x55000000;
            *p++ = ((int)g_leafQuad & 0xffffff) | 0x01000000;
            *p++ = 0x04040004;
        }
    }
    step = 0;
    *p++ = 0x1d000001;
    PopTransform();
    return p;
}

/* @implements 0x036600 us _ZN7CLeaves5ThrowEPK4Vec4S2_Phf
   WHAT IT DOES: Throws up one leaf (the oldest is dropped when all are in use) at a position
   with a velocity, a fresh gust due at once, random spin angles and the height it lands at; it
   remembers and raises the thrower's count of live leaves. Returns the leaf. */
Leaf *CLeaves::Throw(const Vec4 *pos, const Vec4 *vel, unsigned char *count, float ground)
{
    Angle a[2];
    Leaf *e = &buf[tail];
    tail = Next(tail);
    if (tail == head)
        head = Next(head);
    e->t = 2.0f;
    e->vel = *vel;
    e->pos = *pos;
    a[0].a = Rand() * 6.28318531f;
    WrapAngle(&a[0]);
    e->rx = a[0];
    a[1].a = Rand() * 6.28318531f;
    WrapAngle(&a[1]);
    e->rz = a[1];
    e->age = 0;
    e->ground = ground;
    e->count = count;
    if (count)
        (*count)++;
    return e;
}

/* @implements 0x0367c4 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, seeds the leaves' random numbers with 0. */

/* @implements 0x0367ec us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */
