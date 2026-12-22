/* AsContext.c: the script machine: its life, the script objects of the clips, variables, and calling
 * and returning from script functions. The instructions that only work on the stack are in AsOps.c. */
#include "as_int.h"

/* ---- its life ---- */
/* @from 0x04e1a0 */
ASContext *ASContext_New(void)
{
    ASContext *vm = SWG_NEW(ASContext);
    memset(vm, 0, sizeof *vm);
    HandleListInit(&vm->stack);
    HandleListInit(&vm->scopes);
    HandleListInit(&vm->listeners);
    vm->frame = &vm->stack.head;
    return vm;
}

static void forget_clips(ASContext *vm)
{
    int n = vm->nclips;
    vm->nclips = 0;
    for (int i = 0; i < n; i++) {
        ASClipEntry *e = vm->clips[i];
        SwgHandleReset(&e->object);
        SwgHeapFree(e);
    }
}

/* @from 0x04ec30 0x04eec0 0x05cfe8 0x05d368 0x05d6dc */
void ASContext_Delete(ASContext *vm)
{
    if (!vm)
        return;
    SwgHandleReset(&vm->clipClass);
    SwgHandleReset(&vm->soundClass);
    HandleListClear(&vm->listeners);
    forget_clips(vm);
    SwgHeapFree(vm->clips);
    HandleListClear(&vm->scopes);
    HandleListClear(&vm->stack);
    for (int i = 0; i < RR_COUNT(vm->registers); i++)
        SwgHandleReset(&vm->registers[i]);
    SwgHandleReset(&vm->self);
    SwgHandleReset(&vm->root);
    SwgHandleReset(&vm->locals);
    SwgHandleReset(&vm->global);
    /* A machine that never started a movie still owns the game's functions. */
    if (vm->extension && !vm->extensionReady)
        vm->extension->base.base.vt->destroy(&vm->extension->base.base);
    ASContext_FreeNames(vm);
    SwgHeapFree(vm);
}

/* ---- clips ---- */
/* The entries keep their place in memory; the table of them is in the order of making. */
/* @from 0x05f56c */
ASClipEntry *ASContext_FindClip(ASContext *vm, const MovieController *clip)
{
    for (int i = vm->nclips - 1; i >= 0; i--)
        if (vm->clips[i]->clip == clip)
            return vm->clips[i];
    return NULL;
}

/* @from 0x05f0b8 */
ASClipEntry *ASContext_ClipEntry(ASContext *vm, MovieController *clip)
{
    ASClipEntry *e = ASContext_FindClip(vm, clip);
    if (!e) {
        e = SWG_NEW(ASClipEntry);
        *e = (ASClipEntry){ clip, { vm, -1, NULL }, SWG_NO_HANDLE };
        SWG_GROW(vm->clips, vm->nclips, vm->clipCapacity, vm->nclips + 1);
        vm->clips[vm->nclips++] = e;
    }
    return e;
}

/* ---- starting a movie ---- */
/* Puts an object with built-in members under a name of the global object. */
static void enter_class(ASContext *vm, const char *name, ASPropertyHandler *handler)
{
    ASVariable *h = &handler->base.base;
    h->vt->attach(h, vm);
    SwgHandle proto = SwgHandle_New(h);
    SwgHandle object = SwgHandle_New(&ASSObject_New()->base);
    object.object->vt->setMember(object.object, &vm->keys[AS_KEY_PROTO], &proto);
    ASKey key = ASMemberKeyFromName(vm, name);
    vm->global.object->vt->setMember(vm->global.object, &key, &object);
    SwgHandleReset(&object);
    SwgHandleReset(&proto);
}

/* @from 0x05e980 */
static void start(ASContext *vm, Movie *movie)
{
    static const char *const names[AS_KEY_COUNT] = {
        "", "this", "_root", "_level0", "_parent", "_global", "prototype", "constructor", "__proto__",
        "Array", "Boolean", "Number", "Object", "String", "Sound",
    };
    vm->movie = movie;
    for (int i = 0; i < AS_KEY_COUNT; i++)
        vm->keys[i] = ASMemberKeyFromName(vm, names[i]);
    forget_clips(vm);
    SwgHandleReset(&vm->root);
    SwgHandle_Take(&vm->global, SwgHandle_New(&ASSObject_New()->base));
    enter_class(vm, "Math", ASMathClass_New());
    enter_class(vm, "Key", ASKeyClass_New(movie));

    ASVariable *clips = &ASClipClass_New(movie)->base.base, *sounds = &ASSoundClass_New(movie)->base.base;
    clips->vt->attach(clips, vm);
    SwgHandle_Take(&vm->clipClass, SwgHandle_New(clips));
    sounds->vt->attach(sounds, vm);
    SwgHandle_Take(&vm->soundClass, SwgHandle_New(sounds));
    HandleListClear(&vm->listeners);
}

