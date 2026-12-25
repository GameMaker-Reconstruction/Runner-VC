#ifndef __VM_H__
#define __VM_H__

// ============================================================================
// Files/Code/VM.h
// Defines GML Bytecode Virtual Machine instruction opcodes, operand types,
// condition codes, execution frame structures (VMExec, VMCall, VMTry),
// debug metadata structures (VMDebugInfo, VMBreakpoint), TErrStreamConsole,
// the VM compiler/executor/debugger class, and VM dispatch globals.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Code/VMBuffer.h"

// Forward declarations for peer and later-layer types
class  YYObjectBase;
class  CInstance;
class  CCode;
class  CScript;
class  Buffer_Standard;
struct RValue;
struct RToken;
struct VMLabel;

// ============================================================================
// Instruction & variable operand bitmask constants (Files/Code/VM.h:21-30)
// ============================================================================

const int kSingleArg            = 128;         // 0x80
const int kParam                = 64;          // 0x40
const int kBranchTarget         = 32;          // 0x20

const int kVAR_not_array        = (int)0x80000000U; // -2147483648
const int kVAR_objind_over      = 0x40000000;       // 1073741824
const int kVAR_objind_embed     = 0x20000000;       // 536870912
const int kVAR_not_configurable = 0x10000000;       // 268435456
const int kVARIND_mask          = 0x0FFFFFFF;       // 268435455

// ============================================================================
// Base VM opcode index (low 5 bits of instruction byte, Files/Code/VM.h:35)
// ============================================================================

enum eVM_InstructionBase
{
    eVMB_Push           = 0,
    eVMB_Push_Local     = 1,
    eVMB_Push_Global    = 2,
    eVMB_Push_Builtin   = 3,
    eVMB_Push_Immediate = 4,
    eVMB_Pop            = 5,
    eVMB_Dup            = 6,
    eVMB_Conv           = 7,
    eVMB_Mul            = 8,
    eVMB_Div            = 9,
    eVMB_Rem            = 10,
    eVMB_Mod            = 11,
    eVMB_Add            = 12,
    eVMB_Sub            = 13,
    eVMB_And            = 14,
    eVMB_Or             = 15,
    eVMB_Xor            = 16,
    eVMB_Neg            = 17,
    eVMB_Not            = 18,
    eVMB_Shl            = 19,
    eVMB_Shr            = 20,
    eVMB_Set            = 21,
    eVMB_Branch         = 22,
    eVMB_Btrue          = 23,
    eVMB_Bfalse         = 24,
    eVMB_Call           = 25,
    eVMB_Pushenv        = 26,
    eVMB_Popenv         = 27,
    eVMB_Ret            = 28,
    eVMB_Exit           = 29,
    eVMB_Popnull        = 30,
    eVMB_LastOne        = 32,
};

// ============================================================================
// Encoded VM instruction byte (base opcode | kSingleArg | kParam | kBranchTarget)
// (Files/Code/VM.h:73)
// ============================================================================

enum eVM_Instruction
{
    eVMI_PUSH           = 192,
    eVMI_PUSHV          = 128,
    eVMI_PUSH_LOCAL     = 193,
    eVMI_PUSH_GLOBAL    = 194,
    eVMI_PUSH_BUILTIN   = 195,
    eVMI_PUSH_IMMEDIATE = 132,
    eVMI_POP            = 69,
    eVMI_POPV           = 5,
    eVMI_DUP            = 134,
    eVMI_CONV           = 7,
    eVMI_MUL            = 8,
    eVMI_DIV            = 9,
    eVMI_REM            = 10,
    eVMI_MOD            = 11,
    eVMI_ADD            = 12,
    eVMI_SUB            = 13,
    eVMI_AND            = 14,
    eVMI_OR             = 15,
    eVMI_XOR            = 16,
    eVMI_NEG            = 17,
    eVMI_NOT            = 18,
    eVMI_SHL            = 19,
    eVMI_SHR            = 20,
    eVMI_SET            = 21,
    eVMI_BRANCH         = 182,
    eVMI_BTRUE          = 183,
    eVMI_BFALSE         = 184,
    eVMI_CALL           = 217,
    eVMI_CALLV          = 153,
    eVMI_PUSHENV        = 186,
    eVMI_POPENV         = 187,
    eVMI_RET            = 156,
    eVMI_EXIT           = 157,
    eVMI_POPNULL        = 158,
    eVMI_BREAK          = 255,
};

