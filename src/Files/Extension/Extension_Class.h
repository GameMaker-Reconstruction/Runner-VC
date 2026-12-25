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
    /* +0x0000 */ // vptr$CExtensionFunction
    /* +0x0004 */ String             s_name;
    /* +0x0008 */ String             s_extname;
    /* +0x000c */ int                s_kind;
    /* +0x0010 */ int                s_id;
    /* +0x0014 */ int                s_argcount;
    /* +0x0018 */ int                s_argtype[EXT_ARG_MAX];
    /* +0x0058 */ int                s_returntype;
    /* +0x005c */ String             s_script;
    /* +0x0060 */ CExtensionPackage* m_pPackage;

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

YY_LAYOUT_ASSERT(sizeof(CExtensionFunction) == 100,                           "CExtensionFunction size mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFunction, s_name)       == 0x0004,        "CExtensionFunction::s_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFunction, s_extname)    == 0x0008,        "CExtensionFunction::s_extname offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFunction, s_kind)       == 0x000c,        "CExtensionFunction::s_kind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFunction, s_id)         == 0x0010,        "CExtensionFunction::s_id offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFunction, s_argcount)   == 0x0014,        "CExtensionFunction::s_argcount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFunction, s_argtype)    == 0x0018,        "CExtensionFunction::s_argtype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFunction, s_returntype) == 0x0058,        "CExtensionFunction::s_returntype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFunction, s_script)     == 0x005c,        "CExtensionFunction::s_script offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFunction, m_pPackage)   == 0x0060,        "CExtensionFunction::m_pPackage offset mismatch");

// ============================================================================
// DynamicArrayOfCExtensionFunction (Files/Extension/Extension_Class.h:151, 8B)
// ============================================================================

struct DynamicArrayOfCExtensionFunction
{
    /* +0x0000 */ int                  length;
    /* +0x0004 */ CExtensionFunction** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCExtensionFunction) == 8,                      "DynamicArrayOfCExtensionFunction size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCExtensionFunction, length) == 0x0000,       "DynamicArrayOfCExtensionFunction::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCExtensionFunction, arr)    == 0x0004,       "DynamicArrayOfCExtensionFunction::arr offset mismatch");

// ============================================================================
// CExtensionConstant (Files/Extension/Extension_Class.h:178, sizeof == 12)
// ============================================================================

class CExtensionConstant
{
public:
    /* +0x0000 */ // vptr$CExtensionConstant
    /* +0x0004 */ String s_name;
    /* +0x0008 */ String s_value;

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

YY_LAYOUT_ASSERT(sizeof(CExtensionConstant) == 12,                      "CExtensionConstant size mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionConstant, s_name)  == 0x0004,       "CExtensionConstant::s_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionConstant, s_value) == 0x0008,       "CExtensionConstant::s_value offset mismatch");

// ============================================================================
// DynamicArrayOfCExtensionConstant (Files/Extension/Extension_Class.h:211, 8B)
// ============================================================================

struct DynamicArrayOfCExtensionConstant
{
    /* +0x0000 */ int                  length;
    /* +0x0004 */ CExtensionConstant** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCExtensionConstant) == 8,                      "DynamicArrayOfCExtensionConstant size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCExtensionConstant, length) == 0x0000,       "DynamicArrayOfCExtensionConstant::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCExtensionConstant, arr)    == 0x0004,       "DynamicArrayOfCExtensionConstant::arr offset mismatch");

// ============================================================================
// CExtensionFile (Files/Extension/Extension_Class.h:273, sizeof == 44)
// ============================================================================

class CExtensionFile
{
public:
    /* +0x0000 */ // vptr$CExtensionFile
    /* +0x0004 */ String                           s_filename;
    /* +0x0008 */ int                              s_kind;
    /* +0x000c */ String                           s_init;
    /* +0x0010 */ String                           s_final;
    /* +0x0014 */ DynamicArrayOfCExtensionFunction s_functions;
    /* +0x001c */ int                              s_cfunctions;
    /* +0x0020 */ DynamicArrayOfCExtensionConstant s_constants;
    /* +0x0028 */ int                              s_cconstants;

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

YY_LAYOUT_ASSERT(sizeof(CExtensionFile) == 44,                           "CExtensionFile size mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFile, s_filename)   == 0x0004,       "CExtensionFile::s_filename offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFile, s_kind)       == 0x0008,       "CExtensionFile::s_kind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFile, s_init)       == 0x000c,       "CExtensionFile::s_init offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFile, s_final)      == 0x0010,       "CExtensionFile::s_final offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFile, s_functions)  == 0x0014,       "CExtensionFile::s_functions offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFile, s_cfunctions) == 0x001c,       "CExtensionFile::s_cfunctions offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFile, s_constants)  == 0x0020,       "CExtensionFile::s_constants offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionFile, s_cconstants) == 0x0028,       "CExtensionFile::s_cconstants offset mismatch");

// ============================================================================
// DynamicArrayOfCExtensionFile (Files/Extension/Extension_Class.h:354, 8B)
// ============================================================================

struct DynamicArrayOfCExtensionFile
{
    /* +0x0000 */ int              length;
    /* +0x0004 */ CExtensionFile** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCExtensionFile) == 8,                      "DynamicArrayOfCExtensionFile size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCExtensionFile, length) == 0x0000,       "DynamicArrayOfCExtensionFile::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCExtensionFile, arr)    == 0x0004,       "DynamicArrayOfCExtensionFile::arr offset mismatch");

// ============================================================================
// CExtensionPackage (Files/Extension/Extension_Class.h:398, sizeof == 28)
// ============================================================================

class CExtensionPackage
{
public:
    /* +0x0000 */ // vptr$CExtensionPackage
    /* +0x0004 */ String                       s_name;
    /* +0x0008 */ String                       s_folder;
    /* +0x000c */ String                       s_classname;
    /* +0x0010 */ DynamicArrayOfCExtensionFile s_includes;
    /* +0x0018 */ int                          s_cincludes;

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

YY_LAYOUT_ASSERT(sizeof(CExtensionPackage) == 28,                         "CExtensionPackage size mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionPackage, s_name)      == 0x0004,      "CExtensionPackage::s_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionPackage, s_folder)    == 0x0008,      "CExtensionPackage::s_folder offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionPackage, s_classname) == 0x000c,      "CExtensionPackage::s_classname offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionPackage, s_includes)  == 0x0010,      "CExtensionPackage::s_includes offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CExtensionPackage, s_cincludes) == 0x0018,      "CExtensionPackage::s_cincludes offset mismatch");

// ============================================================================
// DynamicArrayOfCExtensionPackage (Files/Extension/Extension_Class.h:439, 8B)
// ============================================================================

struct DynamicArrayOfCExtensionPackage
{
    /* +0x0000 */ int                 length;
    /* +0x0004 */ CExtensionPackage** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCExtensionPackage) == 8,                      "DynamicArrayOfCExtensionPackage size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCExtensionPackage, length) == 0x0000,       "DynamicArrayOfCExtensionPackage::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCExtensionPackage, arr)    == 0x0004,       "DynamicArrayOfCExtensionPackage::arr offset mismatch");

#endif // __EXTENSION_CLASS_H__
