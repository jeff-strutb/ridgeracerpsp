/* AsValue.c: the simple values of the script machine: null, undefined, boolean, integer, number,
 * string, and the place on the operand stack that a call saves. */
#include "as_int.h"

#include <ctype.h>

/* ---- what a value does when its kind has nothing to say ---- */
/* @from 0x04d7d0 0x04d7d8 0x04d7e8 0x04ff8c 0x04ff94 */
void as_nothing(ASVariable *self) { (void)self; }
/* @from 0x04d7e0 */
void as_no_event(ASVariable *self, const SwgEvent *event) { (void)self; }
/* @from 0x04f228 */
MovieController *as_no_clip(const ASVariable *self) { return NULL; }
/* @from 0x05074c */
ASContext *as_no_context(const ASVariable *self) { return NULL; }
/* @from 0x04f238 */
ASVariable *as_prototype(const ASVariable *self) { return self->proto; }
/* @from 0x04f240 */
void as_set_prototype(ASVariable *self, ASVariable *proto) { self->proto = proto; }
/* @from 0x0604d4 */
void as_no_delete(ASVariable *self, const ASKey *key) { (void)self; }
/* @from 0x063024 */
void as_no_copy(ASVariable *self, ASVariable *from) { (void)self; }
/* @from 0x05fbdc 0x05fc60
   A list of names or values starts with a null: the script takes them off until it meets it. */
void as_enumerate_none(ASVariable *self, SwgHandleList *out)
{
    HandleList_PushTake(out, SwgHandle_New(ASNull_New()));
}
/* @from 0x04ff9c 0x04ffa4 0x04ffac 0x04ffb4 0x04ffbc 0x04ffc4 0x04ffcc 0x04ffd4 0x04ffdc 0x04ffe4 0x04ffec */
void as_no_op(ASVariable *self, const ASVariable *right) { (void)self; }
/* @from 0x050000 0x050008 0x0602b8 */
int as_never(const ASVariable *self, const ASVariable *right) { return 0; }
/* @from 0x04ff50 0x04ff58 0x06351c 0x064c0c */
int as_zero(const ASVariable *self) { return 0; }
/* @from 0x04ff60 */
double ASVariableToNumber(const ASVariable *self) { return (double)self->vt->toInteger(self); }

/* @from 0x04fddc */
ASKey ASVariableToKey(ASVariable *self, ASContext *vm)
{
    char *text = self->vt->toString(self);
    ASKey k = ASMemberKeyFromName(vm, text);
    SwgHeapFree(text);
    return k;
}

/* ---- what the prototype answers ---- */
/* @from 0x05dbf4 */
SwgHandle ASVariableGetMember(ASVariable *self, const ASKey *key)
{
    ASVariable *p = self->proto;
    return p && p->vt->getProperty ? p->vt->getProperty(p, self, key) : SWG_NO_HANDLE;
}

/* @from 0x05de94 */
int ASVariableSetMember(ASVariable *self, const ASKey *key, const SwgHandle *value)
{
    ASVariable *p = self->proto;
    if (!p || !p->vt->setProperty)
        return 0;
    SwgHandle held = SwgHandle_Copy(*value);
    int taken = p->vt->setProperty(p, self, key, &held);
    SwgHandleReset(&held);
    return taken != 0;
}

/* @from 0x05e1b4 */
SwgHandle ASVariableCallMethod(ASVariable *self, const ASKey *key, const SwgHandle *args, int count)
{
    ASVariable *p = self->proto;
    return p && p->vt->callProperty ? p->vt->callProperty(p, self, key, count, args) : SWG_NO_HANDLE;
}

/* ---- numbers ---- */
int as_text_to_int(const char *text)
{
    long long v = strtoll(text, NULL, 0);
    return v > INT32_MAX ? INT32_MAX : v < INT32_MIN ? INT32_MIN : (int)v;
}

