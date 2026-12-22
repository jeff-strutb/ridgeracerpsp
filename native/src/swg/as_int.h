/* as_int.h: what the files of the script machine share. */
#ifndef AS_INT_H
#define AS_INT_H

#include "swg_int.h"

/* The parts of a method table that most kinds of value have in common. */
/* SwgValue's own: nothing to update, draw or hear, and no clip. */
#define AS_NO_CLIP \
    .update = as_nothing, .draw = as_nothing, .onEvent = as_no_event, .release = as_nothing, .clip = as_no_clip
#define AS_PROTOTYPE .prototype = as_prototype, .setPrototype = as_set_prototype
#define AS_NO_CONTEXT .context = as_no_context
/* A value without members: its prototype answers for it. */
#define AS_NO_MEMBERS \
    .getMember = ASVariableGetMember, .setMember = ASVariableSetMember, .callMethod = ASVariableCallMethod, \
    .deleteMember = as_no_delete, .copyMembers = as_no_copy, .enumerateNames = as_enumerate_none, \
    .enumerateValues = as_enumerate_none
#define AS_OBJECT_MEMBERS \
    .getMember = ASSObjectGetMember, .setMember = ASSObjectSetMember, .callMethod = ASSObjectCallMethod, \
    .deleteMember = ASSObjectDeleteMember, .copyMembers = ASSObjectCopyMembers, \
    .enumerateNames = ASSObjectEnumerateNames, .enumerateValues = ASSObjectEnumerateValues
#define AS_NO_ARITHMETIC \
    .increment = as_nothing, .decrement = as_nothing, \
    .op = { as_no_op, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op }
#define AS_NO_ORDER .lessThan = as_never, .greaterThan = as_never
#define AS_IS_ZERO .toBoolean = as_zero, .toInteger = as_zero, .toNumber = ASVariableToNumber
/* What an object is as a value: an empty text, equal to itself only. */
#define AS_OBJECT_VALUE \
    .clone = ASSObjectClone, .toKey = ASVariableToKey, .toString = ASSObjectToString, AS_IS_ZERO, \
    AS_NO_ARITHMETIC, AS_NO_ORDER, .equals = ASSObjectEquals

void as_nothing(ASVariable *self);
void as_no_event(ASVariable *self, const SwgEvent *event);
MovieController *as_no_clip(const ASVariable *self);
ASContext *as_no_context(const ASVariable *self);
ASVariable *as_prototype(const ASVariable *self);
void as_set_prototype(ASVariable *self, ASVariable *proto);
void as_no_delete(ASVariable *self, const ASKey *key);
void as_no_copy(ASVariable *self, ASVariable *from);
void as_enumerate_none(ASVariable *self, SwgHandleList *out);
void as_no_op(ASVariable *self, const ASVariable *right);
int as_never(const ASVariable *self, const ASVariable *right);
int as_zero(const ASVariable *self);
double ASVariableToNumber(const ASVariable *self);
ASKey ASVariableToKey(ASVariable *self, ASContext *vm);

SwgHandle ASSObjectGetMember(ASVariable *self, const ASKey *key);
int ASSObjectSetMember(ASVariable *self, const ASKey *key, const SwgHandle *value);
SwgHandle ASSObjectCallMethod(ASVariable *self, const ASKey *key, const SwgHandle *args, int count);
void ASSObjectDeleteMember(ASVariable *self, const ASKey *key);
void ASSObjectCopyMembers(ASVariable *self, ASVariable *from);
void ASSObjectEnumerateNames(ASVariable *self, SwgHandleList *out);
void ASSObjectEnumerateValues(ASVariable *self, SwgHandleList *out);
ASVariable *ASSObjectClone(const ASVariable *self);
char *ASSObjectToString(const ASVariable *self);
int ASSObjectEquals(const ASVariable *self, const ASVariable *right);

/* Numbers in texts: C's rules (a leading 0x or 0 counts), what does not fit is cut to the limits. */
int as_text_to_int(const char *text);
/* A number as an integer, cut to the limits, 0 when it is not a number. */
int as_int(double v);

/* Sets a string value's text, which it takes over. */
void ASString_Take(ASString *s, char *text);
char *ASString_ToString(const ASVariable *self);
void ASString_Init(ASString *s);
void ASString_Fini(ASVariable *s);

/* AsHandler.c: a class of built-in members */
ASClassHandler *ASClassHandler_New(const ASVariableVtbl *vt, Movie *movie);
void ASPropertyHandler_Destroy(ASVariable *self);
int ASPropertyHandlerGetKind(const ASVariable *self);
const char *ASPropertyHandlerGetTypeName(const ASVariable *self);
ASContext *ASPropertyHandlerGetContext(const ASVariable *self);
SwgHandle ASPropertyHandlerGetProperty(ASVariable *self, ASVariable *caller, const ASKey *key);
int ASPropertyHandlerSetProperty(ASVariable *self, ASVariable *caller, const ASKey *key, const SwgHandle *value);
SwgHandle ASPropertyHandlerCallMethod(ASVariable *self, ASVariable *caller, const ASKey *key, int count,
                                      const SwgHandle *args);
#define AS_HANDLER(finish) \
    .fini = finish, .destroy = ASPropertyHandler_Destroy, AS_NO_CLIP, AS_PROTOTYPE, AS_OBJECT_MEMBERS, \
    AS_OBJECT_VALUE, .kind = ASPropertyHandlerGetKind, .typeName = ASPropertyHandlerGetTypeName, \
    .context = ASPropertyHandlerGetContext, .getProperty = ASPropertyHandlerGetProperty, \
    .setProperty = ASPropertyHandlerSetProperty, .callProperty = ASPropertyHandlerCallMethod
void ASPropertyHandler_FiniSlot(ASVariable *self);

/* AsOps.c: what is on top of the operand stack, taken off. It is always a value: undefined when the
   stack is empty or holds an empty place. */
SwgHandle ASContext_PopValue(ASContext *vm);
int ASContext_PopInteger(ASContext *vm);
/* A value as a member name. */
static inline ASKey ASContext_Key(ASContext *vm, const SwgHandle *name) { return name->object->vt->toKey(name->object, vm); }

/* AsClasses.c: clips that scripts make */
void ASContext_PlaceClip(ASContext *vm, MovieController *made, const ASKey *name, unsigned level, ASMovieClip *into,
                         ASVariable *init);
void ASContext_DuplicateClip(ASContext *vm, MovieController *source, const ASKey *name, int level);
char *ASContext_ClipPath(ASContext *vm, MovieController *clip);
int ASContext_FrameOf(MovieController *clip, ASVariable *v);

/* The arguments of the built-in member that runs. */
static inline ASVariable *as_arg(const ASPropertyHandler *h, int i)
{
    static const SwgHandle none;
    return (i < h->count ? h->args[i] : none).object;
}
static inline double as_arg_number(const ASPropertyHandler *h, int i)
{
    ASVariable *v = as_arg(h, i);
    return v ? v->vt->toNumber(v) : 0.0;
}
static inline int as_arg_int(const ASPropertyHandler *h, int i)
{
    ASVariable *v = as_arg(h, i);
    return v ? v->vt->toInteger(v) : 0;
}

#endif
