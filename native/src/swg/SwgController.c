/* SwgController.c: a clip: which frame it shows, what that frame places, and where it is. */
#include "swg_int.h"

static void clip_fini(SwgController *c) { MovieController_Fini((MovieController *)c); }
const SwgControllerVtbl g_movieControllerVtbl = { clip_fini, SWG_CONTROLLER_CLIP };

/* @from 0x15d9d4 0x15db40 0x15acf8 */
void MovieController_Init(MovieController *self, Movie *owner, MovieMemory *memory, MovieController *parent,
                          const SwgData *file, const SwgClipDef *def, int id)
{
    memset(self, 0, sizeof *self);
    self->base.vt = &g_movieControllerVtbl;
    self->owner = owner;
    self->memory = memory;
    self->parentClip = parent;
    self->file = file;
    self->def = def;
    self->xf.matrix = g_movieIdentityMatrix;
    self->xf.cxform = g_movieIdentityCxform;
    self->id = id;
    self->playing = 1;
    self->visible = 1;
    self->frame = self->shownFrame = self->scriptedFrame = -1;
    self->current = &g_movieIdentityMatrix;
    self->world.matrix = g_movieIdentityMatrix;
    self->world.cxform = g_movieIdentityCxform;
    for (int i = 0; i < SWG_SLOTS; i++)
        self->slots[i] = -1;
    gfx_object_cut(self);               /* another clip may have been at this address a tick ago */
}

static void delete_clip(MovieController *owner, MovieController *clip)
{
    SwgMemoryDeleteMovieController(owner->memory->memory, clip);
}

/* @from 0x15dcac 0x15dddc 0x15df0c 0x06246c */
void MovieController_Fini(MovieController *self)
{
    for (MovieController *c = self->children, *next; c; c = next) {
        next = c->next;
        delete_clip(self, c);
    }
    if (self->attachment)
        self->attachment->vt->release(self->attachment);
    if (self->child) {
        SwgCallback *cb = self->owner->callback;
        cb->vt->unloadMovie(cb, self->child);
    }
    SwgHeapFree(self->seen);
    self->seen = NULL;
    self->nseen = self->seenCapacity = 0;
}

/* ---- what frame ---- */
/* The clip that plays: the root of the movie loaded into this one, if there is one, and so on down. */
static MovieController *leaf(const MovieController *self)
{
    while (self->child)
        self = self->child->root;
    return (MovieController *)self;
}

/* @from 0x15e044 */
int MovieController_IsPlaying(const MovieController *self) { return leaf(self)->playing; }

/* @from 0x15e078 */
int MovieController_GetLabelFrame(MovieController *self, const char *label)
{
    MovieController *c = leaf(self);
    int id = Movie_FindName(c->owner, SWG_NAMES_LABEL, label);
    return id == -1 ? -1 : MovieController_FindFrame(c, id);
}

/* @from 0x15e0d8 */
int MovieController_FindFrame(MovieController *self, int label) { return SwgClipDef_FindFrame(self->def, label); }

/* @from 0x15e0f4 */
int MovieController_GetShownFrame(const MovieController *self) { return leaf(self)->shownFrame; }

/* @from 0x15e128 */
int MovieController_GetFrameCount(const MovieController *self) { return leaf(self)->def->nframes; }

/* @from 0x15f6dc */
void MovieController_Stop(MovieController *self) { leaf(self)->playing = 0; }

/* @from 0x15f6f8 */
void MovieController_Play(MovieController *self) { leaf(self)->playing = 1; }

static void jump(MovieController *c, int frame)
{
    c->jumped = 1;
    c->frame = frame;
    c->playing = 0;
}

/* @from 0x15f714 */
void MovieController_GotoFrame(MovieController *self, int frame) { jump(leaf(self), frame); }

/* @from 0x15f754 */
void MovieController_NextFrame(MovieController *self) { jump(leaf(self), leaf(self)->frame + 1); }

/* @from 0x15f798 */
void MovieController_PrevFrame(MovieController *self) { jump(leaf(self), leaf(self)->frame - 1); }

/* @from 0x15f7dc */
void MovieController_GotoLabel(MovieController *self, int label)
{
    jump(leaf(self), MovieController_FindFrame(leaf(self), label));
}

