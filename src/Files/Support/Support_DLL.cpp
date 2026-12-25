// ============================================================================
// Files/Support/Support_DLL.cpp
// Dynamic external DLL / shared-library call dispatch for 0..4 mixed
// (double / string) arguments and 5..16 all-double arguments under both
// cdecl and stdcall calling conventions (on Linux i386, stdcall maps to the
// standard ABI matching the original ELF binary).
// ============================================================================

#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Code/Code_Main.h"
#include "Files/Support/Support_DLL.h"

// ============================================================================
// File-Scope Globals (Files/Support/Support_DLL.cpp:35, 227, 229)
// ============================================================================

bool                         ExtDisabled     = false;
cARRAY_CLASS<DLL_RFunction*> function_loaded;
int                          function_number = 0;

// On Windows, *_std dispatch uses __stdcall; on Linux i386, the original ELF
// uses the default cdecl ABI for both *_std and non-std dispatch paths.
#if defined(_WIN32) && !defined(__LINUX__)
#define YY_DLL_STDCALL __stdcall
#else
#define YY_DLL_STDCALL
#endif

// ============================================================================
// Helper macros for 5..16 double-only dispatch and 0..4 mixed dispatch
// ============================================================================

#define YY_CALL_REAL_BODY(CC) \
    if (ExtDisabled) \
        return; \
    DLL_RFunction* fn = function_loaded.Array[id]; \
    Result->kind = fn->resulttype; \
    if (fn->resulttype == ty_real) \
    { \
        double res = 0.0; \
        switch (fn->argnumb) \
        { \
            case 5: \
                res = ((double (CC *)(double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4]); \
                break; \
            case 6: \
                res = ((double (CC *)(double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5]); \
                break; \
            case 7: \
                res = ((double (CC *)(double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6]); \
                break; \
            case 8: \
                res = ((double (CC *)(double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7]); \
                break; \
            case 9: \
                res = ((double (CC *)(double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8]); \
                break; \
            case 10: \
                res = ((double (CC *)(double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9]); \
                break; \
            case 11: \
                res = ((double (CC *)(double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10]); \
                break; \
            case 12: \
                res = ((double (CC *)(double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11]); \
                break; \
            case 13: \
                res = ((double (CC *)(double, double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12]); \
                break; \
            case 14: \
                res = ((double (CC *)(double, double, double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12], r[13]); \
                break; \
            case 15: \
                res = ((double (CC *)(double, double, double, double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12], r[13], r[14]); \
                break; \
            case 16: \
                res = ((double (CC *)(double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12], r[13], r[14], r[15]); \
                break; \
            default: \
                return; \
        } \
        Result->val = res; \
    } \
    else \
    { \
        const char* res = NULL; \
        switch (fn->argnumb) \
        { \
            case 5: \
                res = ((const char* (CC *)(double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4]); \
                break; \
            case 6: \
                res = ((const char* (CC *)(double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5]); \
                break; \
            case 7: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6]); \
                break; \
            case 8: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7]); \
                break; \
            case 9: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8]); \
                break; \
            case 10: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9]); \
                break; \
            case 11: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10]); \
                break; \
            case 12: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11]); \
                break; \
            case 13: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12]); \
                break; \
            case 14: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12], r[13]); \
                break; \
            case 15: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12], r[13], r[14]); \
                break; \
            case 16: \
                res = ((const char* (CC *)(double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double))fn->function_addr)( \
                    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12], r[13], r[14], r[15]); \
                break; \
            default: \
                return; \
        } \
        if (res != NULL) \
            YYCreateString(Result, res); \
    }

#define YY_CASE_D(CODE, CC, SIG, ARGS) \
    case CODE: \
        Result->val = ((double (CC *)SIG)fn->function_addr)ARGS; \
        break;

#define YY_CASE_S(CODE, CC, SIG, ARGS) \
    case CODE: \
    { \
        const char* res = ((const char* (CC *)SIG)fn->function_addr)ARGS; \
        if (res != NULL) \
            YYCreateString(Result, res); \
        break; \
    }

