#ifndef __JAVASCRIPT_H__
#define __JAVASCRIPT_H__

// ============================================================================
// Files/Javascript/Javascript.h
// Embedded ECMAScript 5.1 / JS runtime types, property enumerators, UTF-8
// codepoint iterator, CScriptRef callable wrapper, built-in prototype globals,
// and internal/exported runtime APIs shared across Javascript_*.cpp subfiles.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Instance/Instance_Class.h"

class  CScript;
class  CCode;
class  CInstance;
struct VMExec;
struct json_object;

// ============================================================================
// Return status enums (Javascript.h:8, Javascript_Core.cpp:1843)
// ============================================================================

enum EJSRetVal
{
    EJSRV_OKAY                = 0,
    EJSRV_TYPE_ERROR          = 1,
    EJSRV_PROPOGATE_EXCEPTION = 2,
};

YY_LAYOUT_ASSERT(sizeof(EJSRetVal) == 4, "EJSRetVal size mismatch");

enum EToObjectRetVal
{
    ETORV_SUCCESS   = 0,
    ETORV_TYPEERROR = 1,
};

YY_LAYOUT_ASSERT(sizeof(EToObjectRetVal) == 4, "EToObjectRetVal size mismatch");

// ============================================================================
// Callable / constructor / instanceof / accessor function pointer typedefs
// (Javascript.h:23,87,88; Javascript_Core.cpp:23,24,38,39,140)
// ============================================================================

typedef void               (*TObjectCall)(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
typedef void               (*TObjectConstructor)(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
typedef void               (*TRoutine)(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
typedef void               (JSConstructorFunc)(RValue& _result, CInstance* _pSelf, CInstance* _pOther, int _argc, RValue* _pArgs);
typedef EHasInstanceRetVal (JSHasInstanceFunc)(YYObjectBase* _pSelf, RValue* _pVal);
typedef EHasInstanceRetVal (*HasInstancePtr)(YYObjectBase* _pSelf, RValue* _pVal);
typedef bool               (*TGetVarRoutine)(CInstance*, int, RValue*);
typedef bool               (*TSetVarRoutine)(CInstance*, int, RValue*);

// ============================================================================
// Property name iterators (Javascript.h:100-128)
// ============================================================================

struct YYObject_PropertyNameIterator
{
    enum EPropertyEnumeratorState
    {
        EPE_YYVARS = 0,
        EPE_ARRAY  = 1,
        EPE_DONE   = 2,
    };

    /* +0x0000 */ YYObjectBase*                  m_object;
    /* +0x0004 */ EPropertyEnumeratorState       m_state;
    /* +0x0008 */ int                            m_yyvarIndex;
    /* +0x000c */ int                            m_testFlags;
    /* +0x0010 */ bool                           m_includePrototypeChain;
    /* +0x0011 */ bool                           m_includeInternals;
    /* +0x0014 */ YYObjectBase*                  m_original;
    /* +0x0018 */ YYObject_PropertyNameIterator* m_prototypeIterator;

    YYObject_PropertyNameIterator(YYObjectBase* _object, int flags = ERV_None);

    bool NextInternal(RValue* result, RValue* value = NULL);
    bool Next(RValue* result);
};

YY_LAYOUT_ASSERT(sizeof(YYObject_PropertyNameIterator) == 28, "YYObject_PropertyNameIterator size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObject_PropertyNameIterator, m_object)                == 0x00, "YYObject_PropertyNameIterator::m_object offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObject_PropertyNameIterator, m_state)                 == 0x04, "YYObject_PropertyNameIterator::m_state offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObject_PropertyNameIterator, m_yyvarIndex)            == 0x08, "YYObject_PropertyNameIterator::m_yyvarIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObject_PropertyNameIterator, m_testFlags)             == 0x0c, "YYObject_PropertyNameIterator::m_testFlags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObject_PropertyNameIterator, m_includePrototypeChain) == 0x10, "YYObject_PropertyNameIterator::m_includePrototypeChain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObject_PropertyNameIterator, m_includeInternals)      == 0x11, "YYObject_PropertyNameIterator::m_includeInternals offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObject_PropertyNameIterator, m_original)              == 0x14, "YYObject_PropertyNameIterator::m_original offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObject_PropertyNameIterator, m_prototypeIterator)     == 0x18, "YYObject_PropertyNameIterator::m_prototypeIterator offset mismatch");