/* ---- the tree ---- */
/* @from 0x15e168 */
MovieController *MovieController_FindChild(MovieController *self, int id, int deep)
{
    for (MovieController *c = self->children; c; c = c->next) {
        if (c->id == id)
            return c;
        MovieController *found = deep ? MovieController_FindChild(c, id, 1) : NULL;
        if (found)
            return found;
    }
    return NULL;
}

/* @from 0x15e1f0 */
void MovieController_OnEvent(MovieController *self, const SwgEvent *event)
{
    for (MovieController *c = self->children; c; c = c->next)
        MovieController_OnEvent(c, event);
    if (self->attachment)
        self->attachment->vt->onEvent(self->attachment, event);
    if (self->child) {
        SwgEvent e = *event;
        Movie_OnEvent(self->child, &e);
    }
    if (event->type == SWG_EV_DOWN) {
        for (ButtonController *b = self->buttons; b; b = b->next)
            FireEventTable(b, (uint8_t)event->a.key | 0x1000u);
        MovieController_RunSlot(self, SWG_SLOT_KEYDOWN);
    } else if (event->type == SWG_EV_UP)
        MovieController_RunSlot(self, SWG_SLOT_KEYUP);
}

/* ---- the opcodes of a frame ---- */
/* @from 0x15eed0 0x062494 */
static void place_button(MovieController *self, const SwgItem *item, const SwgPlace *command, const SwgPlace *cursor)
{
    ButtonController *b = SwgMemoryGetButtonController(self->memory->memory, item->u.button->name);
    if (!b)
        return;
    b->cursor = cursor;
    b->command = command;
    b->parent = self;
    MovieMemory_SetController(self->memory, command->key, &b->base);
    b->prev = NULL;
    b->next = self->buttons;
    if (self->buttons)
        self->buttons->prev = b;
    self->buttons = b;
    if (!self->buttonTail)
        self->buttonTail = b;
}

/* @from 0x15ef9c 0x062444
   A clip of the last frame under the same key, of the same kind and name, goes on; otherwise a new one
   is made. */
static void place_clip(MovieController *self, const SwgItem *item, const SwgPlace *command, const SwgPlace *cursor)
{
    const SwgClipDef *def = item->u.clip;
    MovieController *c = SwgController_AsClip(MovieMemory_GetPreviousController(self->memory, command->key));
    if (c && c->def == def && c->id == command->id) {
        if (c->prev)
            c->prev->next = c->next;
        if (c->next)
            c->next->prev = c->prev;
        if (c == self->oldChildren)
            self->oldChildren = c->next;
    } else
        c = SwgMemoryNewMovieController(self->memory->memory, self, self->file, def, command->id, 0);
    c->placedAt = cursor;
    c->placedBy = command;
    MovieMemory_SetController(self->memory, command->key, &c->base);
    c->next = NULL;
    c->prev = self->childTail;
    if (self->childTail)
        self->childTail->next = c;
    self->childTail = c;
    if (!self->children)
        self->children = c;
}

/* @from 0x15eaa4 0x15eaf0 0x15eb3c 0x15eb88 0x15ebd4 0x15ec14 0x15ec54 0x15ec9c 0x15ed1c 0x15edb0 0x15ee3c */
static void run_op(MovieController *self, const SwgOp *op)
{
    SwgSound *sound = self->owner->sound;
    switch (op->op) {
    case SWG_OP_SCRIPT:
        MovieMemory_QueueScript(self->memory, op->arg[0]);
        break;
    case SWG_OP_SET_SLOT: {
        MovieController *c = SwgController_AsClip(MovieMemory_GetController(self->memory, op->arg[0]));
        if (c)
            MovieController_SetSlot(c, op->arg[1], op->arg[2]);
        break;
    }
    case SWG_OP_START_SOUND:
        if (sound)
            sound->vt->play(sound, Movie_GetString(self->owner, SWG_NAMES_MEMBER,
                                                   self->file->items[op->arg[0]].u.sound), 1, 0.0f);
        break;
    case SWG_OP_STOP_SOUND:
        if (sound)
            sound->vt->stop(sound, Movie_GetString(self->owner, SWG_NAMES_MEMBER,
                                                   self->file->items[op->arg[0]].u.sound));
        break;
    default: {
        const SwgItem *item = &self->file->items[op->command->item];
        if (item->kind == SWG_ITEM_BUTTON)
            place_button(self, item, op->command, op->cursor);
        else if (item->kind == SWG_ITEM_CLIP)
            place_clip(self, item, op->command, op->cursor);
        break;
    }
    }
}

