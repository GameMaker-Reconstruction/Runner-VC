// ============================================================================
// Files/Extension/Extension_Class.cpp
// Out-of-line implementations for CExtensionConstant, CExtensionFunction,
// CExtensionFile, and CExtensionPackage.
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Support/Support_Stream.h"
#include "Files/Extension/Extension_Class.h"

// ============================================================================
// CExtensionConstant
// ============================================================================

CExtensionConstant::CExtensionConstant()
{
    Clear();
}

CExtensionConstant::~CExtensionConstant()
{
    if (s_name != NULL)
    {
        MemoryManager::Free(s_name);
        s_name = NULL;
    }
    if (s_value != NULL)
    {
        MemoryManager::Free(s_value);
        s_value = NULL;
    }
}

void CExtensionConstant::Free()
{
    CExtensionConstant* volatile pSelf = this;
    if (pSelf != NULL)
    {
        delete pSelf;
    }
}

void CExtensionConstant::Clear()
{
    s_name  = NULL;
    s_value = NULL;
}

void CExtensionConstant::Assign(CExtensionConstant* obj)
{
    if (s_name != NULL)
        YYFree(s_name);
    s_name = YYStrDup(obj->s_name);

    if (s_value != NULL)
        YYFree(s_value);
    s_value = YYStrDup(obj->s_value);
}

bool CExtensionConstant::LoadFromExeStream(CStream* str)
{
    Clear();
    if (str->ReadInteger() != 700)
        return false;

    if (s_name != NULL)
    {
        MemoryManager::Free(s_name);
        s_name = NULL;
    }
    str->ReadString(s_name);

    if (s_value != NULL)
    {
        MemoryManager::Free(s_value);
        s_value = NULL;
    }
    str->ReadString(s_value);

    return true;
}

String CExtensionConstant::GetName()
{
    return s_name;
}

void CExtensionConstant::Setname(String v)
{
    if (s_name != NULL)
        YYFree(s_name);
    s_name = YYStrDup(v);
}

String CExtensionConstant::GetValue()
{
    return s_value;
}

void CExtensionConstant::SetValue(String v)
{
    if (s_value != NULL)
        YYFree(s_value);
    s_value = YYStrDup(v);
}

// ============================================================================
// CExtensionFunction
// ============================================================================

CExtensionFunction::CExtensionFunction()
{
    Clear();
}

CExtensionFunction::~CExtensionFunction()
{
    if (s_name != NULL)
    {
        MemoryManager::Free(s_name);
        s_name = NULL;
    }
    if (s_extname != NULL)
    {
        MemoryManager::Free(s_extname);
        s_extname = NULL;
    }
    if (s_script != NULL)
    {
        MemoryManager::Free(s_script);
        s_script = NULL;
    }
}

void CExtensionFunction::Free()
{
    CExtensionFunction* volatile pSelf = this;
    if (pSelf != NULL)
    {
        delete pSelf;
    }
}

void CExtensionFunction::Clear()
{
    s_name     = NULL;
    s_extname  = NULL;
    s_kind     = EXT_KIND_UNDEFINED;
    s_argcount = -1;
    for (int i = 0; i < EXT_ARG_MAX; ++i)
    {
        s_argtype[i] = EXT_ARG_REAL;
    }
    s_returntype = EXT_ARG_REAL;
    s_script     = NULL;
}

void CExtensionFunction::Assign(CExtensionFunction* obj)
{
    if (s_name != NULL)
        YYFree(s_name);
    s_name = YYStrDup(obj->s_name);

    if (s_extname != NULL)
        YYFree(s_extname);
    s_extname = YYStrDup(obj->s_extname);

    s_kind     = obj->s_kind;
    s_id       = obj->s_id;
    s_argcount = obj->s_argcount;
    for (int i = 0; i < EXT_ARG_MAX; ++i)
    {
        s_argtype[i] = obj->s_argtype[i];
    }
    s_returntype = obj->s_returntype;

    if (s_script != NULL)
        YYFree(s_script);
    s_script = YYStrDup(obj->s_script);
}

bool CExtensionFunction::LoadFromExeStream(CStream* str)
{
    Clear();
    if (str->ReadInteger() != 700)
        return false;

    if (s_name != NULL)
    {
        MemoryManager::Free(s_name);
        s_name = NULL;
    }
    str->ReadString(s_name);

    if (s_extname != NULL)
    {
        MemoryManager::Free(s_extname);
        s_extname = NULL;
    }
    str->ReadString(s_extname);

    s_kind     = str->ReadInteger();
    s_id       = str->ReadInteger();
    s_argcount = str->ReadInteger();
    for (int i = 0; i < EXT_ARG_MAX; ++i)
    {
        s_argtype[i] = str->ReadInteger();
    }

    int rt = str->ReadInteger();
    if ((rt != EXT_ARG_STRING) && (rt != EXT_ARG_REAL))
        rt = EXT_ARG_REAL;
    s_returntype = rt;

    return true;
}

