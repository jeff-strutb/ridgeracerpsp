/* AsHandle.c: how the script machine holds its values: counted handles, lists of them, member names
 * and the members of an object. */
#include "swg_int.h"

/* ---- handles ---- */
/* @from 0x05daa4 */
void SwgHandleInit(SwgHandle *h, ASVariable *object)
{
    h->object = object;
    h->refs = NULL;
    if (object) {
        h->refs = SWG_NEW(int32_t);
        *h->refs = 1;
    }
}

SwgHandle SwgHandle_New(ASVariable *object)
{
    SwgHandle h;
    SwgHandleInit(&h, object);
    return h;
}

/* @from 0x05dc90 */
SwgHandle SwgHandle_Copy(SwgHandle h)
{
    if (h.refs)
        ++*h.refs;
    return h;
}

/* @from 0x04ed28 0x05daec 0x05db68 */
void SwgHandleReset(SwgHandle *h)
{
    SwgHandle old = *h;
    if (!old.refs)
        return;
    h->object = NULL;
    h->refs = NULL;
    if (--*old.refs == 0) {
        SwgHeapFree(old.refs);
        if (old.object)
            old.object->vt->destroy(old.object);
    }
}

/* @from 0x05df24 */
void SwgHandleAssign(SwgHandle *h, const SwgHandle *from)
{
    if (h != from)
        SwgHandle_Take(h, SwgHandle_Copy(*from));
}

void SwgHandle_Take(SwgHandle *h, SwgHandle from)
{
    SwgHandle old = *h;
    *h = from;
    SwgHandleReset(&old);
}

/* ---- lists ---- */
void HandleListInit(SwgHandleList *l) { l->head = (SwgListNode){ &l->head, &l->head, SWG_NO_HANDLE }; }

/* @from 0x04eda0 */
void HandleListClear(SwgHandleList *l)
{
    while (!HandleList_Empty(l))
        HandleListErase(l, l->head.next);
}

/* @from 0x05e394 */
void HandleList_PushTake(SwgHandleList *l, SwgHandle h)
{
    SwgListNode *n = SWG_NEW(SwgListNode);
    n->value = h;
    n->next = &l->head;
    n->prev = l->head.prev;
    n->prev->next = n;
    l->head.prev = n;
}

void HandleList_Push(SwgHandleList *l, const SwgHandle *h) { HandleList_PushTake(l, SwgHandle_Copy(*h)); }

/* @from 0x05f64c */
SwgListNode *HandleListErase(SwgHandleList *l, SwgListNode *n)
{
    SwgListNode *next = n->next;
    if (n == &l->head)
        return next;
    n->prev->next = next;
    next->prev = n->prev;
    SwgHandleReset(&n->value);
    SwgHeapFree(n);
    return next;
}

SwgHandle HandleList_Pop(SwgHandleList *l)
{
    if (HandleList_Empty(l))
        return SWG_NO_HANDLE;
    SwgHandle h = SwgHandle_Copy(l->head.prev->value);
    HandleListErase(l, l->head.prev);
    return h;
}

/* ---- member names ---- */
/* A name the movie does not know, in the machine's set. order is when it was first met: such names
   follow one another so in an object's members (the original compared their addresses). */
typedef struct UnknownName { int32_t order; char text[]; } UnknownName;

static int32_t name_order(const char *text)
{
    return ((const UnknownName *)(text - offsetof(UnknownName, text)))->order;
}

static const char *intern(ASContext *vm, const char *text)
{
    int at = 0, n = vm->nnames;
    while (n > 0) {
        int half = n / 2;
        if (strcmp(vm->names[at + half], text) < 0) {
            at += half + 1;
            n -= half + 1;
        } else
            n = half;
    }
    if (at < vm->nnames && strcmp(vm->names[at], text) == 0)
        return vm->names[at];
    size_t len = strlen(text);
    UnknownName *u = SwgHeapAlloc(sizeof *u + len + 1);
    u->order = vm->nnames;
    memcpy(u->text, text, len + 1);
    SWG_GROW(vm->names, vm->nnames, vm->nameCapacity, vm->nnames + 1);
    memmove(&vm->names[at + 1], &vm->names[at], (size_t)(vm->nnames - at) * sizeof *vm->names);
    vm->names[at] = u->text;
    vm->nnames++;
    return u->text;
}

