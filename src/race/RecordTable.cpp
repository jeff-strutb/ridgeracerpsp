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

/* The two record readers (EventData.cpp) only read; retail has them earlier in the same object, so
   its callers know it. */
extern "C" unsigned char *GetRecordDataDivided(AnimData *pb, int frame, int idx) __attribute__((pure));
extern "C" unsigned char *GetRecordData(AnimData *pb, unsigned int frame, int idx) __attribute__((pure));
extern "C" void BuildDividedFrameKeys(void *a, AnimData *pb, AnimData *pos);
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

extern "C" void WriteKeyWithTranslationAnim(Key *k, AnimData *pb, AnimData *pos, int i);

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
    unsigned short f0 = l->from[0], t0 = l->to[0];
    unsigned short f1 = l->from[1], t1 = l->to[1];
    unsigned short f2 = l->from[2], t2 = l->to[2];
    unsigned short d0 = t0 - f0;
    unsigned short d1 = t1 - f1;
    unsigned short d2 = t2 - f2;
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
   HOW: two copies of the block, each with its difference taken; the half turn is a plain integer
   step for x and z (retail has it as an immediate there) and a 16-bit constant only for y.
   WAITS: no
   entry: a = the block, from and to set; exit: to, delta and dist set.
   Remaining difference: 66 words (size equal), one register: retail reads the second copy through a0
   and frees it for the new y, here every read goes through the copy of a0 and one more temporary is
   used. Cause not found. */
extern "C" void ChooseShorterAngleTriple(AngLerp *a)
{
    AngLerp l0 = *a;
    AngLerp l1 = *a;

    Diff(&l0);
    int y = -0x8000 - l1.to[1];
    int x = l1.to[0] - 0x8000;
    int z = l1.to[2] - 0x8000;
    l1.to[0] = x;
    l1.to[1] = y;
    l1.to[2] = z;
    Diff(&l1);
    if (l0.dist < l1.dist)
        *a = l0;
    else
        *a = l1;
}

/* @implements 0x0dc0d0 us BlendNodesAtFrame
   WHAT IT DOES: Walks the node stream of one animation and stores each node's transform blended
   towards a second animation by t: scales (kind 3), packed rotations (kind 7, the shorter way
   round) and translations (kind 11) are interpolated, the single-byte kinds are taken from the
   first animation alone.
   HOW: the same node walk as 0x0db864; the first animation's data comes through the divided-frame
   reader, the second's straight from its current frame. The three angle unions belong to their own cases: they are never set at the source level, the
   compiler clears them at entry because only halves of them are written.
   WAITS: no
   entry: from, to = the animations, out = matrix array, t = blend (0 to 1); exit: out filled.
   Retail blends y (translation and scale) from x: y0 + (y1 - x0) * t, kept here as written. */
