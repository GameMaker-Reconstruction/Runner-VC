#ifndef __EXTENSION_CLASS_H__
#define __EXTENSION_CLASS_H__

// ============================================================================
// Files/Extension/Extension_Class.h
// Extension metadata object model:
//   - CExtensionFunction (100B) & DynamicArrayOfCExtensionFunction (8B)
//   - CExtensionConstant (12B)  & DynamicArrayOfCExtensionConstant (8B)
//   - CExtensionFile (44B)      & DynamicArrayOfCExtensionFile (8B)
//   - CExtensionPackage (28B)   & DynamicArrayOfCExtensionPackage (8B)
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

class CStream;
class CExtensionPackage;

// ============================================================================
// Extension Constants (Files/Extension/Extension_Class.h:35-46)
// ============================================================================

const int EXT_KIND_UNDEFINED = 0;
const int EXT_KIND_CDECL     = 12;

const int EXT_ARG_STRING     = 1;
const int EXT_ARG_REAL       = 2;

const int EXT_ARG_MAX        = 16;

// ============================================================================
// CExtensionFunction (Files/Extension/Extension_Class.h:87, sizeof == 100)
// ============================================================================

class CExtensionFunction
{
public:
    // vptr$CExtensionFunction
    String             s_name;
    String             s_extname;
    int                s_kind;
    int                s_id;
    int                s_argcount;
    int                s_argtype[EXT_ARG_MAX];
    int                s_returntype;
    String             s_script;
    CExtensionPackage* m_pPackage;

    CExtensionFunction();
    virtual ~CExtensionFunction();

    void   Free();
    void   Clear();
    void   Assign(CExtensionFunction* obj);
    bool   LoadFromExeStream(CStream* str);

    String GetName();
    void   SetName(String v);
    String GetExternalName();
    void   SetExternalName(String v);
    int    GetKind();
    void   SetKind(int v);
    int    GetId();
    void   SetId(int v);
    int    GetArgCount();
    void   SetArgCount(int v);
    int*   GetArgTypeArray() { return s_argtype; }
    int    GetArgType(int index);
    void   SetArgType(int index, int value);
    int    GetReturnType();
    void   SetReturnType(int v);
    String GetScript();
    void   SetScript(String v);
};

// ============================================================================
// DynamicArrayOfCExtensionFunction (Files/Extension/Extension_Class.h:151, 8B)
// ============================================================================

struct DynamicArrayOfCExtensionFunction
{
    int                  length;
    CExtensionFunction** arr;
};

// ============================================================================
// CExtensionConstant (Files/Extension/Extension_Class.h:178, sizeof == 12)
// ============================================================================

class CExtensionConstant
{
public:
    // vptr$CExtensionConstant
    String s_name;
    String s_value;

    CExtensionConstant();
    virtual ~CExtensionConstant();

    void   Free();
    void   Clear();
    void   Assign(CExtensionConstant* obj);
    bool   LoadFromExeStream(CStream* str);

    String GetName();
    void   Setname(String v);
    String GetValue();
    void   SetValue(String v);
};

// ============================================================================
// DynamicArrayOfCExtensionConstant (Files/Extension/Extension_Class.h:211, 8B)
// ============================================================================

struct DynamicArrayOfCExtensionConstant
{
    int                  length;
    CExtensionConstant** arr;
};

// ============================================================================
// CExtensionFile (Files/Extension/Extension_Class.h:273, sizeof == 44)
// ============================================================================

class CExtensionFile
{
public:
    // vptr$CExtensionFile
    String                           s_filename;
    int                              s_kind;
    String                           s_init;
    String                           s_final;
    DynamicArrayOfCExtensionFunction s_functions;
    int                              s_cfunctions;
    DynamicArrayOfCExtensionConstant s_constants;
    int                              s_cconstants;

    CExtensionFunction* GetFunction(int index);
    void                SetFunction(int index, CExtensionFunction* value);
    void                SetCFunctions(int value);
    CExtensionConstant* GetConstant(int index);
    void                SetConstant(int index, CExtensionConstant* value);
    void                SetCConstants(int value);

    CExtensionFile();
    virtual ~CExtensionFile();

    void                Free();
    void                Clear();
    void                Assign(CExtensionFile* obj);
    bool                LoadFromExeStream(CStream* str);
    CExtensionFunction* FunctionFindName(String fname);
    CExtensionFunction* FunctionFindId(int id);
    CExtensionConstant* ConstantFindName(String fname);
    void                CreateScripts(CStream* str);

    String              GetFileName();
    void                SetFileName(String v);
    int                 GetKind();
    void                SetKind(int v);
    String              GetFunction_Init();
    void                SetFunction_Init(String v);
    String              GetFunction_Final();
    void                SetFunction_Final(String v);
    int                 GetFunctionsCount();
    void                SetFunctionsCount(int v);
    CExtensionFunction* GetFunctionsData(int index);
    void                SetFunctionsData(int index, CExtensionFunction* v);
    int                 GetConstantsCount();
    void                SetConstantsCount(int v);
    CExtensionConstant* GetConstantsData(int index);
    void                SetConstantsData(int index, CExtensionConstant* v);
};

// ============================================================================
// DynamicArrayOfCExtensionFile (Files/Extension/Extension_Class.h:354, 8B)
// ============================================================================

struct DynamicArrayOfCExtensionFile
{
    int              length;
    CExtensionFile** arr;
};

// ============================================================================
// CExtensionPackage (Files/Extension/Extension_Class.h:398, sizeof == 28)
// ============================================================================

class CExtensionPackage
{
public:
    // vptr$CExtensionPackage
    String                       s_name;
    String                       s_folder;
    String                       s_classname;
    DynamicArrayOfCExtensionFile s_includes;
    int                          s_cincludes;

    CExtensionFile*     GetIncludes(int index);
    void                SetIncludes(int index, CExtensionFile* value);
    void                SetCIncludes(int value);

    CExtensionPackage();
    virtual ~CExtensionPackage();

    void                Free();
    void                Clear();
    void                Assign(CExtensionPackage* obj);
    bool                LoadFromExeStream(CStream* str);
    CExtensionFunction* FunctionFindName(String fname);
    CExtensionFunction* FunctionFindId(int id);
    CExtensionConstant* ConstantFindName(String fname);

    String              GetName();
    void                SetName(String v);
    String              GetFolder();
    void                SetFolder(String v);
    String              GetClassName();
    void                SetClassName(String v);
    int                 GetIncludesCount();
    void                SetIncludesCount(int v);
    CExtensionFile*     GetIncludesFile(int index);
    void                SetIncludesFile(int index, CExtensionFile* v);
};

// ============================================================================
// DynamicArrayOfCExtensionPackage (Files/Extension/Extension_Class.h:439, 8B)
// ============================================================================

struct DynamicArrayOfCExtensionPackage
{
    int                 length;
    CExtensionPackage** arr;
};

#endif // __EXTENSION_CLASS_H__
