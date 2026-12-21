/* Animation pose evaluation, the object file at retail 0x0db2c4 to 0x0e14d8: walks over an
   animation's node stream building matrices (from frame data or from pose keys), builds pose keys
   from frame data or spline tracks, and blends keys between frames. */

struct Flags {
    int m0, m4, m8;
    unsigned flags;         /* +12 */
};

struct Holder {
    Flags *inner;           /* +0 */
};



/* Matrix-stack and transform routines (VFPU, src/system). */
struct Matrix {
    float m[16];
};

extern "C" {
void SetIdentityTransform(void);
void RotateX(float a);
void RotateY(float a);
void RotateZ(float a);
void Translate(float x, float y, float z);
void Scale(float x, float y, float z);
void PushTransformCall(void) __asm__("_Z13PushTransformv");
void PopTransformCall(void) __asm__("_Z12PopTransformv");
void StoreTransformCall(Matrix *m) __asm__("_Z14StoreTransformP6Matrix");
void LoadTransformCall(const Matrix *m) __asm__("_Z13LoadTransformPK6Matrix");
}

/* Animation data (src/race/EventData.cpp): the header, the record list and the node stream,
   with the current frame at +24. */
struct AnimHdr {
    unsigned short flags;
    unsigned short count;   /* +2: record count */
    unsigned short frames;  /* +4: frame count */
    unsigned short frameSize;
    int m8;
    unsigned int mode;
};

struct AnimRec {
    short m0;
    short parent;           /* +2: -1 for a node with its own pose key */
    unsigned char kind;     /* +4 */
    char m5;
    unsigned char key;      /* +6: index into the pose key array */
    unsigned char flags;
    int start;
    int still;
};

struct AnimData {
    AnimHdr *hdr;           /* +0 */
    int *head;              /* +4: word 6 is the segment table offset */
    AnimRec *recs;          /* +8 */
    unsigned char *nodes;   /* +12 */
    int *tab;               /* +16: three key-track offsets per record, then their key counts */
    int m20;
    int frame;              /* +24 */
    float time;             /* +28 */
};

extern "C" unsigned char *GetRecordDataDivided(AnimData *pb, int frame, int idx);
extern "C" unsigned char *GetRecordData(AnimData *pb, unsigned int frame, int idx);
extern "C" void BuildDividedFrameKeys(void *a, AnimData *pb, int arg);
/* The same routine called with two arguments (the third register is left as the caller had it). */
extern "C" void BuildDividedFrameKeys_2(void *a, AnimData *pb) __asm__("BuildDividedFrameKeys");
extern "C" void UnpackAngles(AnimData *pb, const unsigned char *p, unsigned short *x, unsigned short *y,
                         unsigned short *z);

/* A pose key (src/system/KeyBlend.c): translation, scale and three 16-bit angles. */
struct Key {
    float t[3];             /* +0 */
    float s[3];             /* +12 */
    short r[3];             /* +24 */
    unsigned short pad;
};

extern "C" void WriteKeyWithTranslationAnim(Key *k, AnimData *pb, int arg, int i);

/* A float read from four unaligned bytes. */
/* A 16-bit angle (a full turn is 65536), read from two unaligned bytes. */
union Bytes2 {
    unsigned short v;
    unsigned char b[2];
};

union Bytes4 {
    float f;
    struct {
        unsigned char b0, b1, b2, b3;
    } b;
};

/* Four unaligned bytes at p into the union u. */
#define LOAD4(u, p) ((u).b.b0 = (p)[0], (u).b.b1 = (p)[1], (u).b.b2 = (p)[2], (u).b.b3 = (p)[3])

/* The 16-bit little-endian node index at p. */
static inline short Read16(const unsigned char *p)
{
    return (short)(p[0] | (p[1] << 8));
}

/* @implements 0x0db2c4 us BuildNodeMatrices
   WHAT IT DOES: Walks the node stream of an animation at its current frame and stores each node's
   transform into the matrix array: -1 restarts from the identity (or the given base matrix), -2 ends;
   each node's record kind says whether its data is a scale, a rotation or a translation. */
