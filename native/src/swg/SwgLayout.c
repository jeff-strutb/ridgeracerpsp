/* SwgLayout.c: a menu movie in a window of any shape, and its motion between ticks.
 *
 * A movie is laid out for the 480 x 272 of the original, which sit in the middle of the window. Before it
 * is drawn, everything its clips hold is measured once, and each thing gets its fit:
 *
 *   - what covers the original's screen (backgrounds, fades) is scaled evenly until it covers the window;
 *   - a band across the screen, or a column down it, goes on to the window's edges with the colours of
 *     its own edge;
 *   - what slides out of the screen, or in, goes on until it is past the window's edge, so that nothing
 *     is seen waiting beside the screen. Things that belong together (one lies on the other, or they
 *     touch and are of one clip) do so as one.
 *
 * All of that is told from where things are, never from what they are called. In a window of the
 * original's shape nothing changes. In an upright one the page is arranged anew: SwgTall.c.
 *
 * Each thing is named for gfx_object by its clip and its place in it. While it moves it is drawn where it
 * is exactly; at rest on whole pixels, as the original did. */
#include "swg_int.h"

enum { STAGE_W = 480, STAGE_H = 272 };
#define SLACK 3.0f              /* full-screen pictures of the movies miss the edges by up to this */

typedef struct Box { float x0, y0, x1, y1; } Box;

/* What a clip has drawn before, by part: box is what it covered, from its own origin. */
struct SwgSeen {
    int32_t part;
    uint32_t tick;              /* of the last drawing */
    float at[6];
    Box box;
    uint8_t boxed;
};

/* One thing the movie draws. */
typedef struct Item {
    MovieController *clip;
    int32_t part, list;         /* list: the same for the sprites that one command places */
    int32_t sprite;             /* -1: a text or picture */
    uint8_t kind, known, straight, moves;
    uint8_t wide, tall;         /* as large as the screen, by its list's box; both: it covers it */
    uint8_t hidden;             /* a text of unknown size that starts beside the screen */
    Box box, whole;             /* its own, and its list's */
    SwgFit fit;
} Item;

struct SwgLayout {
    uint32_t tick;
    uint8_t measuring, anchored, tall;
    Item *items;
    int32_t count, capacity, next;
    Item *current;
    int32_t *group;             /* scratch of the solver */
    int32_t groupCapacity;
    struct Said { Box box; uint8_t known; } *said;      /* by a text's name: what it covered last, wherever */
    int32_t nsaid;
};

SwgLayout *SwgLayout_New(void) { return SWG_NEW(SwgLayout); }

void SwgLayout_Delete(SwgLayout *self)
{
    if (!self)
        return;
    SwgHeapFree(self->items);
    SwgHeapFree(self->group);
    SwgHeapFree(self->said);
    SwgHeapFree(self);
}

void SwgLayout_SetAnchored(SwgLayout *self, int anchored) { self->anchored = anchored != 0; }

/* ---- names for what the drawing functions draw ---- */
SwgNaming g_swgNaming;

static void begin_naming(const void *owner, int part, float fx, float fy)
{
    g_swgNaming = (SwgNaming){ .owner = owner, .part = part, .fx = fx, .fy = fy,
                               .x0 = 1e9f, .y0 = 1e9f, .x1 = -1e9f, .y1 = -1e9f };
}

void SwgNameDrawingAt(const void *owner, int part, float dx, float dy)
{
    begin_naming(owner, part, dx, dy);
    gfx_object(gfx_frame(), NULL, 0);
}

void SwgNameDrawing(const void *owner, int part) { SwgNameDrawingAt(owner, part, 0.0f, 0.0f); }

/* look: what the thing shows. With another look it has another name, so that a text whose characters
   have changed is not joined to what stood there a tick ago. */
void swg_name(GfxList *l, uint32_t look)
{
    if (g_swgNaming.owner)
        gfx_object(l, g_swgNaming.owner,
                   (int)((uint32_t)g_swgNaming.part ^ (look + (uint32_t)g_swgNaming.serial * 0x9e3779b1u)));
}

/* A name holds until the next one: none is left behind. */
void swg_name_end(GfxList *l)
{
    if (g_swgNaming.owner) {
        gfx_object(l, NULL, 0);
        g_swgNaming.serial++;
    }
}