String CExtensionFunction::GetName()
{
    return s_name;
}

void CExtensionFunction::SetName(String v)
{
    if (s_name != NULL)
        YYFree(s_name);
    s_name = YYStrDup(v);
}

String CExtensionFunction::GetExternalName()
{
    return s_extname;
}

void CExtensionFunction::SetExternalName(String v)
{
    if (s_extname != NULL)
        YYFree(s_extname);
    s_extname = YYStrDup(v);
}

int CExtensionFunction::GetKind()
{
    return s_kind;
}

void CExtensionFunction::SetKind(int v)
{
    s_kind = v;
}

int CExtensionFunction::GetId()
{
    return s_id;
}

void CExtensionFunction::SetId(int v)
{
    s_id = v;
}

int CExtensionFunction::GetArgCount()
{
    return s_argcount;
}

void CExtensionFunction::SetArgCount(int v)
{
    s_argcount = v;
}

int CExtensionFunction::GetArgType(int index)
{
    if ((index >= 0) && (index < EXT_ARG_MAX))
        return s_argtype[index];
    return EXT_ARG_REAL;
}

void CExtensionFunction::SetArgType(int index, int value)
{
    if ((index >= 0) && (index < EXT_ARG_MAX))
        s_argtype[index] = value;
}

int CExtensionFunction::GetReturnType()
{
    return s_returntype;
}

void CExtensionFunction::SetReturnType(int v)
{
    s_returntype = v;
}

String CExtensionFunction::GetScript()
{
    return s_script;
}

void CExtensionFunction::SetScript(String v)
{
    if (s_script != NULL)
        YYFree(s_script);
    s_script = YYStrDup(v);
}

// ============================================================================
// CExtensionFile
// ============================================================================

CExtensionFile::CExtensionFile()
{
    s_functions.arr    = NULL;
    s_functions.length = 0;
    s_cfunctions       = 0;
    s_constants.arr    = NULL;
    s_constants.length = 0;
    s_cconstants       = 0;
    Clear();
}

CExtensionFile::~CExtensionFile()
{
    MemoryManager::Free(s_filename);
    s_filename = NULL;
    MemoryManager::Free(s_init);
    s_init = NULL;
    MemoryManager::Free(s_final);
    s_final = NULL;

    Clear();

    MemoryManager::Free(s_functions.arr);
    s_functions.arr = NULL;
    MemoryManager::Free(s_constants.arr);
    s_constants.arr = NULL;
}

void CExtensionFile::Free()
{
    CExtensionFile* volatile pSelf = this;
    if (pSelf != NULL)
    {
        delete pSelf;
    }
}

void CExtensionFile::Clear()
{
    s_kind     = EXT_KIND_UNDEFINED;
    s_filename = NULL;
    s_final    = NULL;
    s_init     = NULL;
    SetCFunctions(0);
    SetCConstants(0);
}

CExtensionFunction* CExtensionFile::GetFunction(int index)
{
    if ((index >= 0) && (index < s_cfunctions))
        return s_functions.arr[index];
    return NULL;
}

void CExtensionFile::SetFunction(int index, CExtensionFunction* value)
{
    if ((index >= 0) && (index < s_cfunctions))
        s_functions.arr[index]->Assign(value);
}

void CExtensionFile::SetCFunctions(int value)
{
    if (value < 0)
        value = 0;

    if (value < s_cfunctions)
    {
        for (int i = value; i < s_cfunctions; ++i)
        {
            if (s_functions.arr[i] != NULL)
                delete s_functions.arr[i];
            s_functions.arr[i] = NULL;
        }
    }

    MemoryManager::SetLength((void**)&s_functions.arr, (size_t)(value * (int)sizeof(CExtensionFunction*)), __FILE__, __LINE__);
    s_functions.length = value;

    if (value > s_cfunctions)
    {
        for (int i = s_cfunctions; i < value; ++i)
        {
            s_functions.arr[i] = new CExtensionFunction();
        }
    }

    s_cfunctions = value;
}

CExtensionConstant* CExtensionFile::GetConstant(int index)
{
    if ((index >= 0) && (index < s_cconstants))
        return s_constants.arr[index];
    return NULL;
}

void CExtensionFile::SetConstant(int index, CExtensionConstant* value)
{
    if ((index >= 0) && (index < s_cconstants))
        s_constants.arr[index]->Assign(value);
}

