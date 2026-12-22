/* SwgValue.h: the values of the menu movies' ActionScript machine.
 *
 * A value is an object with a method table (47 slots); scripts hold values through counted
 * handles. Kinds: undefined, null, boolean, integer, float, string, object, array, movie clip,
 * sound, function, the saved stack position of a call, and the handlers behind the built-in
 * classes (Math, Key, MovieClip, Sound and the game's own "SWG"). */
#ifndef SWG_VALUE_H
#define SWG_VALUE_H

#include "rr/rr_types.h"
#include "swg/SwgFiles.h"

typedef struct ASVariable ASVariable;
typedef struct ASSObject ASSObject;
typedef struct ASContext ASContext;
typedef struct ASPropertyHandler ASPropertyHandler;
typedef struct ASHookName ASHookName;
typedef struct MovieController MovieController;
typedef struct Movie Movie;
typedef struct SwgEvent SwgEvent;

/* ---- the counted holder of a value ---- */
/* Two handles made from the same bare object count apart, as in the original. */
typedef struct SwgHandle {
    ASVariable *object;
    int32_t *refs;
} SwgHandle;
RR_SIZE32(SwgHandle, 8);
#define SWG_NO_HANDLE ((SwgHandle){ NULL, NULL })

void SwgHandleInit(SwgHandle *h, ASVariable *object);   /* the first holder of a new object */
SwgHandle SwgHandle_New(ASVariable *object);
SwgHandle SwgHandle_Copy(SwgHandle h);                  /* one more holder */
void SwgHandleReset(SwgHandle *h);                      /* lets go; the last one deletes the object */
void SwgHandleAssign(SwgHandle *h, const SwgHandle *from);
void SwgHandle_Take(SwgHandle *h, SwgHandle from);      /* h lets go of its own and takes over from */

/* ---- a list of handles: the operand stack, the scope chain, the key listeners ---- */
/* Doubly linked, because a call remembers a place in the stack as a node. */
typedef struct SwgListNode {
    struct SwgListNode *next, *prev;
    SwgHandle value;
} SwgListNode;
typedef struct SwgHandleList {
    SwgListNode head;               /* its value is not used; head.next is the first */
} SwgHandleList;

void HandleListInit(SwgHandleList *l);
void HandleListClear(SwgHandleList *l);
void HandleList_PushTake(SwgHandleList *l, SwgHandle h);        /* the list takes over h */
void HandleList_Push(SwgHandleList *l, const SwgHandle *h);     /* the list holds h as well */
SwgListNode *HandleListErase(SwgHandleList *l, SwgListNode *n); /* returns the next one */
SwgHandle HandleList_Pop(SwgHandleList *l);                     /* the last one, now the caller's */
static inline int HandleList_Empty(const SwgHandleList *l) { return l->head.next == &l->head; }
static inline SwgHandle *HandleList_Back(SwgHandleList *l) { return &l->head.prev->value; }

/* ---- member names ---- */
/* The movie's number for a name (list SWG_NAMES_MEMBER), or, for a name it does not know (-1),
   the one shared copy of the text in the machine's name set. */
typedef struct ASKey {
    ASContext *owner;
    int32_t id;
    const char *text;
} ASKey;

ASKey ASMemberKeyFromName(ASContext *vm, const char *name);
ASKey ASKey_FromId(ASContext *vm, int id);
int ASMemberKeyEqual(const ASKey *a, const ASKey *b);
const char *ASKey_Text(const ASKey *k);

/* ---- the members of an object ---- */
/* Kept in the order of the original's tree (TaggedIteratorLess): scripts can walk them. */
typedef struct ASMember { ASKey key; SwgHandle value; } ASMember;
typedef struct ASMemberMap { ASMember *items; int32_t count, capacity; } ASMemberMap;

SwgHandle *ASMemberMapFind(const ASMemberMap *m, const ASKey *key);     /* NULL when absent */
SwgHandle *ASMemberMap_At(ASMemberMap *m, const ASKey *key);            /* added when absent */
int ASMemberMapEraseKey(ASMemberMap *m, const ASKey *key);
void ASMemberMap_Clear(ASMemberMap *m);

/* ---- the method table ---- */
enum ASKind {
    AS_STACKPOS = 1, AS_NULL = 2, AS_UNDEFINED = 3, AS_BOOLEAN = 4, AS_INTEGER = 5, AS_FLOAT = 6, AS_STRING = 7,
    AS_OBJECT = 8, AS_ARRAY = 9, AS_MOVIECLIP = 10, AS_SOUND = 11, AS_FUNCTION = 12, AS_HANDLER = 13
};
/* How a built-in member is used. */
enum { AS_GET, AS_SET, AS_CALL };

