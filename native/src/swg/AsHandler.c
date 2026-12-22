/* AsHandler.c: objects with built-in members. A class of clips or sounds, Math, Key and the game's own
 * functions are such objects, put under the __proto__ of the objects they serve: when a member of one
 * of those is used, its prototype is asked first and runs the built-in one. */
#include "as_int.h"

void ASPropertyHandler_Init(ASPropertyHandler *h)
{
    memset(h, 0, sizeof *h);
    ASSObject_Init(&h->base);
}

/* @from 0x04eaa0 */
void ASPropertyHandler_Fini(ASPropertyHandler *h)
{
    SwgHeapFree(h->hooks);
    ASSObject_Fini(&h->base);
}

void ASPropertyHandler_FiniSlot(ASVariable *self) { ASPropertyHandler_Fini((ASPropertyHandler *)self); }

/* @from 0x04eb44 */
void ASPropertyHandler_Destroy(ASVariable *self)
{
    self->vt->fini(self);
    SwgHeapFree(self);
}

/* @from 0x04f1cc */
int ASPropertyHandlerGetKind(const ASVariable *self) { return AS_HANDLER; }
/* @from 0x04f1d4 */
const char *ASPropertyHandlerGetTypeName(const ASVariable *self) { return "propertyhandler"; }
/* @from 0x04f230 */
ASContext *ASPropertyHandlerGetContext(const ASVariable *self) { return ((const ASPropertyHandler *)self)->owner; }

static const ASHookName *find_hook(const ASPropertyHandler *h, const ASKey *key)
{
    for (int i = 0; i < h->nhooks; i++)
        if (ASMemberKeyEqual(&h->hooks[i].key, key))
            return h->hooks[i].hook;
    return NULL;
}

/* @from 0x050018 */
void ASPropertyHandlerAttach(ASVariable *self, ASContext *vm)
{
    ASPropertyHandler *h = (ASPropertyHandler *)self;
    h->owner = vm;
    h->nhooks = 0;
    for (const ASHookName *n = self->vt->hooks(self); n && n->name; n++) {
        SWG_GROW(h->hooks, h->nhooks, h->hookCapacity, h->nhooks + 1);
        h->hooks[h->nhooks++] = (ASHook){ ASMemberKeyFromName(vm, n->name), n };
    }
}

/* @from 0x05e264 */
void ASPropertyHookCheckArgNum(const ASHookName *hook, int count)
{
    int want = hook->arguments;
    if (want < 0) {
        if (count < -want - 1)
            printf("ASContextImpl::PropertyHandler::PropertyHook::CheckArgNum: WARN: %s(%d): too few argument num %d\n",
                   hook->name, -want, count);
    } else if (want != count)
        printf("ASContextImpl::PropertyHandler::PropertyHook::CheckArgNum: WARN: %s(%d): mismatch argument num %d\n",
               hook->name, want, count);
}

/* @from 0x04f248
   An own member of the class comes before the built-in one. */
SwgHandle ASPropertyHandlerGetProperty(ASVariable *self, ASVariable *caller, const ASKey *key)
{
    ASPropertyHandler *h = (ASPropertyHandler *)self;
    SwgHandle own = self->vt->getMember(self, key);
    if (own.object)
        return own;
    const ASHookName *hook = find_hook(h, key);
    if (!hook || hook->kind == AS_HOOK_METHOD)
        return SWG_NO_HANDLE;
    h->caller = caller;
    h->count = 0;
    return self->vt->invoke(self, AS_GET, hook);
}

/* @from 0x050650 */
int ASPropertyHandlerSetProperty(ASVariable *self, ASVariable *caller, const ASKey *key, const SwgHandle *value)
{
    ASPropertyHandler *h = (ASPropertyHandler *)self;
    const ASHookName *hook = find_hook(h, key);
    if (!hook || hook->kind != AS_HOOK_PROPERTY)
        return 0;
    h->caller = caller;
    h->count = 1;
    h->args = value;
    ASPropertyHookCheckArgNum(hook, 1);
    SwgHandle answer = self->vt->invoke(self, AS_SET, hook);
    SwgHandleReset(&answer);
    return 1;
}