int as_int(double v)
{
    return v != v ? 0 : v >= 2147483647.0 ? INT32_MAX : v <= -2147483648.0 ? INT32_MIN : (int)v;
}

/* Division as the console's processor does it when the divisor is 0 or the result does not fit. */
static int divide(int a, int b)
{
    return b == 0 ? (a < 0 ? 1 : -1) : b == -1 ? (int)(0u - (uint32_t)a) : a / b;
}

static int remainder_of(int a, int b) { return b == 0 ? a : b == -1 ? 0 : a % b; }

static int truth(const ASVariable *v) { return v->vt->toBoolean(v) != 0; }
static int integer(const ASVariable *v) { return v->vt->toInteger(v); }
static double number(const ASVariable *v) { return v->vt->toNumber(v); }

static ASVariable *value_new(size_t size, const ASVariableVtbl *vt)
{
    ASVariable *v = SwgHeapAlloc(size);
    v->vt = vt;
    return v;
}

/* Most values hold nothing that must be given back. */
/* @from 0x062f70 0x063134 0x063440 0x0638f8 0x063db4 0x064b30 */
static void plain_fini(ASVariable *self) { (void)self; }
/* @from 0x062f98 0x06315c 0x063468 0x063920 0x063ddc 0x064b58 */
static void plain_destroy(ASVariable *self) { SwgHeapFree(self); }

/* Null and undefined equal their own kind. */
/* @from 0x063524 0x064c14 */
static int same_kind(const ASVariable *self, const ASVariable *right)
{
    return self->vt->kind(self) == right->vt->kind(right);
}

#define PLAIN \
    .fini = plain_fini, .destroy = plain_destroy, AS_NO_CLIP, AS_PROTOTYPE, AS_NO_CONTEXT, AS_NO_MEMBERS

/* ---- null ---- */
/* @from 0x064b90 */
static int null_kind(const ASVariable *self) { return AS_NULL; }
/* @from 0x064b98 */
static const char *null_type(const ASVariable *self) { return "null"; }
/* @from 0x064ba4 */
static ASVariable *null_clone(const ASVariable *self) { return ASNull_New(); }
/* @from 0x064bd0 */
static char *null_text(const ASVariable *self) { return swg_strdup("null"); }

static const ASVariableVtbl s_nullVtbl = {
    PLAIN, AS_IS_ZERO, AS_NO_ARITHMETIC, AS_NO_ORDER,
    .kind = null_kind, .typeName = null_type, .clone = null_clone, .toKey = ASVariableToKey,
    .toString = null_text, .equals = same_kind,
};
ASVariable *ASNull_New(void) { return value_new(sizeof(ASVariable), &s_nullVtbl); }

/* ---- undefined ---- */
/* @from 0x0634a0 */
static int undefined_kind(const ASVariable *self) { return AS_UNDEFINED; }
/* @from 0x0634a8 */
static const char *undefined_type(const ASVariable *self) { return "undefined"; }
/* @from 0x0634b4 */
static ASVariable *undefined_clone(const ASVariable *self) { return ASUndefined_New(); }
/* @from 0x0634e0 0x06302c */
static char *undefined_text(const ASVariable *self) { return swg_strdup("undefined"); }

static const ASVariableVtbl s_undefinedVtbl = {
    PLAIN, AS_IS_ZERO, AS_NO_ARITHMETIC, AS_NO_ORDER,
    .kind = undefined_kind, .typeName = undefined_type, .clone = undefined_clone, .toKey = ASVariableToKey,
    .toString = undefined_text, .equals = same_kind,
};
ASVariable *ASUndefined_New(void) { return value_new(sizeof(ASVariable), &s_undefinedVtbl); }

/* ---- a place on the operand stack ---- */
/* @from 0x062fd0 */
static int position_kind(const ASVariable *self) { return AS_STACKPOS; }
/* @from 0x062fd8 */
static const char *position_type(const ASVariable *self) { return "stackpos"; }
/* @from 0x062fe4 */
static ASVariable *position_clone(const ASVariable *self)
{
    return ASStackPosValue_New(((const ASStackPosValue *)self)->position);
}

