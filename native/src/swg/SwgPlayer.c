/* SwgPlayer.c: the player a screen holds: opening and closing a movie, the pad, and the actions on
 * its clips by name. */
#include "swg_int.h"

/* ---- opening and closing ---- */
/* @from 0x04a5d8 0x04a5f4 */
void SwgMovieConstruct(SwgPlayer *self) { SwgMovieInit(self); }

/* @from 0x04a610 0x04a618
   The movie is released by the screen before (SwgMovieRelease). */
void SwgMovieDestruct(SwgPlayer *self) { (void)self; }

/* @from 0x04a620 */
void SwgMovieInit(SwgPlayer *self)
{
    self->movie = NULL;
    self->ownsRenderer = 0;
    self->ownsSound = 0;
    self->ownsCallBack = 0;
    self->state = 0;
    self->unk_14 = 0;
    self->hook = NULL;
    self->repeats = 1;
}

/* Makes the movie of the player, with a script machine when the file has scripts, and starts it. */
static Movie *open_movie(SwgPlayer *self, const SwgData *file, SwgRenderer *r, SwgSound *s, SwgCallback *cb)
{
    Movie *movie = SWG_NEW(Movie);
    Movie_Init(movie, SwgMemory_New(), file, r, s, NULL, cb, 60, 0);
    if (movie->data->flags & SWG_HAS_SCRIPTS)
        Movie_SetScriptContext(movie, ASContext_New());
    if (movie->context)
        movie->context->extension = ASGameHandler_New(self->hook);
    Movie_Restart(movie);
    return movie;
}

/* @from 0x04a648 */
int SwgMovieCreate(SwgPlayer *self, const SwgData *file, void *const *textures, int unused, SwgCallback *callBack,
                   SwgSound *sound, SwgRenderer *renderer)
{
    SwgMovieRelease(self);
    if (!file || !SwgDataIsValid(file))
        return 0;

    self->ownsRenderer = !renderer;
    if (!renderer)
        renderer = &CSwgRenderer_New(self->hook)->base;
    self->ownsSound = !sound;
    if (!sound)
        sound = &CSwgSoundController_New()->base;
    self->ownsCallBack = !callBack;
    CSwgCallBack *own = NULL;
    if (!callBack) {
        own = CSwgCallBack_New(self->hook);
        /* The names are there from the start: the movie's first frame may already run a command. The
           player's own state is only told once the movie is open, as in the original. */
        own->pictures = &file->lists[SWG_NAMES_PICTURE];
        own->commands = &file->lists[SWG_NAMES_COMMAND];
        callBack = &own->base;
    }

    Movie *movie = open_movie(self, file, renderer, sound, callBack);
    if (file->nsprites > 0)
        movie->textures = textures;
    self->movie = movie;
    if (own) {
        own->state = &self->state;
        own->repeats = &self->repeats;
    }
    return 1;
}

/* @from 0x04b9c4
   Opens a movie whose sprites the screen draws itself: its renderer only collects them. The
   sprites' textures are looked up now. */
int MovieLoad(SwgPlayer *self, const SwgData *file, const int32_t *textures, const SwgRect *rects,
              const int32_t *cells)
{
    SwgMovieRelease(self);
    if (!file)
        return 0;
    if (!SwgDataIsValid(file)) {
        puts("NotSWGFILE");
        return 0;
    }
    self->ownsRenderer = self->ownsSound = self->ownsCallBack = 1;
    CSwgCallBack *callBack = CSwgCallBack_New(self->hook);
    callBack->pictures = &file->lists[SWG_NAMES_PICTURE];
    callBack->commands = &file->lists[SWG_NAMES_COMMAND];
    Movie *movie = open_movie(self, file, &CSwgRenderer2_New()->base, &CSwgSoundController_New()->base,
                              &callBack->base);
    if (file->nsprites > 0) {
        self->loaded = SwgHeapAlloc((size_t)file->nsprites * sizeof *self->loaded);
        for (int i = 0; i < file->nsprites; i++) {
            const CInfo *info = FindTextureInfo((uint32_t)textures[i]);
            self->loaded[i] = info ? info->tex : NULL;
        }
        movie->textures = (void *const *)self->loaded;
    }
    self->movie = movie;
    self->rects = rects;
    self->textures = cells;
    return 1;
}