extern "C" void BuildNodeMatrices(AnimData *pb, Matrix *out, int useBase, Matrix *base)
{
    Bytes2 ax, ay, az;
    unsigned short rx, ry, rz;
    const unsigned char *p;
    short id;

    ax.v = 0;
    ay.v = 0;
    az.v = 0;
    PushTransformCall();
    if (!useBase)
        SetIdentityTransform();
    else
        LoadTransformCall(base);
    p = pb->nodes;
    while ((id = Read16(p)) != -2) {
        p += 2;
        if (id != -1) {
            unsigned char *d = GetRecordDataDivided(pb, pb->frame, id);
            if (d) {
                AnimRec *rec = &pb->recs[id];
                switch (rec->kind) {
                case 0:
                    Scale((float)d[0], 1.0f, 1.0f);
                    break;
                case 1:
                    Scale(1.0f, (float)d[0], 1.0f);
                    break;
                case 2:
                    Scale(1.0f, 1.0f, (float)d[0]);
                    break;
                case 3: {
                    Bytes4 x, y, z;
                    x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
                    d += 4;
                    y.b.b0 = d[0]; y.b.b1 = d[1]; y.b.b2 = d[2]; y.b.b3 = d[3];
                    d += 4;
                    z.b.b0 = d[0]; z.b.b1 = d[1]; z.b.b2 = d[2]; z.b.b3 = d[3];
                    Scale(x.f, y.f, z.f);
                    break;
                }
                case 4: {
                    ax.b[0] = d[0];
                    ax.b[1] = d[1];
                    {
                        unsigned short a = ax.v;
                        rx = a;
                    }
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 5: {
                    ay.b[0] = d[0];
                    ay.b[1] = d[1];
                    {
                        unsigned short a = ay.v;
                        rx = a;
                    }
                    RotateY(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 6: {
                    az.b[0] = d[0];
                    az.b[1] = d[1];
                    {
                        unsigned short a = az.v;
                        rx = a;
                    }
                    RotateZ(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 7: {
                    UnpackAngles(pb, d, &rx, &ry, &rz);
                    RotateZ(rz * 6.28318548f * (1.0f / 65536.0f));
                    RotateY(ry * 6.28318548f * (1.0f / 65536.0f));
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 8:
                    Translate((float)d[0], 0.0f, 0.0f);
                    break;
                case 9:
                    Translate(0.0f, (float)d[0], 0.0f);
                    break;
                case 10:
                    Translate(0.0f, 0.0f, (float)d[0]);
                    break;
                case 11: {
                    Bytes4 x, y, z;
                    x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
                    d += 4;
                    y.b.b0 = d[0]; y.b.b1 = d[1]; y.b.b2 = d[2]; y.b.b3 = d[3];
                    d += 4;
                    z.b.b0 = d[0]; z.b.b1 = d[1]; z.b.b2 = d[2]; z.b.b3 = d[3];
                    Translate(x.f, y.f, z.f);
                    break;
                }
                }
                StoreTransformCall(&out[id]);
            }
        } else {
            if (!useBase)
                SetIdentityTransform();
            else
                LoadTransformCall(base);
        }
    }
    PopTransformCall();
}

/* @implements 0x0db824 us BuildNodeMatricesPlain
   WHAT IT DOES: Calls the 0x0db2c4 routine with the third and fourth arguments zero. */
extern "C" void BuildNodeMatricesPlain(AnimData *a, Matrix *b)
{
    BuildNodeMatrices(a, b, 0, 0);
}

/* @implements 0x0db844 us BuildNodeMatricesOnBase
   WHAT IT DOES: Calls the 0x0db2c4 routine with the third argument zero and the fourth passed on. */
extern "C" void BuildNodeMatricesOnBase(AnimData *a, Matrix *b, Matrix *d)
{
    BuildNodeMatrices(a, b, 0, d);
}

/* @implements 0x0db864 us BuildNodeMatricesWithTranslationAnim
   WHAT IT DOES: The same node walk as 0x0db2c4, starting from the identity, with a second animation
   supplying the translation for nodes of kind 7 (followed by that node's packed rotation); kinds 12
   to 15 store the transform unchanged. */
extern "C" void BuildNodeMatricesWithTranslationAnim(AnimData *pb, AnimData *pos, Matrix *out)
{
    Bytes2 ax, ay, az;
    unsigned short rx, ry, rz;
    const unsigned char *p;
    short id;

    PushTransformCall();
    SetIdentityTransform();
    ax.v = 0;
    ay.v = 0;
    az.v = 0;
    p = pb->nodes;
    while ((id = Read16(p)) != -2) {
        p += 2;
        if (id != -1) {
            unsigned char *d = GetRecordDataDivided(pb, pb->frame, id);
            if (d) {
                unsigned char *t = GetRecordData(pos, pos->frame, id);
                AnimRec *rec = &pb->recs[id];
                switch (rec->kind) {
                case 0:
                    Scale((float)d[0], 1.0f, 1.0f);
                    break;
                case 1:
                    Scale(1.0f, (float)d[0], 1.0f);
                    break;
                case 2:
                    Scale(1.0f, 1.0f, (float)d[0]);
                    break;
                case 3: {
                    Bytes4 x, y, z;
                    x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
                    d += 4;
                    y.b.b0 = d[0]; y.b.b1 = d[1]; y.b.b2 = d[2]; y.b.b3 = d[3];
                    d += 4;
                    z.b.b0 = d[0]; z.b.b1 = d[1]; z.b.b2 = d[2]; z.b.b3 = d[3];
                    Scale(x.f, y.f, z.f);
                    break;
                }
                case 4:
                    ax.b[0] = d[0];
                    ax.b[1] = d[1];
                    {
                        unsigned short a = ax.v;
                        rx = a;
                    }
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                case 5:
                    ay.b[0] = d[0];
                    ay.b[1] = d[1];
                    {
                        unsigned short a = ay.v;
                        rx = a;
                    }
                    RotateY(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                case 6:
                    az.b[0] = d[0];
                    az.b[1] = d[1];
                    {
                        unsigned short a = az.v;
                        rx = a;
                    }
                    RotateZ(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                case 7: {
                    Bytes4 x, y, z;
                    x.b.b0 = t[0]; x.b.b1 = t[1]; x.b.b2 = t[2]; x.b.b3 = t[3];
                    t += 4;
                    y.b.b0 = t[0]; y.b.b1 = t[1]; y.b.b2 = t[2]; y.b.b3 = t[3];
                    t += 4;
                    z.b.b0 = t[0]; z.b.b1 = t[1]; z.b.b2 = t[2]; z.b.b3 = t[3];
                    Translate(x.f, y.f, z.f);
                    UnpackAngles(pb, d, &rx, &ry, &rz);
                    RotateZ(rz * 6.28318548f * (1.0f / 65536.0f));
                    RotateY(ry * 6.28318548f * (1.0f / 65536.0f));
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 8:
                    Translate((float)d[0], 0.0f, 0.0f);
                    break;
                case 9:
                    Translate(0.0f, (float)d[0], 0.0f);
                    break;
                case 10:
                    Translate(0.0f, 0.0f, (float)d[0]);
                    break;
                case 11: {
                    Bytes4 x, y, z;
                    x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
                    d += 4;
                    y.b.b0 = d[0]; y.b.b1 = d[1]; y.b.b2 = d[2]; y.b.b3 = d[3];
                    d += 4;
                    z.b.b0 = d[0]; z.b.b1 = d[1]; z.b.b2 = d[2]; z.b.b3 = d[3];
                    Translate(x.f, y.f, z.f);
                    break;
                }
                case 12:
                case 13:
                case 14:
                case 15:
                    break;
                }
                StoreTransformCall(&out[id]);
            }
        } else {
            SetIdentityTransform();
        }
    }
    PopTransformCall();
}

/* Angle interpolation work block (src/system/KeyBlend.c): two angle triples in, the signed
   difference and its squared length out. */
struct AngLerp {
    unsigned short from[3];     /* +0 */
    unsigned short to[3];       /* +6 */
    short delta[3];             /* +12 */
    float dist;                 /* +20 */
    int m24;
};

/* The difference of the two triples and its squared length. */
static inline void Diff(AngLerp *l)
{
    unsigned short d0 = l->to[0] - l->from[0];
    unsigned short d1 = l->to[1] - l->from[1];
    unsigned short d2 = l->to[2] - l->from[2];
    float x = (short)d0, y = (short)d1, z = (short)d2;

    l->delta[0] = d0;
    l->delta[1] = d1;
    l->delta[2] = d2;
    l->dist = x * x + y * y + z * z;
}

/* @draft 0x0dbf04 us ChooseShorterAngleTriple
   WHAT IT DOES: Finds the shorter way from one angle triple to another: the target triple and its
   equivalent (x + half a turn, half a turn - y, z + half a turn) are both measured, and the block
   keeps the one with the smaller squared difference.
   Remaining difference: register allocation and schedule only (size equal). This build keeps the
   0x8000 constant in a register from the start and so uses one more temporary (t7), shifting every
   later choice by one register; retail materialises it with the second triple's loads.
   2026-11-16 cycle (lreg dump): before sched1 the HImode li 0x8000 (reg 224) already sits right after
   the second triple's loads (12/16/24), retail's place, so sched1 is what lifts it to the top here;
   retail's li lands in a0 just after a0's last use, so its sched1 left it there. No source lever
   found for that sched1 choice; no change made. */
extern "C" void ChooseShorterAngleTriple(AngLerp *a)
{
    AngLerp l0 = *a;
    AngLerp l1 = *a;

    Diff(&l0);
    l1.to[0] += 0x8000;
    l1.to[1] = 0x8000 - l1.to[1];
    l1.to[2] += 0x8000;
    Diff(&l1);
    if (l0.dist < l1.dist)
        *a = l0;
    else
        *a = l1;
}

/* @draft 0x0dc0d0 us BlendNodesAtFrame
   WHAT IT DOES: Walks the node stream of one animation and stores each node's transform blended
   towards a second animation by t: scales (kind 3), packed rotations (kind 7, the shorter way
   round) and translations (kind 11) are interpolated, the single-byte kinds are taken from the
   first animation alone.
   HOW: the same node walk as 0x0db864; the first animation's data comes through the divided-frame
   reader, the second's straight from its current frame.
   WAITS: no
   entry: from, to = the animations, out = matrix array, t = blend (0 to 1); exit: out filled.
   Retail blends y (translation and scale) from x: y0 + (y1 - x0) * t, kept here as written.
   Remaining difference: 2872 vs 2864 bytes, 318 of 718 words. First draft; the control flow follows the
   listing, the cause of the 8 bytes is not looked for yet. */
extern "C" void BlendNodesAtFrame(AnimData *from, AnimData *to, Matrix *out, float t)
{
    AngLerp l;
    Bytes2 ax, ay, az;
    const unsigned char *p;
    short id;

    PushTransformCall();
    SetIdentityTransform();
    ax.v = 0;
    ay.v = 0;
    az.v = 0;
    p = from->nodes;
    while ((id = Read16(p)) != -2) {
        p += 2;
        if (id != -1) {
            unsigned char *d = GetRecordDataDivided(from, from->frame, id);
            if (d) {
                unsigned char *e = GetRecordData(to, to->frame, id);
                AnimRec *rec = &from->recs[id];
                switch (rec->kind) {
                case 0:
                    Scale((float)d[0], 1.0f, 1.0f);
                    break;
                case 1:
                    Scale(1.0f, (float)d[0], 1.0f);
                    break;
                case 2:
                    Scale(1.0f, 1.0f, (float)d[0]);
                    break;
                case 3: {
                    Bytes4 x0;
                    LOAD4(x0, d);
                    d += 4;
                    Bytes4 y0;
                    LOAD4(y0, d);
                    d += 4;
                    Bytes4 z0;
                    LOAD4(z0, d);
                    Bytes4 x1;
                    LOAD4(x1, e);
                    e += 4;
                    Bytes4 y1;
                    LOAD4(y1, e);
                    e += 4;
                    Bytes4 z1;
                    LOAD4(z1, e);
                    Scale(x0.f + (x1.f - x0.f) * t, y0.f + (y1.f - x0.f) * t, z0.f + (z1.f - z0.f) * t);
                    break;
                }
                case 4: {
                    ax.b[0] = d[0];
                    ax.b[1] = d[1];
                    unsigned short a = ax.v;
                    RotateX(a * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 5: {
                    ay.b[0] = d[0];
                    ay.b[1] = d[1];
                    unsigned short a = ay.v;
                    RotateY(a * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 6: {
                    az.b[0] = d[0];
                    az.b[1] = d[1];
                    unsigned short a = az.v;
                    RotateZ(a * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 7: {
                    UnpackAngles(from, d, &l.from[0], &l.from[1], &l.from[2]);
                    UnpackAngles(to, e, &l.to[0], &l.to[1], &l.to[2]);
                    ChooseShorterAngleTriple(&l);
                    unsigned short rx = (unsigned int)((float)l.from[0] + t * (float)l.delta[0]);
                    unsigned short ry = (unsigned int)((float)l.from[1] + t * (float)l.delta[1]);
                    unsigned short rz = (unsigned int)((float)l.from[2] + t * (float)l.delta[2]);
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    RotateY(ry * 6.28318548f * (1.0f / 65536.0f));
                    RotateZ(rz * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 8:
                    Translate((float)d[0], 0.0f, 0.0f);
                    break;
                case 9:
                    Translate(0.0f, (float)d[0], 0.0f);
                    break;
                case 10:
                    Translate(0.0f, 0.0f, (float)d[0]);
                    break;
                case 11: {
                    Bytes4 x0;
                    LOAD4(x0, d);
                    d += 4;
                    Bytes4 y0;
                    LOAD4(y0, d);
                    d += 4;
                    Bytes4 z0;
                    LOAD4(z0, d);
                    Bytes4 x1;
                    LOAD4(x1, e);
                    e += 4;
                    Bytes4 y1;
                    LOAD4(y1, e);
                    e += 4;
                    Bytes4 z1;
                    LOAD4(z1, e);
                    Translate(x0.f + (x1.f - x0.f) * t, y0.f + (y1.f - x0.f) * t, z0.f + (z1.f - z0.f) * t);
                    break;
                }
                case 12:
                case 13:
                case 14:
                case 15:
                    break;
                }
                StoreTransformCall(&out[id]);
            }
        } else {
            SetIdentityTransform();
        }
    }
    PopTransformCall();
}

/* @draft 0x0dcc00 us BlendNodesWithTranslationAnim
   WHAT IT DOES: The 0x0dc0d0 blend with both animations read through the divided-frame reader
   (a node missing from either is skipped), and a third animation supplying the translation of
   kind 7 nodes.
   HOW: as 0x0dc0d0; the third animation's data is read at its current frame and is not tested.
   WAITS: no
   entry: from, to, pos = the animations, out = matrix array, blend (0 to 1); exit: out filled.
   Retail blends y (translation and scale) from x: y0 + (y1 - x0) * t, kept here as written.
   Remaining difference: 3240 vs 3200 bytes, 779 of 810 words. First draft; the cause of the 40 bytes is
   not looked for yet, the word count is mostly the shift that follows from it. */
extern "C" void BlendNodesWithTranslationAnim(AnimData *from, AnimData *to, AnimData *pos, Matrix *out,
                                              float blend)
{
    AngLerp l;
    Bytes2 ax, ay, az;
    const unsigned char *p;
    short id;

    PushTransformCall();
    SetIdentityTransform();
    ax.v = 0;
    ay.v = 0;
    az.v = 0;
    p = from->nodes;
    while ((id = Read16(p)) != -2) {
        p += 2;
        if (id != -1) {
            unsigned char *d = GetRecordDataDivided(from, from->frame, id);
            if (d) {
                unsigned char *e = GetRecordDataDivided(to, to->frame, id);
                if (!e)
                    continue;
                unsigned char *t = GetRecordData(pos, pos->frame, id);
                AnimRec *rec = &from->recs[id];
                switch (rec->kind) {
                case 0:
                    Scale((float)d[0], 1.0f, 1.0f);
                    break;
                case 1:
                    Scale(1.0f, (float)d[0], 1.0f);
                    break;
                case 2:
                    Scale(1.0f, 1.0f, (float)d[0]);
                    break;
                case 3: {
                    Bytes4 x0;
                    LOAD4(x0, d);
                    d += 4;
                    Bytes4 y0;
                    LOAD4(y0, d);
                    d += 4;
                    Bytes4 z0;
                    LOAD4(z0, d);
                    Bytes4 x1;
                    LOAD4(x1, e);
                    e += 4;
                    Bytes4 y1;
                    LOAD4(y1, e);
                    e += 4;
                    Bytes4 z1;
                    LOAD4(z1, e);
                    Scale(x0.f + (x1.f - x0.f) * blend, y0.f + (y1.f - x0.f) * blend, z0.f + (z1.f - z0.f) * blend);
                    break;
                }
                case 4: {
                    ax.b[0] = d[0];
                    ax.b[1] = d[1];
                    unsigned short a = ax.v;
                    RotateX(a * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 5: {
                    ay.b[0] = d[0];
                    ay.b[1] = d[1];
                    unsigned short a = ay.v;
                    RotateY(a * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 6: {
                    az.b[0] = d[0];
                    az.b[1] = d[1];
                    unsigned short a = az.v;
                    RotateZ(a * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 7: {
                    Bytes4 tx, ty, tz;
                    LOAD4(tx, t);
                    t += 4;
                    LOAD4(ty, t);
                    t += 4;
                    LOAD4(tz, t);
                    Translate(tx.f, ty.f, tz.f);
                    UnpackAngles(from, d, &l.from[0], &l.from[1], &l.from[2]);
                    UnpackAngles(to, e, &l.to[0], &l.to[1], &l.to[2]);
                    ChooseShorterAngleTriple(&l);
                    unsigned short rx = (unsigned int)((float)l.from[0] + blend * (float)l.delta[0]);
                    unsigned short ry = (unsigned int)((float)l.from[1] + blend * (float)l.delta[1]);
                    unsigned short rz = (unsigned int)((float)l.from[2] + blend * (float)l.delta[2]);
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    RotateY(ry * 6.28318548f * (1.0f / 65536.0f));
                    RotateZ(rz * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 8:
                    Translate((float)d[0], 0.0f, 0.0f);
                    break;
                case 9:
                    Translate(0.0f, (float)d[0], 0.0f);
                    break;
                case 10:
                    Translate(0.0f, 0.0f, (float)d[0]);
                    break;
                case 11: {
                    Bytes4 x0;
                    LOAD4(x0, d);
                    d += 4;
                    Bytes4 y0;
                    LOAD4(y0, d);
                    d += 4;
                    Bytes4 z0;
                    LOAD4(z0, d);
                    Bytes4 x1;
                    LOAD4(x1, e);
                    e += 4;
                    Bytes4 y1;
                    LOAD4(y1, e);
                    e += 4;
                    Bytes4 z1;
                    LOAD4(z1, e);
                    Translate(x0.f + (x1.f - x0.f) * blend, y0.f + (y1.f - x0.f) * blend, z0.f + (z1.f - z0.f) * blend);
                    break;
                }
                case 12:
                case 13:
                case 14:
                case 15:
                    break;
                }
                StoreTransformCall(&out[id]);
            }
        } else {
            SetIdentityTransform();
        }
    }
    PopTransformCall();
}

/* @draft 0x0dd880 us BlendNodesByNodeWeight
   WHAT IT DOES: The 0x0dcc00 blend with a blend weight of its own for every node, read from an
   array indexed by the node number.
   HOW: as 0x0dcc00.
   WAITS: no
   entry: from, to, pos = the animations, out = matrix array, weights = one per node; exit: out
   filled.
   Retail blends y (translation and scale) from x: y0 + (y1 - x0) * t, kept here as written.
   Remaining difference: 3248 vs 3208 bytes, 772 of 812 words; the same 40 bytes as 0x0dcc00. */
extern "C" void BlendNodesByNodeWeight(AnimData *from, AnimData *to, AnimData *pos, Matrix *out,
                                       const float *weights)
{
    AngLerp l;
    Bytes2 ax, ay, az;
    const unsigned char *p;
    short id;

    PushTransformCall();
    SetIdentityTransform();
    ax.v = 0;
    ay.v = 0;
    az.v = 0;
    p = from->nodes;
    while ((id = Read16(p)) != -2) {
        p += 2;
        if (id != -1) {
            unsigned char *d = GetRecordDataDivided(from, from->frame, id);
            if (d) {
                unsigned char *e = GetRecordDataDivided(to, to->frame, id);
                if (!e)
                    continue;
                unsigned char *t = GetRecordData(pos, pos->frame, id);
                AnimRec *rec = &from->recs[id];
                float weight = weights[id];
                switch (rec->kind) {
                case 0:
                    Scale((float)d[0], 1.0f, 1.0f);
                    break;
                case 1:
                    Scale(1.0f, (float)d[0], 1.0f);
                    break;
                case 2:
                    Scale(1.0f, 1.0f, (float)d[0]);
                    break;
                case 3: {
                    Bytes4 x0;
                    LOAD4(x0, d);
                    d += 4;
                    Bytes4 y0;
                    LOAD4(y0, d);
                    d += 4;
                    Bytes4 z0;
                    LOAD4(z0, d);
                    Bytes4 x1;
                    LOAD4(x1, e);
                    e += 4;
                    Bytes4 y1;
                    LOAD4(y1, e);
                    e += 4;
                    Bytes4 z1;
                    LOAD4(z1, e);
                    Scale(x0.f + (x1.f - x0.f) * weight, y0.f + (y1.f - x0.f) * weight, z0.f + (z1.f - z0.f) * weight);
                    break;
                }
                case 4: {
                    ax.b[0] = d[0];
                    ax.b[1] = d[1];
                    unsigned short a = ax.v;
                    RotateX(a * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 5: {
                    ay.b[0] = d[0];
                    ay.b[1] = d[1];
                    unsigned short a = ay.v;
                    RotateY(a * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 6: {
                    az.b[0] = d[0];
                    az.b[1] = d[1];
                    unsigned short a = az.v;
                    RotateZ(a * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 7: {
                    Bytes4 tx, ty, tz;
                    LOAD4(tx, t);
                    t += 4;
                    LOAD4(ty, t);
                    t += 4;
                    LOAD4(tz, t);
                    Translate(tx.f, ty.f, tz.f);
                    UnpackAngles(from, d, &l.from[0], &l.from[1], &l.from[2]);
                    UnpackAngles(to, e, &l.to[0], &l.to[1], &l.to[2]);
                    ChooseShorterAngleTriple(&l);
                    unsigned short rx = (unsigned int)((float)l.from[0] + weight * (float)l.delta[0]);
                    unsigned short ry = (unsigned int)((float)l.from[1] + weight * (float)l.delta[1]);
                    unsigned short rz = (unsigned int)((float)l.from[2] + weight * (float)l.delta[2]);
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    RotateY(ry * 6.28318548f * (1.0f / 65536.0f));
                    RotateZ(rz * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 8:
                    Translate((float)d[0], 0.0f, 0.0f);
                    break;
                case 9:
                    Translate(0.0f, (float)d[0], 0.0f);
                    break;
                case 10:
                    Translate(0.0f, 0.0f, (float)d[0]);
                    break;
                case 11: {
                    Bytes4 x0;
                    LOAD4(x0, d);
                    d += 4;
                    Bytes4 y0;
                    LOAD4(y0, d);
                    d += 4;
                    Bytes4 z0;
                    LOAD4(z0, d);
                    Bytes4 x1;
                    LOAD4(x1, e);
                    e += 4;
                    Bytes4 y1;
                    LOAD4(y1, e);
                    e += 4;
                    Bytes4 z1;
                    LOAD4(z1, e);
                    Translate(x0.f + (x1.f - x0.f) * weight, y0.f + (y1.f - x0.f) * weight, z0.f + (z1.f - z0.f) * weight);
                    break;
                }
                case 12:
                case 13:
                case 14:
                case 15:
                    break;
                }
                StoreTransformCall(&out[id]);
            }
        } else {
            SetIdentityTransform();
        }
    }
    PopTransformCall();
}

/* The two record readers (EventData.cpp) only read, and the build loop below keeps the header
   pointer across them: the same routines, declared free of side effects. */
extern "C" unsigned char *ReadRecordDivided(AnimData *pb, int frame, int idx)
    __asm__("GetRecordDataDivided") __attribute__((pure));
extern "C" unsigned char *ReadRecord(AnimData *pb, unsigned int frame, int idx)
    __asm__("GetRecordData") __attribute__((pure));

/* @draft 0x0de508 us BuildDividedFrameKeys
   WHAT IT DOES: Builds the pose key of every record of an animation at its current whole frame: the
   same as WriteKeyWithTranslationAnim for each record, with the record data fetched through the divided-frame reader
   (0x0db0d0) and the translation of a kind 7 record taken from the second animation (may be null).
   HOW: a loop over the records, with every case holding its own byte-assembled union (18 of them,
   which is why retail spills most of them to the stack and keeps six in temporaries saved around the
   calls); three zero-initialised angle unions live across the loop receive the angles of kinds 4-6
   beside the key (retail's 16-byte aligned slots are the spilled halfword unions).
   WAITS: no
   entry: keys, pb, pos (second animation or null); exit: keys filled.
   Remaining difference: 2228 vs 2248 bytes, 542 of 562 words. Retail stores the third components
   (offsets 8 and 20) through an FP register, as in WriteKeyFromRecord; cause not found. */
extern "C" void BuildDividedFrameKeys(void *a, AnimData *pb, int arg)
{
    Key *keys = (Key *)a;
    AnimData *pos = (AnimData *)arg;
    Bytes2 ax, ay, az;
    int i;

    ax.v = 0;
    ay.v = 0;
    az.v = 0;
    for (i = 0; i < pb->hdr->count; i++) {
        unsigned char *d = ReadRecordDivided(pb, pb->frame, i);
        unsigned char *d2 = 0;
        if (pos)
            d2 = ReadRecord(pos, pos->frame, i);
        Key *k = &keys[i];
        AnimRec *rec = &pb->recs[i];

        k->t[0] = k->t[1] = k->t[2] = 0.0f;
        k->s[0] = k->s[1] = k->s[2] = 1.0f;
        k->r[0] = k->r[1] = k->r[2] = 0;
        if (d) {
            switch (rec->kind) {
            case 0: {
                Bytes4 u;
                LOAD4(u, d);
                k->s[0] = u.f;
                break;
            }
            case 1: {
                Bytes4 u;
                LOAD4(u, d);
                k->s[1] = u.f;
                break;
            }
            case 2: {
                Bytes4 u;
                LOAD4(u, d);
                k->s[2] = u.f;
                break;
            }
            case 3: {
                Bytes4 x;
                LOAD4(x, d);
                k->s[0] = x.f;
                d += 4;
                Bytes4 y;
                LOAD4(y, d);
                k->s[1] = y.f;
                d += 4;
                Bytes4 z;
                LOAD4(z, d);
                k->s[2] = z.f;
                break;
            }
            case 4:
                ax.b[0] = d[0];
                ax.b[1] = d[1];
                k->r[0] = ax.v;
                break;
            case 5:
                ay.b[0] = d[0];
                ay.b[1] = d[1];
                k->r[1] = ay.v;
                break;
            case 6:
                az.b[0] = d[0];
                az.b[1] = d[1];
                k->r[2] = az.v;
                break;
            case 7:
                if (d2) {
                    Bytes4 x;
                    LOAD4(x, d2);
                    k->t[0] = x.f;
                    d2 += 4;
                    Bytes4 y;
                    LOAD4(y, d2);
                    k->t[1] = y.f;
                    d2 += 4;
                    Bytes4 z;
                    LOAD4(z, d2);
                    k->t[2] = z.f;
                }
                UnpackAngles(pb, d, (unsigned short *)&k->r[0], (unsigned short *)&k->r[1],
                             (unsigned short *)&k->r[2]);
                break;
            case 8: {
                Bytes4 u;
                LOAD4(u, d);
                k->t[0] = u.f;
                break;
            }
            case 9: {
                Bytes4 u;
                LOAD4(u, d);
                k->t[1] = u.f;
                break;
            }
            case 10: {
                Bytes4 u;
                LOAD4(u, d);
                k->t[2] = u.f;
                break;
            }
            case 11: {
                Bytes4 x;
                LOAD4(x, d);
                k->t[0] = x.f;
                d += 4;
                Bytes4 y;
                LOAD4(y, d);
                k->t[1] = y.f;
                d += 4;
                Bytes4 z;
                LOAD4(z, d);
                k->t[2] = z.f;
                break;
            }
            }
        } else if (d2 && rec->kind == 7) {
            Bytes4 x;
            LOAD4(x, d2);
            k->t[0] = x.f;
            d2 += 4;
            Bytes4 y;
            LOAD4(y, d2);
            k->t[1] = y.f;
            d2 += 4;
            Bytes4 z;
            LOAD4(z, d2);
            k->t[2] = z.f;
        }
    }
}

/* @draft 0x0dedd0 us WriteKeyWithTranslationAnim
   WHAT IT DOES: Like WriteKeyFromRecord (0x0df538), but also takes a second animation (the one
   that supplies translations): for a kind 7 record the translation is read from the second
   animation's frame data, whether or not the first has data for the record.
   HOW: reads both animations' record data at their current frames; with no data in the first the key
   is reset (no translation, unit scale, zero angles) and the kind 7 translation is still read; else
   the kind selects the part of the key as in WriteKeyFromRecord.
   WAITS: no
   entry: k = output key, pb = animation, arg = the second animation (may be null), i = record.
   Remaining difference: 442 of 474 words. Retail stores the third components (offsets 8 and 20)
   through an FP register, as in WriteKeyFromRecord; cause not found. */
extern "C" void WriteKeyWithTranslationAnim(Key *k, AnimData *pb, int arg, int i)
{
    Bytes4 x, y, z;
    AnimData *pos = (AnimData *)arg;
    unsigned char *d = GetRecordData(pb, pb->frame, i);
    unsigned char *d2 = 0;
    AnimRec *rec;

    if (pos)
        d2 = GetRecordData(pos, pos->frame, i);
    rec = &pb->recs[i];
    if (!d) {
        k->t[0] = k->t[1] = k->t[2] = 0.0f;
        k->s[0] = k->s[1] = k->s[2] = 1.0f;
        k->r[0] = k->r[1] = k->r[2] = 0;
        if (d2 && rec->kind == 7) {
            x.b.b0 = d2[0]; x.b.b1 = d2[1]; x.b.b2 = d2[2]; x.b.b3 = d2[3];
            k->t[0] = x.f;
            d2 += 4;
            y.b.b0 = d2[0]; y.b.b1 = d2[1]; y.b.b2 = d2[2]; y.b.b3 = d2[3];
            k->t[1] = y.f;
            d2 += 4;
            z.b.b0 = d2[0]; z.b.b1 = d2[1]; z.b.b2 = d2[2]; z.b.b3 = d2[3];
            k->t[2] = z.f;
        }
        return;
    }
    switch (rec->kind) {
    case 0:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->s[0] = x.f;
        break;
    case 1:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->s[1] = x.f;
        break;
    case 2:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->s[2] = x.f;
        break;
    case 3:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->s[0] = x.f;
        d += 4;
        y.b.b0 = d[0]; y.b.b1 = d[1]; y.b.b2 = d[2]; y.b.b3 = d[3];
        k->s[1] = y.f;
        d += 4;
        z.b.b0 = d[0]; z.b.b1 = d[1]; z.b.b2 = d[2]; z.b.b3 = d[3];
        k->s[2] = z.f;
        break;
    case 4:
        k->r[0] = d[0] | (d[1] << 8);
        break;
    case 5:
        k->r[1] = d[0] | (d[1] << 8);
        break;
    case 6:
        k->r[2] = d[0] | (d[1] << 8);
        break;
    case 7:
        if (d2) {
            x.b.b0 = d2[0]; x.b.b1 = d2[1]; x.b.b2 = d2[2]; x.b.b3 = d2[3];
            k->t[0] = x.f;
            d2 += 4;
            y.b.b0 = d2[0]; y.b.b1 = d2[1]; y.b.b2 = d2[2]; y.b.b3 = d2[3];
            k->t[1] = y.f;
            d2 += 4;
            z.b.b0 = d2[0]; z.b.b1 = d2[1]; z.b.b2 = d2[2]; z.b.b3 = d2[3];
            k->t[2] = z.f;
        }
        UnpackAngles(pb, d, (unsigned short *)&k->r[0], (unsigned short *)&k->r[1], (unsigned short *)&k->r[2]);
        break;
    case 8:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->t[0] = x.f;
        break;
    case 9:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->t[1] = x.f;
        break;
    case 10:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->t[2] = x.f;
        break;
    case 11:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->t[0] = x.f;
        d += 4;
        y.b.b0 = d[0]; y.b.b1 = d[1]; y.b.b2 = d[2]; y.b.b3 = d[3];
        k->t[1] = y.f;
        d += 4;
        z.b.b0 = d[0]; z.b.b1 = d[1]; z.b.b2 = d[2]; z.b.b3 = d[3];
        k->t[2] = z.f;
        break;
    }
}

/* @draft 0x0df538 us WriteKeyFromRecord
   WHAT IT DOES: Writes one record's frame data into its pose key: the record kind says which part
   of the key the data holds (a scale, an angle, the packed angles or a translation); with no data
   the key is reset to no translation, unit scale and zero angles.
   Remaining difference: (1) retail stores every third component (s[2], t[2]) through an FPR
   (mtc1 + swc1, 4 places, the 16 missing bytes) and the first two with sw; here all are sw.
   (2) global-alloc gives the key pointer s5 and the three unions s2-s4; retail gives the key s2
   and the unions s3-s5. The reset block's store order already matches.
   2026-11-16 cycle: the four FPR stores are exactly s[2] and t[2] (offsets 20 and 8), in cases 2 and
   10 too, where retail uses union x in s3 like cases 0/1 (which use sw). So the cause is the third
   member's store, not which union holds the bytes; no source shape for it found, no change made. */
extern "C" void WriteKeyFromRecord(Key *k, AnimData *pb, int i, int key)
{
    Bytes4 x, y, z;
    unsigned char *d = GetRecordData(pb, pb->frame, i);
    AnimRec *rec = &pb->recs[i];

    if (!d) {
        k->t[0] = k->t[1] = k->t[2] = 0.0f;
        k->s[0] = k->s[1] = k->s[2] = 1.0f;
        k->r[0] = k->r[1] = k->r[2] = 0;
        return;
    }
    switch (rec->kind) {
    case 0:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->s[0] = x.f;
        break;
    case 1:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->s[1] = x.f;
        break;
    case 2:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->s[2] = x.f;
        break;
    case 3:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->s[0] = x.f;
        d += 4;
        y.b.b0 = d[0]; y.b.b1 = d[1]; y.b.b2 = d[2]; y.b.b3 = d[3];
        k->s[1] = y.f;
        d += 4;
        z.b.b0 = d[0]; z.b.b1 = d[1]; z.b.b2 = d[2]; z.b.b3 = d[3];
        k->s[2] = z.f;
        break;
    case 4:
        k->r[0] = d[0] | (d[1] << 8);
        break;
    case 5:
        k->r[1] = d[0] | (d[1] << 8);
        break;
    case 6:
        k->r[2] = d[0] | (d[1] << 8);
        break;
    case 7:
        UnpackAngles(pb, d, (unsigned short *)&k->r[0], (unsigned short *)&k->r[1], (unsigned short *)&k->r[2]);
        break;
    case 8:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->t[0] = x.f;
        break;
    case 9:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->t[1] = x.f;
        break;
    case 10:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->t[2] = x.f;
        break;
    case 11:
        x.b.b0 = d[0]; x.b.b1 = d[1]; x.b.b2 = d[2]; x.b.b3 = d[3];
        k->t[0] = x.f;
        d += 4;
        y.b.b0 = d[0]; y.b.b1 = d[1]; y.b.b2 = d[2]; y.b.b3 = d[3];
        k->t[1] = y.f;
        d += 4;
        z.b.b0 = d[0]; z.b.b1 = d[1]; z.b.b2 = d[2]; z.b.b3 = d[3];
        k->t[2] = z.f;
        break;
    }
}

/* @draft 0x0dfa88 us WriteKeysForKeyIndex
   WHAT IT DOES: Calls the routine at 0x0df538 for each record of the animation whose key byte equals the
   given key.
   Remaining difference: global-alloc gives the loaded key byte t0 and copies it to a3 for the call;
   retail loads it straight into a3 (the copy preference wins there), which also frees t0 for the
   header pointer (t1 here) and drops one word.
   2026-11-16 cycle (lreg dump): if-conversion hoists the call's argument moves above the test, so the
   key byte (pseudo 193, local-alloc t0) is still live in the beq after the a3 copy and cannot be tied
   to a3. Retail's beq reads a3, so its compare operand was already the a3 copy (193 dead at the copy).
   No source spelling that makes the test read the copy is known; no change made. */
extern "C" void WriteKeysForKeyIndex(Key *self, AnimData *pb, int key)
{
    for (int i = 0; i < pb->hdr->count; i++) {
        AnimRec *rec = &pb->recs[i];
        if (rec->key == key)
            WriteKeyFromRecord(self, pb, i, rec->key);
    }
}

/* @implements 0x0dfb1c us BuildKeysWithTranslationAnim
   WHAT IT DOES: Calls the routine at 0x0dedd0 for each record of the animation with that record's pose
   key. */
extern "C" void BuildKeysWithTranslationAnim(Key *keys, AnimData *pb, int arg)
{
    for (int i = 0; i < pb->hdr->count; i++)
        WriteKeyWithTranslationAnim(&keys[i], pb, arg, i);
}

/* @implements 0x0dfb98 us GetAnimFormat
   WHAT IT DOES: Reads the top four bits of the flags word at +12 of the holder's header. */
extern "C" unsigned GetAnimFormat(Holder *h)
{
    return h->inner->flags >> 28;
}

/* A spline key: a value, its tangent and the frame it falls on. */
struct HKey {
    float v;                /* +0 */
    float tan;              /* +4 */
    unsigned short time;    /* +8 */
    short pad;
};

/* The key span that holds frame t: the index of the first key whose successor is at or after t
   (the last key when t is past the end, -1 when there are no keys). */
static inline int FindKeySpan(const HKey *e, int n, float t)
{
    int i;

    for (i = 1; i < n; i++) {
        if (t <= (float)e[i].time)
            return i - 1;
    }
    return i - 1;
}

/* @draft 0x0dfba8 us EvalHermite
   WHAT IT DOES: Evaluates a Hermite spline through n keys at frame t: finds the span whose end key
   is at or after t and blends its two values and tangents with the cubic Hermite weights.
   Remaining difference: 2 words, two loads swapped. Retail loads the second key's time difference
   operand (12(v0)) before the subu and the second key's value (0(v0)) after it; here the value
   comes first. The search loop is retail's now: an inline search that returns i - 1 from both
   exits gives the separate register for j. */
extern "C" float EvalHermite(HKey *e, int n, float t)
{
    int j = FindKeySpan(e, n, t);

    if (j == -1)
        return 0.0f;
    {
        HKey *a = &e[j];
        HKey *b = a + 1;
        float s = (t - (float)a->time) / (float)(b->time - a->time);
        return (1.0f - s) * (1.0f - s) * (1.0f + 2.0f * s) * a->v + (3.0f - 2.0f * s) * s * s * b->v +
               (1.0f - s) * (1.0f - s) * s * a->tan + s * s * (s - 1.0f) * b->tan;
    }
}

/* @draft 0x0dfca4 us EvalHermiteAngle
   WHAT IT DOES: The same spline evaluation for an angle key track, returning the result converted from
   radians to a 16-bit angle.
   Remaining difference: the span search loop, as in 0x0dfba8.
   2026-11-16 cycle: j stepped with i (for (i = 1, j = 0; i < n; i++, j++)): 73 -> 68 words, 292 -> 288
   bytes (retail 284). loop.c keeps j as its own biv (move a3,zero; addiu a3,a3,1 in the branch slot), so
   retail's j is not a second biv. Retail sets j = i - 1 on both exits (in the loop before the step for
   the break, after the loop for the normal exit) from the final i, and the j == -1 test survives, so j
   is assigned in two blocks (one assignment after the loop lets combine fold j == -1 into i == 0, as
   0x0dfba8's cycle showed). The source shape that sets it on both exits is not found yet. */
extern "C" short EvalHermiteAngle(HKey *e, int n, float t)
{
    int i, j;
    short r = 0;

    for (i = 1, j = 0; i < n; i++, j++) {
        if (t <= (float)e[i].time)
            break;
    }
    if (j != -1) {
        HKey *a = &e[j];
        HKey *b = a + 1;
        float s = (t - (float)a->time) / (float)(b->time - a->time);
        r = (short)(int)(((1.0f - s) * (1.0f - s) * (1.0f + 2.0f * s) * a->v +
                          (3.0f - 2.0f * s) * s * s * b->v + (1.0f - s) * (1.0f - s) * s * a->tan +
                          s * s * (s - 1.0f) * b->tan) * 65536.0f / 6.28318548f);
    }
    return r;
}

/* @implements 0x0dfdc8 us BuildKeyFromSplines
   WHAT IT DOES: Builds a record's pose key from its spline tracks at the animation's current time:
   the key is reset to no translation, unit scale and zero angles, then the record kind says which
   angles (kinds 4 to 7) or the translation (kind 11) come from the tracks. */
extern "C" void BuildKeyFromSplines(AnimData *pb, Key *k, int idx)
{
    int j = idx * 3;

    k->r[0] = k->r[1] = k->r[2] = 0;
    k->t[0] = k->t[1] = k->t[2] = 0.0f;
    k->s[0] = k->s[1] = k->s[2] = 1.0f;
    AnimHdr *h = pb->hdr;
    AnimRec *rec = &pb->recs[idx];
    int *tab = pb->tab;
    int *cnt = tab + h->count * 3;
    HKey *e = (HKey *)((char *)h + tab[j]);
    float t = pb->time;
    switch (rec->kind) {
    case 7:
        k->r[0] = EvalHermiteAngle(e, cnt[j], t);
        j++;
        e = (HKey *)((char *)h + tab[j]);
        k->r[1] = EvalHermiteAngle(e, cnt[j], t);
        j++;
        e = (HKey *)((char *)h + tab[j]);
        k->r[2] = EvalHermiteAngle(e, cnt[j], t);
        break;
    case 8:
    case 9:
    case 10:
        break;
    case 4:
        k->r[0] = EvalHermiteAngle(e, cnt[j], t);
        break;
    case 5:
        k->r[1] = EvalHermiteAngle(e, cnt[j], t);
        break;
    case 6:
        k->r[2] = EvalHermiteAngle(e, cnt[j], t);
        break;
    case 11:
        k->t[0] = EvalHermite(e, cnt[j], t);
        j++;
        e = (HKey *)((char *)h + tab[j]);
        k->t[1] = EvalHermite(e, cnt[j], t);
        j++;
        e = (HKey *)((char *)h + tab[j]);
        k->t[2] = EvalHermite(e, cnt[j], t);
        break;
    }
}

/* @implements 0x0dffd8 us BuildKeysFromSplines
   WHAT IT DOES: Builds the pose keys of every record from the spline tracks; for records of kind 7
   the translation comes instead from the second animation's frame data (three unaligned floats),
   unless that animation's header has flag 0x100 set, in which case nothing is built.
   HOW: the three reads step one pointer variable `p` that is assigned twice (d + 4, then d + 8), so
   the second assignment must wait for the last read through the first (same register, formed after the
   previous store, as retail has it); steps taken on d itself or through an inline helper's parameter
   (a fresh pseudo per call) give both pointers at once.
   WAITS: no
   entry: keys, pb, pos; exit: keys filled. */
extern "C" void BuildKeysFromSplines(Key *keys, AnimData *pb, AnimData *pos)
{
    int i;

    if (pos->hdr->flags & 0x100)
        return;
    for (i = 0; i < pb->hdr->count; i++, keys++) {
        BuildKeyFromSplines(pb, keys, i);
        AnimRec *rec = &pb->recs[i];
        if (rec->kind == 7) {
            Bytes4 x, y, z;
            unsigned char *d = GetRecordData(pos, pos->frame, i);
            unsigned char *p;
            LOAD4(x, d);
            keys->t[0] = x.f;
            p = d + 4;
            LOAD4(y, p);
            keys->t[1] = y.f;
            p = d + 8;
            LOAD4(z, p);
            keys->t[2] = z.f;
        }
    }
}

/* The frame segment table of an animation: segment end frames, segment lengths and the count. */
struct SegTab {
    unsigned short end[32];     /* +0 */
    unsigned short len[32];     /* +64 */
    unsigned short n;           /* +128 */
};

/* @draft 0x0e01a8 us SplitTime
   WHAT IT DOES: Splits the animation's current time into the two frames to blend and the fraction
   between them, through the segment table (each passed segment adds its length to the frame base;
   the last frame of a segment does not blend forward) and the header's frame divider. Returns 0 when
   the animation has no segment table or fewer than two segments.
   Remaining difference: 9 words, all in the k < 2 path. Retail keeps the first frame in t0, the
   register of the 0/1 result, and moves it to v0 at the end, and leaves a delay slot empty; here
   the frame gets a0 and the slot is filled. The source probably reuses the result variable. */
extern "C" int SplitTime(AnimData *pb, int *f0, int *f1, float *frac)
{
    int wrap = 0;
    int off = pb->head[6];
    int i, base, a, b;
    unsigned int k;
    int now;
    float time, fr;
    AnimHdr *h;
    SegTab *sg;

    if (off == 0)
        return 0;
    h = pb->hdr;
    sg = (SegTab *)((char *)h + off);
    if (sg->n < 2)
        return 0;
    now = (int)pb->time;
    base = 0;
    for (i = 0; i < sg->n - 1; i++) {
        if (now == sg->end[i] - 1)
            wrap = 1;
        if (now < sg->end[i])
            break;
        base += sg->len[i];
    }
    time = pb->time;
    k = h->mode >> 28;
    if (k < 2) {
        a = (int)time;
        fr = 0.0f;
        b = a;
        if (wrap != 1) {
            fr = time - (float)a;
            b = a + 1;
        }
    } else if (!wrap) {
        float q = time / (float)(int)k;
        a = (int)q;
        b = a + 1;
        fr = q - (float)a;
    } else {
        float q = time / (float)(int)k;
        a = b = (int)q + 1;
        fr = 1.0f;
    }
    *f0 = a + base;
    *f1 = b + base;
    *frac = fr;
    return 1;
}

/* @draft 0x0e02dc us BuildKeysAtTime
   WHAT IT DOES: Builds the pose keys of every record at the animation's current time: with header
   flag 0x100 they come from the spline tracks (0x0dffd8); otherwise the two frames around the time
   are found (segment table, or the frame divider), all keys are built at one frame when the
   fraction is 0 or 1 (or through 0x0de508 when the next frame is past the last), else the keys at
   both frames are built and each is blended by the fraction, the angles the shorter way round.
   Remaining difference: 1080 vs 1096 bytes, everything up to the blend loop matches. (1) In the
   loop retail reads the second key's s[2] and its three angles through a second pointer
   (&tmp[i] + 16, a3: lwc1 4(a3), lhu 8/10/12(a3)), so the source probably addresses that key
   differently; the remaining 12 bytes are not located yet. (2) The divider path's frac == 1 test
   branches back into the blend with bc1fl (retail) where this build ends in a j. Learned
   (2026-11-16): the next-frame-past-the-end test is `if (f1 < frames) {...} else {0x0de508}`
   (retail places the 0x0de508 call out of line); the other order cost 29 words. */
extern "C" void BuildKeysAtTime(Key *keys, AnimData *pb, int arg)
{
    Key tmp[500];
    AngLerp l;
    int f0, f1;
    float frac;
    int i;

    if (pb->hdr->flags & 0x100) {
        BuildKeysFromSplines(keys, pb, (AnimData *)arg);
        return;
    }
    if (!SplitTime(pb, &f0, &f1, &frac)) {
        unsigned int k = pb->hdr->mode >> 28;
        float time = pb->time;
        if (k < 2) {
            f0 = (int)time;
            f1 = f0 + 1;
            if (f1 < pb->hdr->frames) {
                frac = time - (float)f0;
                if (frac == 0.0f) {
                    pb->frame = (unsigned int)time;
                    BuildKeysWithTranslationAnim(keys, pb, arg);
                    return;
                }
                if (frac == 1.0f) {
                    pb->frame = f1;
                    BuildKeysWithTranslationAnim(keys, pb, arg);
                    return;
                }
            } else {
                pb->frame = (unsigned int)time;
                BuildDividedFrameKeys(keys, pb, arg);
                return;
            }
        } else {
            int last = pb->hdr->frames - 1;
            f0 = (int)(time / (float)(int)k);
            f1 = f0 + 1;
            if (time == (float)last && last % (int)k != 0) {
                pb->frame = f1;
                BuildKeysWithTranslationAnim(keys, pb, arg);
                return;
            }
            if (pb->hdr->frames / (int)k < f1)
                frac = (float)((int)time % (int)k) / (float)(pb->hdr->frames % (int)k);
            else
                frac = time / (float)(int)k - (float)f0;
            if (frac == 0.0f) {
                pb->frame = f0;
                BuildKeysWithTranslationAnim(keys, pb, arg);
                return;
            }
            if (frac == 1.0f) {
                pb->frame = f1;
                BuildKeysWithTranslationAnim(keys, pb, arg);
                return;
            }
        }
    }
    pb->frame = f0;
    BuildKeysWithTranslationAnim(keys, pb, arg);
    pb->frame = f1;
    BuildKeysWithTranslationAnim(tmp, pb, arg);
    for (i = 0; i < pb->hdr->count; i++) {
        Key *a = &keys[i];
        Key *c = &tmp[i];
        float x0, x1, x2, x3, x4, x5;
        float d0, d1, d2, d3, d4, d5;

        x0 = a->t[0]; x1 = a->t[1]; x2 = a->t[2];
        x3 = a->s[0]; x4 = a->s[1]; x5 = a->s[2];
        l.from[0] = a->r[0];
        l.from[1] = a->r[1];
        l.from[2] = a->r[2];
        d0 = c->t[0] - x0; d1 = c->t[1] - x1; d2 = c->t[2] - x2;
        d3 = c->s[0] - x3; d4 = c->s[1] - x4; d5 = c->s[2] - x5;
        l.to[0] = c->r[0];
        l.to[1] = c->r[1];
        l.to[2] = c->r[2];
        d0 *= frac; d1 *= frac; d2 *= frac; d3 *= frac; d4 *= frac; d5 *= frac;
        a->t[0] = x0 + d0;
        a->t[1] = x1 + d1;
        a->t[2] = x2 + d2;
        a->s[0] = x3 + d3;
        a->s[1] = x4 + d4;
        a->s[2] = x5 + d5;
        ChooseShorterAngleTriple(&l);
        a->r[0] = (int)((float)l.from[0] + frac * (float)l.delta[0]);
        a->r[1] = (int)((float)l.from[1] + frac * (float)l.delta[1]);
        a->r[2] = (int)((float)l.from[2] + frac * (float)l.delta[2]);
    }
}

/* @implements 0x0e0724 us BuildKeysAtWholeFrame
   WHAT IT DOES: Sets the animation's whole frame number from its current time (an unsigned
   conversion), then calls the routine at 0x0de508. */
extern "C" void BuildKeysAtWholeFrame(void *a, AnimData *pb)
{
    pb->frame = (unsigned int)pb->time;
    BuildDividedFrameKeys_2(a, pb);
}

/* @draft 0x0e0778 us BuildKeyAtTime
   WHAT IT DOES: Builds one record's pose key at the animation's current time: finds the two frames
   around the time (through the segment table, or the frame divider), builds the key at the first
   frame alone when the fraction is 0 (or at the second when it is 1), otherwise builds both and
   blends the second into the first by the fraction, the angles the shorter way round.
   Remaining difference: 88 words, three places. (1) The k < 2 path stores f1 before f0 here (sched2
   order); retail stores f0 first. (2) The lerp loads the second key's six floats before the
   first's; retail loads out's first (likely the first key read into locals first, as in
   KeyBlend.c). (3) Retail has one shared "set frame, build, return" tail fewer (cross-jumping),
   which shifts the divider path by a word.
   2026-11-16 cycle on (2): out's six floats read into locals before the blend (in out, then tmp
   order): no change at all (88 words, same load order), so the order is sched1's choice, not
   expansion order; reverted. Next look belongs in the sched1 dump (priorities of the two load sets).
   Corrected after the last grade, so not measured: the fraction near the end divides by the
   remainder frames % k (the listing's mfhi at 0x0e0ac4), not by k as the graded body did. */
extern "C" void BuildKeyAtTime(Key *out, AnimData *pb, int arg, int idx)
{
    int f0, f1;
    float frac;
    Key tmp;
    AngLerp l;
    unsigned int k = pb->hdr->mode >> 28;

    if (!SplitTime(pb, &f0, &f1, &frac)) {
        float time = pb->time;
        if (k < 2) {
            f0 = (int)time;
            f1 = f0 + 1;
            frac = time - (float)f0;
            if (frac == 0.0f) {
                pb->frame = (unsigned int)time;
                WriteKeyWithTranslationAnim(out, pb, arg, idx);
                return;
            }
        } else {
            int last = pb->hdr->frames - 1;
            f0 = (int)(time / (float)(int)k);
            f1 = f0 + 1;
            if (time == (float)last && last % (int)k != 0) {
                pb->frame = f1;
                WriteKeyWithTranslationAnim(out, pb, arg, idx);
                return;
            }
            if (pb->hdr->frames / (int)k < f1)
                frac = (float)((int)time % (int)k) / (float)(pb->hdr->frames % (int)k);
            else
                frac = time / (float)(int)k - (float)f0;
            if (frac == 0.0f) {
                pb->frame = f0;
                WriteKeyWithTranslationAnim(out, pb, arg, idx);
                return;
            }
        }
        if (frac == 1.0f) {
            pb->frame = f1;
            WriteKeyWithTranslationAnim(out, pb, arg, idx);
            return;
        }
    }
    pb->frame = f0;
    WriteKeyWithTranslationAnim(out, pb, arg, idx);
    pb->frame = f1;
    WriteKeyWithTranslationAnim(&tmp, pb, arg, idx);
    out->t[0] = out->t[0] + (tmp.t[0] - out->t[0]) * frac;
    out->t[1] = out->t[1] + (tmp.t[1] - out->t[1]) * frac;
    out->t[2] = out->t[2] + (tmp.t[2] - out->t[2]) * frac;
    out->s[0] = out->s[0] + (tmp.s[0] - out->s[0]) * frac;
    out->s[1] = out->s[1] + (tmp.s[1] - out->s[1]) * frac;
    out->s[2] = out->s[2] + (tmp.s[2] - out->s[2]) * frac;
    l.from[0] = out->r[0];
    l.from[1] = out->r[1];
    l.from[2] = out->r[2];
    l.to[0] = tmp.r[0];
    l.to[1] = tmp.r[1];
    l.to[2] = tmp.r[2];
    ChooseShorterAngleTriple(&l);
    out->r[0] = (int)((float)l.from[0] + frac * (float)l.delta[0]);
    out->r[1] = (int)((float)l.from[1] + frac * (float)l.delta[1]);
    out->r[2] = (int)((float)l.from[2] + frac * (float)l.delta[2]);
}

/* @draft 0x0e0b08 us BuildKeysAtTimeForKey
   WHAT IT DOES: The 0x0e0778 blend for every record whose key byte equals the given key (through
   0x0dfa88): the key is reset to no translation, unit scale and zero angles, the two frames around
   the current time are found, the key is built at one frame when the fraction is 0 or 1, otherwise
   a second (reset) key is built at the second frame and blended into the first by the fraction, the
   angles the shorter way round.
   Remaining difference: 20 words (size equal), two places. (1) sched1 hoists the r[2] store
   (sh zero,28) above the 1.0 load; retail issues it after the s stores. (2) The lerp loads the
   second key's six floats before out's, the same as 0x0e0778's note (2). Learned (2026-11-16): the
   frac == 1 test is written in each arm, not once after both; with one shared test the 1.0 of the
   reset was not CSE'd into f21 (the join has two predecessors) and the function was 992 bytes. */
extern "C" void BuildKeysAtTimeForKey(Key *out, AnimData *pb, int key)
{
    int f0, f1;
    float frac;
    Key tmp;
    AngLerp l;
    unsigned int k = pb->hdr->mode >> 28;

    out->t[0] = out->t[1] = out->t[2] = 0.0f;
    out->s[0] = out->s[1] = out->s[2] = 1.0f;
    out->r[0] = out->r[1] = out->r[2] = 0;
    if (!SplitTime(pb, &f0, &f1, &frac)) {
        if (k < 2) {
            float time = pb->time;
            f0 = (int)time;
            f1 = f0 + 1;
            frac = time - (float)f0;
            if (frac == 0.0f) {
                pb->frame = (unsigned int)time;
                WriteKeysForKeyIndex(out, pb, key);
                return;
            }
            if (frac == 1.0f) {
                pb->frame = f1;
                WriteKeysForKeyIndex(out, pb, key);
                return;
            }
        } else {
            float time = pb->time;
            int last = pb->hdr->frames - 1;
            f0 = (int)(time / (float)(int)k);
            f1 = f0 + 1;
            if (time == (float)last && last % (int)k != 0) {
                pb->frame = f1;
                WriteKeysForKeyIndex(out, pb, key);
                return;
            }
            if (pb->hdr->frames / (int)k < f1)
                frac = (float)((int)time % (int)k) / (float)(pb->hdr->frames % (int)k);
            else
                frac = time / (float)(int)k - (float)f0;
            if (frac == 0.0f) {
                pb->frame = f0;
                WriteKeysForKeyIndex(out, pb, key);
                return;
            }
            if (frac == 1.0f) {
                pb->frame = f1;
                WriteKeysForKeyIndex(out, pb, key);
                return;
            }
        }
    }
    pb->frame = f0;
    WriteKeysForKeyIndex(out, pb, key);
    pb->frame = f1;
    tmp.t[0] = tmp.t[1] = tmp.t[2] = 0.0f;
    tmp.s[0] = tmp.s[1] = tmp.s[2] = 1.0f;
    tmp.r[0] = tmp.r[1] = tmp.r[2] = 0;
    WriteKeysForKeyIndex(&tmp, pb, key);
    float x0 = out->t[0], x1 = out->t[1], x2 = out->t[2];
    float x3 = out->s[0], x4 = out->s[1], x5 = out->s[2];
    float d0 = tmp.t[0] - x0, d1 = tmp.t[1] - x1, d2 = tmp.t[2] - x2;
    float d3 = tmp.s[0] - x3, d4 = tmp.s[1] - x4, d5 = tmp.s[2] - x5;
    d0 *= frac; d1 *= frac; d2 *= frac; d3 *= frac; d4 *= frac; d5 *= frac;
    out->t[0] = x0 + d0;
    out->t[1] = x1 + d1;
    out->t[2] = x2 + d2;
    out->s[0] = x3 + d3;
    out->s[1] = x4 + d4;
    out->s[2] = x5 + d5;
    l.from[0] = out->r[0];
    l.from[1] = out->r[1];
    l.from[2] = out->r[2];
    l.to[0] = tmp.r[0];
    l.to[1] = tmp.r[1];
    l.to[2] = tmp.r[2];
    ChooseShorterAngleTriple(&l);
    out->r[0] = (int)((float)l.from[0] + frac * (float)l.delta[0]);
    out->r[1] = (int)((float)l.from[1] + frac * (float)l.delta[1]);
    out->r[2] = (int)((float)l.from[2] + frac * (float)l.delta[2]);
}

/* @draft 0x0e0efc us BuildMatricesFromKeys
   WHAT IT DOES: Walks the node stream of an animation and stores each node's transform, built from
   the pose key of the same index (the record kind says which parts of the key apply), into the matrix
   array; -1 restarts from the identity, or the given base matrix when the mode is 1, mirrored in x
   when the mirror flag is 1.
   Remaining difference: 10 words, global-alloc's choice between two pairs of parameters: retail
   gives out s5 and keys s4, mode s7 and mirror s6; here they are swapped. Each pair has equal use
   counts and live lengths one insn apart (from the order of the parameter copies), so the priority
   tie goes the other way; the source shape that changes it is not found. */
extern "C" void BuildMatricesFromKeys(Matrix *out, Key *keys, AnimData *pb, int mirror, int mode, Matrix *base)
{
    const unsigned char *p;
    short id;

    PushTransformCall();
    if (mode == 1)
        LoadTransformCall(base);
    else
        SetIdentityTransform();
    if (mirror == 1)
        Scale(-1.0f, 1.0f, 1.0f);
    p = pb->nodes;
    while ((id = Read16(p)) != -2) {
        p += 2;
        if (id != -1) {
            AnimRec *rec = &pb->recs[id];
            Key *k = &keys[id];
            switch (rec->kind) {
            case 0:
                Scale(k->s[0], 1.0f, 1.0f);
                break;
            case 1:
                Scale(1.0f, k->s[1], 1.0f);
                break;
            case 2:
                Scale(1.0f, 1.0f, k->s[2]);
                break;
            case 3:
                Scale(k->s[0], k->s[1], k->s[2]);
                break;
            case 4:
                RotateX(k->r[0] * 6.28318548f * (1.0f / 65536.0f));
                break;
            case 5:
                RotateY(k->r[1] * 6.28318548f * (1.0f / 65536.0f));
                break;
            case 6:
                RotateZ(k->r[2] * 6.28318548f * (1.0f / 65536.0f));
                break;
            case 7:
                Translate(k->t[0], k->t[1], k->t[2]);
                RotateZ(k->r[2] * 6.28318548f * (1.0f / 65536.0f));
                RotateY(k->r[1] * 6.28318548f * (1.0f / 65536.0f));
                RotateX(k->r[0] * 6.28318548f * (1.0f / 65536.0f));
                break;
            case 8:
                Translate(k->t[0], 0.0f, 0.0f);
                break;
            case 9:
                Translate(0.0f, k->t[1], 0.0f);
                break;
            case 10:
                Translate(0.0f, 0.0f, k->t[2]);
                break;
            case 11:
                Translate(k->t[0], k->t[1], k->t[2]);
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                break;
            }
            StoreTransformCall(&out[id]);
        } else {
            if (mode == 1)
                LoadTransformCall(base);
            else
                SetIdentityTransform();
            if (mirror == 1)
                Scale(-1.0f, 1.0f, 1.0f);
        }
    }
    PopTransformCall();
}

/* @implements 0x0e1254 us BuildMatricesFromKeysMirrored
   WHAT IT DOES: Calls the routine at 0x0e0efc with flag 1 and zeros for the last two. */
extern "C" void BuildMatricesFromKeysMirrored(Matrix *a, Key *b, AnimData *c)
{
    BuildMatricesFromKeys(a, b, c, 1, 0, 0);
}

/* @implements 0x0e1278 us BuildMatricesFromKeysPlain
   WHAT IT DOES: Calls the routine at 0x0e0efc with zeros for the last three. */
extern "C" void BuildMatricesFromKeysPlain(Matrix *a, Key *b, AnimData *c)
{
    BuildMatricesFromKeys(a, b, c, 0, 0, 0);
}

/* @implements 0x0e129c us BuildMatricesFromKeysOnBase
   WHAT IT DOES: Calls the routine at 0x0e0efc with the fourth argument zero, flag 1 and the fifth passed on. */
extern "C" void BuildMatricesFromKeysOnBase(Matrix *a, Key *b, AnimData *c, Matrix *d)
{
    BuildMatricesFromKeys(a, b, c, 0, 1, d);
}

/* @draft 0x0e12c0 us BuildKeyMatrices
   WHAT IT DOES: Walks the node stream of an animation and stores, for every node with its own pose
   key, the transform built from that key (translation, rotations about z, y and x, then scale) into
   the matrix slot of the key; -1 restarts from the identity, or from the given base matrix when the
   mode is 1.
   Remaining difference: frame and every saved register. The second loop pass (rerun) hoists the
   constants -2 (loop test) and 1 (mode test) into saved registers here (insns "life 1, savings 1",
   moved in pass 2, "not desirable" in pass 1), which pushes out and keys onto the stack; retail
   hoists only -1, so its loop as seen by loop.c's threshold test must be larger.
   2026-11-16 cycle (loop dump): pass 1 counts 67 real insns, moves -1 and both float constants (5
   insns) and calls li 1 / li -2 (life 1, savings 1) not desirable; pass 2 counts 62 and moves them. So
   the threshold is 62..66 and retail's loop must count at least 63..67 real insns after pass 1 (one to
   five more than here, before combine). Read16 is shared with exact functions and was left alone;
   no change made. */
extern "C" void BuildKeyMatrices(Matrix *out, Key *keys, AnimData *pb, int mode, Matrix *base)
{
    const unsigned char *p;
    short id;

    PushTransformCall();
    if (mode == 1)
        LoadTransformCall(base);
    else
        SetIdentityTransform();
    p = pb->nodes;
    while ((id = Read16(p)) != -2) {
        p += 2;
        if (id != -1) {
            AnimRec *rec = &pb->recs[id];
            if (rec->parent == -1) {
                unsigned char n = rec->key;
                Key *k = &keys[n];
                Matrix *m = &out[n];
                Translate(k->t[0], k->t[1], k->t[2]);
                RotateZ(k->r[2] * 6.28318548f * (1.0f / 65536.0f));
                RotateY(k->r[1] * 6.28318548f * (1.0f / 65536.0f));
                RotateX(k->r[0] * 6.28318548f * (1.0f / 65536.0f));
                Scale(k->s[0], k->s[1], k->s[2]);
                StoreTransformCall(m);
            }
        } else {
            if (mode == 1)
                LoadTransformCall(base);
            else
                SetIdentityTransform();
        }
    }
    PopTransformCall();
}

/* @implements 0x0e1498 us BuildKeyMatricesPlain
   WHAT IT DOES: Calls the routine at 0x0e12c0 with zeros for the last two arguments. */
extern "C" void BuildKeyMatricesPlain(Matrix *a, Key *b, AnimData *c)
{
    BuildKeyMatrices(a, b, c, 0, 0);
}

/* @implements 0x0e14b8 us BuildKeyMatricesOnBase
   WHAT IT DOES: Calls the routine at 0x0e12c0 with flag 1 and the fifth argument passed on. */
extern "C" void BuildKeyMatricesOnBase(Matrix *a, Key *b, AnimData *c, Matrix *d)
{
    BuildKeyMatrices(a, b, c, 1, d);
}
