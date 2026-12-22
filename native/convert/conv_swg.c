/* conv_swg.c: a menu movie: from the disc's offsets to the player's pointers.
 *
 * Every record of a frame names its matrix and its colours in one of several ways (an index, or another
 * record that has them); here each gets the matrix and colours themselves. The scripts keep their byte
 * code, whose addresses are positions in the disc's file: that is kept whole beside the rest. */
#include <stdlib.h>
#include "conv.h"
#include "swg/SwgFiles.h"

/* Where the disc's records went, by their offset. */
typedef struct Placed { uint32_t offset; SwgPlace *place; } Placed;

typedef struct SwgConv {
    RrConv *c;
    const RrcFile *in;
    DiscSwgHeader h;
    SwgData *d;
    const SwgMatrix *matrices;
    const SwgCxform *cxforms;
    const SwgCxform *identity;
    Placed *placed;                 /* open addressing, a power of two of them */
    uint32_t nplaced, capacity;
} SwgConv;

static uint32_t word(SwgConv *s, uint64_t offset) { return rrc_u32(conv_at(s->c, s->in, offset, 4)); }

/* A table of the header copied as it is. */
static const void *table(SwgConv *s, DiscSwgTable t, size_t size, size_t align, int32_t *count)
{
    *count = (int32_t)t.count;
    if (t.count == 0)
        return NULL;
    return rrc_memdup(s->c, conv_at(s->c, s->in, t.offset, (uint64_t)t.count * size), t.count * size, align);
}

static int32_t in_range(SwgConv *s, uint32_t i, int32_t count, const char *what)
{
    if (i >= (uint32_t)count)
        rrc_fail(s->c, "%s: %s %u of %d", s->in->name, what, i, count);
    return (int32_t)i;
}

/* ---- the matrix and the colours a record stands for ---- */
enum { REFERENCES = 64 };           /* a chain of records longer than this has no end */

static const SwgMatrix *matrix_at(SwgConv *s, uint32_t i)
{
    return &s->matrices[in_range(s, i, s->d->nmatrices, "matrix")];
}

/* @from 0x15f82c 0x15f89c 0x15f8c4 0x15f8ec 0x15f904 0x15f91c 0x15f934 */
static const SwgMatrix *matrix_of(SwgConv *s, uint32_t offset)
{
    for (int i = 0; i < REFERENCES; i++) {
        switch (word(s, offset)) {
        case SWG_OP_REF_REF:
        case SWG_OP_REF_INDEX:
            offset = word(s, (uint64_t)offset + 8);
            break;
        case SWG_OP_INDEX_REF:
            return matrix_at(s, word(s, (uint64_t)offset + 12));
        case SWG_OP_INDEX_INDEX:
            return matrix_at(s, word(s, (uint64_t)offset + 8));
        case SWG_OP_INLINE:
        case SWG_OP_INLINE_CXFORM:
            return matrix_at(s, word(s, (uint64_t)offset + 20));
        default:
            rrc_fail(s->c, "%s: a matrix is asked of the record at 0x%x", s->in->name, offset);
        }
    }
    rrc_fail(s->c, "%s: records that only name each other at 0x%x", s->in->name, offset);
}

static const SwgCxform *cxform_at(SwgConv *s, uint32_t i)
{
    return &s->cxforms[in_range(s, i, s->d->ncxforms, "colour transform")];
}

/* @from 0x15f94c 0x15f9bc 0x15f9e4 0x15f9fc 0x15fa24 0x15fa3c 0x15fa48 */
static const SwgCxform *cxform_of(SwgConv *s, uint32_t offset)
{
    for (int i = 0; i < REFERENCES; i++) {
        switch (word(s, offset)) {
        case SWG_OP_REF_REF:
            offset = word(s, (uint64_t)offset + 12);
            break;
        case SWG_OP_INDEX_REF:
            offset = word(s, (uint64_t)offset + 8);
            break;
        case SWG_OP_REF_INDEX:
        case SWG_OP_INDEX_INDEX:
            return cxform_at(s, word(s, (uint64_t)offset + 12));
        case SWG_OP_INLINE:
            return s->identity;
        case SWG_OP_INLINE_CXFORM:
            return cxform_at(s, word(s, (uint64_t)offset + 24));
        default:
            rrc_fail(s->c, "%s: colours are asked of the record at 0x%x", s->in->name, offset);
        }
    }
    rrc_fail(s->c, "%s: records that only name each other at 0x%x", s->in->name, offset);
}

/* ---- the records of the frames ---- */
static Placed *find_place(SwgConv *s, uint32_t offset)
{
    uint32_t i = (offset >> 2) * 0x9e3779b1u;
    while (s->placed[i &= s->capacity - 1].place && s->placed[i].offset != offset)
        i++;
    return &s->placed[i];
}