/* @from 0x04b724 */
void SwgMovieRelease(SwgPlayer *self)
{
    Movie *movie = self->movie;
    if (!movie)
        return;
    SwgMemory *memory = movie->memory;
    ASContext *context = movie->context;
    SwgRenderer *renderer = movie->renderer;
    SwgSound *sound = movie->sound;
    SwgCallback *callBack = movie->callback;

    Movie_Fini(movie);
    SwgHeapFree(movie);
    if (callBack && self->ownsCallBack)
        callBack->vt->destroy(callBack);
    if (sound && self->ownsSound)
        sound->vt->destroy(sound);
    if (renderer && self->ownsRenderer)
        renderer->vt->destroy(renderer);
    if (context)
        ASContext_Delete(context);
    SwgMemory_Delete(memory);
    SwgHeapFree(self->loaded);
    self->loaded = NULL;
    self->movie = NULL;
}

/* ---- running ---- */
/* @from 0x04ad30 */
void SwgMovieRestart(SwgPlayer *self)
{
    self->state = 0;
    Movie_Restart(self->movie);
}

/* @from 0x04b290 */
void SwgMovieStep(SwgPlayer *self) { Movie_Update(self->movie, 1.0f); }

/* @from 0x04b2b4 */
void SwgMovieDraw(SwgPlayer *self)
{
    SwgMovieMeasure(self);
    Movie_DrawWithMode(self->movie, 0);
}

void SwgMovieSetAnchored(SwgPlayer *self, int anchored)
{
    SwgRenderer *r = self->movie->renderer;
    if (r && r->layout)
        SwgLayout_SetAnchored(r->layout, anchored);
}

/* ---- what lies where ---- */
static const SwgLayout *layout_of(const SwgPlayer *self)
{
    return self->movie && self->movie->renderer ? self->movie->renderer->layout : NULL;
}

int SwgMovieDrawnCount(const SwgPlayer *self) { return layout_of(self) ? SwgLayout_Count(layout_of(self)) : 0; }

void SwgMovieGetDrawn(const SwgPlayer *self, int i, SwgDrawn *out)
{
    SwgLayout_Get(layout_of(self), i, out);
}

void SwgMoviePoint(const SwgPlayer *self, float *x, float *y)
{
    if (layout_of(self))
        SwgLayout_Point(layout_of(self), x, y);
}

const char *SwgClipName(const MovieController *clip)
{
    const char *name = clip->id >= 0 ? Movie_GetString(clip->owner, SWG_NAMES_CLIP, clip->id) : NULL;
    return name ? name : "";
}

/* As the key would find it (MovieController_OnEvent). */
static const MovieController *key_clip(const MovieController *clip, unsigned key)
{
    const MovieController *found = NULL;
    for (const ButtonController *b = clip->buttons; b; b = b->next)
        for (int i = 0; i < b->ntriggers; i++)
            if ((b->triggers[i].event & 0x1000) && (b->triggers[i].event & 0xff) == (int)key)
                return clip;
    for (const MovieController *c = clip->children; c && !found; c = c->next)
        found = key_clip(c, key);
    const ASMovieClip *o = clip->attachment ? ASVariable_AsMovieClip(clip->attachment) : NULL;
    for (int i = 0; o && i < o->nlevels && !found; i++)
        found = o->levels[i] ? key_clip(o->levels[i], key) : NULL;
    return found || !clip->child ? found : key_clip(clip->child->root, key);
}

const MovieController *SwgMovieKeyClip(const SwgPlayer *self, char key)
{
    return self->movie ? key_clip(self->movie->root, (uint8_t)key) : NULL;
}

void SwgMovieMeasure(SwgPlayer *self)
{
    SwgRenderer *r = self->movie->renderer;
    if (r && r->layout)
        SwgLayout_Measure(r->layout, self->movie, swg_draws_itself(r));
}

