/* AsOps.c: the script machine's instructions that work on the operand stack: pushing, arithmetic,
 * comparisons, members, texts, and the actions on clips that take their arguments from there. */
#include "as_int.h"

/* ---- the stack ---- */
SwgHandle ASContext_PopValue(ASContext *vm)
{
    SwgHandle h = HandleList_Pop(&vm->stack);
    return h.object ? h : SwgHandle_New(ASUndefined_New());
}

int ASContext_PopInteger(ASContext *vm)
{
    SwgHandle h = ASContext_PopValue(vm);
    int v = h.object->vt->toInteger(h.object);
    SwgHandleReset(&h);
    return v;
}

static void push(ASContext *vm, ASVariable *made) { HandleList_PushTake(&vm->stack, SwgHandle_New(made)); }

static void drop(ASContext *vm)
{
    if (!HandleList_Empty(&vm->stack))
        HandleListErase(&vm->stack, vm->stack.head.prev);
}

static char *pop_text(ASContext *vm)
{
    SwgHandle h = ASContext_PopValue(vm);
    char *text = h.object->vt->toString(h.object);
    SwgHandleReset(&h);
    return text;
}

static int truth(const SwgHandle *h) { return h->object->vt->toBoolean(h->object) != 0; }

/* @from 0x05280c */
void ASContextPushConstant(ASContext *vm, int id)
{
    ASKey key = ASKey_FromId(vm, id);
    push(vm, ASString_NewKey(&key));
}
/* @from 0x0529a4 */
void ASContextPushNull(ASContext *vm) { push(vm, ASNull_New()); }
/* @from 0x052a5c */
void ASContextPushUndefined(ASContext *vm) { push(vm, ASUndefined_New()); }
/* @from 0x052b54 */
void ASContextPushBoolean(ASContext *vm, int v) { push(vm, ASBoolean_New(v)); }
/* @from 0x052c1c */
void ASContextPushNumber(ASContext *vm, double v) { push(vm, ASFloat_New(v)); }
/* @from 0x052cf4 */
void ASContextPushInteger(ASContext *vm, int v) { push(vm, ASInteger_New(v)); }
/* @from 0x052b14 */
void ASContextPushRegister(ASContext *vm, int index)
{
    HandleList_PushTake(&vm->stack, index >= 0 && index < RR_COUNT(vm->registers)
                                        ? SwgHandle_Copy(vm->registers[index]) : SWG_NO_HANDLE);
}
/* @from 0x052788 */
void ASContextStoreRegister(ASContext *vm, int index)
{
    if (index >= 0 && index < RR_COUNT(vm->registers) && !HandleList_Empty(&vm->stack))
        SwgHandleAssign(&vm->registers[index], HandleList_Back(&vm->stack));
}
/* @from 0x052dbc
   The same value, not a copy. */
void ASContextPushDuplicate(ASContext *vm)
{
    HandleList_PushTake(&vm->stack, HandleList_Empty(&vm->stack) ? SWG_NO_HANDLE
                                                                : SwgHandle_Copy(*HandleList_Back(&vm->stack)));
}
/* @from 0x052dfc */
void ASContextStackSwap(ASContext *vm)
{
    SwgHandle a = ASContext_PopValue(vm), b = ASContext_PopValue(vm);
    HandleList_PushTake(&vm->stack, a);
    HandleList_PushTake(&vm->stack, b);
}
/* @from 0x052f4c */
void ASContextPop(ASContext *vm) { drop(vm); }

/* ---- operators ---- */
/* @from 0x05fce4
   The right operand is on top. The result is of the kind of the left one, so that is changed first
   where the right one needs it: a text added to makes a text, a fraction makes a fraction, and
   integers divide as fractions. Undefined counts as 0 and stays so. */