/* @from 0x050754
   The game's own functions are the global object SWG. A machine without them is never started, and
   one is started only once. */
void ASContextStartMovie(ASContext *vm, Movie *movie)
{
    if (!vm->extension || vm->extensionReady)
        return;
    start(vm, movie);
    enter_class(vm, "SWG", vm->extension);
    vm->extensionReady = 1;
}

/* @from 0x05099c */
void ASContextEnterClip(ASContext *vm, MovieController *clip)
{
    HandleList_Push(&vm->scopes, &ASContext_ClipEntry(vm, clip)->object);
}

/* @from 0x050af8 */
void ASContextBeginActions(ASContext *vm, MovieController *clip)
{
    ASContextEnterClip(vm, clip);
    SwgHandleAssign(&vm->self, HandleList_Back(&vm->scopes));
    ASContextPushInteger(vm, -1);
    vm->frame = vm->stack.head.next;
    SwgHandle_Take(&vm->locals, SwgHandle_New(&ASSObject_New()->base));
}

/* @from 0x050cc4 */
void ASContextEndActions(ASContext *vm)
{
    SwgHandleReset(&vm->locals);
    HandleListClear(&vm->stack);
    vm->frame = &vm->stack.head;
    for (int i = 0; i < RR_COUNT(vm->registers); i++)
        SwgHandleReset(&vm->registers[i]);
    HandleListClear(&vm->scopes);
    SwgHandleReset(&vm->self);
}

/* @from 0x050e04 */
void ASContextRegisterClip(ASContext *vm, MovieController *clip)
{
    SwgHandle object = SwgHandle_New(&ASMovieClip_New(clip, 0)->base.base);
    ASVariable *o = object.object;
    clip->attachment = o;
    o->vt->setMember(o, &vm->keys[AS_KEY_PROTO], &vm->clipClass);
    ASKey key;
    if (clip->id != -1)
        key = ASKey_FromId(vm, Movie_GetMovieNameId(vm->movie, clip->id));
    else {
        char text[32];
        snprintf(text, sizeof text, "_mc%p_", (void *)clip);
        key = ASMemberKeyFromName(vm, text);
    }
    ASClipEntry *e = ASContext_ClipEntry(vm, clip);
    e->key = key;
    SwgHandleAssign(&e->object, &object);
    if (clip->parentClip) {
        ASVariable *parent = ASContext_ClipEntry(vm, clip->parentClip)->object.object;
        if (parent)
            parent->vt->setMember(parent, &key, &object);
    } else
        SwgHandleAssign(&vm->root, &object);
    SwgHandleReset(&object);
}

/* @from 0x05152c */
void ASContextUnregisterClip(ASContext *vm, MovieController *clip)
{
    ASClipEntry *e = ASContext_FindClip(vm, clip);
    if (!e)
        return;
    ASClipEntry *above = clip->parentClip ? ASContext_FindClip(vm, clip->parentClip) : NULL;
    ASMovieClip *parent = above ? ASVariable_AsMovieClip(above->object.object) : NULL;
    if (parent) {
        ASVariable *p = &parent->base.base;
        ASMovieClipDropLevel(parent, clip);
        SwgHandle v = p->vt->getMember(p, &e->key);
        if (v.object && v.object->vt->clip(v.object) == clip)
            p->vt->deleteMember(p, &e->key);
        SwgHandleReset(&v);
    }
    /* Deleting the member may have run down other clips' entries: the place is looked up anew. */
    for (int i = 0; i < vm->nclips; i++)
        if (vm->clips[i] == e) {
            memmove(&vm->clips[i], &vm->clips[i + 1], (size_t)(vm->nclips - i - 1) * sizeof *vm->clips);
            vm->nclips--;
            break;
        }
    SwgHandleReset(&e->object);
    SwgHeapFree(e);
}