static const ASVariableVtbl s_positionVtbl = {
    PLAIN, AS_IS_ZERO, AS_NO_ARITHMETIC, AS_NO_ORDER,
    .kind = position_kind, .typeName = position_type, .clone = position_clone, .toKey = ASVariableToKey,
    .toString = undefined_text, .equals = as_never,
};
ASVariable *ASStackPosValue_New(SwgListNode *position)
{
    ASVariable *v = value_new(sizeof(ASStackPosValue), &s_positionVtbl);
    ((ASStackPosValue *)v)->position = position;
    return v;
}

/* ---- boolean ---- */
#define FLAG(v) (((ASBoolean *)(v))->value)
/* @from 0x063194 */
static int boolean_kind(const ASVariable *self) { return AS_BOOLEAN; }
/* @from 0x06319c */
static const char *boolean_type(const ASVariable *self) { return "boolean"; }
/* @from 0x0631a8 */
static ASVariable *boolean_clone(const ASVariable *self) { return ASBoolean_New(FLAG(self)); }
/* @from 0x0631e8 */
static char *boolean_text(const ASVariable *self) { return swg_strdup(FLAG(self) ? "true" : "false"); }
/* @from 0x063238 0x063240 */
static int boolean_value(const ASVariable *self) { return FLAG(self); }
/* @from 0x063248 0x0632d8 */
static void boolean_or(ASVariable *self, const ASVariable *r) { FLAG(self) |= truth(r); }
/* @from 0x063290 */
static void boolean_and(ASVariable *self, const ASVariable *r) { FLAG(self) &= truth(r); }
/* @from 0x063320 */
static void boolean_xor(ASVariable *self, const ASVariable *r) { FLAG(self) ^= truth(r); }
/* @from 0x063360 */
static int boolean_equals(const ASVariable *self, const ASVariable *r) { return FLAG(self) == truth(r); }
/* @from 0x0633a0 */
static int boolean_less(const ASVariable *self, const ASVariable *r) { return !FLAG(self) && truth(r); }
/* @from 0x0633f0 */
static int boolean_greater(const ASVariable *self, const ASVariable *r) { return FLAG(self) && !truth(r); }

static const ASVariableVtbl s_booleanVtbl = {
    PLAIN,
    .kind = boolean_kind, .typeName = boolean_type, .clone = boolean_clone, .toKey = ASVariableToKey,
    .toString = boolean_text, .toBoolean = boolean_value, .toInteger = boolean_value,
    .toNumber = ASVariableToNumber, .increment = as_nothing, .decrement = as_nothing,
    .op = { boolean_or, as_no_op, as_no_op, as_no_op, as_no_op, boolean_and, boolean_or, boolean_xor,
            as_no_op, as_no_op, as_no_op },
    .equals = boolean_equals, .lessThan = boolean_less, .greaterThan = boolean_greater,
};
ASVariable *ASBoolean_New(int value)
{
    ASVariable *v = value_new(sizeof(ASBoolean), &s_booleanVtbl);
    FLAG(v) = value != 0;
    return v;
}

