/* SwgMovie.c: a movie: its clock, its input, the mode it is drawn in, and the actions on its clips. */
#include "swg_int.h"

SwgMatrix g_movieIdentityMatrix = { .a = 1.0f, .d = 1.0f, .m10 = 1.0f, .m15 = 1.0f };
SwgCxform g_movieIdentityCxform = { .rm = 1.0f, .gm = 1.0f, .bm = 1.0f, .am = 1.0f };

/* @from 0x15af2c 0x15b170 */
void Movie_Init(Movie *self, SwgMemory *memory, const SwgData *file, SwgRenderer *r, SwgSound *s,
                ASContext *context, SwgCallback *cb, int frameLength, int currentFollowsHot)
{
    memset(self, 0, sizeof *self);
    self->takesEvents = 1;
    Movie_SetMemory(self, memory);
    Movie_SetRenderer(self, r);
    Movie_SetSound(self, s);
    Movie_SetScriptContext(self, context);
    Movie_SetCallback(self, cb);
    Movie_LoadFile(self, file);
    Movie_SetFrameLength(self, frameLength);
    Movie_SetCurrentFollowsHot(self, currentFollowsHot);
}

/* @from 0x15b3b4 0x15b670 */
void Movie_Fini(Movie *self)
{
    if (self->root)
        SwgMemoryDeleteMovieController(self->memory, self->root);
    self->root = NULL;
}

/* @from 0x15b92c */
void Movie_SetMemory(Movie *self, SwgMemory *m) { self->memory = m; }

/* @from 0x15b9bc */
void Movie_SetRenderer(Movie *self, SwgRenderer *r)
{
    self->renderer = r;
    if (r)
        r->vt->attach(r, self);
}

/* @from 0x15b9f8 */
void Movie_SetSound(Movie *self, SwgSound *s)
{
    self->sound = s;
    if (s)
        s->vt->attach(s, self);
}

/* @from 0x15ba34 */
void Movie_SetScriptContext(Movie *self, ASContext *vm) { self->context = vm; }

/* @from 0x15ba3c */
void Movie_SetCallback(Movie *self, SwgCallback *cb)
{
    self->callback = cb;
    if (cb)
        cb->vt->attach(cb, self);
}

/* @from 0x15ba78 */
void Movie_SetFrameLength(Movie *self, int v) { self->frameLength = v; }

/* @from 0x15ba80 */
void Movie_SetCurrentFollowsHot(Movie *self, int v) { self->currentFollowsHot = (uint8_t)v; }

/* @from 0x15b950 0x15a7b0 */
void Movie_LoadFile(Movie *self, const SwgData *file)
{
    self->data = file;
    self->modesEnabled = (file->flags & SWG_USES_MODES) != 0;
    if (self->callback)
        self->callback->vt->onLoad(self->callback);
}

/* @from 0x15ba88
   Starts over: no keys, no selector, and a new root clip. */
void Movie_Restart(Movie *self)
{
    self->frameClock = (float)self->frameLength;
    memset(self->bits, 0, sizeof self->bits);
    self->lastKey = 0;
    self->elapsed = 0.0f;
    self->selector = NULL;
    if (self->root)
        SwgMemoryDeleteMovieController(self->memory, self->root);
    const SwgData *d = self->data;
    SwgMemorySetUpMovie(self->memory, self, d);
    self->rootName = Movie_FindName(self, SWG_NAMES_CLIP, "_root");
    self->root = SwgMemoryNewMovieController(self->memory, NULL, d, d->items[d->rootItem].u.clip, self->rootName, 0);
    if (self->callback)
        self->callback->vt->onRestart(self->callback);
}

/* @from 0x15bbac
   Keys go to the clips and then to the scripts' key listeners; everything else to the item selector,
   if it is the one the current frame has asked for. */
void Movie_OnEvent(Movie *self, SwgEvent *e)
{
    if (self->stopped || !self->takesEvents)
        return;
    int8_t key = e->a.key;
    switch (e->type) {
    case SWG_EV_POINT:
        self->pointerX = e->a.x;
        self->pointerY = e->y;
        break;
    case SWG_EV_DOWN:
        self->lastKey = key;
        self->bits[(key >> 5) & 7] |= 1u << (key & 31);
        break;
    case SWG_EV_UP:
        self->bits[(key >> 5) & 7] &= ~(1u << (key & 31));
        break;
    }
    switch (e->type) {
    case SWG_EV_DOWN:
        MovieController_OnEvent(self->root, e);
        ReplayKeyDown(SwgMemoryGetReplayer(self->memory));
        break;
    case SWG_EV_UP:
        MovieController_OnEvent(self->root, e);
        ReplayKeyUp(SwgMemoryGetReplayer(self->memory));
        break;
    default:
        if (self->selector && self->selector->index == self->selectorId)
            ItemSelector_RunCommand(self->selector, e);
        break;
    }
}