/* ---- variables ---- */
static SwgHandle member_of(const SwgHandle *object, const ASKey *key)
{
    ASVariable *o = object->object;
    return o ? o->vt->getMember(o, key) : SWG_NO_HANDLE;
}

static int has_member(const SwgHandle *object, const ASKey *key)
{
    SwgHandle v = member_of(object, key);
    int found = v.object != NULL;
    SwgHandleReset(&v);
    return found;
}

static void set_member(const SwgHandle *object, const ASKey *key, const SwgHandle *value)
{
    SwgHandle held = SwgHandle_Copy(*object);
    if (held.object)
        held.object->vt->setMember(held.object, key, value);
    SwgHandleReset(&held);
}

static SwgHandle current_scope(ASContext *vm)
{
    return HandleList_Empty(&vm->scopes) ? SWG_NO_HANDLE : SwgHandle_Copy(*HandleList_Back(&vm->scopes));
}

/* The names with a meaning of their own; only names that the movie knows have one. */
static int special_variable(ASContext *vm, const ASKey *key, SwgHandle *out)
{
    if (key->id == -1)
        return 0;
#define IS(k) ASMemberKeyEqual(key, &vm->keys[k])
    if (IS(AS_KEY_EMPTY))
        *out = current_scope(vm);
    else if (IS(AS_KEY_THIS))
        *out = SwgHandle_Copy(vm->self);
    else if (IS(AS_KEY_ROOT) || IS(AS_KEY_LEVEL0))
        *out = SwgHandle_Copy(vm->root);
    else if (IS(AS_KEY_PARENT)) {
        MovieController *clip = vm->self.object ? vm->self.object->vt->clip(vm->self.object) : NULL;
        MovieController *parent = clip ? clip->parentClip : NULL;
        *out = SwgHandle_Copy(parent ? ASContext_ClipEntry(vm, parent)->object : vm->root);
    } else if (IS(AS_KEY_GLOBAL))
        *out = SwgHandle_Copy(vm->global);
    else
        return 0;
#undef IS
    return 1;
}

/* @from 0x05a61c */
SwgHandle ASContextFindVariable(ASContext *vm, const ASKey *key)
{
    SwgHandle v;
    if (special_variable(vm, key, &v))
        return v.object ? v : SwgHandle_New(ASUndefined_New());
    if ((v = member_of(&vm->locals, key)).object || (v = member_of(&vm->self, key)).object)
        return v;
    for (SwgListNode *n = vm->scopes.head.next; n != &vm->scopes.head; n = n->next)
        if ((v = member_of(&n->value, key)).object)
            return v;
    if ((v = member_of(&vm->global, key)).object)
        return v;
    return SwgHandle_New(ASUndefined_New());
}

/* @from 0x0530a8
   The value goes where the name already is a member; a new name goes into the current scope. */
void ASContextSetVariable(ASContext *vm)
{
    SwgHandle value = ASContext_PopValue(vm), name = ASContext_PopValue(vm);
    ASKey key = ASContext_Key(vm, &name);
    SwgHandle in = SWG_NO_HANDLE;
    if (has_member(&vm->locals, &key))
        in = SwgHandle_Copy(vm->locals);
    else if (has_member(&vm->self, &key))
        in = SwgHandle_Copy(vm->self);
    else {
        for (SwgListNode *n = vm->scopes.head.next; !in.object && n != &vm->scopes.head; n = n->next)
            if (has_member(&n->value, &key))
                in = SwgHandle_Copy(n->value);
        if (!in.object)
            in = has_member(&vm->global, &key) ? SwgHandle_Copy(vm->global) : current_scope(vm);
    }
    set_member(&in, &key, &value);
    SwgHandleReset(&in);
    SwgHandleReset(&name);
    SwgHandleReset(&value);
}

/* ---- calls ---- */
/* @from 0x05b964
   A call's part of the stack: the frame of the caller, where it goes on, its locals and its "this".
   Something that is not a function only takes its arguments off. */
