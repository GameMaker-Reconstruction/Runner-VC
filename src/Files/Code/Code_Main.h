#ifndef __CODE_MAIN_H__
#define __CODE_MAIN_H__

// ============================================================================
// Files/Code/Code_Main.h
// Core GML code block representation (`CCode`), AST token (`RToken`), asset
// & type enums, RValue access/conversion/array helpers, and VM/YYC execution
// dispatch entry points.
// ============================================================================

#include <stddef.h>
#include <stdint.h>
#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Error.h"

class VMBuffer;
class CInstance;
class YYObjectBase;
class IBuffer;
struct SubFunction;

#ifndef VARIABLE_ARRAY_MAX_DIMENSION
#define VARIABLE_ARRAY_MAX_DIMENSION 32000
#endif

// ============================================================================
// Asset type enumeration (Files/Code/Code_Main.h:32, sizeof == 4)
// ============================================================================

enum eAssetType
{
    eAT_None       = -1,
    eAT_Object     = 0,
    eAT_Sprite     = 1,
    eAT_Sound      = 2,
    eAT_Room       = 3,
    eAT_Background = 4,
    eAT_Path       = 5,
    eAT_Script     = 6,
    eAT_Font       = 7,
    eAT_Timeline   = 8,
    eAT_Tiles      = 9,
    eAT_Shader     = 10,
};

YY_LAYOUT_ASSERT(sizeof(eAssetType) == 4, "eAssetType size mismatch");

// ============================================================================
// Inline RValue helpers (Files/Code/Code_Main.h:136-140)
// ============================================================================

inline int KIND_RValue(const RValue* _p)
{
    return (_p->kind & MASK_KIND_RVALUE);
}

inline const char* GET_STRING_RValue(const RValue* _p)
{
    return (_p->pRefString != NULL) ? _p->pRefString->get() : NULL;
}

inline void CLEAR_RValue(RValue& res)
{
    res.v64   = 0;
    res.flags = 0;
    res.kind  = VALUE_UNSET;
}

// ============================================================================
// GML compiler type enumeration (Files/Code/Code_Main.h:264, sizeof == 4)
// ============================================================================

enum eGML_TYPE
{
    eGMLT_NONE   = 0,
    eGMLT_ERROR  = -65536,
    eGMLT_DOUBLE = 1,
    eGMLT_STRING = 2,
    eGMLT_INT32  = 4,
};

YY_LAYOUT_ASSERT(sizeof(eGML_TYPE) == 4, "eGML_TYPE size mismatch");

// ============================================================================
// Legacy GML parser AST token node (Files/Code/Code_Main.h:273, sizeof == 44)
// ============================================================================

struct RToken
{
    /* +0x0000 */ int       kind;
    /* +0x0004 */ eGML_TYPE type;
    /* +0x0008 */ int       ind;
    /* +0x000c */ int       ind2;
    /* +0x0010 */ RValue    value;
    /* +0x0020 */ int       itemnumb;
    /* +0x0024 */ RToken*   items;
    /* +0x0028 */ int       position;
};

YY_LAYOUT_ASSERT(sizeof(RToken) == 44, "RToken size mismatch");
YY_LAYOUT_ASSERT(offsetof(RToken, kind)     == 0x00, "RToken::kind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RToken, type)     == 0x04, "RToken::type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RToken, ind)      == 0x08, "RToken::ind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RToken, ind2)     == 0x0c, "RToken::ind2 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RToken, value)    == 0x10, "RToken::value offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RToken, itemnumb) == 0x20, "RToken::itemnumb offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RToken, items)    == 0x24, "RToken::items offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RToken, position) == 0x28, "RToken::position offset mismatch");

// ============================================================================
// Script entry execution flags (Files/Code/Code_Main.h:306, sizeof == 4)
// ============================================================================

enum EScriptEntryFlags
{
    ESEF_NONE                  = 0,
    ESEF_USES_ARGUMENTS_OBJECT = 1,
    ESEF_USES_GC_LOCAL_OBJECT  = 2,
    ESEF_NO_LOCAL_OBJECT       = 4,
};

