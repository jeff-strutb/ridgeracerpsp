/* Blending of keyframed poses (retail 0x0e14d8 to 0x0e1eec). A pose key is six floats and
   three 16-bit angles in 32 bytes. A blend object holds a key count, a set count and a list
   of sets, each a key array and a weight array. Helpers blend the sets into an output key
   array, apply a swap list to a key array, step a key cursor, and unpack angle triples. */

struct Key {
    float tx, ty, tz;           /* +0: the translation */
    float sx, sy, sz;           /* +12: the scale */
    unsigned short r[3];        /* +24 */
    unsigned short pad;         /* +30 */
};

struct KeySet {
    struct Key *keys;           /* +0 */
    float *w;                   /* +4 */
};

struct Blend {
    int n;                      /* +0 key count */
    int m;                      /* +4 set count */
    struct KeySet sets[1];      /* +8 */
};

/* Angle interpolation work block: two angle triples in, the signed difference out. */
struct AngLerp {
    unsigned short from[3];
    unsigned short to[3];
    short delta[3];
};

extern void ChooseShorterAngleTriple(struct AngLerp *a);

/* Sequence of key indices (-1 = none) for the swap pass. */
struct SwapList {
    int count;
    int *idx;
};

/* A key cursor: the set descriptor, an index and a fractional position. */
struct Cursor {
    struct { int p0; unsigned short count; } *seq;   /* count at +4 */
    int pad[5];
    unsigned idx;               /* +24 */
    float pos;                  /* +28 */
};

/* @implements 0x0e14d8 us BlendAllKeys
   WHAT IT DOES: Blends every key of a multi-set pose into the output: for each key it derives a cumulative weight for each set after the first, and lerps the running result toward that set's key by it. */
void BlendAllKeys(struct Blend *b, struct Key *out)
{
    int i, j;
    float t[16];
    struct Key *o;

    for (i = 0; i < b->n; i++) {
        for (j = 0; j < b->m - 1; j++) {
            float sum = 0.0f;
            int k;
            for (k = 0; k <= j + 1; k++)
                sum += b->sets[k].w[i];
            if (sum < 0.001f)
                t[j] = -10.0f;
            else
                t[j] = b->sets[j + 1].w[i] / sum;
        }
        o = &out[i];
        for (j = 0; j < b->m - 1; j++) {
            if (t[j] < -0.5f)
                continue;
            {
                struct Key *a, *c;
                struct AngLerp l;
                float x0, x1, x2, x3, x4, x5;
                float d0, d1, d2, d3, d4, d5;
                if (j == 0) {
                    a = &b->sets[0].keys[i];
                    c = &b->sets[1].keys[i];
                } else {
                    a = o;
                    c = &b->sets[j + 1].keys[i];
                }
                x0 = a->tx; x1 = a->ty; x2 = a->tz;
                x3 = a->sx; x4 = a->sy; x5 = a->sz;
                l.from[0] = a->r[0];
                l.from[1] = a->r[1];
                l.from[2] = a->r[2];
                d0 = c->tx - x0; d1 = c->ty - x1; d2 = c->tz - x2;
                d3 = c->sx - x3; d4 = c->sy - x4; d5 = c->sz - x5;
                l.to[0] = c->r[0];
                l.to[1] = c->r[1];
                l.to[2] = c->r[2];
                d0 *= t[j]; d1 *= t[j]; d2 *= t[j]; d3 *= t[j]; d4 *= t[j]; d5 *= t[j];
                o->tx = x0 + d0;
                o->ty = x1 + d1;
                o->tz = x2 + d2;
                o->sx = x3 + d3;
                o->sy = x4 + d4;
                o->sz = x5 + d5;
                ChooseShorterAngleTriple(&l);
                o->r[0] = (int)((float)l.from[0] + t[j] * (float)l.delta[0]);
                o->r[1] = (int)((float)l.from[1] + t[j] * (float)l.delta[1]);
                o->r[2] = (int)((float)l.from[2] + t[j] * (float)l.delta[2]);
            }
        }
    }
}