/* Where a method gives text it returns a new string, freed with SwgHeapFree. A SwgHandle that is
   returned belongs to the caller; one that is passed stays the caller's. */
typedef struct ASVariableVtbl {
    void (*fini)(ASVariable *self);
    void (*destroy)(ASVariable *self);                          /* fini, and frees the object */
    void (*update)(ASVariable *self);
    void (*draw)(ASVariable *self);
    void (*onEvent)(ASVariable *self, const SwgEvent *event);
    void (*release)(ASVariable *self);
    int (*kind)(const ASVariable *self);
    const char *(*typeName)(const ASVariable *self);
    ASVariable *(*clone)(const ASVariable *self);
    MovieController *(*clip)(const ASVariable *self);
    ASContext *(*context)(const ASVariable *self);
    ASVariable *(*prototype)(const ASVariable *self);
    void (*setPrototype)(ASVariable *self, ASVariable *proto);
    SwgHandle (*getMember)(ASVariable *self, const ASKey *key);
    int (*setMember)(ASVariable *self, const ASKey *key, const SwgHandle *value);
    SwgHandle (*callMethod)(ASVariable *self, const ASKey *key, const SwgHandle *args, int count);
    void (*deleteMember)(ASVariable *self, const ASKey *key);
    void (*copyMembers)(ASVariable *self, ASVariable *from);
    void (*enumerateNames)(ASVariable *self, SwgHandleList *out);
    void (*enumerateValues)(ASVariable *self, SwgHandleList *out);
    ASKey (*toKey)(ASVariable *self, ASContext *vm);
    char *(*toString)(const ASVariable *self);
    int (*toBoolean)(const ASVariable *self);
    int (*toInteger)(const ASVariable *self);
    double (*toNumber)(const ASVariable *self);
    void (*increment)(ASVariable *self);
    void (*decrement)(ASVariable *self);
    void (*op[11])(ASVariable *self, const ASVariable *right);  /* AS_ADD .. */
    int (*equals)(const ASVariable *self, const ASVariable *right);
    int (*lessThan)(const ASVariable *self, const ASVariable *right);
    int (*greaterThan)(const ASVariable *self, const ASVariable *right);
    const ASHookName *(*hooks)(const ASVariable *self);
    void (*attach)(ASVariable *self, ASContext *vm);
    SwgHandle (*invoke)(ASVariable *self, int how, const ASHookName *hook);
    SwgHandle (*getProperty)(ASVariable *self, ASVariable *caller, const ASKey *key);
    int (*setProperty)(ASVariable *self, ASVariable *caller, const ASKey *key, const SwgHandle *value);
    SwgHandle (*callProperty)(ASVariable *self, ASVariable *caller, const ASKey *key, int count, const SwgHandle *args);
} ASVariableVtbl;
RR_SIZE32(ASVariableVtbl, 47 * 4);

enum ASOp { AS_ADD, AS_SUBTRACT, AS_MULTIPLY, AS_DIVIDE, AS_MODULO, AS_BITAND, AS_BITOR, AS_BITXOR,
            AS_SHL, AS_SHR, AS_USHR };

struct ASVariable {
    const ASVariableVtbl *vt;
    ASVariable *proto;              /* what answers for members the object has not */
};
RR_SIZE32(ASVariable, 8);

/* ---- the values ---- */
typedef struct ASBoolean { ASVariable base; uint8_t value; } ASBoolean;
RR_SIZE32(ASBoolean, 0xc);
typedef struct ASInteger { ASVariable base; int32_t value; } ASInteger;
RR_SIZE32(ASInteger, 0xc);
typedef struct ASFloat { ASVariable base; double value; } ASFloat;
/* A string is a text of its own, or, until it is one, the name behind a key. */
typedef struct ASString { ASVariable base; uint8_t hasText; ASKey key; char *text; } ASString;
/* The place on the operand stack where the frame of the calling function starts. */
typedef struct ASStackPosValue { ASVariable base; SwgListNode *position; } ASStackPosValue;
RR_SIZE32(ASStackPosValue, 0xc);

struct ASSObject { ASVariable base; ASMemberMap members; };
typedef struct ASArray { ASSObject base; SwgHandle *items; int32_t count, capacity; } ASArray;