YY_LAYOUT_ASSERT(sizeof(EScriptEntryFlags) == 4, "EScriptEntryFlags size mismatch");

// ============================================================================
// Compiled/executable code block (Files/Code/Code_Main.h:316, sizeof == 124)
// Guarded when Script_Main.cpp has already provided its standalone CCode stub.
// ============================================================================


class CCode
{
public:
    /* +0x0004 */ CCode*      m_pNext;
    /* +0x0008 */ int         i_kind;
    /* +0x000c */ bool        i_compiled;
    /* +0x0010 */ String      i_str;
    /* +0x0014 */ RToken      i_token;
    /* +0x0040 */ RValue      i_value;
    /* +0x0050 */ VMBuffer*   i_pVM;
    /* +0x0054 */ VMBuffer*   i_pVMDebugInfo;
    /* +0x0058 */ char*       i_pCode;
    /* +0x005c */ const char* i_pName;
    /* +0x0060 */ int         i_CodeIndex;
    /* +0x0064 */ YYGMLFuncs* i_pFunc;
    /* +0x0068 */ bool        i_watch;
    /* +0x006c */ int         i_offset;
    /* +0x0070 */ int         i_locals;
    /* +0x0074 */ int         i_args;
    /* +0x0078 */ int         i_flags;

    CCode(int _code, bool _isexp = false);
    virtual ~CCode();

    void        Free() { delete this; }
    VMBuffer*   getVM() { return i_pVM; }
    VMBuffer*   getVMDebugInfo() { return i_pVMDebugInfo; }
    RToken*     GetToken() { return &i_token; }
    int         GetKind() { return i_kind; }
    bool        GetCompiled() { return i_compiled; }
    RValue*     GetValue() { return &i_value; }
    char*       GetScript() { return i_pCode; }
    const char* GetName() const { return i_pName; }
    int         GetCodeIndex() { return i_CodeIndex; }
    YYGMLFuncs* GetFunc() { return i_pFunc; }
    int         GetFlags() { return i_flags; }

    CCode*      GetNext() { return m_pNext; }

    bool        GetWatch() { return i_watch; }
    void        SetWatch(bool _watch) { i_watch = _watch; }

    int         GetOffset() const { return i_offset; }
    void        SetOffset(int _offset) { i_offset = _offset; }

    int         GetNumLocals() const { return i_locals; }
    void        SetNumLocals(int _locals) { i_locals = _locals; }

    int         GetNumArgs() const { return i_args; }

    String      GetText();
};

YY_LAYOUT_ASSERT(sizeof(CCode) == 124, "CCode size mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, m_pNext)        == 0x04, "CCode::m_pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_kind)         == 0x08, "CCode::i_kind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_compiled)     == 0x0c, "CCode::i_compiled offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_str)          == 0x10, "CCode::i_str offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_token)        == 0x14, "CCode::i_token offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_value)        == 0x40, "CCode::i_value offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_pVM)          == 0x50, "CCode::i_pVM offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_pVMDebugInfo) == 0x54, "CCode::i_pVMDebugInfo offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_pCode)        == 0x58, "CCode::i_pCode offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_pName)        == 0x5c, "CCode::i_pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_CodeIndex)    == 0x60, "CCode::i_CodeIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_pFunc)        == 0x64, "CCode::i_pFunc offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_watch)        == 0x68, "CCode::i_watch offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_offset)       == 0x6c, "CCode::i_offset offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_locals)       == 0x70, "CCode::i_locals offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_args)         == 0x74, "CCode::i_args offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCode, i_flags)        == 0x78, "CCode::i_flags offset mismatch");


// ============================================================================
// Dynamic array of CCode pointers (Files/Code/Code_Main.h:394, sizeof == 8)
// ============================================================================