void swg_covers(float x0, float y0, float x1, float y1)
{
    SwgNaming *n = &g_swgNaming;
    n->x0 = rr_minf(n->x0, rr_minf(x0, x1));
    n->y0 = rr_minf(n->y0, rr_minf(y0, y1));
    n->x1 = rr_maxf(n->x1, rr_maxf(x0, x1));
    n->y1 = rr_maxf(n->y1, rr_maxf(y0, y1));
}

/* ---- jumps ---- */
/* The clip and all in it are elsewhere at once: nothing of it slides there from where it was. */
void swg_cut(MovieController *clip)
{
    gfx_object_cut(clip);
    for (MovieController *c = clip->children; c; c = c->next)
        swg_cut(c);
    ASMovieClip *o = ASVariable_AsMovieClip(clip->attachment);
    for (int i = 0; o && i < o->nlevels; i++)
        if (o->levels[i])
            swg_cut(o->levels[i]);
}

/* ---- measuring ---- */
static struct SwgSeen *find_seen(MovieController *clip, int part, uint32_t tick)
{
    struct SwgSeen *stale = NULL;
    for (int i = 0; i < clip->nseen; i++) {
        struct SwgSeen *s = &clip->seen[i];
        if (s->part == part)
            return s;
        if (!stale && tick - s->tick > 1)
            stale = s;
    }
    if (!stale) {
        SWG_GROW(clip->seen, clip->nseen, clip->seenCapacity, clip->nseen + 1);
        stale = &clip->seen[clip->nseen++];
    }
    *stale = (struct SwgSeen){ .part = part, .tick = tick - 2 };
    return stale;
}

static Box join(const Box *a, const Box *b)
{
    return (Box){ rr_minf(a->x0, b->x0), rr_minf(a->y0, b->y0), rr_maxf(a->x1, b->x1), rr_maxf(a->y1, b->y1) };
}

static Box sprite_box(const SwgMatrix *m, float w, float h)
{
    float ax = w * m->a, ay = w * m->b, cx = h * m->c, cy = h * m->d;
    return (Box){ m->tx + rr_minf(ax, 0) + rr_minf(cx, 0), m->ty + rr_minf(ay, 0) + rr_minf(cy, 0),
                  m->tx + rr_maxf(ax, 0) + rr_maxf(cx, 0), m->ty + rr_maxf(ay, 0) + rr_maxf(cy, 0) };
}

static void measure(SwgLayout *self, MovieController *clip, int part, int list, int kind, int sprite,
                    const SwgPlacement *p)
{
    const SwgMatrix *m = &p->matrix;
    float at[6] = { m->a, m->b, m->c, m->d, m->tx, m->ty };
    struct SwgSeen *seen = find_seen(clip, part, self->tick);

    SWG_GROW(self->items, self->count, self->capacity, self->count + 1);
    Item *it = &self->items[self->count++];
    *it = (Item){ .clip = clip, .part = part, .list = list, .kind = (uint8_t)kind, .sprite = sprite, .fit.scale = 1.0f };
    it->moves = seen->tick == self->tick - 1 && memcmp(at, seen->at, sizeof at) != 0;
    if (sprite >= 0) {
        const SwgSprite *s = &clip->file->sprites[sprite];
        it->box = sprite_box(m, s->width, s->height);
        it->known = 1;
        it->straight = fabsf(m->b) < 0.001f && fabsf(m->c) < 0.001f;
    } else {
        Box b = seen->box;
        it->known = seen->boxed;
        it->box = (Box){ m->tx + b.x0, m->ty + b.y0, m->tx + b.x1, m->ty + b.y1 };
    }
    it->whole = it->box;
    seen->tick = self->tick;
    memcpy(seen->at, at, sizeof at);
}

/* ---- where each thing goes ---- */
static float area(const Box *b) { return rr_maxf(b->x1 - b->x0, 1.0f) * rr_maxf(b->y1 - b->y0, 1.0f); }