/* @from 0x04b2d4 */
void SwgMovieSetPaused(SwgPlayer *self, int paused) { self->movie->paused = paused != 0; }

/* @from 0x04b2f0 */
void SwgMovieSetPointer(SwgPlayer *self, float x, float y)
{
    SwgEvent e = { .type = SWG_EV_POINT, .a.x = x, .y = y };
    Movie_OnEvent(self->movie, &e);
}

/* @from 0x04b234 */
void SwgMovieDoNothing(SwgPlayer *self) { (void)self; }

/* ---- the pad ---- */
enum { PAD_FACE = PAD_TRIANGLE | PAD_CIRCLE | PAD_CROSS | PAD_SQUARE };

void SwgMovieSendKey(SwgPlayer *self, char key)
{
    SwgEvent e = { .type = SWG_EV_DOWN, .a.key = key };
    Movie_OnEvent(self->movie, &e);
}

/* A movie knows the pad as letters: w x a d for up, down, left and right, e c s f for triangle,
   cross, square and circle, q z r v for select, start, L and R. One direction or face button
   goes through at a time, a face button only when no other is held. */
static void send_keys(SwgPlayer *self, uint32_t directions, int vertical, int horizontal)
{
    static const struct { uint32_t button; char key; }
        faces[] = { { PAD_TRIANGLE, 'e' }, { PAD_CROSS, 'c' }, { PAD_SQUARE, 's' }, { PAD_CIRCLE, 'f' } },
        others[] = { { PAD_SELECT, 'q' }, { PAD_START, 'z' }, { PAD_L, 'r' }, { PAD_R, 'v' } };
    uint32_t pressed = g_padReader.pressed, held = g_padReader.buttons;
    char key = 0;

    if (directions & PAD_UP) key = 'w';
    else if (directions & PAD_DOWN) key = 'x';
    else if (vertical > 0) key = 'w';
    else if (vertical < 0) key = 'x';
    else if (directions & PAD_LEFT) key = 'a';
    else if (directions & PAD_RIGHT) key = 'd';
    else if (horizontal < 0) key = 'a';
    else if (horizontal > 0) key = 'd';
    for (int i = 0; !key && i < RR_COUNT(faces); i++)
        if ((pressed & faces[i].button) && !(held & PAD_FACE & ~faces[i].button))
            key = faces[i].key;
    if (key)
        SwgMovieSendKey(self, key);
    for (int i = 0; i < RR_COUNT(others); i++)
        if (pressed & others[i].button)
            SwgMovieSendKey(self, others[i].key);
}

/* @from 0x04ad54
   A direction counts when it is pressed, or, while the movie lets it, again and again. */
void SwgMovieSendPad(SwgPlayer *self)
{
    if (self->repeats) {
        SwgMovieSendPadRepeating(self);
        return;
    }
    int vertical = CCustomController_PressedVertical(&g_pad[0]);
    int horizontal = CCustomController_PressedHorizontal(&g_pad[0]);
    send_keys(self, g_padReader.pressed, vertical, horizontal);
}

/* @from 0x04afc8 */
void SwgMovieSendPadRepeating(SwgPlayer *self)
{
    int vertical = CCustomController_RepeatVertical(&g_pad[0]);
    int horizontal = CCustomController_RepeatHorizontal(&g_pad[0]);
    send_keys(self, g_padReader.repeat, vertical, horizontal);
}

/* ---- the text and the sounds ---- */
/* @from 0x04b23c */
void SwgMovieSetTextureTable(SwgPlayer *self, void *const *textures)
{
    ((CSwgRenderer *)self->movie->renderer)->textures = textures;
}

/* @from 0x04b24c */
void *const *SwgMovieGetTextureTable(SwgPlayer *self) { return ((CSwgRenderer *)self->movie->renderer)->textures; }

/* @from 0x04b280 */
SwgTextDrawer *SwgMovieGetTextDrawer(SwgPlayer *self) { return ((CSwgRenderer *)self->movie->renderer)->drawer; }

