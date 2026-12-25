#ifndef __SCRIPT_CLASS_H__
#define __SCRIPT_CLASS_H__

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Script resource definition and container
// ============================================================================

#ifndef __defined_TPointerToObject__
#define __defined_TPointerToObject__
typedef void* TPointerToObject;
#endif

class CStream;
class CCode;
struct YYGMLFuncs;
struct YYScript;

// ----------------------------------------------------------------------------
// CScript (Files/Script/Script_Class.h:47, sizeof == 28)
// Represents a single GML script asset (VM bytecode, YYC native function, or
// legacy source stream).
// ----------------------------------------------------------------------------
class CScript
{
public:
    /* +0x0004 */ CStream*    s_text;
    /* +0x0008 */ CCode*      s_code;
    /* +0x000c */ YYGMLFuncs* s_pFunc;
    /* +0x0010 */ union
    {
        String s_script;
        int    s_compiledIndex;
    };
    /* +0x0014 */ const char* s_name;
    /* +0x0018 */ int         s_offset;

    CScript(const char* _name);
    virtual ~CScript();
    void Free();

    CCode* GetCode();
    static CCode* CScript_GetCode(TPointerToObject _instance_handle)
    {
        if (_instance_handle != NULL)
        {
            return ((CScript*)_instance_handle)->GetCode();
        }
        return NULL;
    }

    void   Clear();
    bool   LoadFromStream(CStream* str);
    bool   LoadFromChunk(YYScript* _pScript, uint8* _pBase);
    bool   Compile();
    String GetText();
};

YY_LAYOUT_ASSERT(sizeof(CScript) == 28, "CScript size mismatch");
YY_LAYOUT_ASSERT(offsetof(CScript, s_text) == 0x04, "CScript::s_text offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScript, s_code) == 0x08, "CScript::s_code offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScript, s_pFunc) == 0x0c, "CScript::s_pFunc offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScript, s_script) == 0x10, "CScript::s_script offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScript, s_compiledIndex) == 0x10, "CScript::s_compiledIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScript, s_name) == 0x14, "CScript::s_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScript, s_offset) == 0x18, "CScript::s_offset offset mismatch");

// ----------------------------------------------------------------------------
// DynamicArrayOfCScript (Files/Script/Script_Class.h:97, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfCScript
{
    /* +0x0000 */ int       length;
    /* +0x0004 */ CScript** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCScript) == 8, "DynamicArrayOfCScript size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCScript, length) == 0x00, "DynamicArrayOfCScript::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCScript, arr) == 0x04, "DynamicArrayOfCScript::arr offset mismatch");

#endif // __SCRIPT_CLASS_H__
