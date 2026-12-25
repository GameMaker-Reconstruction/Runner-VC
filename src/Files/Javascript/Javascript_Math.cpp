// ============================================================================
// Files/Javascript/Javascript_Math.cpp
// ECMAScript 5.1 Math built-in object (Section 15.8): mathematical constants,
// functions, and setup routine.
// ============================================================================

#include <math.h>
#include <limits>
#include "Files/Javascript/Javascript.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Main.h"

static inline double JS_Math_MakeNaN()
{
    union { uint64 u; double d; } v;
    v.u = 0x7fffffffffffffffULL;
    return v.d;
}

static inline double JS_Math_MakePosInf()
{
    union { uint64 u; double d; } v;
    v.u = 0x7ff0000000000000ULL;
    return v.d;
}

static inline double JS_Math_MakeNegInf()
{
    union { uint64 u; double d; } v;
    v.u = 0xfff0000000000000ULL;
    return v.d;
}

static inline double JS_Math_MakeNegZero()
{
    union { uint64 u; double d; } v;
    v.u = 0x8000000000000000ULL;
    return v.d;
}

bool myisinf(double v)
{
    union { double d; uint32 u[2]; } bits;
    bits.d = v;
    return (~bits.u[1] & 0x7ff00000U) == 0;
}

bool myispos(double v)
{
    union { double d; int32 i[2]; } bits;
    bits.d = v;
    return bits.i[1] >= 0;
}

void JS_Math_abs(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = fabs(YYGetReal(&result, 0));
}

void JS_Math_acos(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = acos(YYGetReal(&result, 0));
}

void JS_Math_asin(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = asin(YYGetReal(&result, 0));
}

void JS_Math_atan(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = atan(YYGetReal(&result, 0));
}

void JS_Math_atan2(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc < 2)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    RValue rvY;
    RValue rvX;
    rvY.kind = VALUE_UNDEFINED;
    rvX.kind = VALUE_UNDEFINED;
    if (F_JS_ToNumber(rvY, arg[0]) == EJSRV_TYPE_ERROR ||
        F_JS_ToNumber(rvX, arg[1]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    double y = YYGetReal(&rvY, 0);
    double x = YYGetReal(&rvX, 0);
    result.val = atan2(y, x);
}

void JS_Math_ceil(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = ceil(YYGetReal(&result, 0));
}

void JS_Math_cos(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = cos(YYGetReal(&result, 0));
}

void JS_Math_exp(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = exp(YYGetReal(&result, 0));
}

void JS_Math_floor(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = floor(YYGetReal(&result, 0));
}

void JS_Math_log(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = log(YYGetReal(&result, 0));
}

void JS_Math_max(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    double best = JS_Math_MakeNegInf();
    for (int i = 0; i < argc; ++i)
    {
        if (F_JS_ToNumber(result, arg[i]) == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("NoMessage");
            return;
        }
        double value = YYGetReal(&result, 0);
        if (isnan(value))
        {
            best = value;
        }
        else if (value > best)
        {
            best = value;
        }
    }
    result.kind = VALUE_REAL;
    result.val = best;
}

void JS_Math_min(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    double best = JS_Math_MakePosInf();
    for (int i = 0; i < argc; ++i)
    {
        if (F_JS_ToNumber(result, arg[i]) == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("NoMessage");
            return;
        }
        double value = YYGetReal(&result, 0);
        if (isnan(value))
        {
            best = value;
        }
        else if (value < best)
        {
            best = value;
        }
    }
    result.kind = VALUE_REAL;
    result.val = best;
}

void JS_Math_pow(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc < 2)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }

    RValue rvY;
    RValue rvX;
    rvY.kind = VALUE_UNDEFINED;
    rvX.kind = VALUE_UNDEFINED;
    if (F_JS_ToNumber(rvY, arg[1]) == EJSRV_TYPE_ERROR ||
        F_JS_ToNumber(rvX, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    double y = YYGetReal(&rvY, 0);
    double x = YYGetReal(&rvX, 0);

    if (isnan(y))
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (y == 0.0)
    {
        result.val = 1.0;
        return;
    }
    if (isnan(x))
    {
        result.val = JS_Math_MakeNaN();
        return;
    }

    if (myisinf(y))
    {
        double absX = fabs(x);
        if (absX > 1.0 && myispos(y))
        {
            result.val = JS_Math_MakePosInf();
            return;
        }
        if (absX > 1.0 && !myispos(y))
        {
            result.val = 0.0;
            return;
        }
        if (absX == 1.0)
        {
            result.val = JS_Math_MakeNaN();
            return;
        }
        if (absX < 1.0 && myispos(y))
        {
            result.val = 0.0;
            return;
        }
        result.val = JS_Math_MakePosInf();
        return;
    }

    if (myisinf(x))
    {
        if (myispos(x))
        {
            result.val = (y > 0.0) ? JS_Math_MakePosInf() : 0.0;
            return;
        }
        bool notOddInt = ((double)(int)y != y) || (((int)y & 1) == 0);
        if (myispos(y))
        {
            result.val = notOddInt ? JS_Math_MakePosInf() : JS_Math_MakeNegInf();
            return;
        }
        result.val = notOddInt ? 0.0 : JS_Math_MakeNegZero();
        return;
    }

    if (x == 0.0)
    {
        if (myispos(x))
        {
            result.val = (y > 0.0) ? 0.0 : JS_Math_MakePosInf();
            return;
        }
        bool notOddInt = ((double)(int)y != y) || (((int)y & 1) == 0);
        if (myispos(y))
        {
            result.val = notOddInt ? 0.0 : JS_Math_MakeNegZero();
            return;
        }
        result.val = notOddInt ? JS_Math_MakePosInf() : JS_Math_MakeNegInf();
        return;
    }

    if (!myispos(x) && (double)(int)y != y)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }

    result.val = pow(x, y);
}