/* ---- integer ---- */
#define INT(v) (((ASInteger *)(v))->value)
/* Sums and products keep their low 32 bits. */
#define WRAP(e) ((int32_t)(e))
/* @from 0x063e14 */
static int integer_kind(const ASVariable *self) { return AS_INTEGER; }
/* @from 0x063960 0x063e1c */
static const char *number_type(const ASVariable *self) { return "number"; }
/* @from 0x063e28 */
static ASVariable *integer_clone(const ASVariable *self) { return ASInteger_New(INT(self)); }
/* @from 0x063e68 */
static char *integer_text(const ASVariable *self)
{
    char buf[32];
    snprintf(buf, sizeof buf, "%d", INT(self));
    return swg_strdup(buf);
}
/* @from 0x063eb8 */
static int integer_truth(const ASVariable *self) { return INT(self) != 0; }
/* @from 0x063ec4 */
static int integer_value(const ASVariable *self) { return INT(self); }
/* @from 0x063ecc */
static void integer_increment(ASVariable *self) { INT(self) = WRAP((uint32_t)INT(self) + 1); }
/* @from 0x063edc */
static void integer_decrement(ASVariable *self) { INT(self) = WRAP((uint32_t)INT(self) - 1); }
/* @from 0x063eec */
static void integer_add(ASVariable *self, const ASVariable *r) { INT(self) = WRAP((uint32_t)INT(self) + (uint32_t)integer(r)); }
/* @from 0x063f28 */
static void integer_subtract(ASVariable *self, const ASVariable *r) { INT(self) = WRAP((uint32_t)INT(self) - (uint32_t)integer(r)); }
/* @from 0x063f64 */
static void integer_multiply(ASVariable *self, const ASVariable *r) { INT(self) = WRAP((uint32_t)INT(self) * (uint32_t)integer(r)); }
/* @from 0x063fa4 */
static void integer_divide(ASVariable *self, const ASVariable *r)
{
    int d = integer(r);
    if (d == 0)
        printf("ASContextImpl::Integer::operator/=: WARN: %d division by zero.\n", INT(self));
    INT(self) = d ? divide(INT(self), d) : INT32_MAX;
}
/* @from 0x064014 */
static void integer_modulo(ASVariable *self, const ASVariable *r) { INT(self) = remainder_of(INT(self), integer(r)); }
/* @from 0x06405c */
static void integer_and(ASVariable *self, const ASVariable *r) { INT(self) &= integer(r); }
/* @from 0x064098 */
static void integer_or(ASVariable *self, const ASVariable *r) { INT(self) |= integer(r); }
/* @from 0x0640d4 */
static void integer_xor(ASVariable *self, const ASVariable *r) { INT(self) ^= integer(r); }
/* @from 0x064110 */
static void integer_shl(ASVariable *self, const ASVariable *r) { INT(self) = WRAP((uint32_t)INT(self) << (integer(r) & 31)); }
/* @from 0x06414c */
static void integer_shr(ASVariable *self, const ASVariable *r) { INT(self) >>= integer(r) & 31; }
/* @from 0x064188
   Not a shift of the bits: a division by a power of two, which rounds a negative number up. */
static void integer_ushr(ASVariable *self, const ASVariable *r)
{
    int n = integer(r);
    if (n > 0)
        INT(self) = divide(INT(self), n < 32 ? WRAP(1u << n) : 0);
}
/* @from 0x0641f8 */
static int integer_equals(const ASVariable *self, const ASVariable *r) { return INT(self) == integer(r); }
/* @from 0x064238 */
static int integer_less(const ASVariable *self, const ASVariable *r) { return INT(self) < integer(r); }
/* @from 0x064274 */
static int integer_greater(const ASVariable *self, const ASVariable *r) { return INT(self) > integer(r); }

static const ASVariableVtbl s_integerVtbl = {
    PLAIN,
    .kind = integer_kind, .typeName = number_type, .clone = integer_clone, .toKey = ASVariableToKey,
    .toString = integer_text, .toBoolean = integer_truth, .toInteger = integer_value,
    .toNumber = ASVariableToNumber, .increment = integer_increment, .decrement = integer_decrement,
    .op = { integer_add, integer_subtract, integer_multiply, integer_divide, integer_modulo, integer_and,
            integer_or, integer_xor, integer_shl, integer_shr, integer_ushr },
    .equals = integer_equals, .lessThan = integer_less, .greaterThan = integer_greater,
};
ASVariable *ASInteger_New(int value)
{
    ASVariable *v = value_new(sizeof(ASInteger), &s_integerVtbl);
    INT(v) = value;
    return v;
}

