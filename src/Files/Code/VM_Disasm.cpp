// ============================================================================
// Files/Code/VM_Disasm.cpp
// ============================================================================

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/YYStrBuilder.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/VMBuffer.h"
#include "Files/Code/VM.h"


#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Variable.h"


// WAD string table & debug patch string globals
extern uint32* g_ppYYString;
extern uint8*  g_pWADBaseAddress;
extern char**  g_ppDebugPatchStrings;

// UTF-8 string helpers (Files/Base/Utils.cpp, extern "C")
extern "C"
{
    int     utf8_strlen(const char* _pStr);
    yywchar utf8_extract_char(const char** _ppStr);
    void    utf8_add_char(char** _ppDest, yywchar _ch);
}

// ----------------------------------------------------------------------------
// Operand parameter byte size table for disassembler (VM_Disasm.cpp:17)
// Note: eVMT_GMDebug_StringPatch (index 7) has size 0 here, whereas VM_Exec's
// g_paramSize has size 4.
// ----------------------------------------------------------------------------

int ParamSize(int _arg)
{
    static const int s_paramSize[16] =
    {
        8, // eVMT_Double
        4, // eVMT_Float
        4, // eVMT_Int
        8, // eVMT_Long
        4, // eVMT_Bool
        4, // eVMT_Variable
        4, // eVMT_String
        0, // eVMT_GMDebug_StringPatch
        0, // eVMT_Delete
        0, // eVMT_Undefined
        0,
        0,
        0,
        0,
        0,
        0, // eVMT_Error
    };
    return s_paramSize[_arg & 0xF];
}

// ----------------------------------------------------------------------------
// Instruction opcode to mnemonic string (VM_Disasm.cpp:44)
// ----------------------------------------------------------------------------

const char* Instruction2String(uint8 _ins)
{
    if (_ins == eVMI_BREAK)
    {
        return "break";
    }

    switch (_ins)
    {
    case eVMI_POPV:           return "popv";
    case eVMI_CONV:           return "conv";
    case eVMI_MUL:            return "mul";
    case eVMI_DIV:            return "div";
    case eVMI_REM:            return "rem";
    case eVMI_MOD:            return "mod";
    case eVMI_ADD:            return "add";
    case eVMI_SUB:            return "sub";
    case eVMI_AND:            return "and";
    case eVMI_OR:             return "or";
    case eVMI_XOR:            return "xor";
    case eVMI_NEG:            return "neg";
    case eVMI_NOT:            return "not";
    case eVMI_SHL:            return "shl";
    case eVMI_SHR:            return "shr";
    case eVMI_SET:            return "set";
    case eVMI_POP:            return "pop";
    case eVMI_PUSHV:          return "pushv";
    case eVMI_PUSH_IMMEDIATE: return "push.i";
    case eVMI_DUP:            return "dup";
    case eVMI_CALLV:
    case eVMI_CALL:           return "call";
    case eVMI_RET:            return "ret";
    case eVMI_EXIT:           return "exit";
    case eVMI_POPNULL:        return "popz";
    case eVMI_BRANCH:         return "b";
    case eVMI_BTRUE:          return "bt";
    case eVMI_BFALSE:         return "bf";
    case eVMI_PUSHENV:        return "pushenv";
    case eVMI_POPENV:         return "popenv";
    case eVMI_PUSH:           return "push";
    case eVMI_PUSH_LOCAL:     return "push.l";
    case eVMI_PUSH_GLOBAL:    return "push.g";
    case eVMI_PUSH_BUILTIN:   return "push.b";
    default:                  return "unknown";
    }
}

// ----------------------------------------------------------------------------
// VM operand type suffix string (VM_Disasm.cpp:96)
// ----------------------------------------------------------------------------

const char* Arg2String(int _arg)
{
    static const char* const s_argNames[16] =
    {
        ".d",  // eVMT_Double
        ".f",  // eVMT_Float
        ".i",  // eVMT_Int
        ".l",  // eVMT_Long
        ".b",  // eVMT_Bool
        ".v",  // eVMT_Variable
        ".s",  // eVMT_String
        ".ds", // eVMT_GMDebug_StringPatch
        ".~",  // eVMT_Delete
        ".u",  // eVMT_Undefined
        "",
        "",
        "",
        "",
        "",
        ".e",  // eVMT_Error
    };
    return s_argNames[_arg & 0xF];
}

// ----------------------------------------------------------------------------
// Local formatted string builder helper (VM_Disasm.cpp:118, sizeof == 12)
// ----------------------------------------------------------------------------