struct YYObject_EnumerablePropertyNameIterator : public YYObject_PropertyNameIterator
{
    YYObject_EnumerablePropertyNameIterator(YYObjectBase* _object)
        : YYObject_PropertyNameIterator(_object, ERV_Enumerable)
    {
    }
};

YY_LAYOUT_ASSERT(sizeof(YYObject_EnumerablePropertyNameIterator) == 28, "YYObject_EnumerablePropertyNameIterator size mismatch");

// ============================================================================
// UTF-8 codepoint iterator (Javascript.h:144, methods in Javascript_String.cpp)
// ============================================================================

struct CCodepointIterator_UTF8
{
    /* +0x0000 */ const char* m_input;
    /* +0x0004 */ const char* m_pos;
    /* +0x0008 */ size_t      len;

    CCodepointIterator_UTF8(const char* c);
    void Reset();
    int  GetNext();
};

YY_LAYOUT_ASSERT(sizeof(CCodepointIterator_UTF8) == 12, "CCodepointIterator_UTF8 size mismatch");
YY_LAYOUT_ASSERT(offsetof(CCodepointIterator_UTF8, m_input) == 0x00, "CCodepointIterator_UTF8::m_input offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCodepointIterator_UTF8, m_pos)   == 0x04, "CCodepointIterator_UTF8::m_pos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCodepointIterator_UTF8, len)     == 0x08, "CCodepointIterator_UTF8::len offset mismatch");

// ============================================================================
// Script / function reference object (Javascript.h:158)
// ============================================================================

class CScriptRef : public YYObjectBase
{
public:
    /* +0x0064 */ CScript*           m_callScript;
    /* +0x0068 */ TObjectCall        m_callCpp;
    /* +0x006c */ RValue             m_scope;
    /* +0x007c */ RValue             m_boundThis;
    /* +0x008c */ CCode*             m_code;
    /* +0x0090 */ JSHasInstanceFunc* m_hasInstance;
    /* +0x0094 */ JSConstructorFunc* m_construct;
    /* +0x0098 */ char*              m_tag;

    CScriptRef(int _n = 0, int _kind = VALUE_UNSET);
    virtual ~CScriptRef() {}
};

YY_LAYOUT_ASSERT(sizeof(CScriptRef) == 156, "CScriptRef size mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_callScript)  == 0x64, "CScriptRef::m_callScript offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_callCpp)     == 0x68, "CScriptRef::m_callCpp offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_scope)       == 0x6c, "CScriptRef::m_scope offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_boundThis)   == 0x7c, "CScriptRef::m_boundThis offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_code)        == 0x8c, "CScriptRef::m_code offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_hasInstance) == 0x90, "CScriptRef::m_hasInstance offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_construct)   == 0x94, "CScriptRef::m_construct offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_tag)         == 0x98, "CScriptRef::m_tag offset mismatch");

// ============================================================================
// Global runtime state & built-in prototype pointers (exact DWARF names)
// ============================================================================

extern YYObjectBase* g_pGMObject;
extern const char*   global_builtin_vars[131];
extern char          radixChars[36];
extern char          upperRadixChars[36];
extern int           length_slot;

extern bool          g_fThrownExceptionUnwinding;
extern bool          g_fDoExceptionUnwind;
extern uint8*        g_pExceptionSP;
extern RValue        g_exceptionVar;
extern VMExec*       g_caughtExec;

extern YYObjectBase* g_YYJSStandardBuiltInObjectPrototype;
extern YYObjectBase* JS_Standard_Builtin_Function_Prototype;
extern YYObjectBase* JS_Standard_Builtin_Array_Prototype;
extern YYObjectBase* JS_Standard_Builtin_String_Prototype;
extern YYObjectBase* JS_Standard_Builtin_Boolean_Prototype;
extern YYObjectBase* JS_Standard_Builtin_Error_Prototype;
extern YYObjectBase* JS_Standard_Builtin_EvalError_Prototype;
extern YYObjectBase* JS_Standard_Builtin_RangeError_Prototype;
extern YYObjectBase* JS_Standard_Builtin_ReferenceError_Prototype;
extern YYObjectBase* JS_Standard_Builtin_SyntaxError_Prototype;
extern YYObjectBase* JS_Standard_Builtin_TypeError_Prototype;
extern YYObjectBase* JS_Standard_Builtin_URIError_Prototype;
extern YYObjectBase* JS_Standard_Builtin_Number_Prototype;
extern YYObjectBase* JS_Standard_Builtin_Date_Prototype;
extern YYObjectBase* JS_Standard_Builtin_RegExp_Prototype;

// ============================================================================
// Top-level initialization (Javascript.cpp / Javascript_Core.cpp)
// ============================================================================