/* @from 0x15e2e0
   One step of the clip: goes on a frame, takes its place from its parent, builds the lists of what the
   frame holds, and runs the frame's scripts once. A script may send the clip to another frame: then
   that one is built too, until it stays. */
void MovieController_Update(MovieController *self, const SwgPlacement *parent)
{
    MovieMemory *memory = self->memory;
    Replay *replay = SwgMemoryGetReplayer(memory->memory);
    int before = self->shownFrame;

    if (MovieController_IsPlaying(self) && !self->jumped)
        self->frame++;
    const SwgPlace *at = self->placedAt ? self->placedAt : self->placedBy;
    if (at) {
        self->current = at->matrix;
        self->world.matrix = swg_mul(&parent->matrix, at->matrix);
        self->world.cxform = swg_compose(&parent->cxform, at->cxform);
    } else {
        self->current = &g_movieIdentityMatrix;
        self->world.matrix = parent->matrix;
        self->world.cxform = parent->cxform;
    }
    do {
        if (self->frame < 0 || self->frame >= self->def->nframes)
            self->frame = 0;
        self->oldChildren = self->children;
        self->children = self->childTail = NULL;
        self->buttons = self->buttonTail = NULL;
        MovieMemory_SwapControllers(memory);
        MovieMemory_ClearQueuedScripts(memory);
        self->shownFrame = self->started ? self->frame : 0;
        if (self->shownFrame < self->def->nframes) {
            const SwgFrame *f = &self->def->frames[self->shownFrame];
            for (int i = 0; i < f->nops; i++) {
                self->cursor = &f->ops[i];
                run_op(self, self->cursor);
            }
        }
        for (MovieController *c = self->oldChildren, *next; c; c = next) {
            next = c->next;
            delete_clip(self, c);
        }
        self->oldChildren = NULL;
        if (!self->started) {
            MovieController_RunSlot(self, SWG_SLOT_LOAD);
            self->started = 1;
        }
        int n = memory->nscripts;
        if (n > 0) {
            if (self->scriptedFrame != self->shownFrame || self->jumped) {
                for (int i = 0; i < n; i++)
                    RunReplayScript(replay, memory->scripts[i], self);
                self->scriptedFrame = self->shownFrame;
            }
            MovieMemory_ClearQueuedScripts(memory);
        } else
            self->scriptedFrame = -1;
    } while (self->shownFrame != self->frame);
    /* Neither the next frame nor the one before, but another part of the clip: a jump. */
    if (before >= 0 && (self->shownFrame > before + 1 || self->shownFrame < before - 1))
        swg_cut(self);

    self->world.matrix = swg_mul(&self->world.matrix, &self->xf.matrix);
    self->world.cxform = swg_compose(&self->world.cxform, &self->xf.cxform);
    for (MovieController *c = self->children; c; c = c->next)
        MovieController_Update(c, &self->world);
    if (self->attachment)
        self->attachment->vt->update(self->attachment);
    if (self->child) {
        self->child->root->xf.matrix = self->world.matrix;
        self->child->root->xf.cxform = self->world.cxform;
        Movie_Update(self->child, 1.0f);
    }
    MovieController_RunSlot(self, SWG_SLOT_FRAME);
    if (self->shownFrame == self->frame)
        self->jumped = 0;
}

/* @from 0x15ea7c */
void MovieController_UpdateChild(MovieController *self, MovieController *child)
{
    MovieController_Update(child, &self->world);
}

/* ---- event scripts ---- */
/* @from 0x15f10c */
void MovieController_SetSlot(MovieController *self, int slot, int script) { self->slots[slot] = script; }

/* @from 0x15f11c */
int MovieController_GetSlot(const MovieController *self, int slot) { return self->slots[slot]; }

/* @from 0x15f12c */
void MovieController_RunSlot(MovieController *self, int slot)
{
    if (self->slots[slot] != -1)
        RunReplayScript(SwgMemoryGetReplayer(self->memory->memory), self->slots[slot], self);
}

