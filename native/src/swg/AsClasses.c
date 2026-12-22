/* AsClasses.c: the built-in members of clips, sounds and the Key object. */
#include "as_int.h"

#define NOTHING SWG_NO_HANDLE
#define INTEGER(v) SwgHandle_New(ASInteger_New(v))
#define NUMBER(v) SwgHandle_New(ASFloat_New(v))
#define BOOLEAN(v) SwgHandle_New(ASBoolean_New(v))

static Movie *movie_of(const ASPropertyHandler *h) { return ((const ASClassHandler *)h)->movie; }
static MovieController *caller_clip(const ASPropertyHandler *h) { return h->caller ? h->caller->vt->clip(h->caller) : NULL; }
static ASKey arg_key(const ASPropertyHandler *h, int i)
{
    ASVariable *v = as_arg(h, i);
    return v ? v->vt->toKey(v, h->owner) : ASMemberKeyFromName(h->owner, "");
}
static char *arg_text(const ASPropertyHandler *h, int i)
{
    ASVariable *v = as_arg(h, i);
    return v ? v->vt->toString(v) : swg_strdup("");
}

/* ---- the objects of clips ---- */
/* The clip's own script object, for its levels. */
static ASMovieClip *clip_object(ASContext *vm, MovieController *clip)
{
    return clip ? ASVariable_AsMovieClip(ASContext_ClipEntry(vm, clip)->object.object) : NULL;
}

/* A clip a script has made: gives it its object, under a name and on a level of its parent. */
void ASContext_PlaceClip(ASContext *vm, MovieController *made, const ASKey *name, unsigned level, ASMovieClip *into,
                         ASVariable *init)
{
    SwgHandle object = SwgHandle_New(&ASMovieClip_New(made, 1)->base.base);
    ASVariable *o = object.object;
    made->attachment = o;
    o->vt->setMember(o, &vm->keys[AS_KEY_PROTO], &vm->clipClass);
    if (init)
        o->vt->copyMembers(o, init);
    ASClipEntry *e = ASContext_ClipEntry(vm, made);
    e->key = *name;
    SwgHandleAssign(&e->object, &object);
    if (into) {
        into->base.base.vt->setMember(&into->base.base, name, &object);
        ASMovieClip_SetLevel(into, level, made);
    }
    SwgHandleReset(&object);
}

/* Levels scripts give may have Flash's offset. */
static int plain_level(int level) { return level >= 16384 ? level - 16384 : level; }

/* The clip that is on a level already makes room. */
static void clear_level(ASMovieClip *into, unsigned level)
{
    MovieController *old = into ? ASMovieClip_LevelAt(into, level) : NULL;
    if (old)
        MovieController_Release(old, 0);
}

/* @from 0x0678b0 */
static void attach_movie(ASContext *vm, ASVariable *target, const ASKey *symbol, const ASKey *name, int level,
                         ASVariable *init)
{
    level = plain_level(level);
    int id = Movie_FindName(vm->movie, SWG_NAMES_SYMBOL, ASKey_Text(symbol));
    ASMovieClip *into = ASVariable_AsMovieClip(target);
    if (id == -1 || !into)
        return;
    MovieController *parent = into->clip;
    clear_level(into, (unsigned)level);
    ASContext_PlaceClip(vm, MovieController_CreateNested(parent, id), name, (unsigned)level, into, init);
}

/* @from 0x06b0f0 */
void ASContext_DuplicateClip(ASContext *vm, MovieController *source, const ASKey *name, int level)
{
    level = plain_level(level);
    if (!source)
        return;
    ASVariable *scope = HandleList_Empty(&vm->scopes) ? NULL : HandleList_Back(&vm->scopes)->object;
    MovieController *made = MovieController_Clone(source, scope ? scope->vt->clip(scope) : NULL);
    ASMovieClip *into = clip_object(vm, made->parentClip);
    clear_level(into, (unsigned)level);
    ASContext_PlaceClip(vm, made, name, (unsigned)level, into, NULL);
}