extern "C" void BlendNodesAtFrame(AnimData *from, AnimData *to, Matrix *out, float t)
{
    AngLerp l;
    float x0, y0, z0, x1, y1, z1;
    unsigned short rx, ry, rz;
    const unsigned char *p;
    short id;

    PushTransformCall();
    SetIdentityTransform();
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
                    Bytes4 x0b;
                    LOAD4(x0b, d);
                    x0 = x0b.f;
                    d += 4;
                    Bytes4 y0b;
                    LOAD4(y0b, d);
                    y0 = y0b.f;
                    d += 4;
                    Bytes4 z0b;
                    LOAD4(z0b, d);
                    z0 = z0b.f;
                    Bytes4 x1b;
                    LOAD4(x1b, e);
                    x1 = x1b.f;
                    e += 4;
                    Bytes4 y1b;
                    LOAD4(y1b, e);
                    y1 = y1b.f;
                    e += 4;
                    Bytes4 z1b;
                    LOAD4(z1b, e);
                    z1 = z1b.f;
                    Scale(x0 + (x1 - x0) * t, y0 + (y1 - x0) * t, z0 + (z1 - z0) * t);
                    break;
                }
                case 4: {
                    Bytes2 ax;
                    ax.b[0] = d[0];
                    ax.b[1] = d[1];
                    rx = ax.v;
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 5: {
                    Bytes2 ay;
                    ay.b[0] = d[0];
                    ay.b[1] = d[1];
                    rx = ay.v;
                    RotateY(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 6: {
                    Bytes2 az;
                    az.b[0] = d[0];
                    az.b[1] = d[1];
                    rx = az.v;
                    RotateZ(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 7: {
                    UnpackAngles(from, d, &l.from[0], &l.from[1], &l.from[2]);
                    UnpackAngles(to, e, &l.to[0], &l.to[1], &l.to[2]);
                    ChooseShorterAngleTriple(&l);
                    rx = (unsigned int)((float)l.from[0] + t * (float)l.delta[0]);
                    ry = (unsigned int)((float)l.from[1] + t * (float)l.delta[1]);
                    rz = (unsigned int)((float)l.from[2] + t * (float)l.delta[2]);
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
                    Bytes4 x0b;
                    LOAD4(x0b, d);
                    x0 = x0b.f;
                    d += 4;
                    Bytes4 y0b;
                    LOAD4(y0b, d);
                    y0 = y0b.f;
                    d += 4;
                    Bytes4 z0b;
                    LOAD4(z0b, d);
                    z0 = z0b.f;
                    Bytes4 x1b;
                    LOAD4(x1b, e);
                    x1 = x1b.f;
                    e += 4;
                    Bytes4 y1b;
                    LOAD4(y1b, e);
                    y1 = y1b.f;
                    e += 4;
                    Bytes4 z1b;
                    LOAD4(z1b, e);
                    z1 = z1b.f;
                    Translate(x0 + (x1 - x0) * t, y0 + (y1 - x0) * t, z0 + (z1 - z0) * t);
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

/* @implements 0x0dcc00 us BlendNodesWithTranslationAnim
   WHAT IT DOES: The 0x0dc0d0 blend with both animations read through the divided-frame reader
   (a node missing from either is skipped), and a third animation supplying the translation of
   kind 7 nodes.
   HOW: as 0x0dc0d0; the third animation's data is read at its current frame and is not tested.
   WAITS: no
   entry: from, to, pos = the animations, out = matrix array, blend (0 to 1); exit: out filled.
   Retail blends y (translation and scale) from x: y0 + (y1 - x0) * t, kept here as written. */
extern "C" void BlendNodesWithTranslationAnim(AnimData *from, AnimData *to, AnimData *pos, Matrix *out,
                                              float blend)
{
    AngLerp l;
    float x0, y0, z0, x1, y1, z1;
    unsigned short rx, ry, rz;
    const unsigned char *p;
    short id;

    PushTransformCall();
    SetIdentityTransform();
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
                    Bytes4 x0b;
                    LOAD4(x0b, d);
                    x0 = x0b.f;
                    d += 4;
                    Bytes4 y0b;
                    LOAD4(y0b, d);
                    y0 = y0b.f;
                    d += 4;
                    Bytes4 z0b;
                    LOAD4(z0b, d);
                    z0 = z0b.f;
                    Bytes4 x1b;
                    LOAD4(x1b, e);
                    x1 = x1b.f;
                    e += 4;
                    Bytes4 y1b;
                    LOAD4(y1b, e);
                    y1 = y1b.f;
                    e += 4;
                    Bytes4 z1b;
                    LOAD4(z1b, e);
                    z1 = z1b.f;
                    Scale(x0 + (x1 - x0) * blend, y0 + (y1 - x0) * blend, z0 + (z1 - z0) * blend);
                    break;
                }
                case 4: {
                    Bytes2 ax;
                    ax.b[0] = d[0];
                    ax.b[1] = d[1];
                    rx = ax.v;
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 5: {
                    Bytes2 ay;
                    ay.b[0] = d[0];
                    ay.b[1] = d[1];
                    rx = ay.v;
                    RotateY(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 6: {
                    Bytes2 az;
                    az.b[0] = d[0];
                    az.b[1] = d[1];
                    rx = az.v;
                    RotateZ(rx * 6.28318548f * (1.0f / 65536.0f));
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
                    rx = (unsigned int)((float)l.from[0] + blend * (float)l.delta[0]);
                    ry = (unsigned int)((float)l.from[1] + blend * (float)l.delta[1]);
                    rz = (unsigned int)((float)l.from[2] + blend * (float)l.delta[2]);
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
                    Bytes4 x0b;
                    LOAD4(x0b, d);
                    x0 = x0b.f;
                    d += 4;
                    Bytes4 y0b;
                    LOAD4(y0b, d);
                    y0 = y0b.f;
                    d += 4;
                    Bytes4 z0b;
                    LOAD4(z0b, d);
                    z0 = z0b.f;
                    Bytes4 x1b;
                    LOAD4(x1b, e);
                    x1 = x1b.f;
                    e += 4;
                    Bytes4 y1b;
                    LOAD4(y1b, e);
                    y1 = y1b.f;
                    e += 4;
                    Bytes4 z1b;
                    LOAD4(z1b, e);
                    z1 = z1b.f;
                    Translate(x0 + (x1 - x0) * blend, y0 + (y1 - x0) * blend, z0 + (z1 - z0) * blend);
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
   Remaining difference: 6 words, one register: z0 is $f3 in retail and $f0 here (both blends); retail
   leaves $f0 free for all three first values. Cause not found. */
extern "C" void BlendNodesByNodeWeight(AnimData *from, AnimData *to, AnimData *pos, Matrix *out,
                                       const float *weights)
{
    AngLerp l;
    float x0, y0, z0, x1, y1, z1;
    unsigned short rx, ry, rz;
    const unsigned char *p;
    short id;

    PushTransformCall();
    SetIdentityTransform();
    p = from->nodes;
    while ((id = Read16(p)) != -2) {
        p += 2;
        if (id != -1) {
            unsigned char *d = GetRecordDataDivided(from, from->frame, id);
            unsigned char *e;
            if (d && (e = GetRecordDataDivided(to, to->frame, id)) != 0) {
                unsigned char *m = GetRecordData(pos, pos->frame, id);
                float weight = weights[id];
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
                    Bytes4 x0b;
                    LOAD4(x0b, d);
                    x0 = x0b.f;
                    d += 4;
                    Bytes4 y0b;
                    LOAD4(y0b, d);
                    y0 = y0b.f;
                    d += 4;
                    Bytes4 z0b;
                    LOAD4(z0b, d);
                    z0 = z0b.f;
                    Bytes4 x1b;
                    LOAD4(x1b, e);
                    x1 = x1b.f;
                    e += 4;
                    Bytes4 y1b;
                    LOAD4(y1b, e);
                    y1 = y1b.f;
                    e += 4;
                    Bytes4 z1b;
                    LOAD4(z1b, e);
                    z1 = z1b.f;
                    Scale(x0 + (x1 - x0) * weight, y0 + (y1 - x0) * weight, z0 + (z1 - z0) * weight);
                    break;
                }
                case 4: {
                    Bytes2 ax;
                    ax.b[0] = d[0];
                    ax.b[1] = d[1];
                    rx = ax.v;
                    RotateX(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 5: {
                    Bytes2 ay;
                    ay.b[0] = d[0];
                    ay.b[1] = d[1];
                    rx = ay.v;
                    RotateY(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 6: {
                    Bytes2 az;
                    az.b[0] = d[0];
                    az.b[1] = d[1];
                    rx = az.v;
                    RotateZ(rx * 6.28318548f * (1.0f / 65536.0f));
                    break;
                }
                case 7: {
                    Bytes4 tx, ty, tz;
                    LOAD4(tx, m);
                    m += 4;
                    LOAD4(ty, m);
                    m += 4;
                    LOAD4(tz, m);
                    Translate(tx.f, ty.f, tz.f);
                    UnpackAngles(from, d, &l.from[0], &l.from[1], &l.from[2]);
                    UnpackAngles(to, e, &l.to[0], &l.to[1], &l.to[2]);
                    ChooseShorterAngleTriple(&l);
                    rx = (unsigned int)((float)l.from[0] + weight * (float)l.delta[0]);
                    ry = (unsigned int)((float)l.from[1] + weight * (float)l.delta[1]);
                    rz = (unsigned int)((float)l.from[2] + weight * (float)l.delta[2]);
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
                    Bytes4 x0b;
                    LOAD4(x0b, d);
                    x0 = x0b.f;
                    d += 4;
                    Bytes4 y0b;
                    LOAD4(y0b, d);
                    y0 = y0b.f;
                    d += 4;
                    Bytes4 z0b;
                    LOAD4(z0b, d);
                    z0 = z0b.f;
                    Bytes4 x1b;
                    LOAD4(x1b, e);
                    x1 = x1b.f;
                    e += 4;
                    Bytes4 y1b;
                    LOAD4(y1b, e);
                    y1 = y1b.f;
                    e += 4;
                    Bytes4 z1b;
                    LOAD4(z1b, e);
                    z1 = z1b.f;
                    Translate(x0 + (x1 - x0) * weight, y0 + (y1 - x0) * weight, z0 + (z1 - z0) * weight);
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

/* @draft 0x0de508 us BuildDividedFrameKeys
   WHAT IT DOES: Builds the pose key of every record of an animation at its current whole frame: the
   same as WriteKeyWithTranslationAnim for each record, with the record data fetched through the
   divided-frame reader (0x0db0d0) and the translation of a kind 7 record taken from the second
   animation (may be null).
   HOW: a loop over the records, with every case holding its own byte-assembled union. The first
   record address is held as an integer: retail's test of it has no pointer weight, which puts the
   unions of the no-data path first in the register order. The cases that
   end by setting a third component (z of the scale or of the translation) share one store: retail
   carries that value to the store in an FP register, and stores every other component as an integer.
   WAITS: no
   entry: keys, pb, pos (second animation or null); exit: keys filled.
   Remaining difference: 73 words (size equal). The stack copies of the unions reload into other
   registers in kinds 7, 10 and 11 (retail stores each component after it has loaded the next union);
   three pairs are the third component's order, as in 0x0dedd0. */
extern "C" void BuildDividedFrameKeys(void *a, AnimData *pb, AnimData *pos)
{
    Key *keys = (Key *)a;
    int i;
    unsigned short rx;

    for (i = 0; i < pb->hdr->count; i++) {
        int d = (int)GetRecordDataDivided(pb, pb->frame, i);
        unsigned char *d2 = 0;
        if (pos)
            d2 = GetRecordData(pos, pos->frame, i);
        Key *k = &keys[i];
        AnimRec *rec = &pb->recs[i];
        float third;

        k->t[0] = k->t[1] = k->t[2] = 0.0f;
        k->r[0] = k->r[1] = k->r[2] = 0;
        k->s[0] = k->s[1] = k->s[2] = 1.0f;
        if (d) {
            switch (rec->kind) {
            case 0: {
                Bytes4 u;
                LOAD4(u, (unsigned char *)d);
                k->s[0] = u.f;
                break;
            }
            case 1: {
                Bytes4 u;
                LOAD4(u, (unsigned char *)d);
                k->s[1] = u.f;
                break;
            }
            case 2: {
                Bytes4 u;
                LOAD4(u, (unsigned char *)d);
                third = u.f;
                goto scaleZ;
            }
            case 3: {
                Bytes4 x;
                LOAD4(x, (unsigned char *)d);
                k->s[0] = x.f;
                d += 4;
                Bytes4 y;
                LOAD4(y, (unsigned char *)d);
                k->s[1] = y.f;
                d += 4;
                Bytes4 z;
                LOAD4(z, (unsigned char *)d);
                third = z.f;
            scaleZ:
                k->s[2] = third;
                break;
            }
            case 4: {
                Bytes2 ax;
                ax.b[0] = ((unsigned char *)d)[0];
                ax.b[1] = ((unsigned char *)d)[1];
                rx = ax.v;
                k->r[0] = rx;
                break;
            }
            case 5: {
                Bytes2 ay;
                ay.b[0] = ((unsigned char *)d)[0];
                ay.b[1] = ((unsigned char *)d)[1];
                rx = ay.v;
                k->r[1] = rx;
                break;
            }
            case 6: {
                Bytes2 az;
                az.b[0] = ((unsigned char *)d)[0];
                az.b[1] = ((unsigned char *)d)[1];
                rx = az.v;
                k->r[2] = rx;
                break;
            }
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
                UnpackAngles(pb, (unsigned char *)d, (unsigned short *)&k->r[0], (unsigned short *)&k->r[1],
                             (unsigned short *)&k->r[2]);
                break;
            case 8: {
                Bytes4 u;
                LOAD4(u, (unsigned char *)d);
                k->t[0] = u.f;
                break;
            }
            case 9: {
                Bytes4 u;
                LOAD4(u, (unsigned char *)d);
                k->t[1] = u.f;
                break;
            }
            case 10: {
                Bytes4 u;
                LOAD4(u, (unsigned char *)d);
                third = u.f;
                goto moveZ;
            }
            case 11: {
                Bytes4 x;
                LOAD4(x, (unsigned char *)d);
                k->t[0] = x.f;
                d += 4;
                Bytes4 y;
                LOAD4(y, (unsigned char *)d);
                k->t[1] = y.f;
                d += 4;
                Bytes4 z;
                LOAD4(z, (unsigned char *)d);
                third = z.f;
            moveZ:
                k->t[2] = third;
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
            third = z.f;
            goto moveZ;
        }
    }
}

/* @draft 0x0dedd0 us WriteKeyWithTranslationAnim
   WHAT IT DOES: Like WriteKeyFromRecord (0x0df538), but also takes a second animation (the one
   that supplies translations): for a kind 7 record the translation is read from the second
   animation's frame data, whether or not the first has data for the record.
   HOW: reads both animations' record data at their current frames; the key is reset (no translation,
   unit scale, zero angles) on both paths; with no data in the first only the kind 7 translation is
   read, else the kind selects the part of the key as in WriteKeyFromRecord. The cases that end by
   setting a third component share one store, as in BuildDividedFrameKeys.
   WAITS: no
   entry: k = output key, pb = animation, pos = the second animation (may be null), i = record;
   exit: k written.
   Remaining difference: 6 words, three pairs: where a third component is stored, the or of byte 1 comes
   one place before the load of byte 3. Probable cause: in retail the store is in the same block, so
   the load has one dependent more and goes first; no source found that gives that and the FP register. */
extern "C" void WriteKeyWithTranslationAnim(Key *k, AnimData *pb, AnimData *pos, int i)
{
    float third;
    unsigned short rx;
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
            Bytes4 x, y, z;
            LOAD4(x, d2);
            k->t[0] = x.f;
            d2 += 4;
            LOAD4(y, d2);
            k->t[1] = y.f;
            d2 += 4;
            LOAD4(z, d2);
            third = z.f;
            goto moveZ;
        }
        return;
    }
    k->t[0] = k->t[1] = k->t[2] = 0.0f;
    k->r[0] = k->r[1] = k->r[2] = 0;
    k->s[0] = k->s[1] = k->s[2] = 1.0f;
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
        third = u.f;
        goto scaleZ;
    }
    case 3: {
        Bytes4 x, y, z;
        LOAD4(x, d);
        k->s[0] = x.f;
        d += 4;
        LOAD4(y, d);
        k->s[1] = y.f;
        d += 4;
        LOAD4(z, d);
        third = z.f;
    scaleZ:
        k->s[2] = third;
        break;
    }
    case 4: {
        Bytes2 u;
        u.b[0] = d[0];
        u.b[1] = d[1];
        rx = u.v;
        k->r[0] = rx;
        break;
    }
    case 5: {
        Bytes2 u;
        u.b[0] = d[0];
        u.b[1] = d[1];
        rx = u.v;
        k->r[1] = rx;
        break;
    }
    case 6: {
        Bytes2 u;
        u.b[0] = d[0];
        u.b[1] = d[1];
        rx = u.v;
        k->r[2] = rx;
        break;
    }
    case 7:
        if (d2) {
            Bytes4 x, y, z;
            LOAD4(x, d2);
            k->t[0] = x.f;
            d2 += 4;
            LOAD4(y, d2);
            k->t[1] = y.f;
            d2 += 4;
            LOAD4(z, d2);
            k->t[2] = z.f;
        }
        UnpackAngles(pb, d, (unsigned short *)&k->r[0], (unsigned short *)&k->r[1], (unsigned short *)&k->r[2]);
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
        third = u.f;
        goto moveZ;
    }
    case 11: {
        Bytes4 x, y, z;
        LOAD4(x, d);
        k->t[0] = x.f;
        d += 4;
        LOAD4(y, d);
        k->t[1] = y.f;
        d += 4;
        LOAD4(z, d);
        third = z.f;
    moveZ:
        k->t[2] = third;
        break;
    }
    }
}

/* The upper 16 bytes of a pose key, which BuildKeysAtTime reads through a pointer of their own. */
struct rec03KeyUpper {
    float sy, sz;           /* +0: key +16 */
    short r[3];             /* +8: key +24 */
    unsigned short pad;
};

/* The signed 16-bit value of an angle (a full turn is 65536) in radians. */
static inline float rec03Radians(int a)
{
    unsigned short u = a;
    short s = u;

    return s * 6.28318548f * (1.0f / 65536.0f);
}

/* The node index at p, as the unsigned halfword the stream holds. */
static inline unsigned short rec03ReadNode(const unsigned char *p)
{
    int v = p[0] | (p[1] << 8);

    return v;
}

/* @draft 0x0df538 us WriteKeyFromRecord
   WHAT IT DOES: Writes one record's frame data into its pose key: the record kind says which part
   of the key the data holds (a scale, an angle, the packed angles or a translation); with no data
   the key is reset to no translation, unit scale and zero angles.
   HOW: a switch over the kind; floats are put together from four bytes. The cases that end by setting
   a third component (z of the scale or of the translation) share one store: retail carries that value
   to the store in an FP register, and stores every other component as an integer. The record address
   is held as an integer: retail's test of it has no pointer weight, which gives the key register s2.
   WAITS: no
   entry: k = output key, pb = animation, i = record; exit: k written.
   Remaining difference: 23 words. 8 are the third component's order, as in 0x0dedd0; 15 are v0 and v1
   swapped in kinds 4 to 6, which a function-scope unsigned short between the bytes and the key cured
   in 0x0dedd0 (not tried here). */
extern "C" void WriteKeyFromRecord(Key *k, AnimData *pb, int i)
{
    float third;
    int d = (int)GetRecordData(pb, pb->frame, i);
    AnimRec *rec = &pb->recs[i];

    if (d) {
        switch (rec->kind) {
        case 0: {
            Bytes4 u;
            LOAD4(u, (unsigned char *)d);
            k->s[0] = u.f;
            break;
        }
        case 1: {
            Bytes4 u;
            LOAD4(u, (unsigned char *)d);
            k->s[1] = u.f;
            break;
        }
        case 2: {
            Bytes4 u;
            LOAD4(u, (unsigned char *)d);
            third = u.f;
            goto scaleZ;
        }
        case 3: {
            Bytes4 x, y, z;
            LOAD4(x, (unsigned char *)d);
            k->s[0] = x.f;
            d += 4;
            LOAD4(y, (unsigned char *)d);
            k->s[1] = y.f;
            d += 4;
            LOAD4(z, (unsigned char *)d);
            third = z.f;
        scaleZ:
            k->s[2] = third;
            break;
        }
        case 4:
            k->r[0] = Read16((unsigned char *)d);
            break;
        case 5:
            k->r[1] = Read16((unsigned char *)d);
            break;
        case 6:
            k->r[2] = Read16((unsigned char *)d);
            break;
        case 7:
            UnpackAngles(pb, (unsigned char *)d, (unsigned short *)&k->r[0], (unsigned short *)&k->r[1], (unsigned short *)&k->r[2]);
            break;
        case 8: {
            Bytes4 u;
            LOAD4(u, (unsigned char *)d);
            k->t[0] = u.f;
            break;
        }
        case 9: {
            Bytes4 u;
            LOAD4(u, (unsigned char *)d);
            k->t[1] = u.f;
            break;
        }
        case 10: {
            Bytes4 u;
            LOAD4(u, (unsigned char *)d);
            third = u.f;
            goto moveZ;
        }
        case 11: {
            Bytes4 x, y, z;
            LOAD4(x, (unsigned char *)d);
            k->t[0] = x.f;
            d += 4;
            LOAD4(y, (unsigned char *)d);
            k->t[1] = y.f;
            d += 4;
            LOAD4(z, (unsigned char *)d);
            third = z.f;
        moveZ:
            k->t[2] = third;
            break;
        }
        }
    } else {
        k->t[0] = k->t[1] = k->t[2] = 0.0f;
        k->s[0] = k->s[1] = k->s[2] = 1.0f;
        k->r[0] = k->r[1] = k->r[2] = 0;
    }
}

/* @implements 0x0dfa88 us WriteKeysForKeyIndex
   WHAT IT DOES: Calls the routine at 0x0df538 for each record of the animation whose key byte equals the
   given key.
   HOW: the callee takes three arguments; the key byte is only compared (retail loads it into a3, the
   first register the three arguments leave free).
   WAITS: no
   entry: self = output key, pb = animation, key = key index; exit: self written. */
extern "C" void WriteKeysForKeyIndex(Key *self, AnimData *pb, int key)
{
    for (int i = 0; i < pb->hdr->count; i++) {
        AnimRec *rec = &pb->recs[i];
        if (rec->key == key)
            WriteKeyFromRecord(self, pb, i);
    }
}

/* @implements 0x0dfb1c us BuildKeysWithTranslationAnim
   WHAT IT DOES: Calls the routine at 0x0dedd0 for each record of the animation with that record's pose
   key. */
extern "C" void BuildKeysWithTranslationAnim(Key *keys, AnimData *pb, AnimData *pos)
{
    for (int i = 0; i < pb->hdr->count; i++)
        WriteKeyWithTranslationAnim(&keys[i], pb, pos, i);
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

/* @implements 0x0dfba8 us EvalHermite
   WHAT IT DOES: Evaluates a Hermite spline through n keys at frame t: finds the span whose end key
   is at or after t and blends its two values and tangents with the cubic Hermite weights.
   HOW: an inline search that returns i - 1 from both exits gives the separate register for j; the
   second key's value is read into a local before the sum. */
extern "C" float EvalHermite(HKey *e, int n, float t)
{
    int j = FindKeySpan(e, n, t);

    if (j == -1)
        return 0.0f;
    {
        HKey *a = &e[j];
        HKey *b = a + 1;
        float s = (t - (float)a->time) / (float)(b->time - a->time);
        float end = b->v;
        return (1.0f - s) * (1.0f - s) * (1.0f + 2.0f * s) * a->v + (3.0f - 2.0f * s) * s * s * end +
               (1.0f - s) * (1.0f - s) * s * a->tan + s * s * (s - 1.0f) * b->tan;
    }
}

/* @implements 0x0dfca4 us EvalHermiteAngle
   WHAT IT DOES: The same spline evaluation for an angle key track, returning the result converted from
   radians to a 16-bit angle.
   HOW: as 0x0dfba8, through the same inline span search; the zero for no keys is the other arm of
   the test, not a start value.
   WAITS: no
   entry: e, n = the keys, t = frame; exit: the angle (65536 to a turn). */
extern "C" short EvalHermiteAngle(HKey *e, int n, float t)
{
    int j = FindKeySpan(e, n, t);
    short r;

    if (j != -1) {
        HKey *a = &e[j];
        HKey *b = a + 1;
        float s = (t - (float)a->time) / (float)(b->time - a->time);
        float end = b->v;
        r = (short)(int)(((1.0f - s) * (1.0f - s) * (1.0f + 2.0f * s) * a->v +
                          (3.0f - 2.0f * s) * s * s * end + (1.0f - s) * (1.0f - s) * s * a->tan +
                          s * s * (s - 1.0f) * b->tan) * 65536.0f / 6.28318548f);
    } else {
        r = 0;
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
   HOW: the second frame's keys go to a local array of 500; its upper half (scale y and z, the angles)
   is read through a second pointer, as retail does.
   WAITS: no
   entry: keys, pb, pos = the animation that supplies translations (may be null); exit: keys filled.
   Remaining difference: 84 words, 12 bytes short. Retail keeps the first frame in two registers (v1
   for the frame store, a2 for the join), so its two fraction-1 tails are not merged; the lerp loads
   the second key's floats before the first's. Causes not found. */
extern "C" void BuildKeysAtTime(Key *keys, AnimData *pb, AnimData *pos)
{
    Key tmp[500];
    AngLerp l;
    int f0, f1;
    float frac;
    int i;

    if (pb->hdr->flags & 0x100) {
        BuildKeysFromSplines(keys, pb, pos);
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
                    BuildKeysWithTranslationAnim(keys, pb, pos);
                    return;
                }
                if (frac == 1.0f) {
                    pb->frame = f1;
                    BuildKeysWithTranslationAnim(keys, pb, pos);
                    return;
                }
            } else {
                pb->frame = (unsigned int)time;
                BuildDividedFrameKeys(keys, pb, pos);
                return;
            }
        } else {
            int last = pb->hdr->frames - 1;
            f0 = (int)(time / (float)(int)k);
            f1 = f0 + 1;
            if (time == (float)last && last % (int)k != 0) {
                pb->frame = f1;
                BuildKeysWithTranslationAnim(keys, pb, pos);
                return;
            }
            if (pb->hdr->frames / (int)k < f1)
                frac = (float)((int)time % (int)k) / (float)(pb->hdr->frames % (int)k);
            else
                frac = time / (float)(int)k - (float)f0;
            if (frac == 0.0f) {
                pb->frame = f0;
                BuildKeysWithTranslationAnim(keys, pb, pos);
                return;
            }
            if (frac == 1.0f) {
                pb->frame = f1;
                BuildKeysWithTranslationAnim(keys, pb, pos);
                return;
            }
        }
    }
    pb->frame = f0;
    BuildKeysWithTranslationAnim(keys, pb, pos);
    pb->frame = f1;
    BuildKeysWithTranslationAnim(tmp, pb, pos);
    for (i = 0; i < pb->hdr->count; i++) {
        Key *a = &keys[i];
        Key *c = &tmp[i];
        rec03KeyUpper *u = (rec03KeyUpper *)&c->s[1];
        float x0, x1, x2, x3, x4, x5;
        float d0, d1, d2, d3, d4, d5;

        l.from[0] = a->r[0];
        l.from[1] = a->r[1];
        l.from[2] = a->r[2];
        x0 = a->t[0]; x1 = a->t[1]; x2 = a->t[2];
        x3 = a->s[0]; x4 = a->s[1]; x5 = a->s[2];
        d0 = c->t[0] - x0; d1 = c->t[1] - x1; d2 = c->t[2] - x2;
        d3 = c->s[0] - x3; d4 = u->sy - x4; d5 = u->sz - x5;
        l.to[0] = u->r[0];
        l.to[1] = u->r[1];
        l.to[2] = u->r[2];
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
   HOW: the locals stand in retail's stack order (second key, angle block, the two frames, the
   fraction); the blend reads everything into locals before it stores, as the listing does. The
   fraction near the end divides by the remainder frames % k.
   WAITS: no
   entry: out = key, pb = animation, pos = the animation that supplies translations (may be null),
   idx = record; exit: out written.
   Remaining difference: 12 words: the lerp loads the second key's six floats before out's six, a
   scheduling tie. Reading them into d0..d5 first and subtracting after is worse (30 words). */
extern "C" void BuildKeyAtTime(Key *out, AnimData *pb, AnimData *pos, int idx)
{
    Key tmp;
    AngLerp l;
    int f0, f1;
    float frac;
    unsigned int k = pb->hdr->mode >> 28;

    if (!SplitTime(pb, &f0, &f1, &frac)) {
        float time = pb->time;
        if (k < 2) {
            f0 = (int)time;
            f1 = f0 + 1;
            frac = time - (float)f0;
            if (frac == 0.0f) {
                pb->frame = (unsigned int)time;
                WriteKeyWithTranslationAnim(out, pb, pos, idx);
                return;
            }
            if (frac == 1.0f) {
                pb->frame = f1;
                WriteKeyWithTranslationAnim(out, pb, pos, idx);
                return;
            }
        } else {
            int last = pb->hdr->frames - 1;
            f0 = (int)(time / (float)(int)k);
            f1 = f0 + 1;
            if (time == (float)last && last % (int)k != 0) {
                pb->frame = f1;
                WriteKeyWithTranslationAnim(out, pb, pos, idx);
                return;
            }
            if (pb->hdr->frames / (int)k < f1)
                frac = (float)((int)time % (int)k) / (float)(pb->hdr->frames % (int)k);
            else
                frac = time / (float)(int)k - (float)f0;
            if (frac == 0.0f) {
                pb->frame = f0;
                WriteKeyWithTranslationAnim(out, pb, pos, idx);
                return;
            }
            if (frac == 1.0f) {
                pb->frame = f1;
                WriteKeyWithTranslationAnim(out, pb, pos, idx);
                return;
            }
        }
    }
    pb->frame = f0;
    WriteKeyWithTranslationAnim(out, pb, pos, idx);
    pb->frame = f1;
    WriteKeyWithTranslationAnim(&tmp, pb, pos, idx);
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

/* @draft 0x0e0b08 us BuildKeysAtTimeForKey
   WHAT IT DOES: The 0x0e0778 blend for every record whose key byte equals the given key (through
   0x0dfa88): the key is reset to no translation, unit scale and zero angles, the two frames around
   the current time are found, the key is built at one frame when the fraction is 0 or 1, otherwise
   a second (reset) key is built at the second frame and blended into the first by the fraction, the
   angles the shorter way round.
   Remaining difference: 20 words (size equal), two places. (1) sched1 hoists the r[2] store
   (sh zero,28) above the 1.0 load; retail issues it after the s stores. (2) The lerp loads the
   second key's six floats before out's, as in 0x0e0778. Learned (2026-11-16): the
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

/* @implements 0x0e12c0 us BuildKeyMatrices
   WHAT IT DOES: Walks the node stream of an animation and stores, for every node with its own pose
   key, the transform built from that key (translation, rotations about z, y and x, then scale) into
   the matrix slot of the key; -1 restarts from the identity, or from the given base matrix when the
   mode is 1.
   HOW: the node index and the angles go through inline conversions, which make the loop longer as the
   loop pass counts it: -2 and 1 then stay inside the loop.
   WAITS: no
   entry: out = matrix array, keys, pb, mode (1 = start from base), base; exit: out filled. */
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
    while ((id = (short)rec03ReadNode(p)) != -2) {
        p += 2;
        if (id != -1) {
            AnimRec *rec = &pb->recs[id];
            if (rec->parent == -1) {
                unsigned char n = rec->key;
                Key *k = &keys[n];
                Matrix *m = &out[n];
                Translate(k->t[0], k->t[1], k->t[2]);
                RotateZ(rec03Radians(k->r[2]));
                RotateY(rec03Radians(k->r[1]));
                RotateX(rec03Radians(k->r[0]));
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