// ============================================================================
// Comparison / Set condition codes (Files/Code/VM.h:122)
// ============================================================================

enum eVM_ConditionCode
{
    eVMCC_NONE       = 0,
    eVMCC_LT         = 1,
    eVMCC_LE         = 2,
    eVMCC_EQ         = 3,
    eVMCC_NE         = 4,
    eVMCC_GE         = 5,
    eVMCC_GT         = 6,
    eVMCC_JS_LT      = 7,
    eVMCC_JS_GT      = 8,
    eVMCC_JS_LE      = 9,
    eVMCC_JS_GE      = 10,
    eVMCC_JS_IN      = 11,
    eVMCC_JS_EQ      = 12,
    eVMCC_JS_NE      = 13,
    eVMCC_JS_TYPE_EQ = 14,
    eVMCC_JS_TYPE_NE = 15,
};

// ============================================================================
// VM operand / stack value types (Files/Code/VM.h:142)
// ============================================================================

enum eVM_Type
{
    eVMT_Error               = 15,
    eVMT_Double              = 0,
    eVMT_Float               = 1,
    eVMT_Int                 = 2,
    eVMT_Long                = 3,
    eVMT_Bool                = 4,
    eVMT_Variable            = 5,
    eVMT_String              = 6,
    eVMT_GMDebug_StringPatch = 7,
    eVMT_Delete              = 8,
    eVMT_Undefined           = 9,
    eVMT_PtrType             = 2,
};

// ============================================================================
// Branch encoding type (Files/Code/VM.h:174)
// ============================================================================

enum eVM_BranchType
{
    eVMBT_Short    = 0,
    eVMBT_Long     = 1,
    eVMBT_Gigantic = 2,
    eVMBT_Absolute = 3,
};

// ============================================================================
// VMDebugInfo (Files/Code/VM.h:198, sizeof == 8 / 0x08)
// ============================================================================

struct VMDebugInfo
{
    /* +0x0000 */ int _address;
    /* +0x0004 */ int _offset;
};

YY_LAYOUT_ASSERT(sizeof(VMDebugInfo) == 8, "VMDebugInfo size mismatch");
YY_LAYOUT_ASSERT(offsetof(VMDebugInfo, _address) == 0x00, "VMDebugInfo::_address offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMDebugInfo, _offset) == 0x04, "VMDebugInfo::_offset offset mismatch");

// ============================================================================
// VMBreakpoint (Files/Code/VM.h:205, sizeof == 16 / 0x10)
// ============================================================================

struct VMBreakpoint
{
    /* +0x0000 */ unsigned int  Instruction;
    /* +0x0004 */ unsigned int* pVMAddress;
    /* +0x0008 */ uint32        vmBufSize;
    /* +0x000c */ uint8*        vmBufCondition;
};

YY_LAYOUT_ASSERT(sizeof(VMBreakpoint) == 16, "VMBreakpoint size mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBreakpoint, Instruction) == 0x00, "VMBreakpoint::Instruction offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBreakpoint, pVMAddress) == 0x04, "VMBreakpoint::pVMAddress offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBreakpoint, vmBufSize) == 0x08, "VMBreakpoint::vmBufSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBreakpoint, vmBufCondition) == 0x0c, "VMBreakpoint::vmBufCondition offset mismatch");

// ============================================================================
// VMExec (Files/Code/VM.h:213, sizeof == 96 / 0x60)
// Active execution context for a VM invocation.
// ============================================================================

struct VMExec
{
    /* +0x0000 */ VMExec*       pPrev;
    /* +0x0004 */ VMExec*       pNext;
    /* +0x0008 */ uint8*        pStack;
    /* +0x000c */ int           localCount;
    /* +0x0010 */ YYObjectBase* pLocals;
    /* +0x0014 */ YYObjectBase* pSelf;
    /* +0x0018 */ YYObjectBase* pOther;
    /* +0x001c */ RValue*       pArgs;
    /* +0x0020 */ int           argumentCount;
    /* +0x0024 */ const uint8*  pCode;
    /* +0x0028 */ uint8*        pBP;
    /* +0x002c */ VMBuffer*     pBuffer;
    /* +0x0030 */ int           line;
    /* +0x0034 */ const char*   pName;
    /* +0x0038 */ VMBuffer*     pDebugInfo;
    /* +0x003c */ const char*   pScript;
    /* +0x0040 */ int           stackSize;
    /* +0x0044 */ int           offs;
    /* +0x0048 */ int           boffs;
    /* +0x004c */ int           retCount;
    /* +0x0050 */ int           bufferSize;
    /* +0x0054 */ int           prevoffs;
    /* +0x0058 */ void**        buff;
    /* +0x005c */ int*          jt;
};