static void binary(ASContext *vm, int op)
{
    SwgHandle right = ASContext_PopValue(vm), left = ASContext_PopValue(vm);
    ASVariable *l = left.object, *r = right.object, *result;
    int lk = l->vt->kind(l), rk = r->vt->kind(r);
    if (lk != AS_STRING && rk == AS_STRING) {
        char *text = l->vt->toString(l);
        result = ASString_New(text);
        SwgHeapFree(text);
    } else if (lk == AS_INTEGER && (rk == AS_FLOAT || (rk == AS_INTEGER && op == AS_DIVIDE)))
        result = ASFloat_New(l->vt->toNumber(l));
    else if (lk == AS_UNDEFINED)
        result = ASInteger_New(0);
    else
        result = l->vt->clone(l);
    result->vt->op[op](result, r);
    push(vm, result);
    SwgHandleReset(&left);
    SwgHandleReset(&right);
}
/* @from 0x0541f8 */
void ASContextAdd2(ASContext *vm) { binary(vm, AS_ADD); }
/* @from 0x054218 */
void ASContextSubtract(ASContext *vm) { binary(vm, AS_SUBTRACT); }
/* @from 0x054238 */
void ASContextMultiply(ASContext *vm) { binary(vm, AS_MULTIPLY); }
/* @from 0x054258 */
void ASContextDivide(ASContext *vm) { binary(vm, AS_DIVIDE); }
/* @from 0x054278 */
void ASContextModulo(ASContext *vm) { binary(vm, AS_MODULO); }
/* @from 0x054298 */
void ASContextBitAnd(ASContext *vm) { binary(vm, AS_BITAND); }
/* @from 0x0542b8 */
void ASContextBitOr(ASContext *vm) { binary(vm, AS_BITOR); }
/* @from 0x0542d8 */
void ASContextBitXor(ASContext *vm) { binary(vm, AS_BITXOR); }
/* @from 0x0542f8 */
void ASContextBitLShift(ASContext *vm) { binary(vm, AS_SHL); }
/* @from 0x054318 */
void ASContextBitRShift(ASContext *vm) { binary(vm, AS_SHR); }
/* @from 0x054338 */
void ASContextBitURShift(ASContext *vm) { binary(vm, AS_USHR); }

/* @from 0x0602c0 */
static void unary(ASContext *vm, int up)
{
    SwgHandle v = ASContext_PopValue(vm);
    ASVariable *o = v.object;
    ASVariable *result = o->vt->kind(o) == AS_UNDEFINED ? ASInteger_New(0) : o->vt->clone(o);
    if (up)
        result->vt->increment(result);
    else
        result->vt->decrement(result);
    push(vm, result);
    SwgHandleReset(&v);
}
/* @from 0x05504c */
void ASContextIncrement(ASContext *vm) { unary(vm, 1); }
/* @from 0x05506c */
void ASContextDecrement(ASContext *vm) { unary(vm, 0); }

/* ---- comparisons ---- */
/* Kinds that can be strictly equal: the same one, and booleans and numbers among each other. */
static int comparable(int a, int b)
{
    return a == b || (a >= AS_BOOLEAN && a <= AS_FLOAT && b >= AS_BOOLEAN && b <= AS_FLOAT);
}

enum { COMPARE_EQUAL, COMPARE_STRICT, COMPARE_LESS, COMPARE_GREATER, COMPARE_AND, COMPARE_OR };
static void compare(ASContext *vm, int how)
{
    SwgHandle right = ASContext_PopValue(vm), left = ASContext_PopValue(vm);
    const ASVariable *l = left.object, *r = right.object;
    int answer = 0;
    switch (how) {
    case COMPARE_STRICT:
        if (!comparable(l->vt->kind(l), r->vt->kind(r)))
            break;
        /* fallthrough */
    case COMPARE_EQUAL:   answer = l->vt->equals(l, r); break;
    case COMPARE_LESS:    answer = l->vt->lessThan(l, r); break;
    case COMPARE_GREATER: answer = l->vt->greaterThan(l, r); break;
    case COMPARE_AND:     answer = truth(&left) && truth(&right); break;
    case COMPARE_OR:      answer = truth(&left) || truth(&right); break;
    }
    push(vm, ASBoolean_New(answer));
    SwgHandleReset(&left);
    SwgHandleReset(&right);
}
/* @from 0x054358 */
void ASContextEquals2(ASContext *vm) { compare(vm, COMPARE_EQUAL); }
/* @from 0x054574 */
void ASContextStrictEquals(ASContext *vm) { compare(vm, COMPARE_STRICT); }
/* @from 0x0547d0 */
void ASContextLess2(ASContext *vm) { compare(vm, COMPARE_LESS); }
/* @from 0x0549ec */
void ASContextGreater(ASContext *vm) { compare(vm, COMPARE_GREATER); }
/* @from 0x054c08 */
void ASContextAnd(ASContext *vm) { compare(vm, COMPARE_AND); }
/* @from 0x054e28 */
void ASContextOr(ASContext *vm) { compare(vm, COMPARE_OR); }

/* @from 0x055220 */
int ASContextPopBoolean(ASContext *vm)
{
    SwgHandle v = ASContext_PopValue(vm);
    int answer = truth(&v);
    SwgHandleReset(&v);
    return answer;
}
/* @from 0x05508c */
void ASContextNot(ASContext *vm) { ASContextPushBoolean(vm, !ASContextPopBoolean(vm)); }