void ASContext_FreeNames(ASContext *vm)
{
    for (int i = 0; i < vm->nnames; i++)
        SwgHeapFree(vm->names[i] - offsetof(UnknownName, text));
    SwgHeapFree(vm->names);
    vm->names = NULL;
    vm->nnames = vm->nameCapacity = 0;
}

/* @from 0x05e6cc */
ASKey ASMemberKeyFromName(ASContext *vm, const char *name)
{
    ASKey k = { vm, Movie_FindName(vm->movie, SWG_NAMES_MEMBER, name), NULL };
    if (k.id == -1)
        k.text = intern(vm, name);
    return k;
}

ASKey ASKey_FromId(ASContext *vm, int id) { return (ASKey){ vm, id, id == -1 ? intern(vm, "") : NULL }; }

/* @from 0x05df80 */
int ASMemberKeyEqual(const ASKey *a, const ASKey *b)
{
    return a->id == b->id && (a->id != -1 || a->text == b->text);
}

const char *ASKey_Text(const ASKey *k)
{
    if (k->id != -1)
        return Movie_GetString(k->owner->movie, SWG_NAMES_MEMBER, k->id);
    return k->text ? k->text : "";
}

/* @from 0x05dcb8
   Names the movie knows come first, in its order. */
static int key_less(const ASKey *a, const ASKey *b)
{
    if (a->id != -1 && b->id != -1)
        return a->id < b->id;
    if (a->id != -1 || b->id != -1)
        return a->id != -1;
    return a->text != b->text && name_order(a->text) < name_order(b->text);
}

/* ---- the members of an object ---- */
static int lower_bound(const ASMemberMap *m, const ASKey *key)
{
    int at = 0, n = m->count;
    while (n > 0) {
        int half = n / 2;
        if (key_less(&m->items[at + half].key, key)) {
            at += half + 1;
            n -= half + 1;
        } else
            n = half;
    }
    return at;
}

/* @from 0x05dddc 0x05dd24 */
SwgHandle *ASMemberMapFind(const ASMemberMap *m, const ASKey *key)
{
    int at = lower_bound(m, key);
    return at < m->count && ASMemberKeyEqual(&m->items[at].key, key) ? &m->items[at].value : NULL;
}

SwgHandle *ASMemberMap_At(ASMemberMap *m, const ASKey *key)
{
    int at = lower_bound(m, key);
    if (at >= m->count || !ASMemberKeyEqual(&m->items[at].key, key)) {
        SWG_GROW(m->items, m->count, m->capacity, m->count + 1);
        memmove(&m->items[at + 1], &m->items[at], (size_t)(m->count - at) * sizeof *m->items);
        m->items[at] = (ASMember){ *key, SWG_NO_HANDLE };
        m->count++;
    }
    return &m->items[at].value;
}

/* @from 0x05e2c4 */
int ASMemberMapEraseKey(ASMemberMap *m, const ASKey *key)
{
    int at = lower_bound(m, key);
    if (at >= m->count || !ASMemberKeyEqual(&m->items[at].key, key))
        return 0;
    SwgHandle old = m->items[at].value;
    m->count--;
    memmove(&m->items[at], &m->items[at + 1], (size_t)(m->count - at) * sizeof *m->items);
    SwgHandleReset(&old);
    return 1;
}

void ASMemberMap_Clear(ASMemberMap *m)
{
    ASMemberMap old = *m;
    *m = (ASMemberMap){ 0 };
    for (int i = 0; i < old.count; i++)
        SwgHandleReset(&old.items[i].value);
    SwgHeapFree(old.items);
}