/* ---- where it is ---- */
/* @from 0x15f190 */
void MovieController_GetPosition(const MovieController *self, float *x, float *y)
{
    *x = self->current->tx + self->xf.matrix.tx;
    *y = self->current->ty + self->xf.matrix.ty;
}

/* @from 0x15f1bc */
void MovieController_SetPosition(MovieController *self, float x, float y)
{
    self->xf.matrix.tx = x - self->current->tx;
    self->xf.matrix.ty = y - self->current->ty;
}

/* @from 0x15f1e8 */
void MovieController_ToWorld(const MovieController *self, float *x, float *y) { swg_apply(&self->world.matrix, x, y); }

/* @from 0x15f238 */
void MovieController_ToLocal(const MovieController *self, float *x, float *y)
{
    SwgMatrix inv = swg_invert(&self->world.matrix);
    swg_apply(&inv, x, y);
}

/* @from 0x15f3bc */
void MovieController_ToPlaced(MovieController *self, float *x, float *y, const SwgMatrix *shape,
                              const SwgPlace *command, const SwgPlace *cursor)
{
    const SwgPlace *at = cursor ? cursor : command;
    SwgMatrix placed = at ? swg_mul(&self->world.matrix, at->matrix) : self->world.matrix;
    SwgMatrix whole = swg_mul(&placed, shape);
    SwgMatrix inv = swg_invert(&whole);
    swg_apply(&inv, x, y);
}

/* @from 0x15d3dc */
void MovieController_SetVisible(MovieController *self, int v) { self->visible = v != 0; }

/* @from 0x15d3e8 */
void MovieController_Translate(MovieController *self, float dx, float dy)
{
    self->xf.matrix.tx += dx;
    self->xf.matrix.ty += dy;
}

/* @from 0x15d410 */
void MovieController_Rotate(MovieController *self, float degrees)
{
    float r = degrees * 3.14159274f / 180.0f;
    float c = rr_cosf(r), s = rr_sinf(r);
    self->xf.angle = degrees;
    self->xf.matrix.a = c;
    self->xf.matrix.c = -s;
    self->xf.matrix.b = s;
    self->xf.matrix.d = c;
}

/* @from 0x15d494 */
void MovieController_Scale(MovieController *self, float sx, float sy)
{
    MovieController_SetScale(self, self->xf.matrix.a * sx, self->xf.matrix.d * sy);
}

/* @from 0x15d4bc */
void MovieController_SetScale(MovieController *self, float sx, float sy)
{
    self->xf.matrix.a = sx;
    self->xf.matrix.d = sy;
}

/* @from 0x15d4d0 */
void MovieController_SetMatrix(MovieController *self, const SwgMatrix *m) { self->xf.matrix = *m; }

/* @from 0x15d510 */
void MovieController_SetAlpha(MovieController *self, float a) { self->xf.cxform.am = a; }

/* @from 0x15d51c */
void MovieController_SetCxform(MovieController *self, const SwgCxform *c) { self->xf.cxform = *c; }

/* ---- making and unmaking ---- */
/* @from 0x15fa60 */
MovieController *MovieController_Clone(MovieController *self, MovieController *parent)
{
    MovieController *c = SwgMemoryNewMovieController(self->memory->memory, parent, self->file, self->def, -1, 1);
    c->placedAt = self->placedAt;
    c->placedBy = self->placedBy;
    memcpy(c->slots, self->slots, sizeof c->slots);
    return c;
}

/* @from 0x15faf0 */
MovieController *MovieController_CreateNested(MovieController *self, int i)
{
    const SwgData *d = self->file;
    return SwgMemoryNewMovieController(self->memory->memory, self, d, d->items[d->nested[i]].u.clip, -1, 1);
}

/* @from 0x15fb50
   With defer the clip is only marked; its owner takes it down later. */
void MovieController_Release(MovieController *self, int defer)
{
    if (defer)
        self->dying = 1;
    else
        delete_clip(self, self);
}

/* @from 0x15fb94 */
void MovieController_LoadMovie(MovieController *self, const char *name)
{
    SwgCallback *cb = self->owner->callback;
    if (!cb)
        return;
    if (self->child)
        cb->vt->unloadMovie(cb, self->child);
    self->child = cb->vt->loadMovie(cb, name);
    if (self->child)
        self->child->modesEnabled = self->owner->modesEnabled;
}