static void make_room(SwgConv *s)
{
    if (s->nplaced * 2 < s->capacity)
        return;
    Placed *old = s->placed;
    uint32_t n = s->capacity;
    s->capacity = n ? n * 2 : 1024;
    s->placed = calloc(s->capacity, sizeof *s->placed);
    if (!s->placed)
        rrc_fail(s->c, "out of memory");
    for (uint32_t i = 0; i < n; i++)
        if (old[i].place)
            *find_place(s, old[i].offset) = old[i];
    free(old);
}

/* The record at offset. One that holds what it places (4, 5) is an item's place, met again in every
   frame that moves the item; the shorter ones only say where it is now. */
static const SwgPlace *place_at(SwgConv *s, uint32_t offset)
{
    make_room(s);
    Placed *at = find_place(s, offset);
    if (at->place)
        return at->place;
    SwgPlace *p = RRC_NEW(s->c, SwgPlace);
    p->kind = (int32_t)word(s, offset);
    if (p->kind == SWG_OP_INLINE || p->kind == SWG_OP_INLINE_CXFORM) {
        p->key = (int32_t)word(s, (uint64_t)offset + 4);
        p->item = in_range(s, word(s, (uint64_t)offset + 8), s->d->nitems, "item");
        p->id = (int32_t)word(s, (uint64_t)offset + 12);
        p->mode = (int32_t)word(s, (uint64_t)offset + 16);
    } else {
        p->key = p->item = p->id = -1;
    }
    RRC_SET(s->c, p->matrix, matrix_of(s, offset));
    RRC_SET(s->c, p->cxform, cxform_of(s, offset));
    *at = (Placed){ offset, p };
    s->nplaced++;
    return p;
}

static const SwgOp *convert_ops(SwgConv *s, uint32_t offset, uint32_t count, int32_t nkeys)
{
    static const uint8_t words[SWG_OP_COUNT] = { 4, 4, 4, 4, 6, 7, 2, 4, 2, 2 };
    SwgOp *ops = RRC_ARRAY(s->c, SwgOp, count);
    for (uint32_t i = 0; i < count; i++) {
        SwgOp *o = &ops[i];
        uint32_t op = word(s, offset);
        if (op >= SWG_OP_COUNT)
            rrc_fail(s->c, "%s: opcode %u at 0x%x", s->in->name, op, offset);
        o->op = (int32_t)op;
        if (op <= SWG_OP_INLINE_CXFORM) {
            int own = op >= SWG_OP_INLINE;
            const SwgPlace *command = place_at(s, own ? offset : word(s, (uint64_t)offset + 4));
            if (command->item < 0)
                rrc_fail(s->c, "%s: the record at 0x%x places nothing", s->in->name, offset);
            in_range(s, (uint32_t)command->key, nkeys, "key");
            RRC_SET(s->c, o->command, command);
            if (!own)
                RRC_SET(s->c, o->cursor, place_at(s, offset));
        } else {
            for (int a = 1; a < words[op]; a++)
                o->arg[a - 1] = (int32_t)word(s, (uint64_t)offset + (uint32_t)a * 4);
            if (op == SWG_OP_START_SOUND || op == SWG_OP_STOP_SOUND)
                in_range(s, (uint32_t)o->arg[0], s->d->nitems, "sound");
        }
        offset += words[op] * 4u;
    }
    return ops;
}

/* ---- the items ---- */
static void convert_shapes(SwgConv *s, uint32_t offset, SwgItem *item)
{
    item->count = (int32_t)word(s, offset);
    if (item->count <= 0)
        return;
    SwgShape *shapes = RRC_ARRAY(s->c, SwgShape, item->count);
    uint64_t at = (uint64_t)offset + 4;
    for (int32_t i = 0; i < item->count; i++) {
        SwgShape *o = &shapes[i];
        o->kind = (int32_t)word(s, at);
        if (o->kind != 0 && o->kind != 1)
            rrc_fail(s->c, "%s: a shape of kind %d", s->in->name, o->kind);
        RRC_SET(s->c, o->matrix, matrix_at(s, word(s, at + 8)));
        o->sprite = in_range(s, word(s, at + 12), s->d->nsprites, "sprite");
        at = word(s, at + 4);
    }
    RRC_SET(s->c, item->u.shapes, shapes);
}

static SwgByteColor color_at(SwgConv *s, uint64_t offset)
{
    SwgByteColor color;
    memcpy(&color, conv_at(s->c, s->in, offset, sizeof color), sizeof color);
    return color;
}

/* No movie of the disc has a text of this kind: theirs are pictures that the game draws. The record's
   first word is both the way to the next one and the message's number, as the original read it. */