#define YY_CALL_NORMAL_BODY(CC) \
    if (ExtDisabled) \
        return; \
    DLL_RFunction* fn = function_loaded.Get(id); \
    int code = (fn->resulttype == ty_real) ? 1 : 2; \
    if (fn->argnumb >= 1) code += (fn->argtype[0] == ty_real) ? 10    : 20; \
    if (fn->argnumb >= 2) code += (fn->argtype[1] == ty_real) ? 100   : 200; \
    if (fn->argnumb >= 3) code += (fn->argtype[2] == ty_real) ? 1000  : 2000; \
    if (fn->argnumb >= 4) code += (fn->argtype[3] == ty_real) ? 10000 : 20000; \
    Result->kind = fn->resulttype; \
    switch (code) \
    { \
        /* 0 arguments */ \
        YY_CASE_D(    1, CC, (),                                               ()) \
        YY_CASE_S(    2, CC, (),                                               ()) \
        /* 1 argument */ \
        YY_CASE_D(   11, CC, (double),                                         (r[0])) \
        YY_CASE_S(   12, CC, (double),                                         (r[0])) \
        YY_CASE_D(   21, CC, (const char*),                                    (s[0])) \
        YY_CASE_S(   22, CC, (const char*),                                    (s[0])) \
        /* 2 arguments */ \
        YY_CASE_D(  111, CC, (double, double),                                 (r[0], r[1])) \
        YY_CASE_S(  112, CC, (double, double),                                 (r[0], r[1])) \
        YY_CASE_D(  121, CC, (const char*, double),                            (s[0], r[1])) \
        YY_CASE_S(  122, CC, (const char*, double),                            (s[0], r[1])) \
        YY_CASE_D(  211, CC, (double, const char*),                            (r[0], s[1])) \
        YY_CASE_S(  212, CC, (double, const char*),                            (r[0], s[1])) \
        YY_CASE_D(  221, CC, (const char*, const char*),                       (s[0], s[1])) \
        YY_CASE_S(  222, CC, (const char*, const char*),                       (s[0], s[1])) \
        /* 3 arguments */ \
        YY_CASE_D( 1111, CC, (double, double, double),                         (r[0], r[1], r[2])) \
        YY_CASE_S( 1112, CC, (double, double, double),                         (r[0], r[1], r[2])) \
        YY_CASE_D( 1121, CC, (const char*, double, double),                    (s[0], r[1], r[2])) \
        YY_CASE_S( 1122, CC, (const char*, double, double),                    (s[0], r[1], r[2])) \
        YY_CASE_D( 1211, CC, (double, const char*, double),                    (r[0], s[1], r[2])) \
        YY_CASE_S( 1212, CC, (double, const char*, double),                    (r[0], s[1], r[2])) \
        YY_CASE_D( 1221, CC, (const char*, const char*, double),               (s[0], s[1], r[2])) \
        YY_CASE_S( 1222, CC, (const char*, const char*, double),               (s[0], s[1], r[2])) \
        YY_CASE_D( 2111, CC, (double, double, const char*),                    (r[0], r[1], s[2])) \
        YY_CASE_S( 2112, CC, (double, double, const char*),                    (r[0], r[1], s[2])) \
        YY_CASE_D( 2121, CC, (const char*, double, const char*),               (s[0], r[1], s[2])) \
        YY_CASE_S( 2122, CC, (const char*, double, const char*),               (s[0], r[1], s[2])) \
        YY_CASE_D( 2211, CC, (double, const char*, const char*),               (r[0], s[1], s[2])) \
        YY_CASE_S( 2212, CC, (double, const char*, const char*),               (r[0], s[1], s[2])) \
        YY_CASE_D( 2221, CC, (const char*, const char*, const char*),          (s[0], s[1], s[2])) \
        YY_CASE_S( 2222, CC, (const char*, const char*, const char*),          (s[0], s[1], s[2])) \
        /* 4 arguments */ \
        YY_CASE_D(11111, CC, (double, double, double, double),                 (r[0], r[1], r[2], r[3])) \
        YY_CASE_S(11112, CC, (double, double, double, double),                 (r[0], r[1], r[2], r[3])) \
        YY_CASE_D(11121, CC, (const char*, double, double, double),            (s[0], r[1], r[2], r[3])) \
        YY_CASE_S(11122, CC, (const char*, double, double, double),            (s[0], r[1], r[2], r[3])) \
        YY_CASE_D(11211, CC, (double, const char*, double, double),            (r[0], s[1], r[2], r[3])) \
        YY_CASE_S(11212, CC, (double, const char*, double, double),            (r[0], s[1], r[2], r[3])) \
        YY_CASE_D(11221, CC, (const char*, const char*, double, double),       (s[0], s[1], r[2], r[3])) \
        YY_CASE_S(11222, CC, (const char*, const char*, double, double),       (s[0], s[1], r[2], r[3])) \
        YY_CASE_D(12111, CC, (double, double, const char*, double),            (r[0], r[1], s[2], r[3])) \
        YY_CASE_S(12112, CC, (double, double, const char*, double),            (r[0], r[1], s[2], r[3])) \
        YY_CASE_D(12121, CC, (const char*, double, const char*, double),       (s[0], r[1], s[2], r[3])) \
        YY_CASE_S(12122, CC, (const char*, double, const char*, double),       (s[0], r[1], s[2], r[3])) \
        YY_CASE_D(12211, CC, (double, const char*, const char*, double),       (r[0], s[1], s[2], r[3])) \
        YY_CASE_S(12212, CC, (double, const char*, const char*, double),       (r[0], s[1], s[2], r[3])) \
        YY_CASE_D(12221, CC, (const char*, const char*, const char*, double),  (s[0], s[1], s[2], r[3])) \
        YY_CASE_S(12222, CC, (const char*, const char*, const char*, double),  (s[0], s[1], s[2], r[3])) \
        YY_CASE_D(21111, CC, (double, double, double, const char*),            (r[0], r[1], r[2], s[3])) \
        YY_CASE_S(21112, CC, (double, double, double, const char*),            (r[0], r[1], r[2], s[3])) \
        YY_CASE_D(21121, CC, (const char*, double, double, const char*),       (s[0], r[1], r[2], s[3])) \
        YY_CASE_S(21122, CC, (const char*, double, double, const char*),       (s[0], r[1], r[2], s[3])) \
        YY_CASE_D(21211, CC, (double, const char*, double, const char*),       (r[0], s[1], r[2], s[3])) \
        YY_CASE_S(21212, CC, (double, const char*, double, const char*),       (r[0], s[1], r[2], s[3])) \
        YY_CASE_D(21221, CC, (const char*, const char*, double, const char*),  (s[0], s[1], r[2], s[3])) \
        YY_CASE_S(21222, CC, (const char*, const char*, double, const char*),  (s[0], s[1], r[2], s[3])) \
        YY_CASE_D(22111, CC, (double, double, const char*, const char*),       (r[0], r[1], s[2], s[3])) \
        YY_CASE_S(22112, CC, (double, double, const char*, const char*),       (r[0], r[1], s[2], s[3])) \
        YY_CASE_D(22121, CC, (const char*, double, const char*, const char*),  (s[0], r[1], s[2], s[3])) \
        YY_CASE_S(22122, CC, (const char*, double, const char*, const char*),  (s[0], r[1], s[2], s[3])) \
        YY_CASE_D(22211, CC, (double, const char*, const char*, const char*),  (r[0], s[1], s[2], s[3])) \
        YY_CASE_S(22212, CC, (double, const char*, const char*, const char*),  (r[0], s[1], s[2], s[3])) \
        YY_CASE_D(22221, CC, (const char*, const char*, const char*, const char*), (s[0], s[1], s[2], s[3])) \
        YY_CASE_S(22222, CC, (const char*, const char*, const char*, const char*), (s[0], s[1], s[2], s[3])) \
        default: \
            break; \
    }

