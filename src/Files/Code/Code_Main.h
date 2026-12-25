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

// ============================================================================
// Legacy GML parser AST token node (Files/Code/Code_Main.h:273, sizeof == 44)
// ============================================================================

struct RToken
{
    int       kind;
    eGML_TYPE type;
    int       ind;
    int       ind2;
    RValue    value;
    int       itemnumb;
    RToken*   items;
    int       position;
};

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

// ============================================================================
// Compiled/executable code block (Files/Code/Code_Main.h:316, sizeof == 124)
// Guarded when Script_Main.cpp has already provided its standalone CCode stub.
// ============================================================================

class CCode
{
public:
    CCode*      m_pNext;
    int         i_kind;
    bool        i_compiled;
    String      i_str;
    RToken      i_token;
    RValue      i_value;
    VMBuffer*   i_pVM;
    VMBuffer*   i_pVMDebugInfo;
    char*       i_pCode;
    const char* i_pName;
    int         i_CodeIndex;
    YYGMLFuncs* i_pFunc;
    bool        i_watch;
    int         i_offset;
    int         i_locals;
    int         i_args;
    int         i_flags;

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

// ============================================================================
// Dynamic array of CCode pointers (Files/Code/Code_Main.h:394, sizeof == 8)
// ============================================================================

struct DynamicArrayOfCCode
{
    int     length;
    CCode** arr;
};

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