/* One lies on the other for the most part of the smaller one, or they touch and are of one clip. */
static int together(const Item *a, const Item *b)
{
    if (a->clip == b->clip && a->list == b->list)
        return 1;
    float w = rr_minf(a->box.x1, b->box.x1) - rr_maxf(a->box.x0, b->box.x0);
    float h = rr_minf(a->box.y1, b->box.y1) - rr_maxf(a->box.y0, b->box.y0);
    if (w < -2.0f || h < -2.0f)
        return 0;
    if (a->clip == b->clip)
        return 1;
    if (w < 0.0f || h < 0.0f)
        return 0;
    return rr_maxf(w, 1.0f) * rr_maxf(h, 1.0f) >= 0.5f * rr_minf(area(&a->box), area(&b->box));
}

static int32_t root_of(int32_t *group, int32_t i)
{
    while (group[i] != i)
        i = group[i] = group[group[i]];
    return i;
}

/* Things that belong to no group: one that covers the screen, or lies all across it that way. */
static int apart(const Item *a, int vertical)
{
    if (a->kind == SWG_DRAWN_NOTHING || (a->wide && a->tall))
        return 1;
    float lo = vertical ? a->whole.y0 : a->whole.x0, hi = vertical ? a->whole.y1 : a->whole.x1;
    return lo <= SLACK && hi >= (vertical ? STAGE_H : STAGE_W) - SLACK;
}

/* How far a thing from lo to hi is moved out, with the room before and behind the screen: it starts when
   half of it is out, and all of it is out exactly when it is past the window's edge. One larger than the
   screen goes by how much of the screen it has left. */
static float slide(float lo, float hi, float stage, float before, float behind)
{
    float size = rr_maxf(hi - lo, 1.0f), out0, out1;
    if (size >= stage - 2.0f * SLACK) {
        out0 = (stage - hi) / stage;
        out1 = lo / stage;
    } else {
        out0 = -lo / size;
        out1 = (hi - stage) / size;
    }
    return rr_clampf(out1 * 2.0f - 1.0f, 0.0f, 1.0f) * behind - rr_clampf(out0 * 2.0f - 1.0f, 0.0f, 1.0f) * before;
}

static void solve_axis(SwgLayout *self, const RrView *v, int vertical)
{
    int32_t n = self->count, *group = self->group;
    float stage = vertical ? STAGE_H : STAGE_W;
    float before = vertical ? -v->y0 : -v->x0, behind = vertical ? v->y1 - STAGE_H : v->x1 - STAGE_W;
    if (before <= 0.0f && behind <= 0.0f)
        return;

    for (int32_t i = 0; i < n; i++)
        group[i] = i;
    for (int32_t i = 0; i < n; i++) {
        if (apart(&self->items[i], vertical))
            continue;
        for (int32_t j = i + 1; j < n; j++)
            if (!apart(&self->items[j], vertical) && together(&self->items[i], &self->items[j]))
                group[root_of(group, j)] = root_of(group, i);
    }
    for (int32_t i = 0; i < n; i++) {
        if (root_of(group, i) != i || apart(&self->items[i], vertical))
            continue;
        Box all = { 1e9f, 1e9f, -1e9f, -1e9f };
        int known = 0;
        for (int32_t j = 0; j < n; j++) {
            if (root_of(group, j) != i || !self->items[j].known)
                continue;
            all = join(&all, &self->items[j].whole);
            known = 1;
        }
        if (!known)
            continue;
        float move = vertical ? slide(all.y0, all.y1, stage, before, behind) : slide(all.x0, all.x1, stage, before, behind);
        for (int32_t j = 0; j < n; j++)
            if (root_of(group, j) == i)
                *(vertical ? &self->items[j].fit.dy : &self->items[j].fit.dx) = move;
    }
}

/* The sprites of one command are one thing, their boxes together. */
static void join_lists(SwgLayout *self)
{
    int32_t n = self->count;
    for (int32_t i = 0, j; i < n; i = j) {
        const Item *first = &self->items[i];
        Box whole = first->box;
        for (j = i + 1; j < n && self->items[j].list == first->list && self->items[j].clip == first->clip; j++)
            whole = join(&whole, &self->items[j].box);
        for (int32_t k = i; k < j; k++) {
            Item *a = &self->items[k];
            a->whole = whole;
            if (a->straight) {
                a->wide = whole.x1 - whole.x0 >= STAGE_W - 2.0f * SLACK;
                a->tall = whole.y1 - whole.y0 >= STAGE_H - 2.0f * SLACK;
            } else if (a->sprite >= 0 && a->box.x0 <= SLACK && a->box.y0 <= SLACK && a->box.x1 >= STAGE_W - SLACK
                       && a->box.y1 >= STAGE_H - SLACK)
                a->wide = a->tall = 1;          /* a turning background */
        }
    }
}