int ASContextEnterFunction(ASContext *vm, const SwgHandle *self, ASFunction *fn, int ret, int pushSelf)
{
    int entry = fn ? fn->entry : ret;
    SwgHandle object = SwgHandle_Copy(*self);
    SwgHandle locals = fn ? SwgHandle_New(&ASSObject_New()->base) : SWG_NO_HANDLE;
    int n = ASContext_PopInteger(vm);
    for (int i = 0; i < n && !HandleList_Empty(&vm->stack); i++) {
        SwgHandle arg = ASContext_PopValue(vm);
        if (fn && i < fn->nparams) {
            ASKey name = ASKey_FromId(vm, fn->params[i]);
            locals.object->vt->setMember(locals.object, &name, &arg);
        }
        SwgHandleReset(&arg);
    }
    if (fn) {
        if (pushSelf)
            HandleList_Push(&vm->stack, &object);
        HandleList_PushTake(&vm->stack, SwgHandle_New(ASStackPosValue_New(vm->frame)));
        vm->frame = vm->stack.head.prev;
        ASContextPushInteger(vm, ret);
        HandleList_PushTake(&vm->stack, vm->locals);
        vm->locals = locals;
        HandleList_PushTake(&vm->stack, vm->self);
        vm->self = object;
    } else {
        SwgHandleReset(&object);
        SwgHandleReset(&locals);
    }
    return entry;
}

/* @from 0x0575c0 */
int ASContextReturn(ASContext *vm, int hasValue)
{
    SwgListNode *end = &vm->stack.head, *mark = vm->frame;
    if (mark == end || mark == vm->stack.head.next)
        return -1;
    SwgHandle result = hasValue ? ASContext_PopValue(vm) : SwgHandle_New(ASUndefined_New());
    SwgListNode *n = mark;
    ASVariable *saved = n->value.object;
    vm->frame = saved && saved->vt->kind(saved) == AS_STACKPOS ? ((ASStackPosValue *)saved)->position : end;
    int ret = -1;
    if ((n = n->next) != end) {
        ret = n->value.object ? n->value.object->vt->toInteger(n->value.object) : -1;
        if ((n = n->next) != end) {
            SwgHandleAssign(&vm->locals, &n->value);
            if ((n = n->next) != end)
                SwgHandleAssign(&vm->self, &n->value);
        }
    }
    while (mark != end)
        mark = HandleListErase(&vm->stack, mark);
    HandleList_PushTake(&vm->stack, result);
    return ret;
}

/* @from 0x05687c */
int ASContextCallFunction(ASContext *vm, int ret)
{
    SwgHandle name = ASContext_PopValue(vm);
    ASKey key = ASContext_Key(vm, &name);
    SwgHandle value = ASContextFindVariable(vm, &key);
    SwgHandle self = SwgHandle_Copy(vm->self);
    ret = ASContextEnterFunction(vm, &self, ASVariable_AsFunction(value.object), ret, 0);
    SwgHandleReset(&self);
    SwgHandleReset(&value);
    SwgHandleReset(&name);
    return ret;
}

/* A clip that holds another movie may have the call answered there, by name and first argument. */
static int call_movie(ASContext *vm, const SwgHandle *object, const SwgHandle *name, const SwgHandle *args, int count)
{
    MovieController *clip = object->object->vt->clip(object->object);
    if (object->object->vt->kind(object->object) != AS_MOVIECLIP || !clip || !clip->child)
        return 0;
    char answer[256] = "";
    char *what = name->object->vt->toString(name->object);
    char *arg = count > 0 ? args[0].object->vt->toString(args[0].object) : swg_strdup("");
    int length = Movie_PlayStream(clip->child, what, arg, answer, sizeof answer);
    SwgHeapFree(arg);
    SwgHeapFree(what);
    if (length < 0)
        return 0;
    HandleList_PushTake(&vm->stack, SwgHandle_New(ASString_New(answer)));
    return 1;
}

