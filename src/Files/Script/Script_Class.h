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
    CStream*    s_text;
    CCode*      s_code;
    YYGMLFuncs* s_pFunc;
    union
    {
        String s_script;
        int    s_compiledIndex;
    };
    const char* s_name;
    int         s_offset;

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

// ----------------------------------------------------------------------------
// DynamicArrayOfCScript (Files/Script/Script_Class.h:97, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfCScript
{
    int       length;
    CScript** arr;
};

#endif // __SCRIPT_CLASS_H__
