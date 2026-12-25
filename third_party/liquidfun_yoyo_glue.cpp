// YoYo Games LiquidFun release-assert hook expected by PhysicsWorld_Class.cpp
#include <stddef.h>

typedef void (*b2AssertFn)(bool, const wchar_t*);

void _b2relassert(bool _assertion, const wchar_t* _expression)
{
    (void)_assertion;
    (void)_expression;
}

b2AssertFn b2relassert = _b2relassert;