YY_LAYOUT_ASSERT(sizeof(VMExec) == 96, "VMExec size mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pPrev) == 0x00, "VMExec::pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pStack) == 0x08, "VMExec::pStack offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pLocals) == 0x10, "VMExec::pLocals offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pSelf) == 0x14, "VMExec::pSelf offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pOther) == 0x18, "VMExec::pOther offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pArgs) == 0x1c, "VMExec::pArgs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, argumentCount) == 0x20, "VMExec::argumentCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pCode) == 0x24, "VMExec::pCode offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pBP) == 0x28, "VMExec::pBP offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pBuffer) == 0x2c, "VMExec::pBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, line) == 0x30, "VMExec::line offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pName) == 0x34, "VMExec::pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pDebugInfo) == 0x38, "VMExec::pDebugInfo offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, pScript) == 0x3c, "VMExec::pScript offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, stackSize) == 0x40, "VMExec::stackSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, offs) == 0x44, "VMExec::offs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, boffs) == 0x48, "VMExec::boffs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, retCount) == 0x4c, "VMExec::retCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, bufferSize) == 0x50, "VMExec::bufferSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, prevoffs) == 0x54, "VMExec::prevoffs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, buff) == 0x58, "VMExec::buff offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMExec, jt) == 0x5c, "VMExec::jt offset mismatch");

// ============================================================================
// VM (Files/Code/VM.h:246, sizeof == 36 / 0x24)
// GML bytecode compiler instance state plus static disassembler, executor,
// breakpoint manager, and remote debugger inspection interface.
// ============================================================================

class VM
{
private:
    /* +0x0000 */ VMWriteBuffer* m_pVMB;
    /* +0x0004 */ VMWriteBuffer* m_pDebugInfo;
    /* +0x0008 */ VMDebugInfo*   m_pCurrDebugEntry;
    /* +0x000c */ eVM_Type*      m_pTypeStack;
    /* +0x0010 */ int            m_sp;
    /* +0x0014 */ int            m_stackSize;
    /* +0x0018 */ int            m_maxSp;
    /* +0x001c */ VMLabel*       m_pLoop;
    /* +0x0020 */ VMLabel*       m_pLoopEnd;

public:
    static const int VM_EXEC_SET_SCOPE_HEAD = 1;

    VM();
    ~VM();

    void     Begin(int _numLocals, int _numArgs);
    void     End(VMBuffer** _ppVM, VMBuffer** _ppDebugInfo);
    int      getMaxStackSize() const { return m_maxSp; }

    VMLabel* DefineLabel(const char* _pName);
    void     MarkLabel(VMLabel* _pLabel);

    void     CompilePrimaryExpression(RToken* _pToken);
    void     CompileProgram(RToken* _pToken);

    static void          Disasm(const char* _name, VMBuffer* pVMB, IConsole& _out);
    static void          Exec(CCode* _pCCode, YYObjectBase* _pSelf, YYObjectBase* _pOther, RValue* _pVal, YYObjectBase* _pLocals = NULL, int _argc = 0, RValue* _pArgs = NULL, int flags = 0, YYObjectBase* argumentsObject = NULL);
    static void          ExecRelease(VMExec& exec, RValue* _pVal);
    static void          ExecDebug(VMExec& exec, RValue* _pVal, bool freeLocals);

    static void          SetBreakpoint(unsigned int* _pAddress, uint32 _vmBufSize, uint8* _vmBuffer);
    static void          ClearBreakpoint(unsigned int* _pAddress);
    static VMBreakpoint* GetBreakpoint(unsigned int* _pAddress);
    static void          ResetBreakpoints();
    static void          WriteBreakpointsToMemory();
    static void          ClearBreakpointsFromMemory();

