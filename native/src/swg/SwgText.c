/* SwgText.c: the text drawer: messages of the message file laid out into glyphs and drawn.
 *
 * Laying out a text is slow and a screen draws the same texts in the same order every frame, so the
 * last twenty are kept by their place in that order (the ring). */
#include "swg_int.h"
#include "rr/rr_os.h"
#include "system/PromptText.h"

SwgTextDrawer g_swgTextDrawer;

/* The message file writes its lines and glyphs in the same records under names of its own. */
_Static_assert(sizeof(SwgTextLine) == sizeof(MsgLine) && offsetof(SwgTextLine, glyph) == offsetof(MsgLine, g)
               && offsetof(SwgTextRecord, group) == offsetof(MsgLayout, line), "SwgTextRecord is a MsgLayout");
static int lay_out(SwgTextDrawer *self, int key, SwgTextRecord *rec, int width)
{
    return LayOutMessage(self->source, key, (MsgLayout *)rec, width);
}

/* The kept texts are laid out again once the player's buttons have other names (PromptText.h). */
static void follow_prompts(SwgTextDrawer *self)
{
    static uint32_t version;

    if (version != os_pad_prompt_version()) {
        version = os_pad_prompt_version();
        memset(self->key, 0xff, sizeof self->key);
        self->measuredKey = -1;
    }
}

/* @from 0x04d708 */
void SwgPlayerStaticConstruct(void) { SwgTextDrawerConstruct(&g_swgTextDrawer); }

/* @from 0x04d728 */
void SwgPlayerStaticDestroy(void) { SwgTextDrawerDestruct(&g_swgTextDrawer); }

/* @from 0x046684 0x0466ac */
void SwgTextDrawerConstruct(SwgTextDrawer *self)
{
    self->source = NULL;
    self->measured = NULL;
    self->records = NULL;
    SwgTextDrawerInit(self);
}

/* @from 0x0466d4 0x0466f0 */
void SwgTextDrawerDestruct(SwgTextDrawer *self) { SwgTextDrawerRelease(self); }

/* @from 0x04670c
   Makes the drawer's message source and records when it has none, all kept texts empty. */
void SwgTextDrawerInit(SwgTextDrawer *self)
{
    self->measuredKey = -1;
    self->measuredWidth = -1;
    if (self->source || self->measured)
        return;
    self->source = CMessageText_New();
    self->measured = calloc(1, sizeof *self->measured);
    self->records = calloc(SWG_TEXT_RING, sizeof *self->records);
    for (int i = 0; i < SWG_TEXT_RING; i++) {
        self->key[i] = -1;
        for (int j = 0; j < SWG_TEXT_REFS; j++)
            self->refs[j][i] = -1;
        self->width[i] = -1;
    }
    self->next = 0;
    self->dirty = 0;
}

/* @from 0x0467ec */
void SwgTextDrawerRelease(SwgTextDrawer *self)
{
    if (self->source)
        CMessageText_Delete(self->source);
    self->source = NULL;
    free(self->measured);
    self->measured = NULL;
    free(self->records);
    self->records = NULL;
}

/* @from 0x04686c */
void SwgSetWrapLimit(SwgTextDrawer *self, int v) { self->source->wrapLimit = v; }

/* @from 0x046878 */
void SwgAttachMessageFile(SwgTextDrawer *self, void *file) { AttachMessageFile(self->source, file); }

/* @from 0x046894
   Puts a message number into an argument. A number that is the same as last time for the text in
   turn leaves the kept layout valid. */
void SwgSetTextRef(SwgTextDrawer *self, int index, int ref)
{
    if (self->refs[index][self->next] != ref) {
        self->refs[index][self->next] = ref;
        self->dirty = 1;
    }
    SetMessageArgId(self->source, index, ref);
}

/* @from 0x0468e8 */
void SwgSetText(SwgTextDrawer *self, int index, const char *text, int unused)
{
    self->dirty = 1;
    SetMessageArgAscii(self->source, index, text, unused);
}

/* @from 0x046910 */
void SwgSetTextSjis(SwgTextDrawer *self, int index, const char *text, int font)
{
    self->dirty = 1;
    SetMessageArgSjis(self->source, index, (const uint8_t *)text, font);
}

/* @from 0x046938 */
void SwgSetTextWide(SwgTextDrawer *self, int index, const uint16_t *text, int font)
{
    self->dirty = 1;
    SetMessageArgText(self->source, index, text, font);
}