/* @from 0x068bc0 */
static void swap_depths(ASContext *vm, MovieController *a, MovieController *b)
{
    if (!a->parentClip || a->parentClip != b->parentClip)
        return;
    ASMovieClip *into = clip_object(vm, a->parentClip);
    if (!into)
        return;
    int la = ASMovieClip_LevelOf(into, a), lb = ASMovieClip_LevelOf(into, b);
    if (la < 0 || lb < 0)
        return;
    ASMovieClipDropLevel(into, a);
    ASMovieClipDropLevel(into, b);
    ASMovieClip_SetLevel(into, (unsigned)lb, a);
    ASMovieClip_SetLevel(into, (unsigned)la, b);
}

/* @from 0x068e6c */
static void set_depth(ASContext *vm, MovieController *clip, unsigned level)
{
    ASMovieClip *into = clip_object(vm, clip->parentClip);
    if (!into || ASMovieClip_LevelAt(into, level) == clip)
        return;
    clear_level(into, level);
    ASMovieClipDropLevel(into, clip);
    ASMovieClip_SetLevel(into, level, clip);
}

/* @from 0x068ff8 0x051ecc
   The names of a clip and its parents, outermost first, joined by dots. */
char *ASContext_ClipPath(ASContext *vm, MovieController *clip)
{
    char *path = swg_strdup("");
    while (clip) {
        const char *name = ASKey_Text(&ASContext_ClipEntry(vm, clip)->key);
        clip = clip->parentClip;
        size_t n = strlen(name) + strlen(path) + 2;
        char *longer = SwgHeapAlloc(n);
        snprintf(longer, n, "%s%s%s", clip ? "." : "", name, path);
        SwgHeapFree(path);
        path = longer;
    }
    return path;
}

/* @from 0x06b624
   A frame a script names: by its label, or by its number from 1. */
static int frame_of(MovieController *clip, ASVariable *v)
{
    if (!v)
        return -1;
    if (v->vt->kind(v) != AS_STRING)
        return v->vt->toInteger(v) - 1;
    if (!clip)
        return -1;
    char *label = v->vt->toString(v);
    int frame = MovieController_GetLabelFrame(clip, label);
    SwgHeapFree(label);
    return frame;
}

int ASContext_FrameOf(MovieController *clip, ASVariable *v) { return frame_of(clip, v); }

/* ---- MovieClip ---- */
enum {
    CLIP_ALPHA, CLIP_CURRENTFRAME, CLIP_ATTACHMOVIE, CLIP_DUPLICATE, CLIP_FRAMESLOADED, CLIP_BYTESLOADED,
    CLIP_BYTESTOTAL, CLIP_GLOBALTOLOCAL, CLIP_GOTOANDPLAY, CLIP_GOTOANDSTOP, CLIP_LOADMOVIE, CLIP_LOCALTOGLOBAL,
    CLIP_NAME, CLIP_NEXTFRAME, CLIP_PARENT, CLIP_PLAY, CLIP_PREVFRAME, CLIP_REMOVE, CLIP_ROTATION, CLIP_STOP,
    CLIP_SWAPDEPTHS, CLIP_TARGET, CLIP_TOTALFRAMES, CLIP_VISIBLE, CLIP_X, CLIP_XMOUSE, CLIP_XSCALE, CLIP_Y,
    CLIP_YMOUSE, CLIP_YSCALE, CLIP_ONLOAD, CLIP_ONUNLOAD, CLIP_ONENTERFRAME, CLIP_ONKEYDOWN, CLIP_ONKEYUP
};

