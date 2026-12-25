// ============================================================================
// Files/LLVM/LLVM.cpp
// Default (VM-mode) LLVM / YYC bridge table definitions and InitLLVM entry.
// ============================================================================

#ifndef __YYLLVM__
#define __YYLLVM__
#endif

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"

YY_LAYOUT_ASSERT(sizeof(YYVAR)         == 8,  "YYVAR size mismatch");
YY_LAYOUT_ASSERT(sizeof(YYGMLFuncs)    == 8,  "YYGMLFuncs size mismatch");
YY_LAYOUT_ASSERT(sizeof(SYYStackTrace) == 12, "SYYStackTrace size mismatch");
YY_LAYOUT_ASSERT(sizeof(SLLVMVars)     == 36, "SLLVMVars size mismatch");

// ----------------------------------------------------------------------------
// Global YYC / LLVM runtime tables (default empty definitions for VM Runner)
// ----------------------------------------------------------------------------

SYYStackTrace* SYYStackTrace::s_pStart = NULL;

YYVAR*     g_Vars[1]     = { NULL };
YYVAR*     g_Funcs[1]    = { NULL };
YYGMLFuncs g_GMLFuncs[1] = { { NULL, NULL } };

// ----------------------------------------------------------------------------
// InitLLVM
// ----------------------------------------------------------------------------

void InitLLVM(SLLVMVars* _pVars)
{
    _pVars->pWad               = NULL;
    _pVars->nWadFileLength     = 0;
    _pVars->nGlobalVariables   = 0;
    _pVars->nInstanceVariables = 0;
    _pVars->nYYCode            = 0;
    _pVars->ppVars             = g_Vars;
    _pVars->ppFuncs            = g_Funcs;
    _pVars->pGMLFuncs          = g_GMLFuncs;
    _pVars->pYYStackTrace      = &SYYStackTrace::s_pStart;
}
