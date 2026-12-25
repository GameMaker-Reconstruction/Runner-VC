// ============================================================================
// Files/Code/Code_Function.cpp
// Built-in GML function table management, registration, override, argument
// count queries, and unified script/extension/built-in name resolution.
// ============================================================================

#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Script/Script_Main.h"
#include "Files/Code/Code_Function.h"

// External globals and extension registry queries
extern bool g_fYYC;
int         Extension_Function_GetId(const char* name);
int         Extension_Function_GetArguments(int ind);

// ============================================================================
// Global built-in function registry (Files/Code/Code_Function.cpp:21-23)
// ============================================================================

RFunction* the_functions      = NULL;
int        the_numb           = 0;
static int g_CurrentMaxLength = 0;

// ============================================================================
// Function table query & registration routines
// ============================================================================

void Code_Function_GET_the_function(int idx, String* name, TPointerToObject* routine, int* argnumb, int* regonly)
{
    if ((idx >= 0) && (idx <= the_numb))
    {
        *name    = the_functions[idx].f_name;
        *routine = (TPointerToObject)the_functions[idx].f_routine;
        *argnumb = the_functions[idx].f_argnumb;
        *regonly = the_functions[idx].f_regonly ? 1 : 0;
    }
}

void Function_Add(String name, TRoutine routine, int argnumb, bool regonly)
{
    if (the_numb >= g_CurrentMaxLength)
    {
        g_CurrentMaxLength += 500;
        MemoryManager::SetLength((void**)&the_functions, sizeof(RFunction) * (size_t)g_CurrentMaxLength, __FILE__, __LINE__);
    }

    int idx = the_numb++;
    strcpy(the_functions[idx].f_name, name);
    the_functions[idx].f_routine    = routine;
    the_functions[idx].f_argnumb    = argnumb;
    the_functions[idx].f_regonly    = regonly;
    the_functions[idx].m_UsageCount = (unsigned int)-1;
}

void Function_Replace(String name, TRoutine routine)
{
    for (int i = 0; i < the_numb; ++i)
    {
        if (strcmp(the_functions[i].f_name, name) == 0)
        {
            the_functions[i].f_routine = routine;
            return;
        }
    }
}

int Function_GetArguments(int ind)
{
    if (ind >= 500000)
    {
        return Extension_Function_GetArguments(ind - 500000);
    }

    if (ind >= 100000)
    {
        return -1;
    }

    if ((ind < 0) || (ind >= the_numb))
    {
        return -100;
    }

    return the_functions[ind].f_argnumb;
}

bool Code_Function_Find(String name, int* ind)
{
    *ind = -1;
    if ((name == NULL) || (*name == '\0'))
    {
        return false;
    }

    *ind = Script_Find(name) + 100000;
    if (*ind >= 100000)
    {
        return true;
    }

    *ind = Extension_Function_GetId(name) + 500000;
    if (*ind >= 500000)
    {
        return true;
    }

    if (!g_fYYC && (strcmp("script_execute", name) == 0))
    {
        *ind = 499999;
        return true;
    }

    *ind = -1;
    for (int i = 0; i < the_numb; ++i)
    {
        if (strcmp(the_functions[i].f_name, name) == 0)
        {
            *ind = i;
            return true;
        }
    }

    return false;
}

void FINALIZE_Code_Function()
{
    MemoryManager::Free(the_functions);
    the_functions      = NULL;
    the_numb           = 0;
    g_CurrentMaxLength = 0;
}