/* A clip's object: its children by level, and the level each child was last put at. */
typedef struct ASClipLevel { MovieController *clip; int32_t level; } ASClipLevel;
typedef struct ASMovieClip {
    ASSObject base;
    MovieController *clip;
    uint8_t made;                   /* by a script, not by the movie */
    MovieController **levels;
    int32_t nlevels;
    ASClipLevel *depths;
    int32_t ndepths, depthCapacity;
} ASMovieClip;

typedef struct ASSoundObject { ASSObject base; ASString name; } ASSoundObject;
typedef struct ASFunction { ASSObject base; ASContext *owner; int32_t entry; int32_t *params; int32_t nparams; } ASFunction;

/* ---- objects with built-in members ---- */
/* A built-in member: 0 a property that is only read, 1 a property, 2 a method; its argument count
   (negative -n: at least n - 1) and its number. A NULL name ends a table. */
enum { AS_HOOK_READ, AS_HOOK_PROPERTY, AS_HOOK_METHOD };
struct ASHookName { const char *name; int32_t kind, arguments, method; };
typedef struct ASHook { ASKey key; const ASHookName *hook; } ASHook;

struct ASPropertyHandler {
    ASSObject base;
    ASHook *hooks;
    int32_t nhooks, hookCapacity;
    ASContext *owner;
    ASVariable *caller;             /* whose member is being used */
    int32_t count;                  /* and with what */
    const SwgHandle *args;
};

/* A built-in member of one of the machine's classes. */
typedef SwgHandle (*ASMethod)(ASPropertyHandler *self, int how);
/* The class of clips, of sounds, Math or Key: the base with the movie they belong to. */
typedef struct ASClassHandler { ASPropertyHandler base; Movie *movie; } ASClassHandler;

/* ---- making values ---- */
ASVariable *ASNull_New(void);
ASVariable *ASUndefined_New(void);
ASVariable *ASBoolean_New(int value);
ASVariable *ASInteger_New(int value);
ASVariable *ASFloat_New(double value);
ASVariable *ASString_New(const char *text);
ASVariable *ASString_NewKey(const ASKey *key);
ASVariable *ASStackPosValue_New(SwgListNode *position);
ASSObject *ASSObject_New(void);
ASArray *ASArray_New(void);
void ASArray_Add(ASArray *a, const SwgHandle *value);
ASMovieClip *ASMovieClip_New(MovieController *clip, int made);
ASSoundObject *ASSoundObject_New(void);
ASFunction *ASFunctionConstruct(ASContext *vm, int entry, int nparams, const uint8_t *names);
ASFunction *ASFunction_Copy(const ASFunction *f);
ASPropertyHandler *ASClipClass_New(Movie *movie);
ASPropertyHandler *ASSoundClass_New(Movie *movie);
ASPropertyHandler *ASMathClass_New(void);
ASPropertyHandler *ASKeyClass_New(Movie *movie);

void ASSObject_Init(ASSObject *o);
void ASSObject_Fini(ASSObject *o);
ASPropertyHandler *ASPropertyHandler_New(void);      /* one without built-in members */
void ASPropertyHandler_Init(ASPropertyHandler *h);
void ASPropertyHandler_Fini(ASPropertyHandler *h);
void ASPropertyHandlerAttach(ASVariable *self, ASContext *vm);
void ASPropertyHookCheckArgNum(const ASHookName *hook, int count);

/* The value as an object of a kind, or NULL. */
ASSObject *ASVariable_AsObject(ASVariable *v);          /* any value with members of its own */
ASFunction *ASVariable_AsFunction(ASVariable *v);
ASMovieClip *ASVariable_AsMovieClip(ASVariable *v);
ASPropertyHandler *ASVariable_AsHandler(ASVariable *v);

/* What the prototype answers: an empty handle or 0 when there is none or it does not know. */
SwgHandle ASVariableGetMember(ASVariable *self, const ASKey *key);
int ASVariableSetMember(ASVariable *self, const ASKey *key, const SwgHandle *value);
SwgHandle ASVariableCallMethod(ASVariable *self, const ASKey *key, const SwgHandle *args, int count);

/* A clip object's levels. */
MovieController *ASMovieClip_LevelAt(const ASMovieClip *c, unsigned level);
void ASMovieClip_SetLevel(ASMovieClip *c, unsigned level, MovieController *child);
int ASMovieClip_LevelOf(const ASMovieClip *c, const MovieController *child);
void ASMovieClipDropLevel(ASMovieClip *c, MovieController *child);

#endif