struct TmpStringBuilder
{
    YYStrBuilderYY sb;

    void  Output(const char* szOutput, ...);
    char* GetOutput() { return sb.answer(); }
};
YY_LAYOUT_ASSERT(sizeof(TmpStringBuilder) == 12, "TmpStringBuilder size mismatch");

void TmpStringBuilder::Output(const char* szOutput, ...)
{
    char buff[4096];
    va_list args;
    va_start(args, szOutput);
    vsnprintf(buff, sizeof(buff), szOutput, args);
    va_end(args);
    sb.Add(buff);
}

// ----------------------------------------------------------------------------
// VM::DisasmOne (VM.h:371 / VM_Disasm.cpp)
// ----------------------------------------------------------------------------

int VM::DisasmOne(const char* name, const uint8* _pCode, int _offs, IConsole& _output)
{
    const uint8* pInstr = _pCode + _offs;
    uint32       d      = *(const uint32*)pInstr;
    uint8        ins    = (uint8)(d >> 24);
    int          nextOffs = _offs + 4;

    if ((d & ((uint32)kParam << 24)) != 0)
    {
        nextOffs += ParamSize((d >> 16) & 0xF);
    }

    TmpStringBuilder sb;
    sb.Output("[%08x] %08x : ", (unsigned int)(uintptr_t)pInstr, _offs);

    int col = 11;
    const uint8* pByte = pInstr;
    for (int i = _offs; i < nextOffs; ++i)
    {
        sb.Output("%02x", *pByte++);
        col += 2;
    }

    while (col < 36)
    {
        sb.Output(" ");
        ++col;
    }

    const char* pMnemonic = Instruction2String(ins);
    sb.Output(pMnemonic);
    col += (int)strlen(pMnemonic);

    if ((ins & (kSingleArg | kBranchTarget)) == 0)
    {
        sb.Output(Arg2String((d >> 16) & 0xF));
        sb.Output(Arg2String((d >> 20) & 0xF));
        col += 4;
    }
    else if ((ins & (kSingleArg | kBranchTarget)) == kSingleArg)
    {
        sb.Output(Arg2String((d >> 16) & 0xF));
        col += 2;
    }

    while (col < 46)
    {
        sb.Output(" ");
        ++col;
    }

    const uint8* pParam = _pCode + _offs + 4;
    if ((d & ((uint32)kParam << 24)) != 0)
    {
        switch ((d >> 16) & 0xF)
        {
        case eVMT_Double:
            sb.Output("%f", *(const double*)pParam);
            break;

        case eVMT_Float:
            sb.Output("%f", (double)(*(const float*)pParam));
            break;

        case eVMT_Int:
        {
            int val = *(const int*)pParam;
            if ((ins == eVMI_CALL) && (val < 100000))
            {
                sb.Output("%s", the_functions[val].f_name);
            }
            else
            {
                sb.Output("%d", val);
            }
            break;
        }

        case eVMT_Long:
            sb.Output("%lld", *(const int64*)pParam);
            break;

        case eVMT_Bool:
            sb.Output((*(const int*)pParam == 1) ? "true" : "false");
            // Intentional fall-through matching original VC_Runner binary
            /* fall through */

        case eVMT_Variable:
        {
            int var = *(const int*)pParam;
            if ((var & kVAR_objind_embed) != 0)
            {
                int objInd = (int16)(d & 0xFFFF);
                if ((var & kVAR_objind_over) != 0)
                {
                    objInd += 100000;
                }
                String pVarName = Code_Variable_Find_Name(name, objInd, var & kVARIND_mask);
                sb.Output("$%s$", pVarName);
            }
            else
            {
                sb.Output("$unknown$");
            }
            break;
        }

        case eVMT_String:
        {
            uint32 strOffs = g_ppYYString[*(const int*)pParam];
            const uint8* pEntry = (strOffs != 0) ? (g_pWADBaseAddress + strOffs) : NULL;
            sb.Output("\"%s\"", (const char*)(pEntry + 4));
            break;
        }

        case eVMT_GMDebug_StringPatch:
            sb.Output("\"%s\"", g_ppDebugPatchStrings[*(const int*)pParam]);
            break;

        case eVMT_Error:
            sb.Output("%d", (int)(int16)(d & 0xFFFF));
            break;

        default:
            break;
        }
    }
    else if ((ins & kBranchTarget) != 0)
    {
        int branchTarget = _offs + (((int)(d << 9)) >> 7);
        sb.Output("0x%08x", branchTarget);
    }

    sb.Output("\n");
    _output.Output(sb.GetOutput());
    return nextOffs;
}