/* ---- number ---- */
#define NUM(v) (((ASFloat *)(v))->value)
/* @from 0x063958 */
static int float_kind(const ASVariable *self) { return AS_FLOAT; }
/* @from 0x06396c */
static ASVariable *float_clone(const ASVariable *self) { return ASFloat_New(NUM(self)); }
/* @from 0x0639b4 */
static char *float_text(const ASVariable *self)
{
    char buf[32];
    snprintf(buf, sizeof buf, "%g", NUM(self));
    return swg_strdup(buf);
}
/* @from 0x063a08 */
static int float_truth(const ASVariable *self) { return NUM(self) != 0.0; }
/* @from 0x063a48 */
static int float_int(const ASVariable *self) { return as_int(NUM(self)); }
/* @from 0x063a68 */
static double float_value(const ASVariable *self) { return NUM(self); }
/* @from 0x063a74 */
static void float_increment(ASVariable *self) { NUM(self) += 1.0; }
/* @from 0x063ab8 */
static void float_decrement(ASVariable *self) { NUM(self) -= 1.0; }
/* @from 0x063afc */
static void float_add(ASVariable *self, const ASVariable *r) { NUM(self) += number(r); }
/* @from 0x063b4c */
static void float_subtract(ASVariable *self, const ASVariable *r) { NUM(self) -= number(r); }
/* @from 0x063b9c */
static void float_multiply(ASVariable *self, const ASVariable *r) { NUM(self) *= number(r); }
/* @from 0x063bec */
static void float_divide(ASVariable *self, const ASVariable *r)
{
    double d = number(r);
    if (d == 0.0) {
        printf("ASContextImpl::Float::operator/=: WARN: %e division by zero.\n", NUM(self));
        NUM(self) = 1.7976931348623157e308;
    } else
        NUM(self) /= d;
}
/* @from 0x063ca0 */
static int float_equals(const ASVariable *self, const ASVariable *r) { return NUM(self) == number(r); }
/* @from 0x063cfc */
static int float_less(const ASVariable *self, const ASVariable *r) { return NUM(self) < number(r); }
/* @from 0x063d58 */
static int float_greater(const ASVariable *self, const ASVariable *r) { return NUM(self) > number(r); }

static const ASVariableVtbl s_floatVtbl = {
    PLAIN,
    .kind = float_kind, .typeName = number_type, .clone = float_clone, .toKey = ASVariableToKey,
    .toString = float_text, .toBoolean = float_truth, .toInteger = float_int, .toNumber = float_value,
    .increment = float_increment, .decrement = float_decrement,
    .op = { float_add, float_subtract, float_multiply, float_divide, as_no_op, as_no_op, as_no_op, as_no_op,
            as_no_op, as_no_op, as_no_op },
    .equals = float_equals, .lessThan = float_less, .greaterThan = float_greater,
};
ASVariable *ASFloat_New(double value)
{
    ASVariable *v = value_new(sizeof(ASFloat), &s_floatVtbl);
    NUM(v) = value;
    return v;
}

/* ---- string ---- */
static const char *chars(const ASVariable *self)
{
    const ASString *s = (const ASString *)self;
    return !s->hasText ? ASKey_Text(&s->key) : s->text ? s->text : "";
}