/* @from 0x04b25c */
void SwgMovieAttachMessageText(SwgPlayer *self, void *file)
{
    SwgAttachMessageFile(SwgMovieGetTextDrawer(self), file);
}

/* @from 0x04b8a0 */
void SwgMovieSetCallback(SwgPlayer *self, SwgSoundFn play, SwgSoundFn stop)
{
    CSwgSoundController *s = (CSwgSoundController *)self->movie->sound;
    if (!s || !self->ownsSound)
        return;
    s->play = play;
    s->stop = stop;
}

/* ---- actions on a clip, by its number or its name ---- */
/* @from 0x04b324 */
int SwgMovieFindClip(SwgPlayer *self, const char *clip)
{
    return Movie_FindName(self->movie, SWG_NAMES_CLIP, clip);
}

/* @from 0x04b348 */
void SwgMovieSetPositionById(SwgPlayer *self, int id, float x, float y)
{
    Movie_QueueSetPosition(self->movie, id, x, y, 0);
}

/* @from 0x04b368 */
void SwgMovieSetPosition(SwgPlayer *self, const char *clip, float x, float y)
{
    SwgMovieSetPositionById(self, SwgMovieFindClip(self, clip), x, y);
}

/* @from 0x04b3c8 */
void SwgMovieGetPosition(SwgPlayer *self, const char *clip, float *x, float *y)
{
    MovieController *c = Movie_FindController(self->movie, SwgMovieFindClip(self, clip));
    if (c)
        MovieController_GetPosition(c, x, y);
}

/* @from 0x04b444 */
void SwgMovieRotateById(SwgPlayer *self, int id, float degrees) { Movie_QueueRotate(self->movie, id, degrees, 0); }

/* @from 0x04b464 */
void SwgMovieRotate(SwgPlayer *self, const char *clip, float degrees)
{
    SwgMovieRotateById(self, SwgMovieFindClip(self, clip), degrees);
}

/* @from 0x04b4b4 */
void SwgMovieSetVisibleById(SwgPlayer *self, int id, int visible)
{
    Movie_QueueSetVisible(self->movie, id, (uint8_t)visible, 0);
}

/* @from 0x04b4d8 */
void SwgMovieSetVisible(SwgPlayer *self, const char *clip, int visible)
{
    SwgMovieSetVisibleById(self, SwgMovieFindClip(self, clip), visible);
}

/* @from 0x04b528 */
void SwgMovieGotoFrameById(SwgPlayer *self, int id, int frame, int keep)
{
    Movie_QueueGotoFrame(self->movie, id, frame, keep != 0);
}

/* @from 0x04b548 */
void SwgMovieGotoFrame(SwgPlayer *self, const char *clip, int frame, int keep)
{
    SwgMovieGotoFrameById(self, SwgMovieFindClip(self, clip), frame, keep);
}

/* @from 0x04b5a8 */
void SwgMovieGotoLabelById(SwgPlayer *self, int id, int label, int keep)
{
    Movie_QueueGotoLabel(self->movie, id, label, keep != 0);
}

/* @from 0x04b5c8 */
void SwgMovieGotoLabel(SwgPlayer *self, const char *clip, const char *label, int keep)
{
    int id = SwgMovieFindClip(self, clip);
    SwgMovieGotoLabelById(self, id, Movie_FindName(self->movie, SWG_NAMES_LABEL, label), keep);
}

/* @from 0x04b644 */
void SwgMoviePlayById(SwgPlayer *self, int id, int keep) { Movie_QueuePlay(self->movie, id, keep != 0); }

/* @from 0x04b664 */
void SwgMoviePlay(SwgPlayer *self, const char *clip, int keep)
{
    SwgMoviePlayById(self, SwgMovieFindClip(self, clip), keep);
}

/* @from 0x04b6b4 */
void SwgMovieStopById(SwgPlayer *self, int id, int keep) { Movie_QueueStop(self->movie, id, keep != 0); }

/* @from 0x04b6d4 */
void SwgMovieStop(SwgPlayer *self, const char *clip, int keep)
{
    SwgMovieStopById(self, SwgMovieFindClip(self, clip), keep);
}