/* A background made of the two halves of a picture, side by side or one above the other. */
static void join_halves(SwgLayout *self)
{
    for (int32_t i = 0; i < self->count; i++) {
        Item *a = &self->items[i];
        if (!a->straight || a->wide == a->tall)
            continue;
        for (int32_t j = i + 1; j < self->count; j++) {
            Item *b = &self->items[j];
            if (b->sprite != a->sprite || b->wide != a->wide || b->tall != a->tall)
                continue;
            float gap = a->tall ? rr_maxf(a->box.x0, b->box.x0) - rr_minf(a->box.x1, b->box.x1)
                                : rr_maxf(a->box.y0, b->box.y0) - rr_minf(a->box.y1, b->box.y1);
            Box both = join(&a->box, &b->box);
            if (fabsf(gap) <= 2.0f && both.x0 <= SLACK && both.y0 <= SLACK && both.x1 >= STAGE_W - SLACK
                && both.y1 >= STAGE_H - SLACK)
                a->wide = a->tall = b->wide = b->tall = 1;
        }
    }
}

/* The edges of a band or column that lie on the screen's go on to the window's. */
static uint8_t open_edges(const Item *a)
{
    const Box *b = &a->box, *w = &a->whole;
    uint8_t edges = 0;
    if (w->x0 <= SLACK && w->x1 > SLACK && b->x0 <= w->x0 + 1.0f)
        edges |= SWG_EDGE_LEFT;
    if (w->x1 >= STAGE_W - SLACK && w->x0 < STAGE_W - SLACK && b->x1 >= w->x1 - 1.0f)
        edges |= SWG_EDGE_RIGHT;
    if (w->y0 <= SLACK && w->y1 > SLACK && b->y0 <= w->y0 + 1.0f)
        edges |= SWG_EDGE_TOP;
    if (w->y1 >= STAGE_H - SLACK && w->y0 < STAGE_H - SLACK && b->y1 >= w->y1 - 1.0f)
        edges |= SWG_EDGE_BOTTOM;
    return edges;
}

static void solve(SwgLayout *self, const RrView *v)
{
    int32_t n = self->count;
    if (n > self->groupCapacity)
        self->group = swg_grow(self->group, 0, &self->groupCapacity, n, sizeof *self->group);
    join_lists(self);
    join_halves(self);
    solve_axis(self, v, 0);
    solve_axis(self, v, 1);
    for (int32_t i = 0; i < n; i++) {
        Item *a = &self->items[i];
        const Box *b = &a->box;
        if (a->kind == SWG_DRAWN_NOTHING)
            continue;
        if (a->wide && a->tall)
            a->fit = (SwgFit){ .scale = rr_maxf(v->kx, v->ky) };
        else if (a->wide || a->tall)
            a->fit.edges = open_edges(a);
        else if (!a->known)
            a->hidden = b->x0 < 0.0f || b->x0 >= STAGE_W || b->y0 < 0.0f || b->y0 >= STAGE_H;
    }
}

/* An upright window: every thing has a scale and shift of its own. What covers the screen or lies all across it
   goes on to the window's edges. */