void CExtensionFile::SetCConstants(int value)
{
    if (value < 0)
        value = 0;

    if (value < s_cconstants)
    {
        for (int i = value; i < s_cconstants; ++i)
        {
            if (s_constants.arr[i] != NULL)
                delete s_constants.arr[i];
            s_constants.arr[i] = NULL;
        }
    }

    MemoryManager::SetLength((void**)&s_constants.arr, (size_t)(value * (int)sizeof(CExtensionConstant*)), __FILE__, __LINE__);
    s_constants.length = value;

    if (value > s_cconstants)
    {
        for (int i = s_cconstants; i < value; ++i)
        {
            s_constants.arr[i] = new CExtensionConstant();
        }
    }

    s_cconstants = value;
}

void CExtensionFile::Assign(CExtensionFile* obj)
{
    if (s_filename != NULL)
        YYFree(s_filename);
    s_filename = YYStrDup(obj->s_filename);

    s_kind = obj->s_kind;

    if (s_init != NULL)
        YYFree(s_init);
    s_init = YYStrDup(obj->s_init);

    if (s_final != NULL)
        YYFree(s_final);
    s_final = YYStrDup(obj->s_final);

    SetCFunctions(obj->s_cfunctions);
    for (int i = 0; i < s_cfunctions; ++i)
    {
        s_functions.arr[i]->Assign(obj->s_functions.arr[i]);
    }

    SetCConstants(obj->s_cconstants);
    for (int i = 0; i < s_cconstants; ++i)
    {
        s_constants.arr[i]->Assign(obj->s_constants.arr[i]);
    }
}

bool CExtensionFile::LoadFromExeStream(CStream* str)
{
    Clear();
    if (str->ReadInteger() != 700)
        return false;

    if (s_filename != NULL)
    {
        MemoryManager::Free(s_filename);
        s_filename = NULL;
    }
    str->ReadString(s_filename);

    s_kind = str->ReadInteger();

    if (s_init != NULL)
    {
        MemoryManager::Free(s_init);
        s_init = NULL;
    }
    str->ReadString(s_init);

    if (s_final != NULL)
    {
        MemoryManager::Free(s_final);
        s_final = NULL;
    }
    str->ReadString(s_final);

    int fcount = str->ReadInteger();
    SetCFunctions(fcount);
    for (int i = 0; i < s_cfunctions; ++i)
    {
        s_functions.arr[i]->LoadFromExeStream(str);
    }

    int ccount = str->ReadInteger();
    SetCConstants(ccount);
    for (int i = 0; i < s_cconstants; ++i)
    {
        s_constants.arr[i]->LoadFromExeStream(str);
    }

    return true;
}

CExtensionFunction* CExtensionFile::FunctionFindName(String fname)
{
    for (int i = 0; i < s_cfunctions; ++i)
    {
        if (strcmp(s_functions.arr[i]->s_name, fname) == 0)
            return s_functions.arr[i];
    }
    return NULL;
}

CExtensionFunction* CExtensionFile::FunctionFindId(int id)
{
    for (int i = 0; i < s_cfunctions; ++i)
    {
        if (s_functions.arr[i]->s_id == id)
            return s_functions.arr[i];
    }
    return NULL;
}

CExtensionConstant* CExtensionFile::ConstantFindName(String fname)
{
    for (int i = 0; i < s_cconstants; ++i)
    {
        if (strcmp(s_constants.arr[i]->s_name, fname) == 0)
            return s_constants.arr[i];
    }
    return NULL;
}

String CExtensionFile::GetFileName()
{
    return s_filename;
}

void CExtensionFile::SetFileName(String v)
{
    if (s_filename != NULL)
        YYFree(s_filename);
    s_filename = YYStrDup(v);
}

int CExtensionFile::GetKind()
{
    return s_kind;
}

void CExtensionFile::SetKind(int v)
{
    s_kind = v;
}

String CExtensionFile::GetFunction_Init()
{
    return s_init;
}

void CExtensionFile::SetFunction_Init(String v)
{
    s_init = YYStrDup(v);
}

String CExtensionFile::GetFunction_Final()
{
    return s_final;
}

void CExtensionFile::SetFunction_Final(String v)
{
    if (s_final != NULL)
        YYFree(s_final);
    s_final = YYStrDup(v);
}

int CExtensionFile::GetFunctionsCount()
{
    return s_cfunctions;
}

void CExtensionFile::SetFunctionsCount(int v)
{
    SetCFunctions(v);
}

CExtensionFunction* CExtensionFile::GetFunctionsData(int index)
{
    return GetFunction(index);
}

void CExtensionFile::SetFunctionsData(int index, CExtensionFunction* v)
{
    SetFunction(index, v);
}

int CExtensionFile::GetConstantsCount()
{
    return s_cconstants;
}

void CExtensionFile::SetConstantsCount(int v)
{
    SetCConstants(v);
}

CExtensionConstant* CExtensionFile::GetConstantsData(int index)
{
    return GetConstant(index);
}