/* @from 0x0569f0 */
int ASContextCallMethod(ASContext *vm, int ret)
{
    SwgHandle name = ASContext_PopValue(vm), object = ASContext_PopValue(vm);
    ASVariable *o = object.object;
    ASKey key = ASContext_Key(vm, &name);
    SwgHandle member = o->vt->getMember(o, &key);
    ASFunction *fn = ASVariable_AsFunction(member.object);
    if (fn)
        ret = ASContextEnterFunction(vm, &object, fn, ret, 0);
    else {
        int n = ASContext_PopInteger(vm), count = 0;
        SwgHandle *args = NULL;
        int32_t capacity = 0;
        while (count < n && !HandleList_Empty(&vm->stack)) {
            SWG_GROW(args, count, capacity, count + 1);
            args[count++] = ASContext_PopValue(vm);
        }
        if (!call_movie(vm, &object, &name, args, count)) {
            SwgHandle saved = vm->self;
            vm->self = SwgHandle_Copy(object);
            SwgHandle result = o->vt->callMethod(o, &key, args, count);
            HandleList_PushTake(&vm->stack, result.object ? result : SwgHandle_New(ASUndefined_New()));
            SwgHandle_Take(&vm->self, saved);
        }
        for (int i = 0; i < count; i++)
            SwgHandleReset(&args[i]);
        SwgHeapFree(args);
    }
    SwgHandleReset(&member);
    SwgHandleReset(&object);
    SwgHandleReset(&name);
    return ret;
}

/* Takes a constructor's arguments off the stack and answers the first, a new undefined without any. */
static SwgHandle first_argument(ASContext *vm, int *count)
{
    int n = ASContext_PopInteger(vm);
    SwgHandle first = SWG_NO_HANDLE;
    for (int i = 0; i < n && !HandleList_Empty(&vm->stack); i++) {
        SwgHandle v = ASContext_PopValue(vm);
        if (i == 0)
            first = v;
        else
            SwgHandleReset(&v);
    }
    *count = n;
    return first.object ? first : SwgHandle_New(ASUndefined_New());
}

/* @from 0x05aaf8
   The built-in classes are made here. Any other name is a script function, entered with a new object
   whose class is the function's prototype; it leaves that object on the stack below its frame. */
static int new_object(ASContext *vm, int ret, const SwgHandle *constructor)
{
    ASKey key = ASContext_Key(vm, constructor);
#define IS(k) ASMemberKeyEqual(&key, &vm->keys[k])
    int n;
    if (IS(AS_KEY_ARRAY))
        ASContextInitArray(vm);
    else if (IS(AS_KEY_OBJECT))
        ASContextInitObject(vm);
    else if (IS(AS_KEY_BOOLEAN) || IS(AS_KEY_NUMBER) || IS(AS_KEY_STRING)) {
        SwgHandle v = first_argument(vm, &n);
        ASVariable *o = v.object, *made;
        if (IS(AS_KEY_BOOLEAN))
            made = ASBoolean_New(n > 0 && o->vt->toBoolean(o));
        else if (IS(AS_KEY_NUMBER))
            made = ASFloat_New(n > 0 ? o->vt->toNumber(o) : 0.0);
        else {
            char *text = n > 0 ? o->vt->toString(o) : swg_strdup("");
            made = ASString_New(text);
            SwgHeapFree(text);
        }
        HandleList_PushTake(&vm->stack, SwgHandle_New(made));
        SwgHandleReset(&v);
    } else if (IS(AS_KEY_SOUND)) {
        SwgHandle v = first_argument(vm, &n);
        SwgHandleReset(&v);
        SwgHandle sound = SwgHandle_New(&ASSoundObject_New()->base.base);
        set_member(&sound, &vm->keys[AS_KEY_PROTO], &vm->soundClass);
        HandleList_PushTake(&vm->stack, sound);
    } else {
        SwgHandle variable = ASContextFindVariable(vm, &key);
        ASFunction *fn = ASVariable_AsFunction(variable.object);
        if (fn) {
            SwgHandle object = SwgHandle_New(&ASSObject_New()->base);
            SwgHandle proto = member_of(&variable, &vm->keys[AS_KEY_PROTOTYPE]);
            set_member(&object, &vm->keys[AS_KEY_PROTO], &proto);
            ret = ASContextEnterFunction(vm, &object, fn, ret, 1);
            SwgHandleReset(&proto);
            SwgHandleReset(&object);
        } else {
            printf("ASContextImpl::NewInternal: WARN: constructed from name='%s' type=%s\n", ASKey_Text(&key),
                   variable.object->vt->typeName(variable.object));
            SwgHandle v = first_argument(vm, &n);
            SwgHandleReset(&v);
            ASContextPushUndefined(vm);
            ASContextPushUndefined(vm);
        }
        SwgHandleReset(&variable);
        return ret;
    }
#undef IS
    /* What a constructor returns; the script drops it. */
    ASContextPushUndefined(vm);
    return ret;
}

