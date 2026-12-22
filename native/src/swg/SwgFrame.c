/* SwgFrame.c: drawing what a clip's current frame holds. */
#include "swg_int.h"

/* Where a placed item stands: the clip's place in the world, then the record's. */
static SwgPlacement stand(MovieController *self, const SwgPlace *command, const SwgPlace *cursor)
{
    const SwgPlace *at = cursor ? cursor : command;
    SwgPlacement p;
    p.matrix = swg_mul(&self->world.matrix, at->matrix);
    p.cxform = swg_compose(&self->world.cxform, at->cxform);
    p.mode = 0;
    return p;
}

static SwgLayout *layout_of(const MovieController *self)
{
    return self->owner->renderer ? self->owner->renderer->layout : NULL;
}

static void apply_mode(MovieController *self, SwgPlacement *p, int asked)
{
    if (self->owner->modesEnabled)
        Movie_ApplyMode(self->owner, p, &self->world, asked);
}

/* @from 0x160dec 0x1610c0 0x16122c
   A sprite carries the clip's name in the depth of its matrix while it is drawn. */
static void draw_shapes(MovieController *self, const SwgItem *item, const SwgPlace *command, const SwgPlace *cursor)
{
    SwgRenderer *r = self->owner->renderer;
    SwgPlacement p = stand(self, command, cursor);
    SwgMatrix place = p.matrix;
    apply_mode(self, &p, command->mode);
    SwgLayout *layout = layout_of(self);
    /* Mode 2 draws nothing, and mode 1 a model where red has 1 added. */
    int kind = p.mode == 2 || (p.mode == 1 && rr_f2i(p.cxform.ra) == 1) ? SWG_DRAWN_NOTHING : SWG_DRAWN_THING;
    for (int i = 0; i < item->count; i++) {
        const SwgShape *s = &item->u.shapes[i];
        p.matrix = swg_mul(&place, s->matrix);
        if (layout && !SwgLayout_Item(layout, self, command, i, s->kind == 0 ? kind : SWG_DRAWN_NOTHING, s->sprite, &p))
            continue;
        if (s->kind == 0) {
            p.matrix.depth = (float)self->id;
            r->vt->drawSprite(r, s, &p);
        } else
            r->vt->drawPlainShape(r, s, &p);
        if (layout)
            SwgLayout_ItemEnd(layout, &p);
    }
}

/* @from 0x16137c */
static void draw_texts(MovieController *self, const SwgItem *item, const SwgPlace *command, const SwgPlace *cursor)
{
    SwgRenderer *r = self->owner->renderer;
    SwgPlacement p = stand(self, command, cursor);
    p.matrix = swg_mul(&p.matrix, item->matrix);
    apply_mode(self, &p, command->mode);
    SwgLayout *layout = layout_of(self);
    for (int i = 0; i < item->count; i++) {
        SwgPlacement at = p;
        if (layout && !SwgLayout_Item(layout, self, command, i, SWG_DRAWN_THING, -1, &at))
            continue;
        r->vt->drawText(r, &item->u.texts[i], &at);
        if (layout)
            SwgLayout_ItemEnd(layout, &at);
    }
}

/* @from 0x1616d8 */
static void draw_picture(MovieController *self, const SwgItem *item, const SwgPlace *command, const SwgPlace *cursor)
{
    SwgCallback *cb = self->owner->callback;
    if (!cb)
        return;
    SwgPlacement p = stand(self, command, cursor);
    apply_mode(self, &p, command->mode);
    p.matrix.depth = (float)self->id;
    SwgLayout *layout = layout_of(self);
    if (layout && !SwgLayout_Item(layout, self, command, 0, SWG_DRAWN_THING, -1, &p))
        return;
    cb->vt->drawPicture(cb, self->owner->renderer, self, item->u.picture, &p);
    if (layout)
        SwgLayout_ItemEnd(layout, &p);
}

/* @from 0x161950
   Only a button with a name is offered to the game. */
static void draw_button(MovieController *self, const SwgPlace *command, const SwgPlace *cursor)
{
    SwgCallback *cb = self->owner->callback;
    SwgLayout *layout = layout_of(self);
    if (!cb || (layout && SwgLayout_Measuring(layout)))
        return;
    ButtonController *b = SwgController_AsButton(MovieMemory_GetController(self->memory, command->key));
    if (!b || !Movie_GetString(self->owner, SWG_NAMES_BUTTON, b->shape->name)[0])
        return;
    SwgPlacement p = stand(self, command, cursor);
    p.matrix = swg_mul(&p.matrix, b->shape->matrix);
    apply_mode(self, &p, command->mode);
    cb->vt->drawButton(cb, self->owner->renderer, b, &p);
}

/* @from 0x161cdc */
static void draw_clip(MovieController *self, const SwgPlace *command)
{
    MovieController *c = SwgController_AsClip(MovieMemory_GetController(self->memory, command->key));
    if (!c)
        return;
    apply_mode(self, &c->world, command->mode);
    MovieController_Draw(c);
}

/* @from 0x160d64 */
static void draw_command(MovieController *self, const SwgPlace *command, const SwgPlace *cursor)
{
    const SwgItem *item = &self->file->items[command->item];
    switch (item->kind) {
    case SWG_ITEM_SHAPES:   draw_shapes(self, item, command, cursor); break;
    case SWG_ITEM_TEXTS:    draw_texts(self, item, command, cursor); break;
    case SWG_ITEM_PICTURES: draw_picture(self, item, command, cursor); break;
    case SWG_ITEM_BUTTON:   draw_button(self, command, cursor); break;
    case SWG_ITEM_CLIP:     draw_clip(self, command); break;
    }
}

/* @from 0x160a88 0x160bb4 0x160c00 0x160c4c 0x160c98 0x160ce4 0x160d24
   The first opcode that places nothing ends the drawing: the original's cursor did not step over it. */
void MovieController_Draw(MovieController *self)
{
    if (!self->visible || self->shownFrame < 0 || self->shownFrame >= self->def->nframes)
        return;
    const SwgFrame *f = &self->def->frames[self->shownFrame];
    for (int i = 0; i < f->nops && f->ops[i].op <= SWG_OP_INLINE_CXFORM; i++)
        draw_command(self, f->ops[i].command, f->ops[i].cursor);
    if (self->attachment)
        self->attachment->vt->draw(self->attachment);
    SwgLayout *layout = layout_of(self);
    if (self->child && !(layout && SwgLayout_Measuring(layout)))
        Movie_DrawWithMode(self->child, self->world.mode);
}

/* @from 0x161d88 */
void MovieController_DrawSubClip(MovieController *self, MovieController *clip)
{
    if (MovieController_GetShownFrame(clip) == -1)
        return;
    apply_mode(self, &clip->world, 0);
    MovieController_Draw(clip);
}
