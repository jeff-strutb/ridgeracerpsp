/* AsObject.c: values with members: plain objects, arrays, functions, and the objects of clips and
 * sounds. */
#include "as_int.h"

/* ---- objects ---- */
/* @from 0x04e8d8 0x04e990 */
void ASSObject_Fini(ASSObject *o) { ASMemberMap_Clear(&o->members); }

static void object_fini(ASVariable *self) { ASSObject_Fini((ASSObject *)self); }
/* @from 0x04e9e8 */
static void object_destroy(ASVariable *self)
{
    self->vt->fini(self);
    SwgHeapFree(self);
}

/* @from 0x04f35c
   The prototype is asked before the object itself. */
SwgHandle ASSObjectGetMember(ASVariable *self, const ASKey *key)
{
    SwgHandle found = ASVariableGetMember(self, key);
    if (found.object)
        return found;
    SwgHandle *own = ASMemberMapFind(&((ASSObject *)self)->members, key);
    return own ? SwgHandle_Copy(*own) : SWG_NO_HANDLE;
}

/* @from 0x04f428
   The prototype may take the value; otherwise it becomes a member. An object with built-in members
   that is put under __proto__ becomes the prototype. */
int ASSObjectSetMember(ASVariable *self, const ASKey *key, const SwgHandle *value)
{
    if (ASVariableSetMember(self, key, value))
        return 1;
    SwgHandle held = SwgHandle_Copy(*value);
    SwgHandle_Take(ASMemberMap_At(&((ASSObject *)self)->members, key), held);
    ASVariable *v = held.object;
    ASContext *vm = v ? v->vt->context(v) : NULL;
    if (vm && ASMemberKeyEqual(&vm->keys[AS_KEY_PROTO], key))
        self->vt->setPrototype(self, ASVariable_AsHandler(v) ? v : v->vt->prototype(v));
    return 1;
}

/* @from 0x04f7ec */
SwgHandle ASSObjectCallMethod(ASVariable *self, const ASKey *key, const SwgHandle *args, int count)
{
    return ASVariableCallMethod(self, key, args, count);
}

/* @from 0x04f858 */
void ASSObjectDeleteMember(ASVariable *self, const ASKey *key)
{
    ASMemberMapEraseKey(&((ASSObject *)self)->members, key);
}

/* @from 0x04f874 */
void ASSObjectCopyMembers(ASVariable *self, ASVariable *from)
{
    ASSObject *o = ASVariable_AsObject(from);
    if (!o)
        return;
    for (int i = 0; i < o->members.count; i++) {
        ASMember m = o->members.items[i];
        self->vt->setMember(self, &m.key, &m.value);
    }
}

/* @from 0x04f940 */
void ASSObjectEnumerateNames(ASVariable *self, SwgHandleList *out)
{
    const ASMemberMap *m = &((ASSObject *)self)->members;
    HandleList_PushTake(out, SwgHandle_New(ASNull_New()));
    for (int i = 0; i < m->count; i++)
        HandleList_PushTake(out, SwgHandle_New(ASString_New(ASKey_Text(&m->items[i].key))));
}

/* @from 0x04fc40 */
void ASSObjectEnumerateValues(ASVariable *self, SwgHandleList *out)
{
    const ASMemberMap *m = &((ASSObject *)self)->members;
    HandleList_PushTake(out, SwgHandle_New(ASNull_New()));
    for (int i = 0; i < m->count; i++)
        HandleList_Push(out, &m->items[i].value);
}

/* @from 0x04f1e0
   A copy of an object is a null: operators have no use for objects. */
ASVariable *ASSObjectClone(const ASVariable *self) { return ASNull_New(); }
/* @from 0x04fd68 */
char *ASSObjectToString(const ASVariable *self) { return swg_strdup(""); }
/* @from 0x04fff4 */
int ASSObjectEquals(const ASVariable *self, const ASVariable *right) { return self == right; }

/* @from 0x050738 */
static int object_kind(const ASVariable *self) { return AS_OBJECT; }
/* @from 0x050740 */
static const char *object_type(const ASVariable *self) { return "object"; }

static const ASVariableVtbl s_objectVtbl = {
    .fini = object_fini, .destroy = object_destroy, AS_NO_CLIP, AS_PROTOTYPE, AS_NO_CONTEXT, AS_OBJECT_MEMBERS,
    AS_OBJECT_VALUE, .kind = object_kind, .typeName = object_type,
};

