/* AsMath.c: the Math object of the menu movies' scripts. */
#include "as_int.h"

enum {
    FN_ABS, FN_ACOS, FN_ASIN, FN_ATAN, FN_ATAN2, FN_CEIL, FN_COS, FN_E, FN_EXP, FN_FLOOR, FN_LOG, FN_LOG2E, FN_LOG10E, FN_LN2, FN_LN10,
    FN_MAX, FN_MIN, FN_PI, FN_POW, FN_RANDOM, FN_ROUND, FN_SIN, FN_SQRT, FN_SQRT1_2, FN_SQRT2, FN_TAN
};

/* @from 0x0668f4 */
static const ASHookName *math_hooks(const ASVariable *self)
{
    static const ASHookName hooks[] = {
        { "abs", AS_HOOK_METHOD, 1, FN_ABS },        { "acos", AS_HOOK_METHOD, 1, FN_ACOS },
        { "asin", AS_HOOK_METHOD, 1, FN_ASIN },      { "atan", AS_HOOK_METHOD, 1, FN_ATAN },
        { "atan2", AS_HOOK_METHOD, 2, FN_ATAN2 },    { "ceil", AS_HOOK_METHOD, 1, FN_CEIL },
        { "cos", AS_HOOK_METHOD, 1, FN_COS },        { "E", AS_HOOK_READ, 0, FN_E },
        { "exp", AS_HOOK_METHOD, 1, FN_EXP },        { "floor", AS_HOOK_METHOD, 1, FN_FLOOR },
        { "log", AS_HOOK_METHOD, 1, FN_LOG },        { "LOG2E", AS_HOOK_READ, 0, FN_LOG2E },
        { "LOG10E", AS_HOOK_READ, 0, FN_LOG10E },    { "LN2", AS_HOOK_READ, 0, FN_LN2 },
        { "LN10", AS_HOOK_READ, 0, FN_LN10 },        { "max", AS_HOOK_METHOD, 2, FN_MAX },
        { "min", AS_HOOK_METHOD, 2, FN_MIN },        { "PI", AS_HOOK_READ, 0, FN_PI },
        { "pow", AS_HOOK_METHOD, 2, FN_POW },        { "random", AS_HOOK_METHOD, 0, FN_RANDOM },
        { "round", AS_HOOK_METHOD, 1, FN_ROUND },    { "sin", AS_HOOK_METHOD, 1, FN_SIN },
        { "sqrt", AS_HOOK_METHOD, 1, FN_SQRT },      { "SQRT1_2", AS_HOOK_READ, 0, FN_SQRT1_2 },
        { "SQRT2", AS_HOOK_READ, 0, FN_SQRT2 },      { "tan", AS_HOOK_METHOD, 1, FN_TAN },
        { 0 },
    };
    return hooks;
}

/* @from 0x069f28
   An integer stays one. */
static SwgHandle math_abs(const ASPropertyHandler *h)
{
    ASVariable *v = as_arg(h, 0);
    if (v && v->vt->kind(v) == AS_FLOAT) {
        double d = v->vt->toNumber(v);
        return SwgHandle_New(ASFloat_New(d < 0.0 ? -d : d));
    }
    int i = as_arg_int(h, 0);
    return SwgHandle_New(ASInteger_New(i < 0 ? (int)(0u - (uint32_t)i) : i));
}

/* @from 0x06a958 0x06a9d4
   The answer is the argument itself, not a copy. */
static SwgHandle math_pick(const ASPropertyHandler *h, int greater)
{
    ASVariable *a = as_arg(h, 0), *b = as_arg(h, 1);
    if (!a || !b)
        return SWG_NO_HANDLE;
    int first = greater ? a->vt->greaterThan(a, b) : a->vt->lessThan(a, b);
    return SwgHandle_Copy(h->args[first ? 0 : 1]);
}

/* @from 0x06ac38 */
static SwgHandle math_round(double d)
{
    double whole = floor(d);
    int i = as_int(whole);
    return SwgHandle_New(ASInteger_New(d - whole < 0.5 ? i : (int)((uint32_t)i + 1)));
}

/* @from 0x066c60 0x06a0c4 0x06a178 0x06a22c 0x06a2e0 0x06a3cc 0x06a480 0x06a534 0x06a59c 0x06a650 0x06a704
         0x06a7b8 0x06a820 0x06a888 0x06a8f0 0x06aa50 0x06aab8 0x06aba4 0x06ad64 0x06ae18 0x06aecc 0x06af34
         0x06af9c */
static SwgHandle math_invoke(ASVariable *self, int how, const ASHookName *hook)
{
    const ASPropertyHandler *h = (ASPropertyHandler *)self;
    double x = as_arg_number(h, 0), r = 0.0;
    switch (hook->method) {
    case FN_ABS:     return math_abs(h);
    case FN_MAX:     return math_pick(h, 1);
    case FN_MIN:     return math_pick(h, 0);
    case FN_ROUND:   return math_round(x);
    case FN_ACOS:    r = rr_acos(x); break;
    case FN_ASIN:    r = rr_asin(x); break;
    case FN_ATAN:    r = rr_atan(x); break;
    case FN_ATAN2:   r = rr_atan2(x, as_arg_number(h, 1)); break;
    case FN_CEIL:    r = ceil(x); break;
    case FN_COS:     r = rr_cos(x); break;
    case FN_EXP:     r = rr_exp(x); break;
    case FN_FLOOR:   r = floor(x); break;
    case FN_LOG:     r = rr_log(x); break;
    case FN_POW:     r = rr_pow(x, as_arg_number(h, 1)); break;
    case FN_RANDOM:  r = rr_drand48(); break;
    case FN_SIN:     r = rr_sin(x); break;
    case FN_SQRT:    r = sqrt(x); break;
    case FN_TAN:     r = rr_tan(x); break;
    case FN_E:       r = 2.718281828459045; break;
    case FN_LOG2E:   r = 1.4426950408889634; break;
    case FN_LOG10E:  r = 0.4342944819032518; break;
    case FN_LN2:     r = 0.6931471805599453; break;
    case FN_LN10:    r = 2.302585092994046; break;
    case FN_PI:     r = 3.141592653589793; break;
    case FN_SQRT1_2: r = 0.7071067811865476; break;
    case FN_SQRT2:   r = 1.4142135623730951; break;
    }
    return SwgHandle_New(ASFloat_New(r));
}

/* @from 0x0667a4 0x066848 */
static const ASVariableVtbl s_mathVtbl = {
    AS_HANDLER(ASPropertyHandler_FiniSlot), .hooks = math_hooks, .attach = ASPropertyHandlerAttach, .invoke = math_invoke,
};

ASPropertyHandler *ASMathClass_New(void) { return &ASClassHandler_New(&s_mathVtbl, NULL)->base; }
