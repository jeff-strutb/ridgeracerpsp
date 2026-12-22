/* KeyBlend.c: poses of a skeleton: several poses (sets of bone keys, each with a weight per bone) blended into
 * one, pairs of bones exchanged, a cursor along a sequence of keys, and angles unpacked from its data.
 */
#include "race/RecordTable.h"
#include "rr/rr_math.h"

enum { MAX_SETS = 17 };

/* An angle t of the way along the shorter way, 65536 to the turn. */
static uint16_t turn_part(const AngleLerp *l, int i, float t)
{
    return (uint16_t)rr_f2i((float)l->from[i] + t * (float)l->delta[i]);
}

/* o = a moved toward c by t. o may be a. */
static void blend_key(PoseKey *o, const PoseKey *a, const PoseKey *c, float t)
{
    AngleLerp l = { 0 };
    Vec3 pos = v3_lerp(a->pos, c->pos, t);
    Vec3 scale = v3_lerp(a->scale, c->scale, t);
    for (int i = 0; i < 3; i++) {
        l.from[i] = a->rot[i];
        l.to[i] = c->rot[i];
    }
    o->pos = pos;
    o->scale = scale;
    ChooseShorterAngleTriple(&l);
    for (int i = 0; i < 3; i++)
        o->rot[i] = turn_part(&l, i, t);
}

/* @from 0x0e14d8
   Every bone of the blended pose. */
void BlendAllKeys(PoseBlend *b, PoseKey *out)
{
    for (int i = 0; i < b->nkeys; i++)
        BlendKey(b, out, i);
}

/* @from 0x0e17d8
   One bone. The sets go in one after another, each by its share of the weight so far; one that brings next to
   nothing to next to nothing is passed over. */
void BlendKey(PoseBlend *b, PoseKey *out, int i)
{
    float t[MAX_SETS - 1];
    PoseKey *o = &out[i];
    for (int j = 0; j < b->nsets - 1; j++) {
        float sum = 0.0f;
        for (int k = 0; k <= j + 1; k++)
            sum += b->sets[k].weight[i];
        t[j] = sum < 0.001f ? -10.0f : b->sets[j + 1].weight[i] / sum;
    }
    for (int j = 0; j < b->nsets - 1; j++) {
        if (t[j] < -0.5f)
            continue;
        blend_key(o, j == 0 ? &b->sets[0].keys[i] : o, &b->sets[j + 1].keys[i], t[j]);
    }
}

/* @from 0x0e1aa8
   The first set moved toward the second by the first one's weight. */
void BlendTwoSets(PoseBlend *b, PoseKey *out)
{
    for (int i = 0; i < b->nkeys; i++)
        blend_key(&out[i], &b->sets[0].keys[i], &b->sets[1].keys[i], b->sets[0].weight[i]);
}

/* @from 0x0e1ca8
   Exchanges each key with the one its entry names. */
void KeyApplySwapList(PoseKey *keys, KeySwapList *list)
{
    for (int i = 0; i < list->count; i++) {
        if (list->idx[i] != -1) {
            PoseKey t = keys[i];
            keys[i] = keys[list->idx[i]];
            keys[list->idx[i]] = t;
        }
    }
}

/* @from 0x0e1dac */
void KeyCursorNext(KeyCursor *c)
{
    c->idx++;
    if (c->idx >= c->seq->count)
        c->idx = 0;
}

/* @from 0x0e1dd8
   Back to the start from the last key on; below 0, to the number of keys. */
void KeyCursorAdvance(KeyCursor *c, float step)
{
    float p = c->pos + step;
    c->pos = p;
    if ((float)(c->seq->count - 1) <= p) {
        c->pos = 0.0f;
        return;
    }
    if (p < 0.0f)
        c->pos = (float)c->seq->count;
}

/* @from 0x0e1e34
   Three angles, 65536 to the turn: plain in the formats below 6, else in 11, 11 and 10 bits of four bytes. */
void UnpackAngles(KeyCursor *c, const uint8_t *p, int16_t *x, int16_t *y, int16_t *z)
{
    if (c->seq->format >> 28 < 6) {
        *x = (int16_t)(p[0] | p[1] << 8);
        *y = (int16_t)(p[2] | p[3] << 8);
        *z = (int16_t)(p[4] | p[5] << 8);
        return;
    }
    *x = (int16_t)(p[3] << 8 | (p[2] & 0xe0));
    *y = (int16_t)((p[2] & 0x1f) << 11 | (p[1] >> 2) << 5);
    *z = (int16_t)((p[1] & 3) << 14 | p[0] << 6);
}