/* ---- conversions ---- */
/* @from 0x055444 */
void ASContextToInteger(ASContext *vm) { ASContextPushInteger(vm, ASContext_PopInteger(vm)); }
/* @from 0x0555d4 */
void ASContextToString(ASContext *vm)
{
    char *text = pop_text(vm);
    push(vm, ASString_New(text));
    SwgHeapFree(text);
}
/* @from 0x05582c */
void ASContextTypeOf(ASContext *vm)
{
    SwgHandle v = ASContext_PopValue(vm);
    push(vm, ASString_New(v.object->vt->typeName(v.object)));
    SwgHandleReset(&v);
}
/* @from 0x0552c4 */
void ASContextTrace(ASContext *vm)
{
    SwgHandle v = ASContext_PopValue(vm);
    char *text = v.object->vt->toString(v.object);
    printf("TRACE:%s:%s\n", v.object->vt->typeName(v.object), text);
    SwgHeapFree(text);
    SwgHandleReset(&v);
}

/* ---- texts ---- */
/* @from 0x057f2c */
void ASContextStringLength(ASContext *vm)
{
    char *text = pop_text(vm);
    ASContextPushInteger(vm, (int)strlen(text));
    SwgHeapFree(text);
}
/* @from 0x05814c
   The place counts from 1, and 0 is the start as well. The original stopped the program for a place
   past the end; here that gives an empty text. A negative count takes all that is left. */
void ASContextStringExtract(ASContext *vm)
{
    uint32_t count = (uint32_t)ASContext_PopInteger(vm);
    int first = ASContext_PopInteger(vm);
    char *text = pop_text(vm);
    uint32_t length = (uint32_t)strlen(text), at = first == 0 ? 0 : (uint32_t)first - 1;
    if (at > length)
        at = length;
    if (count < length - at)
        text[at + count] = 0;
    push(vm, ASString_New(text + at));
    SwgHeapFree(text);
}
/* @from 0x05858c */
void ASContextCharToAscii(ASContext *vm)
{
    char *text = pop_text(vm);
    ASContextPushInteger(vm, (int8_t)text[0]);
    SwgHeapFree(text);
}
/* @from 0x0587d8 */
void ASContextAsciiToChar(ASContext *vm)
{
    char text[2] = { (char)ASContext_PopInteger(vm), 0 };
    push(vm, ASString_New(text));
}
/* @from 0x05977c */
char *ASContextGetTopText(ASContext *vm)
{
    ASVariable *v = HandleList_Empty(&vm->stack) ? NULL : HandleList_Back(&vm->stack)->object;
    return v ? v->vt->toString(v) : swg_strdup("");
}
/* @from 0x058c10 */
void ASContextRandomNumber(ASContext *vm)
{
    int limit = ASContext_PopInteger(vm), r = rr_rand();
    ASContextPushInteger(vm, limit ? r % limit : 0);
}

/* ---- variables and members ---- */
/* @from 0x052f84 */
void ASContextGetVariable(ASContext *vm)
{
    SwgHandle name = ASContext_PopValue(vm);
    ASKey key = ASContext_Key(vm, &name);
    HandleList_PushTake(&vm->stack, ASContextFindVariable(vm, &key));
    SwgHandleReset(&name);
}

/* The object of a member instruction: an empty text stands for the current scope. */
static SwgHandle pop_object(ASContext *vm)
{
    SwgHandle object = ASContext_PopValue(vm);
    if (object.object->vt->kind(object.object) == AS_STRING && !HandleList_Empty(&vm->scopes)) {
        ASKey key = ASContext_Key(vm, &object);
        ASVariable *scope = HandleList_Back(&vm->scopes)->object;
        if (scope && ASMemberKeyEqual(&key, &vm->keys[AS_KEY_EMPTY]))
            SwgHandleAssign(&object, HandleList_Back(&vm->scopes));
    }
    return object;
}

/* The name in a member instruction. The properties of a clip may be given by number. */
static ASKey member_key(ASContext *vm, const SwgHandle *object, const SwgHandle *name)
{
    static const char *const properties[] = {
        "_x", "_y", "_xscale", "_yscale", "_currentframe", "_totalframes", "_alpha", "_visible", "_width", "_height",
        "_rotation", "_target", "_framesloaded", "_name", "_droptarget", "_url", "_highquality", "_focusrect",
        "_soundbuftime",
    };
    const ASVariable *o = object->object, *n = name->object;
    if (o->vt->kind(o) == AS_MOVIECLIP && n->vt->kind(n) != AS_STRING) {
        int i = n->vt->toInteger(n);
        if (i >= 0 && i < RR_COUNT(properties))
            return ASMemberKeyFromName(vm, properties[i]);
    }
    return ASContext_Key(vm, name);
}