// ----------------------------------------------------------------------------
// VM::Disasm (VM.h:277)
// ----------------------------------------------------------------------------

void VM::Disasm(const char* _name, VMBuffer* pVMB, IConsole& _out)
{
    int          size  = pVMB->getTotalSize();
    const uint8* pCode = pVMB->getBuffer();
    int          offs  = 0;
    while (offs < size)
    {
        offs = VM::DisasmOne(_name, pCode, offs, _out);
    }
}

// ----------------------------------------------------------------------------
// VM::DebugInfo (VM.h:372)
// ----------------------------------------------------------------------------

VMDebugInfo* VM::DebugInfo(VMBuffer* _pDebugInfo, int _address)
{
    VMDebugInfo* pResult = NULL;
    if (_pDebugInfo != NULL)
    {
        int count = _pDebugInfo->getTotalSize() / (int)sizeof(VMDebugInfo);
        if (count > 0)
        {
            VMDebugInfo* pEntries = (VMDebugInfo*)_pDebugInfo->getBuffer();
            for (int i = 0; i < count; ++i)
            {
                if (pEntries[i]._address > _address)
                {
                    break;
                }
                pResult = &pEntries[i];
            }
        }
    }
    return pResult;
}

// ----------------------------------------------------------------------------
// VM::DebugLine (VM.h:373)
// ----------------------------------------------------------------------------

char* VM::DebugLine(VMDebugInfo* _pDebugInfo, const char* _pScript)
{
    static char buff[256];

    if (_pDebugInfo == NULL)
    {
        return "<unknown source line>";
    }

    int len  = utf8_strlen(_pScript);
    int offs = (_pDebugInfo->_offset <= len) ? _pDebugInfo->_offset : (len - 1);

    const char* pCurr      = _pScript;
    const char* pLineStart = _pScript;
    for (int i = 0; i < offs; ++i)
    {
        if (utf8_extract_char(&pCurr) == '\n')
        {
            pLineStart = pCurr;
        }
    }

    pCurr = pLineStart;
    char* pDest = buff;
    while ((*pCurr != '\n') && (pDest < &buff[255]))
    {
        yywchar ch = utf8_extract_char(&pCurr);
        utf8_add_char(&pDest, ch);
    }
    *pDest = '\0';
    return buff;
}

// ----------------------------------------------------------------------------
// VM::DebugLineNumber (VM.h:374)
// ----------------------------------------------------------------------------

int VM::DebugLineNumber(VMDebugInfo* _pDebugInfo, const char* _pScript, char** ppScriptName)
{
    if (_pDebugInfo == NULL)
    {
        return -1;
    }

    int len  = (int)strlen(_pScript);
    int offs = (_pDebugInfo->_offset <= len) ? _pDebugInfo->_offset : (len - 1);
    if (offs < 0)
    {
        return -1;
    }

    if (offs == 0)
    {
        return 1;
    }

    int         lineCount = 0;
    const char* pCurr     = _pScript + offs;
    for (;;)
    {
        const char* pTmp = pCurr;
        if (utf8_extract_char(&pTmp) == '\n')
        {
            if (strncmp(pCurr + 1, "#line ", 6) == 0)
            {
                break;
            }
            ++lineCount;
        }

        // Step backwards to previous UTF-8 codepoint lead byte
        do
        {
            --pCurr;
        }
        while (((signed char)*pCurr < 0) && (((unsigned char)*pCurr & 0xC0) != 0xC0));

        if (pCurr == _pScript)
        {
            return lineCount + 1;
        }
    }

    const char* pNameStart = pCurr + 7;
    const char* pScan      = pCurr + 6;
    do
    {
        ++pScan;
    }
    while (!isspace((unsigned char)*pScan));

    const char* pNum = pScan;
    while (isspace((unsigned char)*pNum))
    {
        ++pNum;
    }

    int lineNum = lineCount + (int)strtol(pNum, NULL, 10) - 1;
    if (ppScriptName != NULL)
    {
        size_t nameLen = (size_t)(pScan - pNameStart);
        char*  pName   = (char*)malloc(nameLen + 1);
        *ppScriptName  = pName;
        memcpy(pName, pNameStart, nameLen);
        pName[nameLen] = '\0';
    }
    return lineNum;
}