// ============================================================================
// Call_Real_std (0x0066e660)
// ============================================================================

void Call_Real_std(int id, double* r, RValue* Result)
{
    YY_CALL_REAL_BODY(YY_DLL_STDCALL)
}

// ============================================================================
// Call_Normal_std (0x0066f2f0)
// ============================================================================

void Call_Normal_std(int id, double* r, String* s, RValue* Result)
{
    YY_CALL_NORMAL_BODY(YY_DLL_STDCALL)
}

// ============================================================================
// Call_Real (0x0066fda0)
// ============================================================================

void Call_Real(int id, double* r, RValue* Result)
{
    YY_CALL_REAL_BODY()
}

// ============================================================================
// Call_Normal (0x00670a30)
// ============================================================================

void Call_Normal(int id, double* r, String* s, RValue* Result)
{
    YY_CALL_NORMAL_BODY()
}

// ============================================================================
// DLL_Call (0x006714e0)
// ============================================================================

void DLL_Call(int id, int anumb, RValue* arg, RValue* Result)
{
    Result->kind = VALUE_REAL;
    Result->val  = 0.0;

    if ((id < 0) || (id >= function_number))
        return;

    DLL_RFunction* fn = function_loaded.Array[id];
    if ((fn->argnumb != anumb) || (fn->dll_handle == NULL))
        return;

    double r[17];
    String s[17];
    memset(r, 0, sizeof(r));
    memset(s, 0, sizeof(s));

    for (int i = 0; i < anumb; ++i)
    {
        unsigned int k = (unsigned int)(arg[i].kind & MASK_KIND_RVALUE);
        if ((k == VALUE_REAL) || (k == VALUE_STRING) || (k == VALUE_OBJECT) ||
            (k == VALUE_INT32) || (k == VALUE_INT64) || (k == VALUE_BOOL))
        {
            r[i] = YYGetReal(arg, i);
        }
        else
        {
            r[i] = 0.0;
        }
    }

    for (int i = 0; i < anumb; ++i)
    {
        if (arg[i].kind == VALUE_PTR)
        {
            s[i] = (const char*)arg[i].ptr;
        }
        else if (((arg[i].kind & MASK_KIND_RVALUE) == VALUE_STRING) && (arg[i].pRefString != NULL))
        {
            s[i] = arg[i].pRefString->get();
        }
        else
        {
            s[i] = NULL;
        }
    }

    if (function_loaded.Array[id]->calltype == dll_stdcall)
    {
        if (anumb < 5)
            Call_Normal_std(id, r, s, Result);
        else
            Call_Real_std(id, r, Result);
    }
    else
    {
        if (anumb < 5)
            Call_Normal(id, r, s, Result);
        else
            Call_Real(id, r, Result);
    }
}

// ============================================================================
// DLL_Free_All (0x00671710)
// ============================================================================

void DLL_Free_All()
{
    for (int i = 0; i < function_number; ++i)
    {
        if (function_loaded.Array[i]->dll_handle != NULL)
        {
            DLL_Free(function_loaded.Array[i]->dll_name);
        }
    }
}

// ============================================================================
// FINALIZATION_Support_DLL (0x00671750)
// ============================================================================

void FINALIZATION_Support_DLL()
{
    DLL_Free_All();
}