    static void          GetLocalVariables(Buffer_Standard* _pBuffer, YYObjectBase* pLocalObject, bool _bGetData, int offset = 0);
    static void          GetInstanceVariables(Buffer_Standard* _pBuffer, YYObjectBase* O, bool _bGetData, int offset = 0, int num_vars = -1);
    static void          GetObjectBaseVariables(Buffer_Standard* _pBuffer, YYObjectBase* O, bool _bGetData);
    static void          GetGlobalVariables(Buffer_Standard* _pBuffer, bool _bGetData);
    static void          GetRuntimeState(Buffer_Standard* _pBuffer, int _flags);
    static void          GetRuntimeStateRealtime(Buffer_Standard* _pBuffer, int _flags);
    static void          WriteRenderStates(Buffer_Standard* _pBuffer, bool _bWrite);
    static void          WriteCallStack(Buffer_Standard* _pBuffer, VMExec* pVMExec, bool _bWriteCallStack);
    static void          WriteInstanceBuiltInVariables(Buffer_Standard* _pBuffer, CInstance* _pInst);

    static void          GetStructureCounts(Buffer_Standard* _pBuffer);
    static void          GetAllInstanceIDs(Buffer_Standard* _pBuffer, bool _bGetInstanceIds);
    static void          WriteRValueToBuffer(RValue* pValue, Buffer_Standard* _pBuffer);

    static int           WriteDSSizeCount(Buffer_Standard* _pBuffer, int dsSize, int& startIndex);
    static void          GetDSList(Buffer_Standard* _pBuffer, int index, int startIndex);
    static void          GetDSMap(Buffer_Standard* _pBuffer, int index, int startIndex);
    static void          GetDSStack(Buffer_Standard* _pBuffer, int index, int startIndex);
    static void          GetDSQueue(Buffer_Standard* _pBuffer, int index, int startIndex);
    static void          GetDSPriority(Buffer_Standard* _pBuffer, int index, int startIndex);
    static void          GetDSGrid(Buffer_Standard* _pBuffer, int index, int startIndex);

    static bool          PokeDSList(int dsIndex, int dsPos, RValue& rval);
    static bool          PokeDSMap(int dsIndex, int dsPos, RValue& rval);
    static bool          PokeDSStack(int dsIndex, int dsPos, RValue& rval);
    static bool          PokeDSQueue(int dsIndex, int dsPos, RValue& rval);
    static bool          PokeDSPriority(int dsIndex, int dsPos, RValue& rval);
    static bool          PokeDSGrid(int dsIndex, int xpos, int ypos, RValue& rval);

    static void          Quit();
    static void          Init();

    void                 EmitBreak(unsigned short _break);
    void                 Emit(eVM_Instruction _ins, eVM_Type _t1, ...);
    void                 Emit(eVM_Instruction _ins, eVM_Type _t1, eVM_Type _t2, ...);
    void                 Emit(eVM_Instruction _ins, eVM_Type _t1, eVM_Type _t2, eVM_ConditionCode _cc);
    void                 EmitI(eVM_Instruction _ins, eVM_Type _t1, ...);
    void                 EmitI(eVM_Instruction _ins, eVM_Type _t1, eVM_Type _t2, ...);
    void                 Emit(eVM_Instruction _ins, eVM_BranchType _bt, VMLabel* _pLabel);
    void                 EmitDebugInfo(RToken* _pToken);

    void                 CompileExpression(RToken* _pToken);
    void                 CompileBlock(RToken* _pToken);
    void                 CompileStatement(RToken* _pToken);
    void                 CompileGlobalVar(RToken* _pToken);
    void                 CompileIf(RToken* _pToken);
    void                 CompileConstant(RToken* _pToken);
    void                 CompileBinary(RToken* _pToken);
    void                 CompileUnary(RToken* _pToken);
    void                 CompileFunction(RToken* _pToken);
    void                 CompileVariable(RToken* _pToken);

    void                 CompileAssign(RToken* _pToken);
    void                 CompileRepeat(RToken* _pToken);
    void                 CompileWhile(RToken* _pToken);
    void                 CompileDo(RToken* _pToken);
    void                 CompileFor(RToken* _pToken);
    void                 CompileWith(RToken* _pToken);
    void                 CompileSwitch(RToken* _pToken);
    void                 CompileBreak(RToken* _pToken);
    void                 CompileContinue(RToken* _pToken);
    void                 CompileExit(RToken* _pToken);
    void                 CompileReturn(RToken* _pToken);
    void                 CompilePop(RToken* _pToken, eVM_Type _t);