/* @from 0x065f60 */
static const ASHookName *clip_hooks(const ASVariable *self)
{
    static const ASHookName hooks[] = {
        { "_alpha", AS_HOOK_PROPERTY, 1, CLIP_ALPHA },
        { "_currentframe", AS_HOOK_READ, 0, CLIP_CURRENTFRAME },
        { "attachMovie", AS_HOOK_METHOD, -4, CLIP_ATTACHMOVIE },
        { "duplicateMovieClip", AS_HOOK_METHOD, 2, CLIP_DUPLICATE },
        { "_framesloaded", AS_HOOK_READ, 0, CLIP_FRAMESLOADED },
        { "getBytesLoaded", AS_HOOK_READ, 0, CLIP_BYTESLOADED },
        { "getBytesTotal", AS_HOOK_READ, 0, CLIP_BYTESTOTAL },
        { "globalToLocal", AS_HOOK_METHOD, 1, CLIP_GLOBALTOLOCAL },
        { "gotoAndPlay", AS_HOOK_METHOD, 1, CLIP_GOTOANDPLAY },
        { "gotoAndStop", AS_HOOK_METHOD, 1, CLIP_GOTOANDSTOP },
        { "loadMovie", AS_HOOK_METHOD, 1, CLIP_LOADMOVIE },
        { "localToGlobal", AS_HOOK_METHOD, 1, CLIP_LOCALTOGLOBAL },
        { "_name", AS_HOOK_READ, 0, CLIP_NAME },
        { "nextFrame", AS_HOOK_METHOD, 0, CLIP_NEXTFRAME },
        { "_parent", AS_HOOK_READ, 0, CLIP_PARENT },
        { "play", AS_HOOK_METHOD, 0, CLIP_PLAY },
        { "prevFrame", AS_HOOK_METHOD, 0, CLIP_PREVFRAME },
        { "removeMovieClip", AS_HOOK_METHOD, 0, CLIP_REMOVE },
        { "_rotation", AS_HOOK_PROPERTY, 1, CLIP_ROTATION },
        { "stop", AS_HOOK_METHOD, 0, CLIP_STOP },
        { "swapDepths", AS_HOOK_METHOD, 1, CLIP_SWAPDEPTHS },
        { "_target", AS_HOOK_READ, 0, CLIP_TARGET },
        { "_totalframes", AS_HOOK_READ, 0, CLIP_TOTALFRAMES },
        { "_visible", AS_HOOK_PROPERTY, 1, CLIP_VISIBLE },
        { "_x", AS_HOOK_PROPERTY, 1, CLIP_X },
        { "_xmouse", AS_HOOK_READ, 0, CLIP_XMOUSE },
        { "_xscale", AS_HOOK_PROPERTY, 1, CLIP_XSCALE },
        { "_y", AS_HOOK_PROPERTY, 1, CLIP_Y },
        { "_ymouse", AS_HOOK_READ, 0, CLIP_YMOUSE },
        { "_yscale", AS_HOOK_PROPERTY, 1, CLIP_YSCALE },
        { "onLoad", AS_HOOK_PROPERTY, 1, CLIP_ONLOAD },
        { "onUnload", AS_HOOK_PROPERTY, 1, CLIP_ONUNLOAD },
        { "onEnterFrame", AS_HOOK_PROPERTY, 1, CLIP_ONENTERFRAME },
        { "onKeyDown", AS_HOOK_PROPERTY, 1, CLIP_ONKEYDOWN },
        { "onKeyUp", AS_HOOK_PROPERTY, 1, CLIP_ONKEYUP },
        { 0 },
    };
    return hooks;
}

/* @from 0x067ebc 0x0682fc
   Changes the x and y of the point object that is given. */
static SwgHandle convert_point(ASPropertyHandler *h, MovieController *clip, int toWorld)
{
    ASVariable *point = as_arg(h, 0);
    if (!point)
        return NOTHING;
    ASKey key[2] = { ASMemberKeyFromName(h->owner, "x"), ASMemberKeyFromName(h->owner, "y") };
    float v[2];
    for (int i = 0; i < 2; i++) {
        SwgHandle member = point->vt->getMember(point, &key[i]);
        if (!member.object)
            return NOTHING;
        v[i] = (float)member.object->vt->toNumber(member.object);
        SwgHandleReset(&member);
    }
    if (toWorld)
        MovieController_ToWorld(clip, &v[0], &v[1]);
    else
        MovieController_ToLocal(clip, &v[0], &v[1]);
    for (int i = 0; i < 2; i++) {
        SwgHandle n = NUMBER(v[i]);
        point->vt->setMember(point, &key[i], &n);
        SwgHandleReset(&n);
    }
    return NOTHING;
}

/* @from 0x0698e4 0x0698b8 0x069a20 0x069a4c 0x069a78 0x069aa4
   An event of the clip: what a script puts there is run when it happens. */
static SwgHandle event_script(ASPropertyHandler *h, MovieController *clip, int how, int slot)
{
    if (how == AS_GET)
        return SwgHandle_New(&ASFunctionConstruct(h->owner, MovieController_GetSlot(clip, slot), 0, NULL)->base.base);
    ASFunction *f = ASVariable_AsFunction(as_arg(h, 0));
    MovieController_SetSlot(clip, slot, f ? f->entry : -1);
    return NOTHING;
}

