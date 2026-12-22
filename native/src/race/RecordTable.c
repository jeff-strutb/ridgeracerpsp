/* The poses of an animation. The node stream is walked with the transform stack: each node adds its record's
 * scale, turn or move to the transform, which is stored as that node's matrix. The records' values come
 * straight from the frame data or from pose keys. */
#include "race/RecordTable.h"

#include <string.h>

#include "race/EventData.h"

enum {                          /* AnimRec.kind */
    KIND_SCALE_X, KIND_SCALE_Y, KIND_SCALE_Z, KIND_SCALE,
    KIND_TURN_X, KIND_TURN_Y, KIND_TURN_Z, KIND_TURN,
    KIND_MOVE_X, KIND_MOVE_Y, KIND_MOVE_Z, KIND_MOVE
    /* 12 to 15 add nothing */
};
enum { NODE_ROOT = -1, NODE_END = -2 };
enum { ANIM_SPLINES = 0x100 };  /* AnimHdr.flags */

/* ---- reading the data, which is not aligned ---- */

static uint16_t ReadHalf(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static float ReadFloat(const uint8_t *p)
{
    float f;

    memcpy(&f, p, 4);
    return f;
}

static Vec3 ReadVec3(const uint8_t *p)
{
    return v3_make(ReadFloat(p), ReadFloat(p + 4), ReadFloat(p + 8));
}

/* The three angles of a KIND_TURN record, in the format of its animation. */
static void ReadAngles(const AnimData *pb, const uint8_t *p, uint16_t *a)
{
    KeySequence seq = { .format = pb->hdr->mode };
    KeyCursor c = { .seq = &seq };
    int16_t x, y, z;

    UnpackAngles(&c, p, &x, &y, &z);
    a[0] = (uint16_t)x;
    a[1] = (uint16_t)y;
    a[2] = (uint16_t)z;
}

static float Radians(uint16_t a)
{
    return a * 6.28318548f * (1.0f / 65536.0f);
}

/* The matrices of pose keys take an angle as signed. */
static float SignedRadians(uint16_t a)
{
    return (int16_t)a * 6.28318548f * (1.0f / 65536.0f);
}

static void StartFrom(const Matrix *base)
{
    if (base)
        LoadTransform(base);
    else
        SetIdentityTransform();
}

/* ---- matrices from the frame data ---- */

/* Adds one record to the transform. move: the place that goes with a KIND_TURN record, or NULL. */
static void AddRecord(const AnimData *pb, const AnimRec *rec, const uint8_t *d, const uint8_t *move)
{
    uint16_t a[3];
    Vec3 v;

    switch (rec->kind) {
    case KIND_SCALE_X:
        Scale((float)d[0], 1.0f, 1.0f);
        break;
    case KIND_SCALE_Y:
        Scale(1.0f, (float)d[0], 1.0f);
        break;
    case KIND_SCALE_Z:
        Scale(1.0f, 1.0f, (float)d[0]);
        break;
    case KIND_SCALE:
        v = ReadVec3(d);
        Scale(v.x, v.y, v.z);
        break;
    case KIND_TURN_X:
        RotateX(Radians(ReadHalf(d)));
        break;
    case KIND_TURN_Y:
        RotateY(Radians(ReadHalf(d)));
        break;
    case KIND_TURN_Z:
        RotateZ(Radians(ReadHalf(d)));
        break;
    case KIND_TURN:
        if (move) {
            v = ReadVec3(move);
            Translate(v.x, v.y, v.z);
        }
        ReadAngles(pb, d, a);
        RotateZ(Radians(a[2]));
        RotateY(Radians(a[1]));
        RotateX(Radians(a[0]));
        break;
    case KIND_MOVE_X:
        Translate((float)d[0], 0.0f, 0.0f);
        break;
    case KIND_MOVE_Y:
        Translate(0.0f, (float)d[0], 0.0f);
        break;
    case KIND_MOVE_Z:
        Translate(0.0f, 0.0f, (float)d[0]);
        break;
    case KIND_MOVE:
        v = ReadVec3(d);
        Translate(v.x, v.y, v.z);
        break;
    }
}

/* @from 0x0db2c4 */
void BuildNodeMatrices(AnimData *pb, Matrix *out, int useBase, const Matrix *base)
{
    const uint8_t *p = pb->nodes;
    int16_t id;

    if (!useBase)
        base = NULL;
    PushTransform();
    StartFrom(base);
    for (; (id = (int16_t)ReadHalf(p)) != NODE_END; p += 2) {
        const uint8_t *d;

        if (id == NODE_ROOT) {
            StartFrom(base);
            continue;
        }
        d = GetRecordDataDivided(pb, pb->frame, id);
        if (d) {
            AddRecord(pb, &pb->recs[id], d, NULL);
            StoreTransform(&out[id]);
        }
    }
    PopTransform();
}

/* @from 0x0db824 */
void BuildNodeMatricesPlain(AnimData *a, Matrix *out)
{
    BuildNodeMatrices(a, out, 0, NULL);
}

/* @from 0x0db844
   The base is handed on but not asked for, so it has no effect; that is how the game has it. */
void BuildNodeMatricesOnBase(AnimData *a, Matrix *out, const Matrix *base)
{
    BuildNodeMatrices(a, out, 0, base);
}

/* @from 0x0db864 */
void BuildNodeMatricesWithTranslationAnim(AnimData *pb, AnimData *pos, Matrix *out)
{
    const uint8_t *p = pb->nodes;
    int16_t id;

    PushTransform();
    SetIdentityTransform();
    for (; (id = (int16_t)ReadHalf(p)) != NODE_END; p += 2) {
        const uint8_t *d;

        if (id == NODE_ROOT) {
            SetIdentityTransform();
            continue;
        }
        d = GetRecordDataDivided(pb, pb->frame, id);
        if (d) {
            AddRecord(pb, &pb->recs[id], d, GetRecordData(pos, (uint32_t)pos->frame, id));
            StoreTransform(&out[id]);
        }
    }
    PopTransform();
}

static float Square(float x)
{
    return x * x;
}

static void TakeDifference(AngleLerp *l)
{
    for (int i = 0; i < 3; i++)
        l->delta[i] = (int16_t)(l->to[i] - l->from[i]);
    l->dist = Square(l->delta[0]) + Square(l->delta[1]) + Square(l->delta[2]);
}

/* @from 0x0dbf04
   The same attitude has two sets of angles; this takes the one that is nearer to where the turn starts. */
void ChooseShorterAngleTriple(AngleLerp *a)
{
    AngleLerp same = *a, other = *a;

    TakeDifference(&same);
    other.to[0] = (uint16_t)(other.to[0] + 0x8000);
    other.to[1] = (uint16_t)(0x8000 - other.to[1]);
    other.to[2] = (uint16_t)(other.to[2] + 0x8000);
    TakeDifference(&other);
    *a = same.dist < other.dist ? same : other;
}

/* The angles a share t of the way from l->from to l->to. */
static void MixAngles(AngleLerp *l, float t, uint16_t *out)
{
    ChooseShorterAngleTriple(l);
    for (int i = 0; i < 3; i++)
        out[i] = (uint16_t)rr_f2i((float)l->from[i] + t * (float)l->delta[i]);
}

/* The original blends y from the first animation's x, and so does this. */
static Vec3 MixVec3(const uint8_t *d, const uint8_t *e, float t)
{
    Vec3 a = ReadVec3(d), b = ReadVec3(e);

    return v3_make(a.x + (b.x - a.x) * t, a.y + (b.y - a.x) * t, a.z + (b.z - a.z) * t);
}

/* Adds one record, blended from d to e where it has a whole vector or three angles; the others are the
   first animation's. */
static void AddMixedRecord(const AnimData *from, const AnimData *to, const AnimRec *rec, const uint8_t *d,
                           const uint8_t *e, const uint8_t *move, float t)
{
    AngleLerp l = { 0 };
    uint16_t a[3];
    Vec3 v;

    switch (rec->kind) {
    case KIND_SCALE:
        v = MixVec3(d, e, t);
        Scale(v.x, v.y, v.z);
        break;
    case KIND_TURN:
        if (move) {
            v = ReadVec3(move);
            Translate(v.x, v.y, v.z);
        }
        ReadAngles(from, d, l.from);
        ReadAngles(to, e, l.to);
        MixAngles(&l, t, a);
        RotateX(Radians(a[0]));
        RotateY(Radians(a[1]));
        RotateZ(Radians(a[2]));
        break;
    case KIND_MOVE:
        v = MixVec3(d, e, t);
        Translate(v.x, v.y, v.z);
        break;
    default:
        AddRecord(from, rec, d, NULL);
        break;
    }
}

/* @from 0x0dc0d0
   The second animation is read at its frame as it is, whatever its divider. */
void BlendNodesAtFrame(AnimData *from, AnimData *to, Matrix *out, float t)
{
    const uint8_t *p = from->nodes;
    int16_t id;

    PushTransform();
    SetIdentityTransform();
    for (; (id = (int16_t)ReadHalf(p)) != NODE_END; p += 2) {
        const uint8_t *d;

        if (id == NODE_ROOT) {
            SetIdentityTransform();
            continue;
        }
        d = GetRecordDataDivided(from, from->frame, id);
        if (d) {
            AddMixedRecord(from, to, &from->recs[id], d, GetRecordData(to, (uint32_t)to->frame, id), NULL, t);
            StoreTransform(&out[id]);
        }
    }
    PopTransform();
}

/* weights: one per node, or NULL for the same blend everywhere. */
static void BlendNodes(AnimData *from, AnimData *to, AnimData *pos, Matrix *out, const float *weights, float blend)
{
    const uint8_t *p = from->nodes;
    int16_t id;

    PushTransform();
    SetIdentityTransform();
    for (; (id = (int16_t)ReadHalf(p)) != NODE_END; p += 2) {
        const uint8_t *d, *e;

        if (id == NODE_ROOT) {
            SetIdentityTransform();
            continue;
        }
        d = GetRecordDataDivided(from, from->frame, id);
        e = d ? GetRecordDataDivided(to, to->frame, id) : NULL;
        if (e) {
            AddMixedRecord(from, to, &from->recs[id], d, e, GetRecordData(pos, (uint32_t)pos->frame, id),
                           weights ? weights[id] : blend);
            StoreTransform(&out[id]);
        }
    }
    PopTransform();
}

/* @from 0x0dcc00 */
void BlendNodesWithTranslationAnim(AnimData *from, AnimData *to, AnimData *pos, Matrix *out, float blend)
{
    BlendNodes(from, to, pos, out, NULL, blend);
}

/* @from 0x0dd880 */
void BlendNodesByNodeWeight(AnimData *from, AnimData *to, AnimData *pos, Matrix *out, const float *weights)
{
    BlendNodes(from, to, pos, out, weights, 0.0f);
}

/* ---- pose keys from the frame data ---- */

static void ResetKey(PoseKey *k)
{
    k->pos = v3_make(0.0f, 0.0f, 0.0f);
    k->scale = v3_make(1.0f, 1.0f, 1.0f);
    k->rot[0] = k->rot[1] = k->rot[2] = 0;
}

/* Writes the part of the key that the record holds. Here the kinds of one axis hold a float, where the
   matrices above read a byte. */
static void ReadKeyPart(PoseKey *k, const AnimData *pb, const AnimRec *rec, const uint8_t *d, const uint8_t *move)
{
    switch (rec->kind) {
    case KIND_SCALE_X:
        k->scale.x = ReadFloat(d);
        break;
    case KIND_SCALE_Y:
        k->scale.y = ReadFloat(d);
        break;
    case KIND_SCALE_Z:
        k->scale.z = ReadFloat(d);
        break;
    case KIND_SCALE:
        k->scale = ReadVec3(d);
        break;
    case KIND_TURN_X:
        k->rot[0] = ReadHalf(d);
        break;
    case KIND_TURN_Y:
        k->rot[1] = ReadHalf(d);
        break;
    case KIND_TURN_Z:
        k->rot[2] = ReadHalf(d);
        break;
    case KIND_TURN:
        if (move)
            k->pos = ReadVec3(move);
        ReadAngles(pb, d, k->rot);
        break;
    case KIND_MOVE_X:
        k->pos.x = ReadFloat(d);
        break;
    case KIND_MOVE_Y:
        k->pos.y = ReadFloat(d);
        break;
    case KIND_MOVE_Z:
        k->pos.z = ReadFloat(d);
        break;
    case KIND_MOVE:
        k->pos = ReadVec3(d);
        break;
    }
}

/* A whole key from a record's data (NULL: it has none now) and its place in the translation animation. */
static void WriteKey(PoseKey *k, const AnimData *pb, const AnimData *pos, int i, const uint8_t *d)
{
    const uint8_t *move = pos ? GetRecordData(pos, (uint32_t)pos->frame, i) : NULL;
    const AnimRec *rec = &pb->recs[i];

    ResetKey(k);
    if (d)
        ReadKeyPart(k, pb, rec, d, move);
    else if (move && rec->kind == KIND_TURN)
        k->pos = ReadVec3(move);
}

/* @from 0x0de508 */
void BuildDividedFrameKeys(PoseKey *keys, AnimData *pb, AnimData *pos)
{
    for (int i = 0; i < pb->hdr->count; i++)
        WriteKey(&keys[i], pb, pos, i, GetRecordDataDivided(pb, pb->frame, i));
}

/* @from 0x0dedd0 */
void WriteKeyWithTranslationAnim(PoseKey *k, AnimData *pb, AnimData *pos, int i)
{
    WriteKey(k, pb, pos, i, GetRecordData(pb, (uint32_t)pb->frame, i));
}

/* @from 0x0df538
   Only the record's own part is written, so that several records can make up one key; a record without data
   resets the key. */
void WriteKeyFromRecord(PoseKey *k, AnimData *pb, int i)
{
    const uint8_t *d = GetRecordData(pb, (uint32_t)pb->frame, i);

    if (d)
        ReadKeyPart(k, pb, &pb->recs[i], d, NULL);
    else
        ResetKey(k);
}

/* @from 0x0dfa88 */
void WriteKeysForKeyIndex(PoseKey *k, AnimData *pb, int key)
{
    for (int i = 0; i < pb->hdr->count; i++) {
        if (pb->recs[i].key == key)
            WriteKeyFromRecord(k, pb, i);
    }
}

/* @from 0x0dfb1c */
void BuildKeysWithTranslationAnim(PoseKey *keys, AnimData *pb, AnimData *pos)
{
    for (int i = 0; i < pb->hdr->count; i++)
        WriteKeyWithTranslationAnim(&keys[i], pb, pos, i);
}

/* @from 0x0dfb98 */
uint32_t GetAnimFormat(const AnimData *a)
{
    return a->hdr->mode >> 28;
}

/* ---- pose keys from splines ---- */

/* The key that begins the span t is in: the last one past the end, -1 without keys. */
static int FindKeySpan(const HKey *e, int n, float t)
{
    int i;

    for (i = 1; i < n; i++) {
        if (t <= (float)e[i].time)
            break;
    }
    return i - 1;
}

/* The cubic between two keys; past the last one it runs on to what follows in the file, as in the original. */
static float EvalSpan(const HKey *a, float t)
{
    const HKey *b = a + 1;
    float s = (t - (float)a->time) / (float)(b->time - a->time);

    return (1.0f - s) * (1.0f - s) * (1.0f + 2.0f * s) * a->v + (3.0f - 2.0f * s) * s * s * b->v +
           (1.0f - s) * (1.0f - s) * s * a->tan + s * s * (s - 1.0f) * b->tan;
}

/* @from 0x0dfba8 */
float EvalHermite(const HKey *e, int n, float t)
{
    int j = FindKeySpan(e, n, t);

    return j == -1 ? 0.0f : EvalSpan(&e[j], t);
}

/* @from 0x0dfca4
   The keys are in radians. */
int16_t EvalHermiteAngle(const HKey *e, int n, float t)
{
    int j = FindKeySpan(e, n, t);

    return j == -1 ? 0 : (int16_t)rr_f2i(EvalSpan(&e[j], t) * 65536.0f / 6.28318548f);
}

/* A record's three tracks: where each starts, from the header, and after all of those how many keys each
   has. */
typedef struct Tracks {
    const HKey *keys[3];
    int32_t count[3];
} Tracks;

static Tracks FindTracks(const AnimData *pb, int idx)
{
    const int32_t *start = (const int32_t *)pb->tab;
    const int32_t *count = start + pb->hdr->count * 3;
    Tracks t;

    for (int i = 0; i < 3; i++) {
        t.keys[i] = (const HKey *)((const uint8_t *)pb->hdr + start[idx * 3 + i]);
        t.count[i] = count[idx * 3 + i];
    }
    return t;
}

/* @from 0x0dfdc8 */
void BuildKeyFromSplines(AnimData *pb, PoseKey *k, int idx)
{
    Tracks s = FindTracks(pb, idx);
    float t = pb->time;

    ResetKey(k);
    switch (pb->recs[idx].kind) {
    case KIND_TURN:
        for (int i = 0; i < 3; i++)
            k->rot[i] = (uint16_t)EvalHermiteAngle(s.keys[i], s.count[i], t);
        break;
    case KIND_TURN_X:
        k->rot[0] = (uint16_t)EvalHermiteAngle(s.keys[0], s.count[0], t);
        break;
    case KIND_TURN_Y:
        k->rot[1] = (uint16_t)EvalHermiteAngle(s.keys[0], s.count[0], t);
        break;
    case KIND_TURN_Z:
        k->rot[2] = (uint16_t)EvalHermiteAngle(s.keys[0], s.count[0], t);
        break;
    case KIND_MOVE:
        k->pos.x = EvalHermite(s.keys[0], s.count[0], t);
        k->pos.y = EvalHermite(s.keys[1], s.count[1], t);
        k->pos.z = EvalHermite(s.keys[2], s.count[2], t);
        break;
    }
}

/* @from 0x0dffd8
   The places of the KIND_TURN records are read from the second animation's frames; if that one is made of
   splines too, nothing is built. */
void BuildKeysFromSplines(PoseKey *keys, AnimData *pb, AnimData *pos)
{
    if (pos->hdr->flags & ANIM_SPLINES)
        return;
    for (int i = 0; i < pb->hdr->count; i++) {
        BuildKeyFromSplines(pb, &keys[i], i);
        if (pb->recs[i].kind == KIND_TURN)
            keys[i].pos = ReadVec3(GetRecordData(pos, (uint32_t)pos->frame, i));
    }
}

/* ---- pose keys between two frames ---- */

/* @from 0x0e01a8
   The two frames of data to blend, by the segment table. The last frame of a segment does not run on into
   the next one. */
int SplitTime(AnimData *pb, int *f0, int *f1, float *frac)
{
    const SegTab *sg;
    bool last = false;
    int now, i, a, b, base = 0;
    int k = (int)(pb->hdr->mode >> 28);
    float time = pb->time, q;

    if (pb->head->segments == 0)
        return 0;
    sg = (const SegTab *)((const uint8_t *)pb->hdr + pb->head->segments);
    if (sg->n < 2)
        return 0;
    now = rr_f2i(time);
    for (i = 0; i < sg->n - 1; i++) {
        if (now == sg->end[i] - 1)
            last = true;
        if (now < sg->end[i])
            break;
        base += sg->len[i];
    }
    if (k < 2) {
        a = rr_f2i(time);
        b = a;
        *frac = 0.0f;
        if (!last) {
            b++;
            *frac = time - (float)a;
        }
    } else {
        q = time / (float)k;
        a = rr_f2i(q);
        b = a + 1;
        *frac = q - (float)a;
        if (last) {
            a = b;
            *frac = 1.0f;
        }
    }
    *f0 = a + base;
    *f1 = b + base;
    return 1;
}

/* The two frames of data around the animation's time and the share of the second. Returns false when one
   frame is enough: then it is set as the animation's. */
static bool FindFrames(AnimData *pb, int *f0, int *f1, float *frac)
{
    int k = (int)(pb->hdr->mode >> 28);
    int frames = pb->hdr->frames;
    float time = pb->time;

    if (SplitTime(pb, f0, f1, frac))
        return true;
    if (k < 2) {
        *f0 = rr_f2i(time);
        *f1 = *f0 + 1;
        *frac = time - (float)*f0;
    } else {
        *f0 = rr_f2i(time / (float)k);
        *f1 = *f0 + 1;
        if (time == (float)(frames - 1) && (frames - 1) % k != 0) {
            pb->frame = *f1;
            return false;
        }
        /* The last block of frames may be a short one. */
        if (frames / k < *f1)
            *frac = (float)(rr_f2i(time) % k) / (float)(frames % k);
        else
            *frac = time / (float)k - (float)*f0;
    }
    if (*frac == 0.0f) {
        pb->frame = *f0;
        return false;
    }
    if (*frac == 1.0f) {
        pb->frame = *f1;
        return false;
    }
    return true;
}

/* Moves the key a share of the way to another. */
static void MixKey(PoseKey *k, const PoseKey *to, float t)
{
    AngleLerp l = { .from = { k->rot[0], k->rot[1], k->rot[2] }, .to = { to->rot[0], to->rot[1], to->rot[2] } };

    k->pos.x += (to->pos.x - k->pos.x) * t;
    k->pos.y += (to->pos.y - k->pos.y) * t;
    k->pos.z += (to->pos.z - k->pos.z) * t;
    k->scale.x += (to->scale.x - k->scale.x) * t;
    k->scale.y += (to->scale.y - k->scale.y) * t;
    k->scale.z += (to->scale.z - k->scale.z) * t;
    MixAngles(&l, t, k->rot);
}

/* @from 0x0e02dc */
void BuildKeysAtTime(PoseKey *keys, AnimData *pb, AnimData *pos)
{
    PoseKey next[500];
    int f0, f1;
    float frac;

    if (pb->hdr->flags & ANIM_SPLINES) {
        BuildKeysFromSplines(keys, pb, pos);
        return;
    }
    if (pb->hdr->mode >> 28 < 2 && rr_f2i(pb->time) + 1 >= pb->hdr->frames && !SplitTime(pb, &f0, &f1, &frac)) {
        BuildKeysAtWholeFrame(keys, pb, pos);       /* at the last frame or past it */
        return;
    }
    if (!FindFrames(pb, &f0, &f1, &frac)) {
        BuildKeysWithTranslationAnim(keys, pb, pos);
        return;
    }
    pb->frame = f0;
    BuildKeysWithTranslationAnim(keys, pb, pos);
    pb->frame = f1;
    BuildKeysWithTranslationAnim(next, pb, pos);
    for (int i = 0; i < pb->hdr->count; i++)
        MixKey(&keys[i], &next[i], frac);
}

/* @from 0x0e0724 */
void BuildKeysAtWholeFrame(PoseKey *keys, AnimData *pb, AnimData *pos)
{
    pb->frame = rr_f2i(pb->time);
    BuildDividedFrameKeys(keys, pb, pos);
}

/* @from 0x0e0778 */
void BuildKeyAtTime(PoseKey *out, AnimData *pb, AnimData *pos, int idx)
{
    PoseKey next;
    int f0, f1;
    float frac;

    if (!FindFrames(pb, &f0, &f1, &frac)) {
        WriteKeyWithTranslationAnim(out, pb, pos, idx);
        return;
    }
    pb->frame = f0;
    WriteKeyWithTranslationAnim(out, pb, pos, idx);
    pb->frame = f1;
    WriteKeyWithTranslationAnim(&next, pb, pos, idx);
    MixKey(out, &next, frac);
}

/* @from 0x0e0b08 */
void BuildKeysAtTimeForKey(PoseKey *out, AnimData *pb, int key)
{
    PoseKey next;
    int f0, f1;
    float frac;

    ResetKey(out);
    if (!FindFrames(pb, &f0, &f1, &frac)) {
        WriteKeysForKeyIndex(out, pb, key);
        return;
    }
    pb->frame = f0;
    WriteKeysForKeyIndex(out, pb, key);
    pb->frame = f1;
    ResetKey(&next);
    WriteKeysForKeyIndex(&next, pb, key);
    MixKey(out, &next, frac);
}

/* ---- matrices from pose keys ---- */

static void StartMirrored(const Matrix *base, int mirror)
{
    StartFrom(base);
    if (mirror == 1)
        Scale(-1.0f, 1.0f, 1.0f);
}

/* @from 0x0e0efc */
void BuildMatricesFromKeys(Matrix *out, const PoseKey *keys, AnimData *pb, int mirror, int mode, const Matrix *base)
{
    const uint8_t *p = pb->nodes;
    int16_t id;

    if (mode != 1)
        base = NULL;
    PushTransform();
    StartMirrored(base, mirror);
    for (; (id = (int16_t)ReadHalf(p)) != NODE_END; p += 2) {
        const PoseKey *k;

        if (id == NODE_ROOT) {
            StartMirrored(base, mirror);
            continue;
        }
        k = &keys[id];
        switch (pb->recs[id].kind) {
        case KIND_SCALE_X:
            Scale(k->scale.x, 1.0f, 1.0f);
            break;
        case KIND_SCALE_Y:
            Scale(1.0f, k->scale.y, 1.0f);
            break;
        case KIND_SCALE_Z:
            Scale(1.0f, 1.0f, k->scale.z);
            break;
        case KIND_SCALE:
            Scale(k->scale.x, k->scale.y, k->scale.z);
            break;
        case KIND_TURN_X:
            RotateX(SignedRadians(k->rot[0]));
            break;
        case KIND_TURN_Y:
            RotateY(SignedRadians(k->rot[1]));
            break;
        case KIND_TURN_Z:
            RotateZ(SignedRadians(k->rot[2]));
            break;
        case KIND_TURN:
            Translate(k->pos.x, k->pos.y, k->pos.z);
            RotateZ(SignedRadians(k->rot[2]));
            RotateY(SignedRadians(k->rot[1]));
            RotateX(SignedRadians(k->rot[0]));
            break;
        case KIND_MOVE_X:
            Translate(k->pos.x, 0.0f, 0.0f);
            break;
        case KIND_MOVE_Y:
            Translate(0.0f, k->pos.y, 0.0f);
            break;
        case KIND_MOVE_Z:
            Translate(0.0f, 0.0f, k->pos.z);
            break;
        case KIND_MOVE:
            Translate(k->pos.x, k->pos.y, k->pos.z);
            break;
        }
        StoreTransform(&out[id]);
    }
    PopTransform();
}

/* @from 0x0e1254 */
void BuildMatricesFromKeysMirrored(Matrix *out, const PoseKey *keys, AnimData *pb)
{
    BuildMatricesFromKeys(out, keys, pb, 1, 0, NULL);
}

/* @from 0x0e1278 */
void BuildMatricesFromKeysPlain(Matrix *out, const PoseKey *keys, AnimData *pb)
{
    BuildMatricesFromKeys(out, keys, pb, 0, 0, NULL);
}

/* @from 0x0e129c */
void BuildMatricesFromKeysOnBase(Matrix *out, const PoseKey *keys, AnimData *pb, const Matrix *base)
{
    BuildMatricesFromKeys(out, keys, pb, 0, 1, base);
}

/* @from 0x0e12c0
   Only the nodes with a pose key of their own count here, and each has a whole key. */
void BuildKeyMatrices(Matrix *out, const PoseKey *keys, AnimData *pb, int mode, const Matrix *base)
{
    const uint8_t *p = pb->nodes;
    int16_t id;

    if (mode != 1)
        base = NULL;
    PushTransform();
    StartFrom(base);
    for (; (id = (int16_t)ReadHalf(p)) != NODE_END; p += 2) {
        const AnimRec *rec;

        if (id == NODE_ROOT) {
            StartFrom(base);
            continue;
        }
        rec = &pb->recs[id];
        if (rec->parent == -1) {
            const PoseKey *k = &keys[rec->key];

            Translate(k->pos.x, k->pos.y, k->pos.z);
            RotateZ(SignedRadians(k->rot[2]));
            RotateY(SignedRadians(k->rot[1]));
            RotateX(SignedRadians(k->rot[0]));
            Scale(k->scale.x, k->scale.y, k->scale.z);
            StoreTransform(&out[rec->key]);
        }
    }
    PopTransform();
}

/* @from 0x0e1498 */
void BuildKeyMatricesPlain(Matrix *out, const PoseKey *keys, AnimData *pb)
{
    BuildKeyMatrices(out, keys, pb, 0, NULL);
}

/* @from 0x0e14b8 */
void BuildKeyMatricesOnBase(Matrix *out, const PoseKey *keys, AnimData *pb, const Matrix *base)
{
    BuildKeyMatrices(out, keys, pb, 1, base);
}