struct DynamicArrayOfCCode
{
    /* +0x0000 */ int     length;
    /* +0x0004 */ CCode** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCCode) == 8, "DynamicArrayOfCCode size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCCode, length) == 0x00, "DynamicArrayOfCCode::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCCode, arr)    == 0x04, "DynamicArrayOfCCode::arr offset mismatch");

// ============================================================================
// Global code execution state (defined in Files/Code/Code_Main.cpp & peers)
// ============================================================================

extern bool         Argument_Relative;
extern RValue*      Argument;
extern int          g_ArgumentCount;

extern int          g_TotalCodeBlocks;
extern CCode*       g_pFirstCode;

extern CCode**      g_ppCodeEntries;
extern int          g_nCodeEntries;
extern int          g_nCodeCurrEntry;

extern int          g_countSTRING_RValue;
extern uint32       g_countInOutSTRING_RValue;
extern uint32       g_comparisonSTRING_RValue;

// WAD sub-function and global-script tables (defined in Files/Runner/Runner_Form.cpp)
extern SubFunction* g_pSubFunctions;
extern int          g_numSubFunctions;
extern int*         g_pGlobalScripts;
extern int          g_numGlobalScripts;

// ============================================================================
// RValue type inspection & argument extraction (Files/Code/Code_Main.cpp)
// ============================================================================

const char* KindName(const RValue* _pV);
intptr_t    YYGetPtrOrInt(const RValue* _pV, int _argNum);
bool        YYGetBool(const RValue* _pV, int _argNum);
int32       YYGetInt32(const RValue* _pV, int _argNum);
uint32      YYGetUint32(const RValue* _pV, int _argNum);
int64       YYGetInt64(const RValue* _pV, int _argNum);
double      YYGetReal(const RValue* _pV, int _argNum);
void*       YYGetPtr(const RValue* _pV, int _argNum);
float       YYGetFloat(const RValue* _pV, int _argNum);
const char* YYGetString(const RValue* _pV, int _argNum);

// ============================================================================
// Code entry registry, RValue array/copy/conversion & execution API
// ============================================================================

int                      Code_CreateEntry(uint32 _index, bool _flag);
CCode*                   Code_GetEntry(int _index);

RefDynamicArrayOfRValue* ARRAY_RefAlloc(void* pOwner);
RefDynamicArrayOfRValue* CopyRefArrayAndUnref(RefDynamicArrayOfRValue* _pSource, void* _pOwner);
void                     DEEP_COPY_RValue(RValue* _pDest, const RValue* _pSource);
bool                     GET_RValue(RValue* _pRet, RValue* _pV, int _index);
void                     SET_RValue_Array(RValue* _pDest, RValue* _pV, int _index);
void                     SET_RValue(RValue* _pDest, RValue* _pV, int _index);
RValue*                  ARRAY_RVAL_RValue(const RValue* pV, int _index);
YYRValue*                ARRAY_LVAL_RValue(YYRValue* pV, int _index);

void                     STRING_RValue(char** _ppCurrent, char** _ppBase, int* _pMaxLen, const RValue* _pV);
double                   REAL_RValue_Ex(const RValue* _pV);
void*                    PTR_RValue(const RValue* _pV);
int64                    INT64_RValue(const RValue* _pV);
int32                    INT32_RValue(const RValue* _pV);
bool                     BOOL_RValue(const RValue* _pV);
int                      HASH_RValue(const RValue* _pVS);

void*                    YYAlloc(int _size);
void*                    YYRealloc(void* _p, int _size);
void                     YYFree(const void* _p);

int                      Code_Main_GET_Argument_Relative();
void                     Code_Main_SET_Argument_Relative(int b);

bool                     ExecuteIt(CInstance* selfinst, CInstance* otherinst, CCode* code, RValue* res, int flags);
bool                     Code_Execute(CInstance* selfinst, CInstance* otherinst, CCode* code, RValue* res, int flags);
bool                     Code_Execute_Special(CInstance* selfinst, CInstance* otherinst, CCode* code, RValue* res, int flags);

void                     FINALIZE_Code_Main();

#endif // __CODE_MAIN_H__