void ASSObject_Init(ASSObject *o)
{
    memset(o, 0, sizeof *o);
    o->base.vt = &s_objectVtbl;
}

ASSObject *ASSObject_New(void)
{
    ASSObject *o = SWG_NEW(ASSObject);
    ASSObject_Init(o);
    return o;
}

/* ---- arrays ---- */
/* @from 0x062528 */
static void array_fini(ASVariable *self)
{
    ASArray *a = (ASArray *)self;
    for (int i = 0; i < a->count; i++)
        SwgHandleReset(&a->items[i]);
    SwgHeapFree(a->items);
    ASSObject_Fini(&a->base);
}
/* @from 0x062638 */
static int array_kind(const ASVariable *self) { return AS_ARRAY; }
/* @from 0x062640 */
static const char *array_type(const ASVariable *self) { return "array"; }

/* @from 0x0626ec
   A member that no prototype answers is an element: its name as a number. */
static SwgHandle array_get(ASVariable *self, const ASKey *key)
{
    const ASArray *a = (ASArray *)self;
    SwgHandle found = ASVariableGetMember(self, key);
    if (found.object)
        return found;
    uint32_t i = (uint32_t)as_text_to_int(ASKey_Text(key));
    return i < (uint32_t)a->count ? SwgHandle_Copy(a->items[i]) : SwgHandle_New(ASUndefined_New());
}

void ASArray_Add(ASArray *a, const SwgHandle *value)
{
    SWG_GROW(a->items, a->count, a->capacity, a->count + 1);
    a->items[a->count++] = SwgHandle_Copy(*value);
}

/* @from 0x06297c
   The array grows to the element; the new ones before it are one and the same undefined value. */
static int array_set(ASVariable *self, const ASKey *key, const SwgHandle *value)
{
    ASArray *a = (ASArray *)self;
    if (ASVariableSetMember(self, key, value))
        return 1;
    int i = as_text_to_int(ASKey_Text(key));
    if (i < 0 || i >= 1 << 24)      /* no array of the original could be that long */
        return 1;
    if (i >= a->count) {
        SwgHandle undefined = SwgHandle_New(ASUndefined_New());
        while (i >= a->count)
            ASArray_Add(a, &undefined);
        SwgHandleReset(&undefined);
    }
    SwgHandleAssign(&a->items[i], value);
    return 1;
}

/* @from 0x062bd4 */
static void array_delete(ASVariable *self, const ASKey *key)
{
    ASArray *a = (ASArray *)self;
    int i = as_text_to_int(ASKey_Text(key));
    if (i >= 0 && i < a->count)
        SwgHandleReset(&a->items[i]);
}

/* @from 0x062d5c */
static void array_names(ASVariable *self, SwgHandleList *out)
{
    HandleList_PushTake(out, SwgHandle_New(ASNull_New()));
    for (int i = 0; i < ((ASArray *)self)->count; i++)
        HandleList_PushTake(out, SwgHandle_New(ASInteger_New(i)));
}

/* @from 0x062e80 */
static void array_values(ASVariable *self, SwgHandleList *out)
{
    const ASArray *a = (ASArray *)self;
    HandleList_PushTake(out, SwgHandle_New(ASNull_New()));
    for (int i = 0; i < a->count; i++)
        HandleList_Push(out, &a->items[i]);
}

static const ASVariableVtbl s_arrayVtbl = {
    /* @from 0x0625ac */
    .fini = array_fini, .destroy = object_destroy, AS_NO_CLIP, AS_PROTOTYPE, AS_NO_CONTEXT, AS_OBJECT_VALUE,
    .kind = array_kind, .typeName = array_type, .getMember = array_get, .setMember = array_set,
    .callMethod = ASSObjectCallMethod, .deleteMember = array_delete, .copyMembers = ASSObjectCopyMembers,
    .enumerateNames = array_names, .enumerateValues = array_values,
};

ASArray *ASArray_New(void)
{
    ASArray *a = SWG_NEW(ASArray);
    ASSObject_Init(&a->base);
    a->base.base.vt = &s_arrayVtbl;
    return a;
}