/* @from 0x046960 */
void SwgLayOutText(SwgTextDrawer *self, SwgTextRecord *rec, int *page, int key, int width)
{
    *page = lay_out(self, key, rec, width);
}

/* @from 0x046c78 */
void SwgResetTextRing(SwgTextDrawer *self)
{
    self->next = 0;
    self->dirty = 0;
}

/* @from 0x046c84 */
int SwgGetTextRingSlot(const SwgTextDrawer *self) { return self->next; }

/* @from 0x046c8c
   The length of a text of one line; 0 when it has more or cannot be laid out. */
int SwgMeasureText(SwgTextDrawer *self, int key, int width)
{
    SwgTextRecord *rec = self->measured;
    self->page = lay_out(self, key, rec, width);
    if (self->page == -1)
        return 0;
    self->measuredKey = key;
    self->measuredWidth = width;
    if (rec->groups != 1)
        return 0;
    int length = 0;
    for (int i = 0; i < rec->group[0].count; i++)
        length += rec->group[0].glyph[i].u1 - rec->group[0].glyph[i].u0;
    return length;
}

/* @from 0x046d50 */
int SwgCountTextLines(SwgTextDrawer *self, int key, int width)
{
    follow_prompts(self);
    if (key != self->measuredKey || width != self->measuredWidth) {
        self->page = lay_out(self, key, self->measured, width);
        if (self->page == -1)
            return 0;
        self->measuredKey = key;
        self->measuredWidth = width;
    }
    return self->measured->groups;
}

/* ---- drawing ---- */

/* A text while it is drawn. */
typedef struct TextRun {
    GfxList *list;
    void *const *textures;
    int page;                           /* the text's first texture */
    int current;                        /* the page number of the glyph drawn last */
    float r, g, b, a;
    float px[2], py[2], u[2], v[2];     /* the glyph in hand */
    uint32_t look;                      /* what the text shows, for its name */
    int named;                          /* the buttons it names (system/PromptText.h) */
    float x0, y0, x1, y1;               /* and where it is on the screen */
} TextRun;

/* All that makes the text look as it does: another text of the same place gets another name. */
static uint32_t text_look(const SwgTextRecord *rec, int page)
{
    uint32_t h = swg_look(0x811c9dc5u, (uint32_t)page);
    for (int i = 0; i < rec->groups; i++)
        for (int j = 0; j < rec->group[i].count; j++) {
            const SwgGlyph *g = &rec->group[i].glyph[j];
            h = swg_look(h, (uint32_t)(uint16_t)g->u0 << 16 | (uint16_t)g->v0);
            h = swg_look(h, (uint32_t)(uint16_t)g->x << 16 | (uint16_t)g->y);
        }
    return h;
}

static void run_begin(TextRun *t, const SwgTextRecord *rec, void *const *textures, int page, float r, float g,
                      float b, float a)
{
    t->list = gfx_frame();
    t->textures = textures;
    t->page = page;
    /* The original starts with the page number of the text, not 0: a text whose page is not 0
       sends its texture once more at the first glyph. */
    t->current = page;
    t->r = r;
    t->g = g;
    t->b = b;
    t->a = a;
    SwgSetBlendMode(-1);
    SwgSendTexture(textures[page]);
    t->named = rec->groups > 0 && rec->group[0].count > 0 ? (uint16_t)(rec->group[0].glyph[0].unk_0c >> 16) : 0;
    t->x0 = t->y0 = 1e9f;
    t->x1 = t->y1 = -1e9f;
    t->look = g_swgNaming.owner ? text_look(rec, page) : 0;
    swg_name(t->list, t->look);
}

static int run_end(TextRun *t)
{
    if (t->named && t->x1 >= t->x0)
        PromptTextDrawn(t->named, t->x0, t->y0, t->x1, t->y1);
    swg_name_end(t->list);
    return 1;
}

/* The corners of a glyph in its texture, which is sent when it is another one. */
static void run_glyph(TextRun *t, const SwgGlyph *g)
{
    t->u[0] = g->u0;
    t->u[1] = g->u1;
    int number = g->v0 / 1000;          /* the texture page */
    if (number != t->current) {
        t->current = number;
        SwgSendTexture(t->textures[t->page + number * 10]);
    }
    t->v[0] = g->v0 % 1000;
    t->v[1] = g->v1 % 1000;
}