void InitJavaScriptFunctions();
void INITIALIZE_JavaScript();
void JS_GlobalObjectSetup();
void JS_ResourceSetup();
void JS_FunctionSetup();
void JS_ObjectSetup();
void JS_ArrayObjectSetup();
void JS_StringSetup();
void JS_MathObjectSetup();
void JS_BooleanObjectSetup();
void JS_ErrorObjectSetup();
void JS_NumberObjectSetup();
void JS_DateObjectSetup();
void JS_RegExpObjectSetup();
void JS_JSONObjectSetup();

// ============================================================================
// Core JavaScript runtime helpers (Javascript_Core.cpp)
// ============================================================================

bool          isGlobalBuiltinVar(const char* in);
int           getRadixChar(char c, int radix);
bool          isValidRadixChar(char c, int radix);

void          JS_Global_parseInt(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg);
void          JS_Global_unimplemented(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg);
void          JS_Global_parseFloat(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg);

void          F_JSInstanceOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSThis(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSNull(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSOther(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSGlobalScope(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSForInIterator(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSForInIteratorGetNext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSForInIteratorDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSNewObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSNewProperty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

YYObjectBase* JS_SetupProperty(TObjectCall _get, TObjectCall _set);
YYObjectBase* JS_SetupBuiltinAccessorFunction(TGetVarRoutine cppCall, int length);
YYObjectBase* JS_SetupBuiltinProperty(TGetVarRoutine _get, TSetVarRoutine _set);

EJSRetVal     F_JS_ToObject(RValue* result, RValue* input);
EJSRetVal     F_JS_ToObject(RValue& Result, RValue* input);
bool          JS_ToBoolean(RValue& in);
bool          JS_IsCallable_Object(YYObjectBase* obj);
bool          JS_IsCallable(RValue& in);

EJSRetVal     F_JS_ToPropertyDescriptor(RValue* Result, RValue* v);
void          F_JS_FromPropertyDescriptor(RValue* Result, RValue* Desc);
bool          JS_IsDataDescriptor(RValue* property_descriptor);
bool          JS_IsAccessorDescriptor(RValue* property_descriptor);
bool          JS_IsGenericDescriptor(RValue* property_descriptor);
bool          JS_SameValue(RValue* a, RValue* b);

void          Call_Accessor_Get(YYObjectBase* set_this_value, RValue* result, RValue* _accessor);
void          Call_Accessor_Set(YYObjectBase* set_this_value, RValue* pValue, RValue* _accessor);
EJSRetVal     Call_ScriptRef(YYObjectBase* set_this_value, RValue* result, CScriptRef* call, int argc, RValue* args);
EJSRetVal     Call_RValue(YYObjectBase* set_this_value, RValue* result, RValue* _call, int argc, RValue* args);

EJSRetVal     F_JS_ToNumber(RValue& Result, RValue& input);
bool          yyisinf(RValue& val);
EJSRetVal     F_JS_ToUint32(RValue& result, RValue& val);
EJSRetVal     F_JS_ToInt32(RValue& result, RValue& val);
double        F_JS_ToInteger(RValue& val);
void          F_JS_IsNaN(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JS_IsFinite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
EJSRetVal     F_JS_ToPrimitive(RValue& Result, RValue& input, int PreferredType);
EJSRetVal     F_JS_ToString(RValue& Result, RValue* v);

void          F_JSScriptRef(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
EToObjectRetVal F_JSToObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSError(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSPrint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSTypeof(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSNew(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

void          F_JSTryHook(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSTryUnHook(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSFinishCatch(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          UnwindExceptionStack();
void          F_JSFinishFinally(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSThrow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

void          JSThrowTypeError(const char* _pMessage);
void          JSThrowSyntaxError(const char* _pMessage);
void          JSThrowRangeError(const char* _pMessage);
void          JSThrowReferenceError(const char* _pMessage);

EJSRetVal     JS_Global_abstractRelationalComparison(RValue& result, RValue& left, RValue& right, bool leftFirst);
bool          IsNotCompatibleKind(int _left, int _right);
bool          JS_Global_abstractStrictEqualityComparison(RValue& left, RValue& right);
EJSRetVal     JS_Global_abstractEqualityComparison(RValue& result, RValue& left, RValue& right);

// ============================================================================
// Object subsystem (Javascript_Object.cpp)
// ============================================================================

void               JS_StandardBuiltInObjectConstructor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void               JS_StandardScriptRefConstructor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
EHasInstanceRetVal HasInstance(YYObjectBase* F, RValue* _V);
void               F_JSObjectConstructor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void               F_JSObjectConstructor_Internal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void               F_JSObjectCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
EJSRetValBool      JS_DefineOwnProperty_Internal(YYObjectBase* obj, const char* name, RValue* property_descriptor, bool should_throw);
EJSRetValBool      JS_DefineOwnProperty(YYObjectBase* obj, const char* name, RValue* property_descriptor, bool should_throw);
EJSRetValBool      JS_DefineOwnPropertyRV(YYObjectBase* obj, RValue* name, RValue* property_descriptor, bool should_throw);
void               JS_GetOwnProperty(YYObjectBase* obj, RValue* result, const char* p);
void               JS_DeleteProperty(YYObjectBase* obj, RValue* result, const char* p, bool _throw);
void               JS_DefaultGetOwnProperty(YYObjectBase* obj, RValue* result, const char* p);
void               JS_GetProperty(YYObjectBase* obj, RValue* result, const char* p);
bool               JS_HasProperty(YYObjectBase* obj, const char* P);
bool               JS_Object_Delete(YYObjectBase* O, const char* P, bool fThrow);
bool               JS_CanPut(YYObjectBase* O, const char* P);
void               JS_Object_Put(YYObjectBase* O, RValue* pValue, const char* P, bool fThrow);
void               F_JS_Object_Get(YYObjectBase* O, RValue* result, const char* P);
bool               F_JS_IsPrimitive(RValue& r);
EJSRetVal          F_JS_Object_DefaultValue(YYObjectBase* O, RValue& Result, int PreferredType);
void               F_JS_Object_prototype_toString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// ============================================================================
// Function subsystem (Javascript_Function.cpp)
// ============================================================================

const char* ObjectBaseToString(YYObjectBase* pBase);
CScriptRef* JS_SetupFunction(TObjectCall cppCall, int length, bool has_construct = false);

// ============================================================================
// Array subsystem (Javascript_Array.cpp)
// ============================================================================

void          F_JSNewArray_NoArguments(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSArrayCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          JS_Array_Put(YYObjectBase* obj, RValue* pValue, const char* p);
bool          SetArrayEntry(YYObjectBase* _pInnerArray, size_t _index, RValue* _pEntry);
bool          JSArrayGet(RValue* _pJSArray, RValue* _pIndex, RValue* _pRes);
bool          JSArrayPut(RValue* _pJSArray, RValue* _pIndex, RValue* _pRes);
void          F_JSNewArray(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_NewGMLArray(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// ============================================================================
// Arguments subsystem (Javascript_Arguments.cpp)
// ============================================================================

void CreateArgumentsObject(RValue& result, YYObjectBase* func, int argc, RValue* args, bool strict);
void JS_Argument_Get(YYObjectBase* obj, RValue* result, const char* p);
void JS_Argument_Put(YYObjectBase* obj, RValue* pValue, const char* p);

// ============================================================================
// Boolean, Error, Number, String, RegExp, JSON subsystems
// ============================================================================

void          F_JSBooleanCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          F_JSBooleanConstruct(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

void          NativeErrorCall(const char* _pName, YYObjectBase* pPrototype, RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
YYObjectBase* JS_CreateNativeErrorSetup(const char* pName, TObjectCall _constructor, YYObjectBase** ppPrototype, YYObjectBase* _proto);

void          JS_Number_Call(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void          JS_Number_Constructor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

void          JS_String(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg);
void          JS_String_GetOwnProperty(YYObjectBase* obj, RValue* result, const char* p);
bool          JS_isWhitespace(int codepoint);

void          JS_RegExp(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg);
void          JS_RegExp_prototype_exec(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg);

json_object*  EncodeObject(RValue* pValue);
void          json_parse_jsarray(json_object* _jobj, RValue& result);
void          json_parse(json_object* _jobj, RValue& result);
void          json_parse_to_object(json_object* _jobj, RValue& result);

// Formatting helper from g_dfmt.cpp
char*         g_dfmt(char* buf, double* d, int ndig, size_t bufsize);

// Peer GML / JSON utilities (owned by Function_Graphics.cpp / Function_File.cpp)
void          CreateArray(RValue* pRValue, int n_args, ...);
void          GetTextFromArg(const RValue* _arg, const int _len, char** _ppStr);
void          DSMapToJSON(int _map, char** _ppJsonStr);
int           JSONToDSMap(char* _jsonData, int _map);

#endif // __JAVASCRIPT_H__