/* @from 0x0693c0 0x06963c */
static SwgHandle position(ASPropertyHandler *h, MovieController *clip, int how, int axis)
{
    float at[2];
    MovieController_GetPosition(clip, &at[0], &at[1]);
    if (how == AS_GET)
        return NUMBER(at[axis]);
    at[axis] = (float)as_arg_number(h, 0);
    MovieController_SetPosition(clip, at[0], at[1]);
    return NOTHING;
}

/* @from 0x069538 0x0697b4 */
static SwgHandle scale(ASPropertyHandler *h, float *term, int how)
{
    if (how == AS_GET)
        return NUMBER(*term);
    *term = (float)as_arg_number(h, 0);
    return NOTHING;
}

/* @from 0x0663f0 0x0675cc 0x0676d0 0x067788 0x067cbc 0x067d60 0x067e14 0x067e68 0x068148 0x0681cc 0x068248
         0x068588 0x0687b8 0x068808 0x068898 0x0688e8 0x068938 0x06898c 0x068ab8 0x068b08 0x069248 0x0692fc
         0x0694bc 0x069738 */
static SwgHandle clip_invoke(ASVariable *self, int how, const ASHookName *hook)
{
    ASPropertyHandler *h = (ASPropertyHandler *)self;
    ASContext *vm = h->owner;
    MovieController *clip = caller_clip(h);
    if (!clip)                                  /* the member of something that is no clip */
        return NOTHING;
    switch (hook->method) {
    case CLIP_ALPHA:
        if (how == AS_GET)
            return NUMBER(clip->xf.cxform.am * 100.0f);
        clip->xf.cxform.am = (float)(as_arg_number(h, 0) / 100.0);
        break;
    case CLIP_CURRENTFRAME:
        return INTEGER(MovieController_GetShownFrame(clip) + 1);
    case CLIP_FRAMESLOADED:
    case CLIP_TOTALFRAMES:
        return INTEGER(MovieController_GetFrameCount(clip));
    case CLIP_BYTESLOADED:
    case CLIP_BYTESTOTAL:
        return INTEGER(0);
    case CLIP_ATTACHMOVIE: {
        ASKey symbol = arg_key(h, 0), name = arg_key(h, 1);
        attach_movie(vm, h->caller, &symbol, &name, as_arg_int(h, 2), h->count == 4 ? as_arg(h, 3) : NULL);
        break;
    }
    case CLIP_DUPLICATE: {
        ASKey name = arg_key(h, 0);
        ASContext_DuplicateClip(vm, clip, &name, as_arg_int(h, 1));
        break;
    }
    case CLIP_GLOBALTOLOCAL:
        return convert_point(h, clip, 0);
    case CLIP_LOCALTOGLOBAL:
        return convert_point(h, clip, 1);
    case CLIP_GOTOANDPLAY:
        MovieController_GotoFrame(clip, frame_of(clip, as_arg(h, 0)));
        MovieController_Play(clip);
        break;
    case CLIP_GOTOANDSTOP:
        MovieController_GotoFrame(clip, frame_of(clip, as_arg(h, 0)));
        break;
    case CLIP_LOADMOVIE: {
        char *name = arg_text(h, 0);
        MovieController_LoadMovie(clip, name);
        SwgHeapFree(name);
        break;
    }
    case CLIP_NAME: {
        ASKey name = clip->id == -1 ? ASMemberKeyFromName(vm, "")
                                    : ASKey_FromId(vm, Movie_GetMovieNameId(movie_of(h), clip->id));
        return SwgHandle_New(ASString_NewKey(&name));
    }
    case CLIP_TARGET: {
        char *path = ASContext_ClipPath(vm, clip);
        SwgHandle r = SwgHandle_New(ASString_New(path));
        SwgHeapFree(path);
        return r;
    }
    case CLIP_PARENT:
        return SwgHandle_Copy(clip->parentClip ? ASContext_ClipEntry(vm, clip->parentClip)->object : vm->root);
    case CLIP_NEXTFRAME:
        MovieController_NextFrame(clip);
        break;
    case CLIP_PREVFRAME:
        MovieController_PrevFrame(clip);
        break;
    case CLIP_PLAY:
        MovieController_Play(clip);
        break;
    case CLIP_STOP:
        MovieController_Stop(clip);
        break;
    case CLIP_REMOVE:
        MovieController_Release(clip, 1);
        break;
    case CLIP_ROTATION:
        if (how == AS_GET)
            return NUMBER(clip->xf.angle);
        MovieController_Rotate(clip, (float)as_arg_number(h, 0));
        break;
    case CLIP_SWAPDEPTHS: {
        ASVariable *v = as_arg(h, 0);
        MovieController *other = v ? v->vt->clip(v) : NULL;
        if (other)
            swap_depths(vm, clip, other);
        else
            set_depth(vm, clip, (unsigned)as_arg_int(h, 0));
        break;
    }
    case CLIP_VISIBLE: {
        if (how == AS_GET)
            return BOOLEAN(clip->visible);
        ASVariable *v = as_arg(h, 0);
        clip->visible = v && v->vt->toBoolean(v);
        break;
    }
    case CLIP_X:
        return position(h, clip, how, 0);
    case CLIP_Y:
        return position(h, clip, how, 1);
    case CLIP_XSCALE:
        return scale(h, &clip->xf.matrix.a, how);
    case CLIP_YSCALE:
        return scale(h, &clip->xf.matrix.d, how);
    case CLIP_XMOUSE:
        return NUMBER(movie_of(h)->pointerX);
    case CLIP_YMOUSE:
        return NUMBER(movie_of(h)->pointerY);
    default:
        return event_script(h, clip, how, SWG_SLOT_LOAD + hook->method - CLIP_ONLOAD);
    }
    return NOTHING;
}