/* @from 0x15bd20
   Lets time pass: as many frames as have come due. */
void Movie_Update(Movie *self, float dt)
{
    if (self->paused || self->stopped)
        return;
    self->elapsed += dt;
    if (self->callback)
        self->callback->vt->beginUpdate(self->callback);
    while ((float)self->frameLength <= self->frameClock) {
        Movie_SetSelector(self, -1, NULL);
        self->frameClock -= (float)self->frameLength;
        SwgPlacement whole = { g_movieIdentityMatrix, g_movieIdentityCxform, 0 };
        MovieController_Update(self->root, &whole);
        Movie_RefreshSelector(self);
    }
    if (self->callback)
        self->callback->vt->endUpdate(self->callback);
    self->frameClock += (float)self->data->frameRate * dt;
}

/* @from 0x15bee8
   mode is what the clip this movie is loaded into is drawn in. */
void Movie_DrawWithMode(Movie *self, int mode)
{
    SwgRenderer *r = self->renderer;
    if (self->stopped || !r)
        return;
    r->vt->beginDraw(r);
    self->mode = mode;
    self->root->world.mode = mode;
    MovieController_Draw(self->root);
    if (mode == 0) {
        if (self->mode == 1) {
            r->vt->leaveMode1(r);
            r->vt->enterMode2(r);
            r->vt->enterMode0(r);
        } else if (self->mode == 2)
            r->vt->enterMode0(r);
    }
    r->vt->endDraw(r);
}

/* @from 0x15c2a4
   A placement is drawn in the mode of what it is in, or else in the one its record asks for. */
void Movie_ApplyMode(Movie *self, SwgPlacement *to, const SwgPlacement *from, int fallback)
{
    SwgRenderer *r = self->renderer;
    if (!r)
        return;
    to->mode = from->mode ? from->mode : fallback;
    if (to->mode == self->mode)
        return;
    switch (to->mode) {
    case 0:
        r->vt->enterMode0(r);
        break;
    case 1:
        r->vt->enterMode1(r);
        break;
    case 2:
        r->vt->leaveMode1(r);
        r->vt->enterMode2(r);
        break;
    }
    self->mode = to->mode;
}

/* ---- names ---- */
/* @from 0x15c0f0
   The member name (SWG_NAMES_MEMBER) that a clip name is known to the scripts by. */
int Movie_GetMovieNameId(const Movie *self, int i) { return self->data->memberNames[i]; }

/* @from 0x15c098 */
const char *Movie_GetString(const Movie *self, int list, int i)
{
    const SwgNameList *l = &self->data->lists[list];
    return i >= 0 && i < l->count ? l->names[i] : "";
}

/* @from 0x15c07c */
int Movie_FindName(const Movie *self, int list, const char *name) { return SwgFindName(self->data, list, name); }

/* ---- the movie's objects ---- */
/* @from 0x15bfe4 */
MovieController *Movie_FindController(Movie *self, int id)
{
    return self->root->id == id ? self->root : MovieController_FindChild(self->root, id, 1);
}

/* @from 0x15c014 */
ButtonController *Movie_FindObject(Movie *self, int id) { return SwgMemoryGetButtonController(self->memory, id); }

/* @from 0x15c03c */
ItemSelector *Movie_GetSelector(Movie *self, int id) { return SwgMemoryGetItemSelector(self->memory, id); }

/* @from 0x15c064 */
int Movie_GetSelectorId(const Movie *self) { return self->selector ? self->selector->index : -1; }

/* @from 0x15c1c4
   A frame's script asks for an item selector; -1 none. */
void Movie_SetSelector(Movie *self, int id, MovieController *clip)
{
    self->selectorId = id;
    if (id != -1) {
        self->selectorClip = clip;
        self->selectorFrame = MovieController_GetShownFrame(clip);
    }
}

/* @from 0x15c200 */
void Movie_RefreshSelector(Movie *self)
{
    if (self->selectorId == -1) {
        self->selector = NULL;
        return;
    }
    ItemSelector *s = Movie_GetSelector(self, self->selectorId);
    s->clip = self->selectorClip;
    s->clipFrame = self->selectorFrame;
    if (s != self->selector) {
        self->selector = s;
        RefreshHotItem(s);
    }
}

/* @from 0x15c278 */
int Movie_TestBit(const Movie *self, int8_t key) { return self->bits[(key >> 5) & 7] >> (key & 31) & 1; }

/* ---- to the callback and the script player ---- */
/* @from 0x15c104 */
void Movie_CallFunction(Movie *self, int name, MovieController *clip, void *provider)
{
    if (self->callback)
        self->callback->vt->runCommand(self->callback, name, clip, provider);
}