/* ---- functions ---- */
/* @from 0x063068 */
static void function_fini(ASVariable *self)
{
    SwgHeapFree(((ASFunction *)self)->params);
    ASSObject_Fini((ASSObject *)self);
}
/* @from 0x063120 */
static int function_kind(const ASVariable *self) { return AS_FUNCTION; }
/* @from 0x063128 */
static const char *function_type(const ASVariable *self) { return "function"; }

static const ASVariableVtbl s_functionVtbl = {
    /* @from 0x0630c0 */
    .fini = function_fini, .destroy = object_destroy, AS_NO_CLIP, AS_PROTOTYPE, AS_NO_CONTEXT, AS_OBJECT_MEMBERS,
    AS_OBJECT_VALUE, .kind = function_kind, .typeName = function_type,
};

static ASFunction *function_new(ASContext *vm, int entry, int nparams)
{
    ASFunction *f = SWG_NEW(ASFunction);
    ASSObject_Init(&f->base);
    f->base.base.vt = &s_functionVtbl;
    f->owner = vm;
    f->entry = entry;
    f->nparams = nparams;
    if (nparams > 0)
        f->params = SwgHeapAlloc((size_t)nparams * sizeof *f->params);
    return f;
}

/* @from 0x06b4a4
   names are the parameters' numbers in the movie's list, as little-endian words of the byte code. */
ASFunction *ASFunctionConstruct(ASContext *vm, int entry, int nparams, const uint8_t *names)
{
    ASFunction *f = function_new(vm, entry, nparams);
    for (int i = 0; i < nparams; i++, names += 4)
        f->params[i] = (int32_t)(names[0] | (uint32_t)names[1] << 8 | (uint32_t)names[2] << 16 | (uint32_t)names[3] << 24);
    return f;
}

/* The code only: the copy has no members. */
ASFunction *ASFunction_Copy(const ASFunction *from)
{
    ASFunction *f = function_new(from->owner, from->entry, from->nparams);
    if (from->nparams > 0)
        memcpy(f->params, from->params, (size_t)from->nparams * sizeof *f->params);
    return f;
}

/* ---- the object of a sound ---- */
/* @from 0x0621a0 */
static void sound_fini(ASVariable *self)
{
    ASString_Fini(&((ASSoundObject *)self)->name.base);
    ASSObject_Fini((ASSObject *)self);
}
/* @from 0x0622a8 */
static int sound_kind(const ASVariable *self) { return AS_SOUND; }
/* @from 0x0622b0 */
static const char *sound_type(const ASVariable *self) { return "sound"; }

static const ASVariableVtbl s_soundVtbl = {
    /* @from 0x062220 */
    .fini = sound_fini, .destroy = object_destroy, AS_NO_CLIP, AS_PROTOTYPE, AS_NO_CONTEXT, AS_OBJECT_MEMBERS,
    AS_OBJECT_VALUE, .kind = sound_kind, .typeName = sound_type,
};

ASSoundObject *ASSoundObject_New(void)
{
    ASSoundObject *s = SWG_NEW(ASSoundObject);
    ASSObject_Init(&s->base);
    s->base.base.vt = &s_soundVtbl;
    ASString_Init(&s->name);
    return s;
}

/* ---- the object of a clip ---- */
/* @from 0x06357c */
static void clip_fini(ASVariable *self)
{
    ASMovieClip *c = (ASMovieClip *)self;
    SwgHeapFree(c->depths);
    SwgHeapFree(c->levels);
    ASSObject_Fini(&c->base);
}
/* @from 0x0638e4 */
static int clip_kind(const ASVariable *self) { return AS_MOVIECLIP; }
/* @from 0x0638ec */
static const char *clip_type(const ASVariable *self) { return "movieclip"; }
/* @from 0x05fad4 */
static MovieController *clip_clip(const ASVariable *self) { return ((const ASMovieClip *)self)->clip; }

/* The clips that scripts have put on levels live with the clip's object: it steps them, draws them,
   passes events on and takes them down. */
/* @from 0x0636fc */
static void clip_update(ASVariable *self)
{
    ASMovieClip *c = (ASMovieClip *)self;
    for (int i = 0; i < c->nlevels; i++) {
        MovieController *child = c->levels[i];
        if (!child)
            continue;
        if (!child->dying)
            MovieController_UpdateChild(c->clip, child);
        if (child->dying)
            MovieController_Release(child, 0);
    }
}