    void                 BinaryTypeCoercion(RToken* _pToken, int _op);
    void                 PatchLabel(VMLabel* _pLabel);

    void                 Push(eVM_Type _t);
    eVM_Type             Pop();
    eVM_Type             Peek(int _offset);

    static int           DisasmOne(const char* name, const uint8* _pCode, int _offs, IConsole& _output);
    static VMDebugInfo*  DebugInfo(VMBuffer* _pDebugInfo, int _address);
    static char*         DebugLine(VMDebugInfo* _pDebugInfo, const char* _pScript);
    static int           DebugLineNumber(VMDebugInfo* _pDebugInfo, const char* _pScript, char** ppScriptName = NULL);

    static VMBreakpoint  m_breakpoints[256];

    friend struct _VMLayoutCheck;
};

struct _VMLayoutCheck
{
    YY_LAYOUT_ASSERT(sizeof(VM) == 36, "VM size mismatch");
    YY_LAYOUT_ASSERT(offsetof(VM, m_pVMB) == 0x00, "VM::m_pVMB offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(VM, m_pDebugInfo) == 0x04, "VM::m_pDebugInfo offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(VM, m_pCurrDebugEntry) == 0x08, "VM::m_pCurrDebugEntry offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(VM, m_pTypeStack) == 0x0c, "VM::m_pTypeStack offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(VM, m_sp) == 0x10, "VM::m_sp offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(VM, m_stackSize) == 0x14, "VM::m_stackSize offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(VM, m_maxSp) == 0x18, "VM::m_maxSp offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(VM, m_pLoop) == 0x1c, "VM::m_pLoop offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(VM, m_pLoopEnd) == 0x20, "VM::m_pLoopEnd offset mismatch");
};

// ============================================================================
// TErrStreamConsole (Files/Code/VM.h:381, sizeof == 12 / 0x0c)
// Buffered IConsole sink used to format VM runtime error messages.
// ============================================================================

class TErrStreamConsole : public IConsole
{
protected:
    /* +0x0004 */ unsigned int m_outputBufferSize;
    /* +0x0008 */ char*        m_outputBuffer;

public:
    const char* GetOutputBuffer() { return m_outputBuffer; }

    TErrStreamConsole();

    virtual ~TErrStreamConsole()
    {
        if (m_outputBuffer != NULL)
        {
            MemoryManager::Free(m_outputBuffer);
            m_outputBuffer = NULL;
        }
    }

    virtual bool Create(const wchar_t* szTitle, bool bNoClose = true)
    {
        (void)szTitle;
        (void)bNoClose;
        return true;
    }

    virtual void Output(const char* szOutput, ...);

    friend struct _TErrStreamConsoleLayoutCheck;
};

struct _TErrStreamConsoleLayoutCheck
{
    YY_LAYOUT_ASSERT(sizeof(TErrStreamConsole) == 12, "TErrStreamConsole size mismatch");
    YY_LAYOUT_ASSERT(offsetof(TErrStreamConsole, m_outputBufferSize) == 0x04, "TErrStreamConsole::m_outputBufferSize offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(TErrStreamConsole, m_outputBuffer) == 0x08, "TErrStreamConsole::m_outputBuffer offset mismatch");
};

// ============================================================================
// VMTry (Files/Code/VM.h:397, sizeof == 12 / 0x0c)
// ============================================================================

struct VMTry
{
    /* +0x0000 */ VMTry* pPrev;
    /* +0x0004 */ int    offsCatch;
    /* +0x0008 */ int    offsFinally;
};

YY_LAYOUT_ASSERT(sizeof(VMTry) == 12, "VMTry size mismatch");
YY_LAYOUT_ASSERT(offsetof(VMTry, pPrev) == 0x00, "VMTry::pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMTry, offsCatch) == 0x04, "VMTry::offsCatch offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMTry, offsFinally) == 0x08, "VMTry::offsFinally offset mismatch");