/* @from 0x065e10 0x065eb4 */
static const ASVariableVtbl s_clipClassVtbl = {
    AS_HANDLER(ASPropertyHandler_FiniSlot), .hooks = clip_hooks, .attach = ASPropertyHandlerAttach, .invoke = clip_invoke,
};
ASPropertyHandler *ASClipClass_New(Movie *movie) { return &ASClassHandler_New(&s_clipClassVtbl, movie)->base; }

/* ---- Sound ---- */
enum { SOUND_ATTACH, SOUND_GETPAN, SOUND_GETVOLUME, SOUND_SETPAN, SOUND_SETVOLUME, SOUND_START, SOUND_STOP };

/* @from 0x065c80 */
static const ASHookName *sound_hooks(const ASVariable *self)
{
    static const ASHookName hooks[] = {
        { "attachSound", AS_HOOK_METHOD, 1, SOUND_ATTACH },
        { "getPan", AS_HOOK_METHOD, 0, SOUND_GETPAN },
        { "getVolume", AS_HOOK_METHOD, 0, SOUND_GETVOLUME },
        { "setPan", AS_HOOK_METHOD, 1, SOUND_SETPAN },
        { "setVolume", AS_HOOK_METHOD, 1, SOUND_SETVOLUME },
        { "start", AS_HOOK_METHOD, -1, SOUND_START },
        { "stop", AS_HOOK_METHOD, -2, SOUND_STOP },
        { 0 },
    };
    return hooks;
}

/* @from 0x065d94 0x067024 0x0671b0 0x067230 0x0672b0 0x067320 0x067390 0x0674e8
   A sound object only holds the name of a sound; pan and volume are the player's. */
static SwgHandle sound_invoke(ASVariable *self, int how, const ASHookName *hook)
{
    ASPropertyHandler *h = (ASPropertyHandler *)self;
    SwgSound *out = movie_of(h)->sound;
    ASSoundObject *sound = h->caller && h->caller->vt->kind(h->caller) == AS_SOUND ? (ASSoundObject *)h->caller : NULL;
    switch (hook->method) {
    case SOUND_ATTACH:
        if (sound)
            ASString_Take(&sound->name, arg_text(h, 0));
        break;
    case SOUND_GETPAN:
        return INTEGER(out ? out->vt->getPan(out) : 0);
    case SOUND_GETVOLUME:
        return INTEGER(out ? out->vt->getVolume(out) : 0);
    case SOUND_SETPAN:
        if (out)
            out->vt->setPan(out, as_arg_int(h, 0));
        break;
    case SOUND_SETVOLUME:
        if (out)
            out->vt->setVolume(out, as_arg_int(h, 0));
        break;
    case SOUND_START:
        if (out && sound) {
            char *name = ASString_ToString(&sound->name.base);
            out->vt->play(out, name, h->count < 2 ? 1 : as_arg_int(h, 1), h->count > 0 ? (float)as_arg_number(h, 0) : 0.0f);
            SwgHeapFree(name);
        }
        break;
    case SOUND_STOP:
        if (out) {
            char *name = arg_text(h, 0);
            out->vt->stop(out, name);
            SwgHeapFree(name);
        }
        break;
    }
    return NOTHING;
}