static void convert_texts(SwgConv *s, uint32_t offset, SwgItem *item)
{
    item->count = (int32_t)word(s, offset);
    RRC_SET(s->c, item->matrix, matrix_at(s, word(s, (uint64_t)offset + 4)));
    if (item->count <= 0)
        return;
    SwgTextItem *texts = RRC_ARRAY(s->c, SwgTextItem, item->count);
    uint64_t at = (uint64_t)offset + 8;
    for (int32_t i = 0; i < item->count; i++) {
        SwgTextItem *t = &texts[i];
        t->key = (int32_t)word(s, at);
        t->unk_04 = rrc_s16(conv_at(s->c, s->in, at + 4, 2));
        t->align = rrc_u16(conv_at(s->c, s->in, at + 6, 2));
        t->color = color_at(s, at + 20);
        at = word(s, at);
    }
    RRC_SET(s->c, item->u.texts, texts);
}

static void convert_picture(SwgConv *s, uint32_t offset, SwgItem *item)
{
    SwgPictureItem *p = RRC_NEW(s->c, SwgPictureItem);
    p->index = in_range(s, word(s, offset), (int32_t)s->h.lists[SWG_NAMES_PICTURE].count, "picture");
    p->blend = rrc_u16(conv_at(s->c, s->in, (uint64_t)offset + 20, 2));
    p->color = color_at(s, (uint64_t)offset + 24);
    item->count = 1;
    RRC_SET(s->c, item->u.picture, p);
}

static void convert_button(SwgConv *s, uint32_t offset, SwgItem *item)
{
    SwgButton *b = RRC_NEW(s->c, SwgButton);
    b->name = (int32_t)word(s, offset);
    b->ntriggers = (int32_t)word(s, (uint64_t)offset + 4);
    b->width = rrc_f32(conv_at(s->c, s->in, (uint64_t)offset + 8, 4));
    b->height = rrc_f32(conv_at(s->c, s->in, (uint64_t)offset + 12, 4));
    RRC_SET(s->c, b->matrix, matrix_at(s, word(s, (uint64_t)offset + 16)));
    if (b->ntriggers > 0)
        RRC_SET(s->c, b->triggers,
                rrc_memdup(s->c, conv_at(s->c, s->in, (uint64_t)offset + 20, (uint64_t)b->ntriggers * sizeof(SwgTrigger)),
                           (size_t)b->ntriggers * sizeof(SwgTrigger), 4));
    item->count = 1;
    RRC_SET(s->c, item->u.button, b);
}

static void convert_clip(SwgConv *s, uint32_t offset, SwgItem *item)
{
    DiscSwgClip k;
    memcpy(&k, conv_at(s->c, s->in, offset, sizeof k), sizeof k);
    SwgClipDef *d = RRC_NEW(s->c, SwgClipDef);
    d->nkeys = (int32_t)k.keys;
    d->nlabels = (int32_t)k.labelsCount;
    d->nframes = (int32_t)k.framesCount;
    if (d->nlabels > 0)
        RRC_SET(s->c, d->labels,
                rrc_memdup(s->c, conv_at(s->c, s->in, k.labelsOffset, (uint64_t)k.labelsCount * sizeof(SwgLabel)),
                           k.labelsCount * sizeof(SwgLabel), 4));
    if (d->nframes > 0) {
        SwgFrame *frames = RRC_ARRAY(s->c, SwgFrame, d->nframes);
        for (uint32_t i = 0; i < k.framesCount; i++) {
            uint64_t at = (uint64_t)k.framesOffset + (uint64_t)i * sizeof(DiscSwgFrame);
            uint32_t count = word(s, at + 4);
            frames[i].nops = (int32_t)count;
            if (count)
                RRC_SET(s->c, frames[i].ops, convert_ops(s, word(s, at), count, d->nkeys));
        }
        RRC_SET(s->c, d->frames, frames);
    }
    item->count = 1;
    RRC_SET(s->c, item->u.clip, d);
}

static void convert_items(SwgConv *s)
{
    int32_t n = s->d->nitems = (int32_t)s->h.commands.count;
    SwgItem *items = RRC_ARRAY(s->c, SwgItem, n);
    for (int32_t i = 0; i < n; i++) {
        DiscSwgCommand e;
        memcpy(&e, conv_at(s->c, s->in, s->h.commands.offset + (uint64_t)i * sizeof e, sizeof e), sizeof e);
        items[i].kind = (int32_t)e.kind;
        switch (e.kind) {
        case SWG_ITEM_SHAPES:   convert_shapes(s, e.offset, &items[i]); break;
        case SWG_ITEM_BUTTON:   convert_button(s, e.offset, &items[i]); break;
        case SWG_ITEM_TEXTS:    convert_texts(s, e.offset, &items[i]); break;
        case SWG_ITEM_PICTURES: convert_picture(s, e.offset, &items[i]); break;
        case SWG_ITEM_SOUND:
            items[i].count = 1;
            items[i].u.sound = (int32_t)word(s, e.offset);
            break;
        case SWG_ITEM_CLIP:     convert_clip(s, e.offset, &items[i]); break;
        default:
            rrc_fail(s->c, "%s: item %d is of kind %u", s->in->name, i, e.kind);
        }
    }
    RRC_SET(s->c, s->d->items, items);
}