/* @implements 0x0e17d8 us BlendKey
   WHAT IT DOES: Blends one key of a multi-set pose into the output: derives a cumulative weight for each set after the first, and lerps the running result toward that set's key by it, as the all-keys routine does for each key. */
void BlendKey(struct Blend *b, struct Key *out, int i)
{
    int j;
    float t[16];
    struct Key *o;

    for (j = 0; j < b->m - 1; j++) {
        float sum = 0.0f;
        int k;
        for (k = 0; k <= j + 1; k++)
            sum += b->sets[k].w[i];
        if (sum < 0.001f)
            t[j] = -10.0f;
        else
            t[j] = b->sets[j + 1].w[i] / sum;
    }
    o = &out[i];
    for (j = 0; j < b->m - 1; j++) {
        if (t[j] < -0.5f)
            continue;
        {
            struct Key *a, *c;
            struct AngLerp l;
            float x0, x1, x2, x3, x4, x5;
            float d0, d1, d2, d3, d4, d5;
            if (j == 0) {
                a = &b->sets[0].keys[i];
                c = &b->sets[1].keys[i];
            } else {
                a = o;
                c = &b->sets[j + 1].keys[i];
            }
            x0 = a->tx; x1 = a->ty; x2 = a->tz;
            x3 = a->sx; x4 = a->sy; x5 = a->sz;
            l.from[0] = a->r[0];
            l.from[1] = a->r[1];
            l.from[2] = a->r[2];
            d0 = c->tx - x0; d1 = c->ty - x1; d2 = c->tz - x2;
            d3 = c->sx - x3; d4 = c->sy - x4; d5 = c->sz - x5;
            l.to[0] = c->r[0];
            l.to[1] = c->r[1];
            l.to[2] = c->r[2];
            d0 *= t[j]; d1 *= t[j]; d2 *= t[j]; d3 *= t[j]; d4 *= t[j]; d5 *= t[j];
            o->tx = x0 + d0;
            o->ty = x1 + d1;
            o->tz = x2 + d2;
            o->sx = x3 + d3;
            o->sy = x4 + d4;
            o->sz = x5 + d5;
            ChooseShorterAngleTriple(&l);
            o->r[0] = (int)((float)l.from[0] + t[j] * (float)l.delta[0]);
            o->r[1] = (int)((float)l.from[1] + t[j] * (float)l.delta[1]);
            o->r[2] = (int)((float)l.from[2] + t[j] * (float)l.delta[2]);
        }
    }
}

/* @implements 0x0e1aa8 us BlendTwoSets
   WHAT IT DOES: Blends the first two sets of a pose into the output: every key is the first set's key moved toward the second set's key by the first set's weight for that key, the angles by the shortest way round. */
void BlendTwoSets(struct Blend *b, struct Key *out)
{
    int i;
    struct AngLerp l;

    for (i = 0; i < b->n; i++) {
        struct Key *o = &out[i];
        struct KeySet *ks = b->sets;

        o->tx = b->sets[0].keys[i].tx + (b->sets[1].keys[i].tx - b->sets[0].keys[i].tx) * ks->w[i];
        o->ty = b->sets[0].keys[i].ty + (b->sets[1].keys[i].ty - b->sets[0].keys[i].ty) * ks->w[i];
        o->tz = b->sets[0].keys[i].tz + (b->sets[1].keys[i].tz - b->sets[0].keys[i].tz) * ks->w[i];
        o->sx = b->sets[0].keys[i].sx + (b->sets[1].keys[i].sx - b->sets[0].keys[i].sx) * ks->w[i];
        o->sy = b->sets[0].keys[i].sy + (b->sets[1].keys[i].sy - b->sets[0].keys[i].sy) * ks->w[i];
        o->sz = b->sets[0].keys[i].sz + (b->sets[1].keys[i].sz - b->sets[0].keys[i].sz) * ks->w[i];
        l.from[0] = b->sets[0].keys[i].r[0];
        l.from[1] = b->sets[0].keys[i].r[1];
        l.from[2] = b->sets[0].keys[i].r[2];
        l.to[0] = b->sets[1].keys[i].r[0];
        l.to[1] = b->sets[1].keys[i].r[1];
        l.to[2] = b->sets[1].keys[i].r[2];
        ChooseShorterAngleTriple(&l);
        o->r[0] = (int)((float)l.from[0] + ks->w[i] * (float)l.delta[0]);
        o->r[1] = (int)((float)l.from[1] + ks->w[i] * (float)l.delta[1]);
        o->r[2] = (int)((float)l.from[2] + ks->w[i] * (float)l.delta[2]);
    }
}