/* @from 0x053534 */
void ASContextGetMember(ASContext *vm)
{
    SwgHandle name = ASContext_PopValue(vm), object = pop_object(vm);
    ASKey key = member_key(vm, &object, &name);
    SwgHandle v = object.object->vt->getMember(object.object, &key);
    HandleList_PushTake(&vm->stack, v.object ? v : SwgHandle_New(ASUndefined_New()));
    SwgHandleReset(&object);
    SwgHandleReset(&name);
}
/* @from 0x0539dc */
void ASContextSetMember(ASContext *vm)
{
    SwgHandle value = ASContext_PopValue(vm), name = ASContext_PopValue(vm), object = pop_object(vm);
    ASKey key = member_key(vm, &object, &name);
    object.object->vt->setMember(object.object, &key, &value);
    SwgHandleReset(&object);
    SwgHandleReset(&name);
    SwgHandleReset(&value);
}
/* @from 0x053e2c */
void ASContextDefineLocal(ASContext *vm, int hasValue)
{
    SwgHandle value = hasValue ? ASContext_PopValue(vm) : SwgHandle_New(ASUndefined_New());
    SwgHandle name = ASContext_PopValue(vm);
    ASKey key = ASContext_Key(vm, &name);
    if (vm->locals.object)
        vm->locals.object->vt->setMember(vm->locals.object, &key, &value);
    SwgHandleReset(&name);
    SwgHandleReset(&value);
}

/* @from 0x0540a0 */
void ASContextEnumerate(ASContext *vm)
{
    ASContextGetVariable(vm);
    SwgHandle v = ASContext_PopValue(vm);
    v.object->vt->enumerateNames(v.object, &vm->stack);
    SwgHandleReset(&v);
}
/* @from 0x05414c */
void ASContextEnumerate2(ASContext *vm)
{
    ASContextGetVariable(vm);
    SwgHandle v = ASContext_PopValue(vm);
    v.object->vt->enumerateValues(v.object, &vm->stack);
    SwgHandleReset(&v);
}

/* Takes a member away; answers whether it was there and defined. */
static int delete_member(ASContext *vm, const SwgHandle *object, const SwgHandle *name)
{
    ASVariable *o = object->object;
    if (!o)
        return 0;
    ASKey key = ASContext_Key(vm, name);
    SwgHandle v = o->vt->getMember(o, &key);
    int defined = v.object && v.object->vt->kind(v.object) != AS_UNDEFINED;
    SwgHandleReset(&v);
    o->vt->deleteMember(o, &key);
    return defined;
}
/* @from 0x055d80 */
void ASContextDelete(ASContext *vm)
{
    SwgHandle name = ASContext_PopValue(vm), object = ASContext_PopValue(vm);
    ASContextPushBoolean(vm, delete_member(vm, &object, &name));
    SwgHandleReset(&object);
    SwgHandleReset(&name);
}
/* @from 0x055fa4 */
void ASContextDelete2(ASContext *vm)
{
    SwgHandle name = ASContext_PopValue(vm);
    ASContextPushBoolean(vm, delete_member(vm, &vm->self, &name));
    SwgHandleReset(&name);
}

/* @from 0x056168 */
void ASContextInstanceOf(ASContext *vm)
{
    SwgHandle constructor = ASContext_PopValue(vm), object = ASContext_PopValue(vm);
    ASVariable *o = object.object;
    SwgHandle proto = o->vt->getMember(o, &vm->keys[AS_KEY_PROTO]);
    SwgHandle made = proto.object ? proto.object->vt->getMember(proto.object, &vm->keys[AS_KEY_CONSTRUCTOR])
                                  : SWG_NO_HANDLE;
    ASContextPushBoolean(vm, constructor.object == made.object);
    SwgHandleReset(&made);
    SwgHandleReset(&proto);
    SwgHandleReset(&object);
    SwgHandleReset(&constructor);
}

/* @from 0x0578dc
   The value on top is the first element. */