// ============================================================================
// VMCall (Files/Code/VM.h:405, sizeof == 60 / 0x3c)
// Saved script call frame stored on the VM stack.
// ============================================================================

struct VMCall
{
    /* +0x0000 */ int           offs;
    /* +0x0004 */ int           line;
    /* +0x0008 */ int           argumentCount;
    /* +0x000c */ int           pBP;
    /* +0x0010 */ YYObjectBase* pSelf;
    /* +0x0014 */ YYObjectBase* pOther;
    /* +0x0018 */ VMBuffer*     pBuffer;
    /* +0x001c */ VMBuffer*     pDebugInfo;
    /* +0x0020 */ const char*   pScript;
    /* +0x0024 */ const char*   pName;
    /* +0x0028 */ VMTry*        pTry;
    /* +0x002c */ int           localCount;
    /* +0x0030 */ YYObjectBase* pLocals;
    /* +0x0034 */ YYObjectBase* pScopeHead;
    /* +0x0038 */ int           args;
};

YY_LAYOUT_ASSERT(sizeof(VMCall) == 60, "VMCall size mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, offs) == 0x00, "VMCall::offs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, line) == 0x04, "VMCall::line offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, argumentCount) == 0x08, "VMCall::argumentCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pBP) == 0x0c, "VMCall::pBP offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pSelf) == 0x10, "VMCall::pSelf offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pOther) == 0x14, "VMCall::pOther offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pBuffer) == 0x18, "VMCall::pBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pDebugInfo) == 0x1c, "VMCall::pDebugInfo offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pScript) == 0x20, "VMCall::pScript offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pName) == 0x24, "VMCall::pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pTry) == 0x28, "VMCall::pTry offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, localCount) == 0x2c, "VMCall::localCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pLocals) == 0x30, "VMCall::pLocals offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, pScopeHead) == 0x34, "VMCall::pScopeHead offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMCall, args) == 0x38, "VMCall::args offset mismatch");

// ============================================================================
// VM instruction dispatch function pointer & extern declarations
// ============================================================================

typedef uint8* (*PFUNC_DoInstruction)(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);

extern int                 g_paramSize[16];
extern PFUNC_DoInstruction g_instructions[eVMB_LastOne];

extern VMExec*             g_pCurrentExec;
extern bool                g_DoSingleStep;
extern bool                g_DoLineSingleStep;
extern bool                g_fJSGarbageCollection;
extern bool                g_fJSIgnoreBadRefs;
extern const char*         g_SingleStepCurrentScript;
extern int                 g_SingleStepCurrentLine;
extern int                 g_SingleStepRetCount;
extern int                 g_DebugStepType;
struct RFunction;
extern char*               g_pEvalName;
extern RFunction*          g_pFunction;
extern int                 g_retCount;
extern bool                g_fVMUse;
extern bool                g_fVMDebug;
extern bool                g_fVMDisasm;
extern bool                g_fVMTrace;
extern bool                g_fSuppressErrors;
extern int                 g_ArgumentCount;
extern int                 g_InstructionCount;
extern int                 g_maxSizeStack;
extern bool                g_UseMultithreadedGC;
extern bool                g_TargetMultithreadedGC;

uint8* DoPopLocalVariable(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoConvIntToVariable(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoCallLibrary(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoCallGML(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);

void          VMError(VMExec* pVMExec, const char* pFormat, ...);
void          PushContextStack(YYObjectBase* _pObj);
void          PopContextStack();
YYObjectBase* GetContextStackTop();
void          AddObjectToGCFreeList(YYObjectBase* _pObj);
void          ResetObjectGCList();
void          AddObjectToDisposeList(YYObjectBase* _pObj);
void          ProcessObjectDisposeList();
void          StartGCThread();
void          EndGCThread();
void          WaitForGCThread();
void          KickOffGCThread();
void          MarkObjectAsCurrent(void* _pObj);
void          IncrementalMarkAndSweep();
void          RemoveGCRoot(YYObjectBase* _pObj);
void          MarkAndSweepGen(int _gen, int _frame, bool injectdynamicroots);
void          ResetGC();
void          FreeAllObjects();
void          DoGenerationalGC();
bool          MarkAndSweep(YYObjectBase* ptr_to_check);
const char*   vmGetCallStack();
int           ParamSize(int _arg);

#endif // __VM_H__