/* @from 0x055a98 */
int ASContextNewObject(ASContext *vm, int ret)
{
    SwgHandle constructor = ASContext_PopValue(vm);
    ret = new_object(vm, ret, &constructor);
    SwgHandleReset(&constructor);
    return ret;
}

/* @from 0x055bc0
   The object the constructor is a member of plays no part. */
int ASContextNewMethod(ASContext *vm, int ret)
{
    SwgHandle constructor = ASContext_PopValue(vm), object = ASContext_PopValue(vm);
    ret = new_object(vm, ret, &constructor);
    SwgHandleReset(&object);
    SwgHandleReset(&constructor);
    return ret;
}

/* @from 0x056390 */
void ASContextDefineFunction(ASContext *vm, int entry, int name, int nparams, const uint8_t *params)
{
    ASFunction *fn = ASFunctionConstruct(vm, entry, nparams, params);
    SwgHandle function = SwgHandle_New(&fn->base.base);
    ASVariable *p = &ASPropertyHandler_New()->base.base;
    SwgHandle proto = SwgHandle_New(p);
    p->vt->attach(p, vm);
    SwgHandle constructor = SwgHandle_New(&ASFunction_Copy(fn)->base.base);
    set_member(&proto, &vm->keys[AS_KEY_CONSTRUCTOR], &constructor);
    set_member(&function, &vm->keys[AS_KEY_PROTOTYPE], &proto);
    if (name == -1)
        HandleList_Push(&vm->stack, &function);
    else {
        ASKey key = ASKey_FromId(vm, name);
        SwgHandle scope = current_scope(vm);
        set_member(&scope, &key, &function);
        SwgHandleReset(&scope);
    }
    SwgHandleReset(&constructor);
    SwgHandleReset(&proto);
    SwgHandleReset(&function);
}

/* @from 0x0591c0
   Called from outside with one text: where the function's code starts, or -1 when the clip has none. */
int ASContextEnterClipFunction(ASContext *vm, MovieController *clip, const char *name, const char *arg)
{
    SwgHandle object = SwgHandle_Copy(ASContext_ClipEntry(vm, clip)->object);
    ASKey key = ASMemberKeyFromName(vm, name);
    SwgHandle member = member_of(&object, &key);
    ASFunction *fn = ASVariable_AsFunction(member.object);
    int entry = -1;
    if (fn) {
        HandleList_PushTake(&vm->stack, SwgHandle_New(ASString_New(arg)));
        ASContextPushInteger(vm, 1);
        entry = ASContextEnterFunction(vm, &object, fn, -1, 0);
    }
    SwgHandleReset(&member);
    SwgHandleReset(&object);
    return entry;
}

/* ---- keys ---- */
/* @from 0x060b14
   Every listener's function runs in the listener's clip, or with the listener as its scope. */
static void send_key(ASContext *vm, Replay *replay, const char *name)
{
    ASKey key = ASMemberKeyFromName(vm, name);
    /* The listeners as they are now: a function may take itself off the list. */
    int32_t n = 0, capacity = 0;
    SwgHandle *who = NULL;
    for (SwgListNode *l = vm->listeners.head.next; l != &vm->listeners.head; l = l->next) {
        SWG_GROW(who, n, capacity, n + 1);
        who[n++] = SwgHandle_Copy(l->value);
    }
    for (int i = 0; i < n; i++) {
        SwgHandle member = member_of(&who[i], &key);
        ASFunction *fn = ASVariable_AsFunction(member.object);
        if (fn) {
            MovieController *clip = who[i].object->vt->clip(who[i].object);
            if (!clip)
                HandleList_Push(&vm->scopes, &who[i]);
            RunReplayScript(replay, fn->entry, clip);
        }
        SwgHandleReset(&member);
        SwgHandleReset(&who[i]);
    }
    SwgHeapFree(who);
}

/* @from 0x059188 */
void ASContextKeyDown(ASContext *vm, void *replay) { send_key(vm, replay, "onKeyDown"); }
/* @from 0x0591a4 */
void ASContextKeyUp(ASContext *vm, void *replay) { send_key(vm, replay, "onKeyUp"); }