/* @from 0x04f718 */
SwgHandle ASPropertyHandlerCallMethod(ASVariable *self, ASVariable *caller, const ASKey *key, int count,
                                      const SwgHandle *args)
{
    ASPropertyHandler *h = (ASPropertyHandler *)self;
    const ASHookName *hook = find_hook(h, key);
    if (!hook || hook->kind != AS_HOOK_METHOD)
        return SWG_NO_HANDLE;
    h->caller = caller;
    h->args = args;
    h->count = count;
    ASPropertyHookCheckArgNum(hook, count);
    return self->vt->invoke(self, AS_CALL, hook);
}

/* ---- a handler without built-in members: the prototype of a script's own class ---- */
/* @from 0x050718 */
static const ASHookName *no_hooks(const ASVariable *self) { return NULL; }
/* @from 0x050720 */
static SwgHandle no_answer(ASVariable *self, int how, const ASHookName *hook) { return SWG_NO_HANDLE; }

static const ASVariableVtbl s_plainVtbl = {
    AS_HANDLER(ASPropertyHandler_FiniSlot), .hooks = no_hooks, .attach = ASPropertyHandlerAttach, .invoke = no_answer,
};

ASPropertyHandler *ASPropertyHandler_New(void)
{
    ASPropertyHandler *h = SWG_NEW(ASPropertyHandler);
    ASPropertyHandler_Init(h);
    h->base.base.vt = &s_plainVtbl;
    return h;
}

/* ---- a class of the machine ---- */
ASClassHandler *ASClassHandler_New(const ASVariableVtbl *vt, Movie *movie)
{
    ASClassHandler *h = SWG_NEW(ASClassHandler);
    ASPropertyHandler_Init(&h->base);
    h->base.base.base.vt = vt;
    h->movie = movie;
    return h;
}

/* ---- "SWG": the game's functions ---- */
typedef struct GameHandler {
    ASPropertyHandler base;
    CSwgSub *hook;              /* the object of the game's that answers */
} GameHandler;

enum { SET_INT, SET_FLOAT, GET_INT, GET_FLOAT, GET_INT_AT };

/* @from 0x04e74c 0x050010 */
static const ASHookName *game_hooks(const ASVariable *self)
{
    static const ASHookName hooks[] = {
        { "SetIntData", AS_HOOK_METHOD, 2, SET_INT },
        { "SetFloatData", AS_HOOK_METHOD, 2, SET_FLOAT },
        { "GetIntData", AS_HOOK_METHOD, 1, GET_INT },
        { "GetFloatData", AS_HOOK_METHOD, 1, GET_FLOAT },
        { "GetIntData2", AS_HOOK_METHOD, 2, GET_INT_AT },
        { 0 },
    };
    return hooks;
}

/* @from 0x0502bc */
static SwgHandle game_invoke(ASVariable *self, int how, const ASHookName *hook)
{
    const ASPropertyHandler *h = (ASPropertyHandler *)self;
    CSwgSub *game = ((GameHandler *)self)->hook;
    int id = as_arg_int(h, 0);
    switch (hook->method) {
    case SET_INT:
        if (game)
            game->vt->handleEvent(game, id, as_arg_int(h, 1));
        break;
    case SET_FLOAT:
        if (game)
            game->vt->handleFloatEvent(game, id, (float)as_arg_number(h, 1));
        break;
    case GET_INT:
        return SwgHandle_New(ASInteger_New(game ? game->vt->answerQuery(game, id) : 0));
    case GET_FLOAT:
        return SwgHandle_New(ASFloat_New(game ? game->vt->answerFloatQuery(game, id) : 0.0f));
    case GET_INT_AT:
        return SwgHandle_New(ASInteger_New(game ? game->vt->answerIndexedQuery(game, id, as_arg_int(h, 1)) : 0));
    }
    return SWG_NO_HANDLE;
}

/* @from 0x04ef20 0x04f070 0x0502a0 */
static const ASVariableVtbl s_gameVtbl = {
    AS_HANDLER(ASPropertyHandler_FiniSlot), .hooks = game_hooks, .attach = ASPropertyHandlerAttach, .invoke = game_invoke,
};

ASPropertyHandler *ASGameHandler_New(CSwgSub *hook)
{
    GameHandler *g = SWG_NEW(GameHandler);
    ASPropertyHandler_Init(&g->base);
    g->base.base.base.vt = &s_gameVtbl;
    g->hook = hook;
    return &g->base;
}
