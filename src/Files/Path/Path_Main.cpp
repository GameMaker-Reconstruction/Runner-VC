// ============================================================================
// Files/Path/Path_Main.cpp
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Path/Path_Class.h"
#include "Files/Path/Path_Main.h"


#include "Files/Runner/YYFile.h"


#include "Files/Support/Support_Stream.h"


#include "Files/Code/Code_Error.h"


// ============================================================================
// Registry state (Files/Path/Path_Main.cpp:35-37)
// ============================================================================

namespace Path_Main
{
    String* names  = NULL;
    int     number = 0;
}

static DynamicArrayOfCPath items = { 0, NULL };

// ============================================================================
// Path registry lifecycle, loading, lookup, and editing API
// ============================================================================

void Path_Quit()
{
    if (items.arr != NULL)
    {
        for (int i = 0; i < Path_Main::number; ++i)
        {
            if (items.arr[i] != NULL)
            {
                items.arr[i]->Free();
                items.arr[i] = NULL;
            }
        }
        MemoryManager::Free(items.arr);
        items.arr    = NULL;
        items.length = 0;

        if (Path_Main::names != NULL)
        {
            MemoryManager::Free(Path_Main::names);
        }
        Path_Main::names  = NULL;
        Path_Main::number = 0;
    }
}

void Path_Init()
{
    Path_Quit();
}

bool Path_Load(CStream* _str)
{
    Path_Quit();

    int ver = _str->ReadInteger();
    if (ver != 420 && ver != 800)
    {
        return false;
    }

    Path_Main::number = _str->ReadInteger();
    MemoryManager::SetLength((void**)&items.arr, sizeof(CPath*) * Path_Main::number, __FILE__, __LINE__);
    items.length = Path_Main::number;
    MemoryManager::SetLength((void**)&Path_Main::names, sizeof(String) * Path_Main::number, __FILE__, __LINE__);

    for (int i = 0; i < Path_Main::number; ++i)
    {
        CStream* pSub = (ver == 800) ? _str->ReadCompressedStream() : _str;
        bool exists = pSub->ReadBoolean();
        items.arr[i]        = NULL;
        Path_Main::names[i] = NULL;

        if (exists)
        {
            if (Path_Main::names[i] != NULL)
            {
                MemoryManager::Free(Path_Main::names[i]);
                Path_Main::names[i] = NULL;
            }
            pSub->ReadString(Path_Main::names[i]);
            items.arr[i] = new CPath();
            if (!items.arr[i]->LoadFromStream(pSub))
            {
                return false;
            }
        }

        if (ver == 800 && pSub != NULL)
        {
            delete pSub;
        }
    }

    return true;
}

bool Path_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;

    uint32 count = *(uint32*)_pChunk;
    Path_Main::number = (int)count;
    MemoryManager::SetLength((void**)&items.arr, sizeof(CPath*) * count, __FILE__, __LINE__);
    items.length = (int)count;
    MemoryManager::SetLength((void**)&Path_Main::names, sizeof(String) * count, __FILE__, __LINE__);

    for (uint32 i = 0; i < count; ++i)
    {
        uint32 offset = *(uint32*)(_pChunk + 4 + i * 4);
        char*  pNameCopy = NULL;
        CPath* pPath     = NULL;

        if (offset != 0)
        {
            YYPath* pEntry = (YYPath*)(g_pWADBaseAddress + offset);
            if (pEntry != NULL)
            {
                pPath = new CPath();
                pPath->LoadFromChunk(pEntry, _pBase);

                const char* pName = (pEntry->pName != 0)
                    ? (const char*)(g_pWADBaseAddress + pEntry->pName)
                    : NULL;
                size_t len = strlen(pName);
                pNameCopy = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
                strcpy(pNameCopy, pName);
            }
        }

        if (Path_Main::names[i] != NULL)
        {
            MemoryManager::Free(Path_Main::names[i]);
            Path_Main::names[i] = NULL;
        }

        items.arr[i]        = pPath;
        Path_Main::names[i] = pNameCopy;
    }

    return true;
}

int Path_Number()
{
    return Path_Main::number;
}

bool Path_Exists(int index)
{
    return (index >= 0) && (index < Path_Main::number) && (items.arr[index] != NULL);
}

String Path_Name(int index)
{
    if (index >= 0 && index < Path_Main::number && items.arr[index] != NULL)
    {
        return Path_Main::names[index];
    }
    return "<undefined>";
}

int Path_Find(String name)
{
    for (int i = 0; i < Path_Main::number; ++i)
    {
        if (items.arr[i] != NULL && strcmp(Path_Main::names[i], name) == 0)
        {
            return i;
        }
    }
    return -1;
}

CPath* Path_Data(int index)
{
    if (index >= 0 && index < Path_Main::number)
    {
        return items.arr[index];
    }
    return NULL;
}

int Path_Add()
{
    int idx = Path_Main::number++;
    MemoryManager::SetLength((void**)&items.arr, sizeof(CPath*) * Path_Main::number, __FILE__, __LINE__);
    items.length = Path_Main::number;
    MemoryManager::SetLength((void**)&Path_Main::names, sizeof(String) * Path_Main::number, __FILE__, __LINE__);

    char buf[256];
    snprintf(buf, sizeof(buf), "__newpath%d", idx);
    Path_Main::names[idx] = YYStrDup(buf);
    items.arr[idx]        = new CPath();

    return Path_Main::number - 1;
}

bool Path_Delete(int index)
{
    if (index < 0 || index >= Path_Main::number || items.arr[index] == NULL)
    {
        return false;
    }

    items.arr[index]->Free();
    items.arr[index] = NULL;
    MemoryManager::Free(Path_Main::names[index]);
    Path_Main::names[index] = NULL;
    return true;
}

int Path_Duplicate(int index)
{
    if (index < 0 || index >= Path_Main::number || items.arr[index] == NULL)
    {
        return -1;
    }

    int newIdx = Path_Main::number++;
    MemoryManager::SetLength((void**)&items.arr, sizeof(CPath*) * Path_Main::number, __FILE__, __LINE__);
    items.length = Path_Main::number;
    MemoryManager::SetLength((void**)&Path_Main::names, sizeof(String) * Path_Main::number, __FILE__, __LINE__);

    char buf[256];
    snprintf(buf, sizeof(buf), "__newpath%d", newIdx);
    Path_Main::names[newIdx] = YYStrDup(buf);
    items.arr[newIdx]        = new CPath();
    items.arr[newIdx]->Assign(items.arr[index]);

    return Path_Main::number - 1;
}

bool Path_Assign(int index, int source)
{
    if (source < 0 || source >= Path_Main::number || items.arr[source] == NULL)
    {
        return false;
    }
    if (index < 0 || index >= Path_Main::number)
    {
        return false;
    }
    if (index == source)
    {
        Error_Show_Action("ERROR: Can not assign a path to itself!", false);
        return false;
    }

    if (items.arr[index] == NULL)
    {
        items.arr[index] = new CPath();
    }
    items.arr[index]->Assign(items.arr[source]);
    return true;
}

void INITIALIZE_Path()
{
    items.arr    = NULL;
    items.length = 0;
}