/* @from 0x0463a4
   Draws the glyph in hand, unless it lies beside the window. A text with a name is always drawn whole:
   its glyphs find those of the tick before by their number. */
static void run_draw(TextRun *t)
{
    const SwgNaming *n = &g_swgNaming;
    const RrView *view = rr_view();
    float left = t->px[0] + n->fx, right = t->px[1] + n->fx;
    swg_covers(left, t->py[0] + n->fy, right, t->py[1] + n->fy);
    if (t->named && t->a > 0.2f && right > view->x0 && left < view->x1) {
        t->x0 = rr_minf(t->x0, left);
        t->y0 = rr_minf(t->y0, t->py[0]);
        t->x1 = rr_maxf(t->x1, right);
        t->y1 = rr_maxf(t->y1, t->py[1]);
    }
    if (!n->owner && (left > view->x1 || right < view->x0))
        return;
    GfxVtx *q = gfx_vtx(2);
    for (int i = 0; i < 2; i++)
        q[i] = (GfxVtx){ .x = i ? right : left, .y = t->py[i] + n->fy, .z = 65535.0f, .u = t->u[i], .v = t->v[i] };
    gfx_color(t->list, swg_color(t->r, t->g, t->b, t->a));
    gfx_draw_2d(t->list, GFX_SPRITES, GFX_V_UV, q, 2);
}

/* A glyph of its own size at (x, y) + its place in the text. */
static void run_place(TextRun *t, const SwgGlyph *g, int x, int y)
{
    run_glyph(t, g);
    t->px[0] = g->x + x;
    t->px[1] = g->x + (t->u[1] - t->u[0]) + x;
    t->py[0] = g->y + y;
    t->py[1] = g->y + (t->v[1] - t->v[0]) + y;
}

/* The advance of a scaled line: at is where the glyph starts, before the line's own left edge is
   added; behind it comes the gap the text has there at full size. */
static int scaled_width(const TextRun *t, float sx) { return (int)((t->u[1] - t->u[0]) * sx); }
static int scaled_gap(const TextRun *t, const SwgTextLine *line, int j)
{
    if (j == line->count - 1)
        return 0;
    return line->glyph[j + 1].x - (line->glyph[j].x + (t->u[1] - t->u[0]));
}
static void scaled_rows(TextRun *t, int top, float sy, int y)
{
    t->py[0] = top + y;
    t->py[1] = top + (int)((t->v[1] - t->v[0]) * sy) + y;
}

static int lower(int a, float b) { return (float)a < b ? (int)b : a; }

/* The text in turn: the kept one, or, when that is another or an argument has changed, laid out
   now. Moves the ring on. NULL: it is right of the window or there is no such message. */
static const SwgTextRecord *next_text(SwgTextDrawer *self, int x, int key, int width)
{
    if ((float)x > rr_view()->x1)
        return NULL;
    int slot = self->next;
    SwgTextRecord *rec = &self->records[slot];
    self->page = self->pages[slot];
    follow_prompts(self);
    if (key != self->key[slot] || width != self->width[slot] || self->dirty) {
        self->page = lay_out(self, key, rec, width);
        if (self->page == -1)
            return NULL;
        self->key[slot] = key;
        self->width[slot] = width;
        self->pages[slot] = self->page;
    }
    self->dirty = 0;
    self->next = slot + 1 >= SWG_TEXT_RING ? 0 : slot + 1;
    return rec;
}

/* The fade of the texts that appear glyph by glyph. The alpha takes each glyph's factor on top of
   those before it. */
static void run_fade(TextRun *t, float from, float *along, float step)
{
    t->a *= rr_clampf(from - *along, 0.0f, 1.0f);
    *along += step;
}

/* Every line starts one row below the lowest glyph drawn so far. offsets: an x for each line, or
   NULL. */
static void draw_lines(TextRun *t, const SwgTextRecord *rec, int x, int y, const int *offsets)
{
    int bottom = 0;
    for (int i = 0; i < rec->groups; i++) {
        const SwgTextLine *line = &rec->group[i];
        int left = offsets && line->count > 0 ? x + offsets[i] : x;
        for (int j = 0; j < line->count; j++) {
            run_place(t, &line->glyph[j], left, y);
            bottom = lower(bottom, t->py[1]);
            run_draw(t);
        }
        y = bottom + 1;
    }
}