void JS_Math_random(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    (void)argc;
    (void)arg;
    result.kind = VALUE_REAL;
    result.val = fYYRandom(2147483647.0);
}

void JS_Math_round(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = (double)lrint(YYGetReal(&result, 0));
}

void JS_Math_sin(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = sin(YYGetReal(&result, 0));
}

void JS_Math_sqrt(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = sqrt(YYGetReal(&result, 0));
}

void JS_Math_tan(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)_self;
    (void)other;
    result.kind = VALUE_REAL;
    if (argc <= 0)
    {
        result.val = JS_Math_MakeNaN();
        return;
    }
    if (F_JS_ToNumber(result, arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }
    result.val = tan(YYGetReal(&result, 0));
}

void JS_MathObjectSetup()
{
    RValue mathVal;
    YYSetInstance(&mathVal);
    YYObjectBase* pMath = mathVal.pObj;
    pMath->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pMath, g_YYJSStandardBuiltInObjectPrototype);
    pMath->m_class = "Math";
    pMath->m_flags |= EOBF_EXTENSIBLE;
    pMath->m_getOwnProperty = JS_DefaultGetOwnProperty;
    pMath->m_deleteProperty = JS_DeleteProperty;
    pMath->m_defineOwnProperty = JS_DefineOwnProperty_Internal;

    pMath->Add("E",       2.718281828459045,  0);
    pMath->Add("LN10",    2.302585092994046,  0);
    pMath->Add("LN2",     0.6931471805599453, 0);
    pMath->Add("LOG2E",   1.4426950408889634, 0);
    pMath->Add("LOG10E",  0.4342944819032518, 0);
    pMath->Add("PI",      3.141592653589793,  0);
    pMath->Add("SQRT1_2", 0.7071067811865476, 0);
    pMath->Add("SQRT2",   1.4142135623730951, 0);

    pMath->Add("abs",    (YYObjectBase*)JS_SetupFunction(JS_Math_abs,    0, false), 0);
    pMath->Add("acos",   (YYObjectBase*)JS_SetupFunction(JS_Math_acos,   0, false), 0);
    pMath->Add("asin",   (YYObjectBase*)JS_SetupFunction(JS_Math_asin,   0, false), 0);
    pMath->Add("atan",   (YYObjectBase*)JS_SetupFunction(JS_Math_atan,   0, false), 0);
    pMath->Add("atan2",  (YYObjectBase*)JS_SetupFunction(JS_Math_atan2,  0, false), 0);
    pMath->Add("ceil",   (YYObjectBase*)JS_SetupFunction(JS_Math_ceil,   0, false), 0);
    pMath->Add("cos",    (YYObjectBase*)JS_SetupFunction(JS_Math_cos,    0, false), 0);
    pMath->Add("exp",    (YYObjectBase*)JS_SetupFunction(JS_Math_exp,    0, false), 0);
    pMath->Add("floor",  (YYObjectBase*)JS_SetupFunction(JS_Math_floor,  0, false), 0);
    pMath->Add("log",    (YYObjectBase*)JS_SetupFunction(JS_Math_log,    0, false), 0);
    pMath->Add("max",    (YYObjectBase*)JS_SetupFunction(JS_Math_max,    0, false), 0);
    pMath->Add("min",    (YYObjectBase*)JS_SetupFunction(JS_Math_min,    0, false), 0);
    pMath->Add("pow",    (YYObjectBase*)JS_SetupFunction(JS_Math_pow,    0, false), 0);
    pMath->Add("random", (YYObjectBase*)JS_SetupFunction(JS_Math_random, 0, false), 0);
    pMath->Add("round",  (YYObjectBase*)JS_SetupFunction(JS_Math_round,  0, false), 0);
    pMath->Add("sin",    (YYObjectBase*)JS_SetupFunction(JS_Math_sin,    0, false), 0);
    pMath->Add("sqrt",   (YYObjectBase*)JS_SetupFunction(JS_Math_sqrt,   0, false), 0);
    pMath->Add("tan",    (YYObjectBase*)JS_SetupFunction(JS_Math_tan,    0, false), 0);

    g_pGlobal->Add("Math", pMath, 0);
}