static void solve_tall(SwgLayout *self)
{
    int32_t list = -1, lid = INT32_MAX;
    join_lists(self);
    join_halves(self);
    for (int32_t i = 0; i < self->count; i++) {
        const Item *a = &self->items[i];
        if (a->clip->world.cxform.am <= 0.0f || a->kind == SWG_DRAWN_NOTHING)
            continue;
        if (list < 0 && SwgTallIsSide(a->clip))
            list = i;
        else if (list >= 0 && a->wide && a->tall && !SwgTallIsGround(a->clip)) {
            lid = i;
            break;
        }
    }
    SwgTallPage(list >= 0);
    for (int32_t i = 0; i < self->count; i++) {
        Item *a = &self->items[i];
        const Box *b = &a->whole;
        int stripe = a->straight && a->wide != a->tall;
        a->fit.placed = 1;
        if (stripe)
            a->fit.edges = open_edges(a);
        a->fit.at = SwgTallSpot(&(SwgThing){ .clip = a->clip, .sprite = a->sprite, .known = a->known,
                                             .cover = a->wide && a->tall && a->kind != SWG_DRAWN_NOTHING,
                                             .band = stripe && a->wide, .over = i > lid,
                                             .x0 = b->x0, .y0 = b->y0, .x1 = b->x1, .y1 = b->y1 }, &a->fit.edges);
        if (!a->known && a->kind != SWG_DRAWN_NOTHING)
            a->hidden = b->x0 < 0.0f || b->x0 >= STAGE_W || b->y0 < 0.0f || b->y0 >= STAGE_H;
    }
}

/* Before every drawing. A renderer whose drawSprite a screen has replaced places its sprites itself, and
   names them. */
void SwgLayout_Measure(SwgLayout *self, Movie *movie, int own)
{
    const RrView *v = rr_view();
    self->tick++;
    self->count = self->next = 0;
    self->current = NULL;
    self->tall = 0;
    if (!own || movie->stopped)
        return;
    int mode = movie->mode;
    self->measuring = 1;
    movie->mode = movie->root->world.mode = 0;
    MovieController_Draw(movie->root);
    movie->mode = mode;
    self->measuring = 0;
    if (self->anchored || self->count == 0)
        return;
    self->tall = (uint8_t)v->tall;
    if (v->tall)
        solve_tall(self);
    else if (v->x0 < 0.0f || v->y0 < 0.0f)
        solve(self, v);
}

int SwgLayout_Measuring(const SwgLayout *self) { return self->measuring; }

/* ---- drawing ---- */
/* The next thing the movie draws, in the same order both times. The first time it is measured, and 0 says
   that it is not to be drawn. The second time it gets its name, and a text or picture its place; a sprite
   asks SwgLayout_Fit. */
int SwgLayout_Item(SwgLayout *self, MovieController *clip, const SwgPlace *command, int i, int kind, int sprite,
                   SwgPlacement *p)
{
    int part = (int)((uint32_t)(command->key & 0x3ff) << 22 | (uint32_t)(command->item & 0x3fff) << 8 | (uint32_t)(i & 0xff));
    if (self->measuring) {
        measure(self, clip, part, command->key, kind, sprite, p);
        return 0;
    }
    Item *it = self->next < self->count ? &self->items[self->next++] : NULL;
    if (it && (it->clip != clip || it->part != part))
        it = NULL;                              /* the game changed the movie while it was drawn */
    self->current = it;
    if (it && it->fit.placed)
        gfx_place(gfx_frame(), it->fit.at.sx, it->fit.at.ox, it->fit.at.sy, it->fit.at.oy);
    begin_naming(it ? clip : NULL, part, 0.0f, 0.0f);
    if (!it || sprite >= 0)
        return 1;
    SwgMatrix *m = &p->matrix;
    if (it->hidden)
        m->tx = rr_view()->x0 - 4.0f * rr_view()->w;    /* drawn out of sight, which tells its size */
    else {
        m->tx += it->fit.dx;
        m->ty += it->fit.dy;
    }
    if (it->moves) {
        g_swgNaming.fx = m->tx - (float)rr_f2i(m->tx);
        g_swgNaming.fy = m->ty - (float)rr_f2i(m->ty);
    }
    return 1;
}

/* The text or picture that an item is, by its number among the movie's names; -1: none. */
static int text_of(const Item *it, const Movie *movie)
{
    const SwgItem *item = &movie->data->items[it->part >> 8 & 0x3fff];
    return it->sprite < 0 && item->kind == SWG_ITEM_PICTURES ? item->u.picture->index : -1;
}

