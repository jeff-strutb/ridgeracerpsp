/* SwgContext.h: the menu movies' ActionScript machine: a stack machine whose instructions are the
 * functions below. The script player (system/ReplayStream) reads the byte code and calls them.
 *
 * The original reaches them through a table of 80 methods of which only the start of a movie has a
 * second version (the one that offers the game's own functions as "SWG"): here they are plain
 * functions, and ASContextStartMovie does both. */
#ifndef SWG_CONTEXT_H
#define SWG_CONTEXT_H

#include "swg/SwgValue.h"

/* The names the machine itself knows. */
enum {
    AS_KEY_EMPTY, AS_KEY_THIS, AS_KEY_ROOT, AS_KEY_LEVEL0, AS_KEY_PARENT, AS_KEY_GLOBAL, AS_KEY_PROTOTYPE,
    AS_KEY_CONSTRUCTOR, AS_KEY_PROTO, AS_KEY_ARRAY, AS_KEY_BOOLEAN, AS_KEY_NUMBER, AS_KEY_OBJECT,
    AS_KEY_STRING, AS_KEY_SOUND, AS_KEY_COUNT
};

/* A clip that is alive: its name and its script object. */
typedef struct ASClipEntry { MovieController *clip; ASKey key; SwgHandle object; } ASClipEntry;

struct ASContext {
    Movie *movie;
    char **names;                       /* the names no movie knew, sorted; kept while the machine lives */
    int32_t nnames, nameCapacity;
    ASKey keys[AS_KEY_COUNT];
    SwgHandle global, locals, root, self;
    SwgHandle registers[4];
    SwgHandleList stack;
    SwgListNode *frame;                 /* where the running function's part of the stack starts */
    SwgHandleList scopes;
    ASClipEntry **clips;
    int32_t nclips, clipCapacity;
    SwgHandleList listeners;            /* the objects that hear the keys */
    SwgHandle clipClass, soundClass;
    ASPropertyHandler *extension;       /* the game's own functions; the machine's from the start on */
    uint8_t extensionReady;
};

ASContext *ASContext_New(void);
void ASContext_Delete(ASContext *vm);
void ASContext_FreeNames(ASContext *vm);
/* The entry of a clip, made empty when there is none; NULL from Find then. */
ASClipEntry *ASContext_ClipEntry(ASContext *vm, MovieController *clip);
ASClipEntry *ASContext_FindClip(ASContext *vm, const MovieController *clip);
SwgHandle ASContextFindVariable(ASContext *vm, const ASKey *key);
int ASContextEnterFunction(ASContext *vm, const SwgHandle *self, ASFunction *fn, int ret, int pushSelf);

void ASContextStartMovie(ASContext *vm, Movie *movie);
void ASContextBeginActions(ASContext *vm, MovieController *clip);
void ASContextEndActions(ASContext *vm);
void ASContextRegisterClip(ASContext *vm, MovieController *clip);
void ASContextUnregisterClip(ASContext *vm, MovieController *clip);
void ASContextCloneSprite(ASContext *vm);
void ASContextRemoveSprite(ASContext *vm);
void ASContextTargetPath(ASContext *vm);
void ASContextEnterClip(ASContext *vm, MovieController *clip);
MovieController *ASContextSetTarget2(ASContext *vm);
MovieController *ASContextWith(ASContext *vm);
MovieController *ASContextLeaveScope(ASContext *vm);
void ASContextStoreRegister(ASContext *vm, int index);      /* the original's slot 14 */
void ASContextPushConstant(ASContext *vm, int id);
void ASContextPushNull(ASContext *vm);
void ASContextPushUndefined(ASContext *vm);
void ASContextPushRegister(ASContext *vm, int index);
void ASContextPushBoolean(ASContext *vm, int v);
void ASContextPushNumber(ASContext *vm, double v);
void ASContextPushInteger(ASContext *vm, int v);
void ASContextPushDuplicate(ASContext *vm);
void ASContextStackSwap(ASContext *vm);
void ASContextPop(ASContext *vm);
void ASContextGetVariable(ASContext *vm);
void ASContextSetVariable(ASContext *vm);
void ASContextGetMember(ASContext *vm);
void ASContextSetMember(ASContext *vm);
void ASContextDefineLocal(ASContext *vm, int hasValue);
void ASContextEnumerate(ASContext *vm);
void ASContextEnumerate2(ASContext *vm);
void ASContextAdd2(ASContext *vm);
void ASContextSubtract(ASContext *vm);
void ASContextMultiply(ASContext *vm);
void ASContextDivide(ASContext *vm);
void ASContextModulo(ASContext *vm);
void ASContextBitAnd(ASContext *vm);
void ASContextBitOr(ASContext *vm);
void ASContextBitXor(ASContext *vm);
void ASContextBitLShift(ASContext *vm);
void ASContextBitRShift(ASContext *vm);
void ASContextBitURShift(ASContext *vm);
void ASContextEquals2(ASContext *vm);
void ASContextStrictEquals(ASContext *vm);
void ASContextLess2(ASContext *vm);
void ASContextGreater(ASContext *vm);
void ASContextAnd(ASContext *vm);
void ASContextOr(ASContext *vm);
void ASContextIncrement(ASContext *vm);
void ASContextDecrement(ASContext *vm);
void ASContextNot(ASContext *vm);
int ASContextPopBoolean(ASContext *vm);
void ASContextTrace(ASContext *vm);
void ASContextToInteger(ASContext *vm);
void ASContextToString(ASContext *vm);
void ASContextTypeOf(ASContext *vm);
/* These take the return address and answer where the script goes on. */
int ASContextNewObject(ASContext *vm, int ret);
int ASContextNewMethod(ASContext *vm, int ret);
int ASContextCallFunction(ASContext *vm, int ret);
int ASContextCallMethod(ASContext *vm, int ret);
int ASContextReturn(ASContext *vm, int hasValue);
void ASContextDelete(ASContext *vm);
void ASContextDelete2(ASContext *vm);
void ASContextInstanceOf(ASContext *vm);
void ASContextDefineFunction(ASContext *vm, int entry, int name, int nparams, const uint8_t *params);
void ASContextInitArray(ASContext *vm);
void ASContextInitObject(ASContext *vm);
void ASContextStringLength(ASContext *vm);
void ASContextStringExtract(ASContext *vm);
void ASContextCharToAscii(ASContext *vm);
void ASContextAsciiToChar(ASContext *vm);
int ASContextGotoFrame2(ASContext *vm);         /* the frame, or -1 */
void ASContextRandomNumber(ASContext *vm);
void ASContextGetURL2(ASContext *vm);
void ASContextStartDrag(ASContext *vm);
void ASContextKeyDown(ASContext *vm, void *replay);
void ASContextKeyUp(ASContext *vm, void *replay);
int ASContextEnterClipFunction(ASContext *vm, MovieController *clip, const char *name, const char *arg);
char *ASContextGetTopText(ASContext *vm);       /* a new string */

#endif