void CExtensionFile::SetConstantsData(int index, CExtensionConstant* v)
{
    SetConstant(index, v);
}

// ============================================================================
// CExtensionPackage
// ============================================================================

CExtensionPackage::CExtensionPackage()
{
    s_includes.arr    = NULL;
    s_includes.length = 0;
    s_cincludes       = 0;
    Clear();
}

CExtensionPackage::~CExtensionPackage()
{
    MemoryManager::Free(s_name);
    s_name = NULL;
    MemoryManager::Free(s_folder);
    s_folder = NULL;
    MemoryManager::Free(s_classname);
    s_classname = NULL;

    Clear();
}

void CExtensionPackage::Free()
{
    CExtensionPackage* volatile pSelf = this;
    if (pSelf != NULL)
    {
        delete pSelf;
    }
}

void CExtensionPackage::Clear()
{
    s_name      = NULL;
    s_folder    = NULL;
    s_classname = NULL;

    char tempName[256];
    snprintf(tempName, sizeof(tempName), "temp%d", (int)YYRandom(999));
    s_folder = YYStrDup(tempName);

    SetCIncludes(0);
}

CExtensionFile* CExtensionPackage::GetIncludes(int index)
{
    if ((index >= 0) && (index < s_cincludes))
        return s_includes.arr[index];
    return NULL;
}

void CExtensionPackage::SetIncludes(int index, CExtensionFile* value)
{
    if ((index >= 0) && (index < s_cincludes))
        s_includes.arr[index]->Assign(value);
}

void CExtensionPackage::SetCIncludes(int value)
{
    if (value < 0)
        value = 0;

    if (value < s_cincludes)
    {
        for (int i = value; i < s_cincludes; ++i)
        {
            if (s_includes.arr[i] != NULL)
                delete s_includes.arr[i];
            s_includes.arr[i] = NULL;
        }
    }

    MemoryManager::SetLength((void**)&s_includes.arr, (size_t)(value * (int)sizeof(CExtensionFile*)), __FILE__, __LINE__);
    s_includes.length = value;

    if (value > s_cincludes)
    {
        for (int i = s_cincludes; i < value; ++i)
        {
            s_includes.arr[i] = new CExtensionFile();
        }
    }

    s_cincludes = value;
}

void CExtensionPackage::Assign(CExtensionPackage* obj)
{
    Clear();

    if (s_name != NULL)
        YYFree(s_name);
    s_name = YYStrDup(obj->s_name);

    if (s_folder != NULL)
        YYFree(s_folder);
    s_folder = YYStrDup(obj->s_folder);

    SetCIncludes(obj->s_cincludes);
    for (int i = 0; i < s_cincludes; ++i)
    {
        s_includes.arr[i]->Assign(obj->s_includes.arr[i]);
    }
}

CExtensionFunction* CExtensionPackage::FunctionFindName(String fname)
{
    for (int i = 0; i < s_cincludes; ++i)
    {
        CExtensionFunction* fn = s_includes.arr[i]->FunctionFindName(fname);
        if (fn != NULL)
            return fn;
    }
    return NULL;
}

CExtensionFunction* CExtensionPackage::FunctionFindId(int id)
{
    for (int i = 0; i < s_cincludes; ++i)
    {
        CExtensionFunction* fn = s_includes.arr[i]->FunctionFindId(id);
        if (fn != NULL)
            return fn;
    }
    return NULL;
}

CExtensionConstant* CExtensionPackage::ConstantFindName(String fname)
{
    for (int i = 0; i < s_cincludes; ++i)
    {
        CExtensionConstant* cn = s_includes.arr[i]->ConstantFindName(fname);
        if (cn != NULL)
            return cn;
    }
    return NULL;
}

String CExtensionPackage::GetName()
{
    return s_name;
}

void CExtensionPackage::SetName(String v)
{
    if (s_name != NULL)
        YYFree(s_name);
    s_name = YYStrDup(v);
}

String CExtensionPackage::GetFolder()
{
    return s_folder;
}

void CExtensionPackage::SetFolder(String v)
{
    if (s_folder != NULL)
        YYFree(s_folder);
    s_folder = YYStrDup(v);
}

String CExtensionPackage::GetClassName()
{
    return s_classname;
}

void CExtensionPackage::SetClassName(String v)
{
    if (s_classname != NULL)
        YYFree(s_classname);
    s_classname = YYStrDup(v);
}

int CExtensionPackage::GetIncludesCount()
{
    return s_cincludes;
}

void CExtensionPackage::SetIncludesCount(int v)
{
    SetCIncludes(v);
}

CExtensionFile* CExtensionPackage::GetIncludesFile(int index)
{
    return GetIncludes(index);
}

void CExtensionPackage::SetIncludesFile(int index, CExtensionFile* v)
{
    SetIncludes(index, v);
}