/* @from 0x065b30 0x065bd4 */
static const ASVariableVtbl s_soundClassVtbl = {
    AS_HANDLER(ASPropertyHandler_FiniSlot), .hooks = sound_hooks, .attach = ASPropertyHandlerAttach, .invoke = sound_invoke,
};
ASPropertyHandler *ASSoundClass_New(Movie *movie) { return &ASClassHandler_New(&s_soundClassVtbl, movie)->base; }

/* ---- Key ---- */
enum { KEY_UP, KEY_DOWN, KEY_RIGHT, KEY_LEFT, KEY_SPACE, KEY_BACKSPACE, KEY_GETCODE, KEY_ISDOWN, KEY_ADDLISTENER,
       KEY_REMOVELISTENER };

/* @from 0x0665bc */
static const ASHookName *key_hooks(const ASVariable *self)
{
    static const ASHookName hooks[] = {
        { "UP", AS_HOOK_READ, 0, KEY_UP },
        { "DOWN", AS_HOOK_READ, 0, KEY_DOWN },
        { "RIGHT", AS_HOOK_READ, 0, KEY_RIGHT },
        { "LEFT", AS_HOOK_READ, 0, KEY_LEFT },
        { "SPACE", AS_HOOK_READ, 0, KEY_SPACE },
        { "BACKSPACE", AS_HOOK_READ, 0, KEY_BACKSPACE },
        { "getCode", AS_HOOK_METHOD, 0, KEY_GETCODE },
        { "isDown", AS_HOOK_METHOD, 1, KEY_ISDOWN },
        { "addListener", AS_HOOK_METHOD, 1, KEY_ADDLISTENER },
        { "removeListener", AS_HOOK_METHOD, 1, KEY_REMOVELISTENER },
        { 0 },
    };
    return hooks;
}

/* @from 0x069ea0 */
static void remove_listener(SwgHandleList *l, const ASVariable *object)
{
    for (SwgListNode *n = l->head.next; n != &l->head;)
        n = n->value.object == object ? HandleListErase(l, n) : n->next;
}

/* @from 0x066728 0x069ad0 0x069b28 0x069b80 0x069bd8 0x069c30 0x069c88 0x069ce0 0x069d48 0x069e08 0x069e5c */
static SwgHandle key_invoke(ASVariable *self, int how, const ASHookName *hook)
{
    ASPropertyHandler *h = (ASPropertyHandler *)self;
    switch (hook->method) {
    case KEY_UP:        return INTEGER(38);
    case KEY_DOWN:      return INTEGER(40);
    case KEY_RIGHT:     return INTEGER(39);
    case KEY_LEFT:      return INTEGER(37);
    case KEY_SPACE:     return INTEGER(32);
    case KEY_BACKSPACE: return INTEGER(8);
    case KEY_GETCODE:   return INTEGER(movie_of(h)->lastKey);
    case KEY_ISDOWN:    return BOOLEAN(Movie_TestBit(movie_of(h), (int8_t)as_arg_int(h, 0)));
    case KEY_ADDLISTENER:
        if (h->count > 0)
            HandleList_Push(&h->owner->listeners, &h->args[0]);
        break;
    case KEY_REMOVELISTENER:
        if (h->count > 0)
            remove_listener(&h->owner->listeners, h->args[0].object);
        break;
    }
    return NOTHING;
}

/* @from 0x06646c 0x066510 */
static const ASVariableVtbl s_keyClassVtbl = {
    AS_HANDLER(ASPropertyHandler_FiniSlot), .hooks = key_hooks, .attach = ASPropertyHandlerAttach, .invoke = key_invoke,
};
ASPropertyHandler *ASKeyClass_New(Movie *movie) { return &ASClassHandler_New(&s_keyClassVtbl, movie)->base; }