/* After it was drawn: notes what a text or picture covered. */
void SwgLayout_ItemEnd(SwgLayout *self, const SwgPlacement *p)
{
    const SwgNaming *n = &g_swgNaming;
    Item *it = self->current;
    if (it && it->sprite < 0 && n->x1 >= n->x0) {
        struct SwgSeen *s = find_seen(it->clip, it->part, self->tick);
        s->box = (Box){ n->x0 - p->matrix.tx, n->y0 - p->matrix.ty, n->x1 - p->matrix.tx, n->y1 - p->matrix.ty };
        s->boxed = 1;
        int text = text_of(it, it->clip->owner);
        if (text >= self->nsaid) {
            struct Said *more = SwgHeapAlloc((size_t)(text + 64) * sizeof *more);
            memset(more, 0, (size_t)(text + 64) * sizeof *more);
            if (self->nsaid)
                memcpy(more, self->said, (size_t)self->nsaid * sizeof *more);
            SwgHeapFree(self->said);
            self->said = more;
            self->nsaid = text + 64;
        }
        if (text >= 0)
            self->said[text] = (struct Said){ s->box, 1 };
    }
    self->current = NULL;
    if (self->tall)
        gfx_place(gfx_frame(), 1.0f, 0.0f, 1.0f, 0.0f);
    SwgNameDrawing(NULL, 0);            /* what the game drew there may have left a name */
}

/* Of the sprite in hand; *moves: it was elsewhere a tick ago. */
SwgFit SwgLayout_Fit(const SwgLayout *self, int *moves)
{
    const Item *it = self ? self->current : NULL;
    *moves = it && it->moves;
    return it ? it->fit : (SwgFit){ .scale = 1.0f };
}

/* ---- what was drawn ---- */
int SwgLayout_Count(const SwgLayout *self) { return self->count; }

void SwgLayout_Get(const SwgLayout *self, int i, SwgDrawn *out)
{
    const Item *it = &self->items[i];
    const Box *b = &it->box;
    Box last;
    float s = it->fit.scale;
    int text = text_of(it, it->clip->owner), known = it->known;

    *out = (SwgDrawn){ .clip = it->clip, .sprite = it->sprite, .alpha = it->clip->world.cxform.am };
    if (text >= 0)
        out->text = Movie_GetString(it->clip->owner, SWG_NAMES_PICTURE, text);
    if (!known && text >= 0 && text < self->nsaid && self->said[text].known) {
        /* not drawn here yet, but as large as it was elsewhere (its box is only its origin so far) */
        last = self->said[text].box;
        last = (Box){ b->x0 + last.x0, b->y0 + last.y0, b->x0 + last.x1, b->y0 + last.y1 };
        b = &last;
        known = 1;
    }
    if (!known || it->hidden || it->kind == SWG_DRAWN_NOTHING)
        return;
    out->x0 = (b->x0 - STAGE_W / 2) * s + STAGE_W / 2 + it->fit.dx;
    out->x1 = (b->x1 - STAGE_W / 2) * s + STAGE_W / 2 + it->fit.dx;
    out->y0 = (b->y0 - STAGE_H / 2) * s + STAGE_H / 2 + it->fit.dy;
    out->y1 = (b->y1 - STAGE_H / 2) * s + STAGE_H / 2 + it->fit.dy;
}

/* In an upright window: back by the scale and shift of what is nearest to the point. */
void SwgLayout_Point(const SwgLayout *self, float *x, float *y)
{
    const Item *best = NULL;
    float least = 1e9f;
    if (!self->tall)
        return;
    for (int32_t i = 0; i < self->count; i++) {
        const Item *a = &self->items[i];
        const SwgSpot *s = &a->fit.at;
        if (!a->known || a->hidden || a->wide || a->tall || a->kind == SWG_DRAWN_NOTHING
            || a->clip->world.cxform.am < 0.08f)
            continue;
        float dx = rr_maxf(rr_maxf(a->box.x0 * s->sx + s->ox - *x, *x - a->box.x1 * s->sx - s->ox), 0.0f);
        float dy = rr_maxf(rr_maxf(a->box.y0 * s->sy + s->oy - *y, *y - a->box.y1 * s->sy - s->oy), 0.0f);
        if (dx + dy * 2.0f <= least) {          /* of two, the one in front */
            least = dx + dy * 2.0f;
            best = a;
        }
    }
    if (best) {
        const SwgSpot *s = &best->fit.at;
        *x = SwgTallRowX(s, (*x - s->ox) / s->sx);
        *y = (*y - s->oy) / s->sy;
    }
}