/* @from 0x04699c */
int SwgDrawLaidOutText(void *unused, int x, int y, const SwgTextRecord *rec, int page, void *const *textures,
                       float r, float g, float b, float a)
{
    TextRun t;
    run_begin(&t, rec, textures, page, r, g, b, a);
    draw_lines(&t, rec, x, y, NULL);
    return run_end(&t);
}

/* @from 0x0477b0 */
int SwgDrawText(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width,
                void *const *textures)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    draw_lines(&t, rec, x, y, NULL);
    return run_end(&t);
}

/* @from 0x047b84 */
int SwgDrawTextLineOffsets(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key,
                           const int *offsets, int width, void *const *textures)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    draw_lines(&t, rec, x, y, offsets);
    return run_end(&t);
}

/* @from 0x046de0
   Each line is centred on x. A line without glyphs leaves the next one where it would have been. */
int SwgDrawTextCentred(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width,
                       void *const *textures)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    int bottom = 0, previous = 0;
    for (int i = 0; i < rec->groups; i++) {
        const SwgTextLine *line = &rec->group[i];
        int length = 0;
        for (int j = 0; j < line->count; j++)
            length += line->glyph[j].u1 - line->glyph[j].u0;
        for (int j = 0; j < line->count; j++) {
            run_place(&t, &line->glyph[j], x - length / 2, y);
            bottom = lower(bottom, t.py[1]);
            run_draw(&t);
        }
        if (bottom == 0)
            bottom = previous;
        y = bottom + 1;
        previous = bottom;
    }
    return run_end(&t);
}

/* @from 0x047248 */
int SwgDrawTextScaled(SwgTextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a,
                      int key, int width, void *const *textures)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    int bottom = 0, previous = 0;
    int top = rec->group[0].glyph[0].y;
    for (int i = 0; i < rec->groups; i++) {
        const SwgTextLine *line = &rec->group[i];
        int at = line->glyph[0].x;
        float left = 0;
        for (int j = 0; j < line->count; j++)
            left += (line->glyph[j].u1 - line->glyph[j].u0) * sx;
        left = x - left * 0.5f;
        for (int j = 0; j < line->count; j++) {
            run_glyph(&t, &line->glyph[j]);
            t.px[0] = (int)(at + left);
            at += scaled_width(&t, sx);
            t.px[1] = (int)(at + left);
            at += scaled_gap(&t, line, j);
            scaled_rows(&t, top, sy, y);
            bottom = lower(bottom, t.py[1]);
            run_draw(&t);
        }
        if (bottom == 0)
            bottom = previous;
        y = bottom + 1;
        previous = bottom;
    }
    return run_end(&t);
}

/* Lines scaled from their left edge at x; with step not 0 fading along the text. */
static void draw_scaled_left(TextRun *t, const SwgTextRecord *rec, int x, int y, float sx, float sy,
                             int fading, float from, float step)
{
    int bottom = 0;
    float along = 0;
    int top = rec->group[0].glyph[0].y;
    for (int i = 0; i < rec->groups; i++) {
        const SwgTextLine *line = &rec->group[i];
        int at = line->glyph[0].x;
        for (int j = 0; j < line->count; j++) {
            run_glyph(t, &line->glyph[j]);
            t->px[0] = at + x;
            at += scaled_width(t, sx);
            t->px[1] = at + x;
            at += scaled_gap(t, line, j);
            scaled_rows(t, top, sy, y);
            bottom = lower(bottom, t->py[1]);
            if (fading)
                run_fade(t, from, &along, step);
            run_draw(t);
        }
        y = bottom + 1;
    }
}

/* @from 0x047f7c */
int SwgDrawTextScaledLeft(SwgTextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a,
                          int key, int width, void *const *textures)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    draw_scaled_left(&t, rec, x, y, sx, sy, 0, 0, 0);
    return run_end(&t);
}

/* @from 0x048410 */
int SwgDrawTextFading(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width,
                      void *const *textures, float from, float step)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    int bottom = 0;
    float along = 0;
    for (int i = 0; i < rec->groups; i++) {
        const SwgTextLine *line = &rec->group[i];
        for (int j = 0; j < line->count; j++) {
            run_place(&t, &line->glyph[j], x, y);
            bottom = lower(bottom, t.py[1]);
            run_fade(&t, from, &along, step);
            run_draw(&t);
        }
        y = bottom + 1;
    }
    return run_end(&t);
}

/* @from 0x048838 */
int SwgDrawTextScaledFading(SwgTextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a,
                            int key, int width, void *const *textures, float from, float step)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    draw_scaled_left(&t, rec, x, y, sx, sy, 1, from, step);
    return run_end(&t);
}