/* @from 0x0637a4 */
static void clip_draw(ASVariable *self)
{
    ASMovieClip *c = (ASMovieClip *)self;
    for (int i = 0; i < c->nlevels; i++)
        if (c->levels[i])
            MovieController_DrawSubClip(c->clip, c->levels[i]);
}

/* @from 0x063810 */
static void clip_event(ASVariable *self, const SwgEvent *event)
{
    ASMovieClip *c = (ASMovieClip *)self;
    for (int i = 0; i < c->nlevels; i++)
        if (c->levels[i])
            MovieController_OnEvent(c->levels[i], event);
}

/* @from 0x063880 */
static void clip_release(ASVariable *self)
{
    ASMovieClip *c = (ASMovieClip *)self;
    for (int i = 0; i < c->nlevels; i++)
        if (c->levels[i])
            MovieController_Release(c->levels[i], 0);
}

static const ASVariableVtbl s_clipVtbl = {
    /* @from 0x063638 */
    .fini = clip_fini, .destroy = object_destroy, .update = clip_update, .draw = clip_draw, .onEvent = clip_event,
    .release = clip_release, .clip = clip_clip, AS_PROTOTYPE, AS_NO_CONTEXT, AS_OBJECT_MEMBERS, AS_OBJECT_VALUE,
    .kind = clip_kind, .typeName = clip_type,
};

/* @from 0x05f374 */
ASMovieClip *ASMovieClip_New(MovieController *clip, int made)
{
    ASMovieClip *c = SWG_NEW(ASMovieClip);
    ASSObject_Init(&c->base);
    c->base.base.vt = &s_clipVtbl;
    c->clip = clip;
    c->made = made != 0;
    return c;
}

MovieController *ASMovieClip_LevelAt(const ASMovieClip *c, unsigned level)
{
    return level < (unsigned)c->nlevels ? c->levels[level] : NULL;
}

/* @from 0x05f5dc */
static int find_depth(const ASMovieClip *c, const MovieController *child)
{
    for (int i = 0; i < c->ndepths; i++)
        if (c->depths[i].clip == child)
            return i;
    return -1;
}

void ASMovieClip_SetLevel(ASMovieClip *c, unsigned level, MovieController *child)
{
    if (level >= 1u << 24)          /* no list of the original could be that long */
        return;
    if (level >= (unsigned)c->nlevels) {
        MovieController **levels = SwgHeapAlloc((level + 1) * sizeof *levels);
        if (c->nlevels)
            memcpy(levels, c->levels, (size_t)c->nlevels * sizeof *levels);
        SwgHeapFree(c->levels);
        c->levels = levels;
        c->nlevels = (int32_t)level + 1;
    }
    c->levels[level] = child;
    int i = find_depth(c, child);
    if (i < 0) {
        SWG_GROW(c->depths, c->ndepths, c->depthCapacity, c->ndepths + 1);
        i = c->ndepths++;
        c->depths[i].clip = child;
    }
    c->depths[i].level = (int32_t)level;
}

int ASMovieClip_LevelOf(const ASMovieClip *c, const MovieController *child)
{
    int i = find_depth(c, child);
    return i < 0 ? -1 : c->depths[i].level;
}

/* @from 0x06b050 */
void ASMovieClipDropLevel(ASMovieClip *c, MovieController *child)
{
    int i = find_depth(c, child);
    if (i < 0)
        return;
    if (c->levels[c->depths[i].level] == child)
        c->levels[c->depths[i].level] = NULL;
    c->depths[i] = c->depths[--c->ndepths];
}

/* ---- what kind of object a value is ---- */
ASSObject *ASVariable_AsObject(ASVariable *v) { return v && v->vt->kind(v) >= AS_OBJECT ? (ASSObject *)v : NULL; }
ASFunction *ASVariable_AsFunction(ASVariable *v) { return v && v->vt->kind(v) == AS_FUNCTION ? (ASFunction *)v : NULL; }
ASMovieClip *ASVariable_AsMovieClip(ASVariable *v) { return v && v->vt->kind(v) == AS_MOVIECLIP ? (ASMovieClip *)v : NULL; }
ASPropertyHandler *ASVariable_AsHandler(ASVariable *v) { return v && v->vt->kind(v) == AS_HANDLER ? (ASPropertyHandler *)v : NULL; }