/* @from 0x061b28 */
void ASString_Fini(ASVariable *self) { SwgHeapFree(((ASString *)self)->text); }
/* @from 0x061b80 */
static void string_destroy(ASVariable *self)
{
    ASString_Fini(self);
    SwgHeapFree(self);
}
/* @from 0x0642ac */
static int string_kind(const ASVariable *self) { return AS_STRING; }
/* @from 0x0642b4 */
static const char *string_type(const ASVariable *self) { return "string"; }
/* @from 0x0642c0 */
static ASVariable *string_clone(const ASVariable *self)
{
    const ASString *s = (const ASString *)self;
    return s->hasText ? ASString_New(chars(self)) : ASString_NewKey(&s->key);
}
/* @from 0x06435c */
static ASKey string_key(ASVariable *self, ASContext *vm)
{
    const ASString *s = (const ASString *)self;
    return s->hasText ? ASMemberKeyFromName(vm, chars(self)) : s->key;
}
/* @from 0x064454 */
char *ASString_ToString(const ASVariable *self) { return swg_strdup(chars(self)); }
/* @from 0x0644d0 */
static int string_truth(const ASVariable *self) { return chars(self)[0] != 0; }
/* @from 0x06264c */
static int string_int(const ASVariable *self) { return as_text_to_int(chars(self)); }
/* @from 0x064548 */
/* Decimal numbers only, as the game's C library reads them: the host's strtod also takes "inf", "nan"
   and hexadecimal, which are 0 here. */
static double string_number(const ASVariable *self)
{
    const char *s = chars(self), *d = s;

    while (isspace((unsigned char)*d))
        d++;
    if (*d == '+' || *d == '-')
        d++;
    if ((!isdigit((unsigned char)*d) && *d != '.') || (d[0] == '0' && (d[1] == 'x' || d[1] == 'X')))
        return 0.0;
    return strtod(s, NULL);
}

void ASString_Take(ASString *s, char *text)
{
    char *old = s->text;
    s->text = text;
    s->hasText = 1;
    SwgHeapFree(old);
}

/* @from 0x0645e0 */
static void string_add(ASVariable *self, const ASVariable *right)
{
    const char *a = chars(self);
    char *b = right->vt->toString(right);
    size_t na = strlen(a), nb = strlen(b);
    char *sum = SwgHeapAlloc(na + nb + 1);
    memcpy(sum, a, na);
    memcpy(sum + na, b, nb + 1);
    SwgHeapFree(b);
    ASString_Take((ASString *)self, sum);
}

static int compare(const ASVariable *self, const ASVariable *right)
{
    char *b = right->vt->toString(right);
    int order = strcmp(chars(self), b);
    SwgHeapFree(b);
    return order;
}
/* @from 0x0646c0 */
static int string_equals(const ASVariable *self, const ASVariable *r) { return compare(self, r) == 0; }
/* @from 0x064838 */
static int string_less(const ASVariable *self, const ASVariable *r) { return compare(self, r) < 0; }
/* @from 0x0649b0 */
static int string_greater(const ASVariable *self, const ASVariable *r) { return compare(self, r) > 0; }

static const ASVariableVtbl s_stringVtbl = {
    .fini = ASString_Fini, .destroy = string_destroy, AS_NO_CLIP, AS_PROTOTYPE, AS_NO_CONTEXT, AS_NO_MEMBERS,
    .kind = string_kind, .typeName = string_type, .clone = string_clone, .toKey = string_key,
    .toString = ASString_ToString, .toBoolean = string_truth, .toInteger = string_int, .toNumber = string_number,
    .increment = as_nothing, .decrement = as_nothing,
    .op = { string_add, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op, as_no_op,
            as_no_op, as_no_op },
    .equals = string_equals, .lessThan = string_less, .greaterThan = string_greater,
};

void ASString_Init(ASString *s)
{
    memset(s, 0, sizeof *s);
    s->base.vt = &s_stringVtbl;
    s->key.id = -1;
    s->hasText = 1;
}

ASVariable *ASString_New(const char *text)
{
    ASString *s = SWG_NEW(ASString);
    ASString_Init(s);
    s->text = swg_strdup(text);
    return &s->base;
}

/* A name that has no text of its own yet. */
ASVariable *ASString_NewKey(const ASKey *key)
{
    ASString *s = SWG_NEW(ASString);
    ASString_Init(s);
    s->hasText = 0;
    s->key = *key;
    return &s->base;
}