/* ---- the lists ---- */
static void convert_names(SwgConv *s)
{
    for (int l = 0; l < SWG_NAME_LISTS; l++) {
        DiscSwgList from = s->h.lists[l];
        SwgNameList *to = &s->d->lists[l];
        to->count = (int32_t)from.count;
        if (!from.count)
            continue;
        const char **names = RRC_ARRAY(s->c, const char *, from.count);
        for (uint32_t i = 0; i < from.count; i++) {
            uint32_t offset = word(s, from.offset + (uint64_t)i * 4);
            const char *name = (const char *)conv_at(s->c, s->in, offset, 1);
            if (!memchr(name, 0, s->in->size - offset))
                rrc_fail(s->c, "%s: a name without an end at 0x%x", s->in->name, offset);
            RRC_SET(s->c, names[i], rrc_strdup(s->c, name));
        }
        RRC_SET(s->c, to->names, names);
    }
}

static void convert_selectors(SwgConv *s)
{
    int32_t n = s->d->nselectors = (int32_t)s->h.selectors.count;
    if (n <= 0)
        return;
    SwgSelectorDef *defs = RRC_ARRAY(s->c, SwgSelectorDef, n);
    for (int32_t i = 0; i < n; i++) {
        uint64_t at = s->h.selectors.offset + (uint64_t)i * 12;
        uint32_t count = word(s, at + 4);
        defs[i].count = (int32_t)count;
        defs[i].start = (int32_t)word(s, at + 8);
        if (count)
            RRC_SET(s->c, defs[i].items,
                    rrc_memdup(s->c, conv_at(s->c, s->in, word(s, at), (uint64_t)count * sizeof(SwgSelectorItem)),
                               count * sizeof(SwgSelectorItem), 4));
    }
    RRC_SET(s->c, s->d->selectors, defs);
}

/* @from 0x15a7b0 0x15d318 */
void *SwgData_Convert(RrConv *c, const RrcFile *in)
{
    SwgConv s = { .c = c, .in = in };
    memcpy(&s.h, conv_at(c, in, 0, sizeof s.h), sizeof s.h);
    if (memcmp(s.h.tag, "SWG", 4) != 0 || s.h.version != SWG_VERSION)
        rrc_fail(c, "%s: not a movie of version 0x%x", in->name, SWG_VERSION);

    SwgData *d = s.d = RRC_NEW(c, SwgData);
    d->flags = s.h.flags;
    d->frameRate = (int32_t)s.h.frameRate;
    s.matrices = table(&s, s.h.matrices, sizeof(SwgMatrix), 16, &d->nmatrices);
    RRC_SET(c, d->matrices, s.matrices);
    s.cxforms = table(&s, s.h.cxforms, sizeof(SwgCxform), 16, &d->ncxforms);
    RRC_SET(c, d->cxforms, s.cxforms);
    SwgCxform *identity = RRC_NEW(c, SwgCxform);
    identity->rm = identity->gm = identity->bm = identity->am = 1.0f;
    s.identity = identity;
    RRC_SET(c, d->sprites, table(&s, s.h.sprites, sizeof(SwgSprite), 4, &d->nsprites));
    RRC_SET(c, d->memberNames, table(&s, s.h.names, 4, 4, &d->nmemberNames));

    convert_names(&s);
    convert_items(&s);
    convert_selectors(&s);
    RRC_SET(c, d->buttons, table(&s, s.h.buttons, 4, 4, &d->nbuttons));
    RRC_SET(c, d->nested, table(&s, s.h.nested, 4, 4, &d->nnested));
    d->rootItem = in_range(&s, s.h.rootEntry, d->nitems, "root");
    if (d->items[d->rootItem].kind != SWG_ITEM_CLIP)
        rrc_fail(c, "%s: the root is no clip", in->name);
    for (int32_t i = 0; i < d->nbuttons; i++)
        if (d->items[in_range(&s, (uint32_t)d->buttons[i], d->nitems, "button")].kind != SWG_ITEM_BUTTON)
            rrc_fail(c, "%s: item %d is no button", in->name, d->buttons[i]);

    if (d->flags & SWG_HAS_SCRIPTS) {
        RRC_SET(c, d->code, rrc_memdup(c, in->data, in->size, 16));
        d->codeSize = in->size;
    }
    free(s.placed);
    return d;
}