/* The scrolling drawers draw the text's first line once round, followed by gap free pixels; *scroll
   is brought back into the round. */
static float scroll_round(float *scroll, int length)
{
    if (*scroll > 0)
        *scroll -= length;
    if (*scroll < -length)
        *scroll += length;
    return *scroll;
}
static int line_length(const SwgTextLine *line)
{
    if (line->count < 1)
        return 0;
    const SwgGlyph *last = &line->glyph[line->count - 1];
    return (last->x - line->glyph[0].x) + (last->u1 - last->u0);
}

/* A text that runs is drawn on whole pixels, or, with a name, where it is exactly: then it runs smoothly. */
static float run_place_of(float at) { return g_swgNaming.owner ? at : (float)(int)at; }
/* Its glyphs come and go at the ends, so each has a name of its own. */
static void run_name(TextRun *t, int glyph) { swg_name(t->list, swg_look(t->look, (uint32_t)glyph + 1)); }

/* Cuts the glyph in hand to the window; 0 when nothing of it is left. sx: how its texture is
   scaled. */
static int cut_to_window(TextRun *t, int left, int width, float sx)
{
    if (t->px[1] < left || t->px[0] > left + width)
        return 0;
    if (t->px[0] < left) {
        t->u[0] += run_place_of((left - t->px[0]) / sx);
        t->px[0] = left;
    }
    if (t->px[1] > left + width) {
        t->u[1] -= run_place_of((t->px[1] - left - width) / sx);
        t->px[1] = left + width;
    }
    return 1;
}

static void draw_scrolling(TextRun *t, const SwgTextLine *line, int x, int y, int left, int width, int gap,
                           float *scroll)
{
    int length = line_length(line) + gap;
    int top = line->glyph[0].y;
    float shift = scroll_round(scroll, length);
    for (int j = 0; j < line->count; j++) {
        const SwgGlyph *g = &line->glyph[j];
        run_glyph(t, g);
        float w = t->u[1] - t->u[0];
        t->px[0] = run_place_of(g->x + x + shift);
        if (t->px[0] < x - w)
            t->px[0] += length;
        else if (t->px[0] > x + length)
            t->px[0] -= length;
        t->px[1] = w + t->px[0];
        t->py[0] = top + y;
        t->py[1] = top + (t->v[1] - t->v[0]) + y;
        if (cut_to_window(t, left, width, 1.0f)) {
            run_name(t, j);
            run_draw(t);
        }
    }
}

/* @from 0x048d1c */
int SwgDrawTextScrolling(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width,
                         int gap, void *const *textures, float *scroll)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    draw_scrolling(&t, &rec->group[0], x, y, x, width, gap, scroll);
    return run_end(&t);
}

/* @from 0x049188
   The window's left edge is apart from the text's x. */
int SwgDrawTextScrollingLine(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key,
                             int left, int width, int gap, void *const *textures, float *scroll)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    draw_scrolling(&t, &rec->group[0], x, y, left, width, gap, scroll);
    return run_end(&t);
}

/* @from 0x049600 */
int SwgDrawTextScaledScrolling(SwgTextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b,
                               float a, int key, int width, int gap, void *const *textures, float *scroll)
{
    const SwgTextRecord *rec = next_text(self, x, key, width);
    if (!rec)
        return 0;
    TextRun t;
    run_begin(&t, rec, textures, self->page, r, g, b, a);
    const SwgTextLine *line = &rec->group[0];
    int length = (int)(line_length(line) * sx) + gap;
    int top = line->glyph[0].y;
    float shift = scroll_round(scroll, length);
    for (int j = 0; j < line->count; j++) {
        const SwgGlyph *gl = &line->glyph[j];
        run_glyph(&t, gl);
        int across = (int)((gl->x - line->glyph[0].x) * sx + line->glyph[0].x);
        t.px[0] = run_place_of(across + x + shift);
        if (t.px[0] < x - (t.u[1] - t.u[0]) * sx)
            t.px[0] += length;
        else if (t.px[0] > x + length)
            t.px[0] -= length;
        t.px[1] = scaled_width(&t, sx) + t.px[0];
        scaled_rows(&t, top, sy, y);
        if (cut_to_window(&t, x, width, sx)) {
            run_name(&t, j);
            run_draw(&t);
        }
    }
    return run_end(&t);
}