/* @implements 0x0e1ca8 us KeyApplySwapList
   WHAT IT DOES: Applies a swap list to a key array: for each list entry that is not -1, the key at the entry's position is exchanged with the key whose index the entry holds. */
void KeyApplySwapList(struct Key *keys, struct SwapList *list)
{
    int i;
    struct Key tmp;

    for (i = 0; i < list->count; i++) {
        if (list->idx[i] != -1) {
            tmp = keys[i];
            keys[i] = keys[list->idx[i]];
            keys[list->idx[i]] = tmp;
        }
    }
}

/* @implements 0x0e1dac us KeyCursorNext
   WHAT IT DOES: Advances a key cursor to the next key index, wrapping to zero at the end of its key list. */
void KeyCursorNext(struct Cursor *c)
{
    c->idx++;
    if (c->idx >= c->seq->count)
        c->idx = 0;
}

/* @implements 0x0e1dd8 us KeyCursorAdvance
   WHAT IT DOES: Moves a key cursor's fractional position by a step, wrapping to zero once it reaches the last key and to the key count when it goes below zero. */
void KeyCursorAdvance(struct Cursor *c, float step)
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

/* Packed-angle formats: the format code is in the top four bits of the word at +12. */
struct AngSrc {
    int p0, p4, p8;
    unsigned fmt;               /* +12 */
};
struct AngObj {
    struct AngSrc *src;
};

/* @draft 0x0e1e34 us UnpackAngles
   WHAT IT DOES: Unpacks three 16-bit angles from a byte stream: formats below 6 hold three plain little-endian halfwords; the others pack them in four bytes of 14, 5 and 5 bit fields.
   Remaining difference: size right, 18 words, registers: retail keeps the source in t1 and the
   outputs x and y in t2 and t3, here the source is in a0. In retail the second halfword's high
   byte is in a0, which keeps the source out of it. A reader that steps a cursor before it reads
   its copy puts all three right, but the copy then stays as a move, one word too many; one that
   steps after it reads (its value whole or put together in one variable), and a packed halfword, give
   what is here or worse. Reading a byte at a time through the cursor's address, as Lz::DecodeStep does,
   puts the source and the outputs in t1 to t3, but its single steps stay: two words too many.
   In the second halfword the low byte must be placed before the high one, in the first after it; here
   the two tie (four uses, four steps each) and the high one is born first. One more step between
   the two loads, or a copy of the low byte that takes no code, would settle it. */
void UnpackAngles(struct AngObj *o, const unsigned char *p, short *x, short *y, short *z)
{
    if ((o->src->fmt >> 28) < 6) {
        *x = p[0] | (p[1] << 8);
        p += 2;
        *y = p[0] | (p[1] << 8);
        p += 2;
        *z = p[0] | (p[1] << 8);
        return;
    }
    {
        unsigned b1 = p[1];
        unsigned b2 = p[2];
        unsigned b0 = p[0];
        unsigned b3 = p[3];

        *x = (b3 << 8) | (b2 & 0xe0);
        *y = ((b2 & 0x1f) << 11) | ((b1 >> 2) << 5);
        *z = ((b1 & 3) << 14) | (b0 << 6);
    }
}