void ASContextInitArray(ASContext *vm)
{
    ASArray *a = ASArray_New();
    int n = ASContext_PopInteger(vm);
    for (int i = 0; i < n && !HandleList_Empty(&vm->stack); i++) {
        SwgHandle v = ASContext_PopValue(vm);
        ASArray_Add(a, &v);
        SwgHandleReset(&v);
    }
    push(vm, &a->base.base);
}
/* @from 0x057c08 */
void ASContextInitObject(ASContext *vm)
{
    ASVariable *o = &ASSObject_New()->base;
    SwgHandle object = SwgHandle_New(o);
    int n = ASContext_PopInteger(vm);
    for (int i = 0; i < n && !HandleList_Empty(&vm->stack); i++) {
        SwgHandle value = ASContext_PopValue(vm), name = ASContext_PopValue(vm);
        ASKey key = ASContext_Key(vm, &name);
        o->vt->setMember(o, &key, &value);
        SwgHandleReset(&name);
        SwgHandleReset(&value);
    }
    HandleList_PushTake(&vm->stack, object);
}

/* ---- scopes ---- */
/* @from 0x0524dc */
MovieController *ASContextSetTarget2(ASContext *vm)
{
    SwgHandle name = ASContext_PopValue(vm);
    ASKey key = ASContext_Key(vm, &name);
    SwgHandle v = ASContextFindVariable(vm, &key);
    MovieController *clip = v.object->vt->clip(v.object);
    if (clip)
        ASContextEnterClip(vm, clip);
    SwgHandleReset(&v);
    SwgHandleReset(&name);
    return clip;
}
/* @from 0x0525f4 */
MovieController *ASContextWith(ASContext *vm)
{
    SwgHandle v = ASContext_PopValue(vm);
    MovieController *clip = v.object->vt->clip(v.object);
    if (ASVariable_AsObject(v.object))
        HandleList_Push(&vm->scopes, &v);
    else
        HandleList_PushTake(&vm->scopes, HandleList_Empty(&vm->scopes) ? SWG_NO_HANDLE
                                                                      : SwgHandle_Copy(*HandleList_Back(&vm->scopes)));
    SwgHandleReset(&v);
    return clip;
}

static MovieController *scope_clip(ASContext *vm)
{
    ASVariable *o = HandleList_Empty(&vm->scopes) ? NULL : HandleList_Back(&vm->scopes)->object;
    return o ? o->vt->clip(o) : NULL;
}

/* @from 0x052720 */
MovieController *ASContextLeaveScope(ASContext *vm)
{
    if (!HandleList_Empty(&vm->scopes))
        HandleListErase(&vm->scopes, vm->scopes.head.prev);
    return scope_clip(vm);
}

/* ---- clips ---- */
/* @from 0x0517f8 */
void ASContextCloneSprite(ASContext *vm)
{
    int level = ASContext_PopInteger(vm);
    SwgHandle name = ASContext_PopValue(vm), source = ASContext_PopValue(vm);
    ASKey key = ASContext_Key(vm, &name);
    ASContext_DuplicateClip(vm, source.object->vt->clip(source.object), &key, level);
    SwgHandleReset(&source);
    SwgHandleReset(&name);
}
/* @from 0x051df8 */
void ASContextRemoveSprite(ASContext *vm)
{
    SwgHandle v = ASContext_PopValue(vm);
    MovieController *clip = v.object->vt->clip(v.object);
    if (clip)
        MovieController_Release(clip, 1);
    SwgHandleReset(&v);
}
/* @from 0x051ecc */
void ASContextTargetPath(ASContext *vm)
{
    SwgHandle v = ASContext_PopValue(vm);
    char *path = ASContext_ClipPath(vm, v.object->vt->clip(v.object));
    push(vm, ASString_New(path));
    SwgHeapFree(path);
    SwgHandleReset(&v);
}
/* @from 0x058a44 */
int ASContextGotoFrame2(ASContext *vm)
{
    SwgHandle v = ASContext_PopValue(vm);
    int frame = ASContext_FrameOf(scope_clip(vm), v.object);
    SwgHandleReset(&v);
    return frame;
}
/* @from 0x058d94 */
void ASContextGetURL2(ASContext *vm)
{
    SwgHandle target = ASContext_PopValue(vm);
    char *address = pop_text(vm);
    ASVariable *t = target.object;
    MovieController *clip;
    if (t->vt->kind(t) == AS_MOVIECLIP)
        clip = t->vt->clip(t);
    else {
        ASKey key = ASContext_Key(vm, &target);
        SwgHandle v = ASContextFindVariable(vm, &key);
        clip = v.object->vt->clip(v.object);
        SwgHandleReset(&v);
    }
    if (clip)
        MovieController_LoadMovie(clip, address);
    SwgHeapFree(address);
    SwgHandleReset(&target);
}
/* @from 0x059000
   Nothing is dragged in these menus: the arguments are only taken off. */
void ASContextStartDrag(ASContext *vm)
{
    drop(vm);
    if (ASContextPopBoolean(vm))
        for (int i = 0; i < 4; i++)
            drop(vm);
    drop(vm);
}