/* @from 0x15c13c */
void Movie_PassActionData(Movie *self, const uint8_t *data, MovieController *clip, void *provider)
{
    if (self->callback)
        self->callback->vt->passActionData(self->callback, data, clip, provider);
}

/* @from 0x15c35c */
int Movie_PlayStream(Movie *self, const char *name, const char *arg, char *out, int size)
{
    return PlayReplayStream(SwgMemoryGetReplayer(self->memory), self->root, name, arg, out, size);
}

/* ---- actions ---- */
/* @from 0x15c174 */
void Movie_ClearQueuedCommands(Movie *self) { SwgMemoryClearCommands(self->memory); }

/* @from 0x15c19c */
void Movie_RemoveQueuedCommands(Movie *self, int id) { SwgMemoryRemoveCommands(self->memory, id); }

/* @from 0x15c520 0x15c8a4 0x15c698 0x15cac8 0x15cce0 0x15cf1c 0x15d154
   Acts on the clip if it is there. The action is queued when it is not, and also when now is set: then
   it is done again on every clip of that name that is made. */
static int act(Movie *m, int id, int now, MovieCommand *c)
{
    MovieController *clip = Movie_FindController(m, id);
    if (clip)
        MovieCommand_Execute(c, clip);
    if (!clip || now) {
        MovieCommand *queued = SWG_NEW(MovieCommand);
        *queued = *c;
        queued->id = id;
        queued->immediate = (uint8_t)now;
        SwgMemorySubmitCommand(m->memory, queued);
    }
    return clip != NULL;
}

static int act_pair(Movie *m, int id, int now, SwgAction action, float x, float y)
{
    return act(m, id, now, &(MovieCommand){ .action = action, .arg.f = { x, y } });
}

static int act_int(Movie *m, int id, int now, SwgAction action, int v)
{
    return act(m, id, now, &(MovieCommand){ .action = action, .arg.i = v });
}

/* @from 0x15c83c */
int Movie_QueueTranslate(Movie *m, int id, float x, float y, int now) { return act_pair(m, id, now, SWG_DO_TRANSLATE, x, y); }
/* @from 0x15c870 */
int Movie_QueueSetPosition(Movie *m, int id, float x, float y, int now) { return act_pair(m, id, now, SWG_DO_SET_POSITION, x, y); }
/* @from 0x15ca34 */
int Movie_QueueRotate(Movie *m, int id, float degrees, int now) { return act_pair(m, id, now, SWG_DO_ROTATE, degrees, 0.0f); }
/* @from 0x15ca60 */
int Movie_QueueScale(Movie *m, int id, float x, float y, int now) { return act_pair(m, id, now, SWG_DO_SCALE, x, y); }
/* @from 0x15ca94 */
int Movie_QueueSetScale(Movie *m, int id, float x, float y, int now) { return act_pair(m, id, now, SWG_DO_SET_SCALE, x, y); }
/* @from 0x15cc88 */
int Movie_QueueSetMatrix(Movie *m, int id, const SwgMatrix *mtx, int now)
{
    return act(m, id, now, &(MovieCommand){ .action = SWG_DO_SET_MATRIX, .arg.matrix = *mtx });
}
/* @from 0x15ccb4 */
int Movie_QueueSetAlpha(Movie *m, int id, float a, int now) { return act_pair(m, id, now, SWG_DO_SET_ALPHA, a, 0.0f); }
/* @from 0x15cea8 */
int Movie_QueueSetCxform(Movie *m, int id, const SwgCxform *c, int now)
{
    return act(m, id, now, &(MovieCommand){ .action = SWG_DO_SET_CXFORM, .arg.cxform = *c });
}
/* @from 0x15ced4 */
int Movie_QueueStop(Movie *m, int id, int now) { return act_int(m, id, now, SWG_DO_STOP, 0); }
/* @from 0x15cef8 */
int Movie_QueuePlay(Movie *m, int id, int now) { return act_int(m, id, now, SWG_DO_PLAY, 0); }
/* @from 0x15d0ac */
int Movie_QueueGotoFrame(Movie *m, int id, int frame, int now) { return act_int(m, id, now, SWG_DO_GOTO_FRAME, frame); }
/* @from 0x15d0dc */
int Movie_QueueNextFrame(Movie *m, int id, int now) { return act_int(m, id, now, SWG_DO_NEXT_FRAME, 0); }
/* @from 0x15d100 */
int Movie_QueuePrevFrame(Movie *m, int id, int now) { return act_int(m, id, now, SWG_DO_PREV_FRAME, 0); }
/* @from 0x15d124 */
int Movie_QueueGotoLabel(Movie *m, int id, int label, int now) { return act_int(m, id, now, SWG_DO_GOTO_LABEL, label); }
/* @from 0x15d2e4 */
int Movie_QueueSetVisible(Movie *m, int id, int visible, int now) { return act_int(m, id, now, SWG_DO_SET_VISIBLE, visible != 0); }
