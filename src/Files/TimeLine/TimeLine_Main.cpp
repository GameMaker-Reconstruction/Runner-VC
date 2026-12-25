// ============================================================================
// Files/TimeLine/TimeLine_Main.cpp
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Platform/cARRAY_MEMORY.h"
#include "Files/TimeLine/TimeLine_Class.h"
#include "Files/TimeLine/TimeLine_Main.h"


#include "Files/Runner/YYFile.h"


extern int Current_Object;

// ============================================================================
// File-scope timeline registry storage (Files/TimeLine/TimeLine_Main.cpp:26-27)
// ============================================================================

static cARRAY_CLASS<CTimeLine*>*   items = NULL;
static cARRAY_MEMORY<const char*>* names = NULL;

// ============================================================================
// Timeline lifecycle, loading, lookup, and editing API
// ============================================================================

void TimeLine_Quit()
{
    if (items != NULL)
    {
        delete items;
    }
    if (names != NULL)
    {
        delete names;
    }
    items = NULL;
    names = NULL;
}

void TimeLine_Init()
{
    if (items != NULL)
    {
        delete items;
    }
    items = new cARRAY_CLASS<CTimeLine*>();

    if (names != NULL)
    {
        delete names;
    }
    names = new cARRAY_MEMORY<const char*>();
}

bool TimeLine_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;

    uint32 count = *(uint32*)_pChunk;
    items->setLength((int)count);
    names->setLength((int)count);

    for (uint32 i = 0; i < count; ++i)
    {
        uint32 offset = *(uint32*)(_pChunk + 4 + i * 4);
        const char* pName = NULL;
        CTimeLine*  pTL   = NULL;

        if (offset != 0)
        {
            YYTimeline* pEntry = (YYTimeline*)(g_pWADBaseAddress + offset);
            if (pEntry != NULL)
            {
                pTL = new CTimeLine();
                pTL->LoadFromChunk(pEntry, _pBase);
                pName = (pEntry->pName != 0)
                    ? (const char*)(g_pWADBaseAddress + pEntry->pName)
                    : NULL;
            }
        }

        if (names->Array[i] != NULL)
        {
            MemoryManager::Free(names->Array[i]);
        }
        items->Array[i] = pTL;
        names->Array[i] = pName;
    }

    return true;
}

bool TrackView_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    int count = *(int*)_pChunk;
    dbg_csol.Output("TrackView count : %d\n", count);

    int* pData = (int*)(_pChunk + 12);
    for (int i = 0; i < count; ++i)
    {
        int frameRate  = pData[-1];
        int trackCount = pData[0];
        dbg_csol.Output("TrackView frameRate : %d\n", frameRate);
        dbg_csol.Output("TrackView trackCount : %d\n", trackCount);
        pData += 1;
    }

    return true;
}

int TimeLine_Number()
{
    return items->GetLength();
}

bool TimeLine_Exists(int index)
{
    if (index < 0 || index >= items->GetLength())
    {
        return false;
    }
    return items->Get(index) != NULL;
}

String TimeLine_Name(int index)
{
    if (index >= 0 && index < items->GetLength() && items->Get(index) != NULL)
    {
        return names->Get(index);
    }
    return "<undefined>";
}

int TimeLine_Find(String name)
{
    int len = names->GetLength();
    for (int i = 0; i < len; ++i)
    {
        if (i < items->GetLength() && items->Get(i) != NULL && strcmp(names->Get(i), name) == 0)
        {
            return i;
        }
    }
    return -1;
}

CTimeLine* TimeLine_Data(int index)
{
    if (index >= 0 && index < items->GetLength())
    {
        return items->Get(index);
    }
    return NULL;
}

bool TimeLine_Prepare()
{
    for (int i = 0; i < items->GetLength(); ++i)
    {
        if (items->Get(i) != NULL)
        {
            Current_Object = i;
            if (!items->Get(i)->Compile())
            {
                return false;
            }
        }
    }
    return true;
}

int TimeLine_Add()
{
    int idx = items->GetLength();
    char buf[128];
    sprintf(buf, "__newtimeline%d", idx);
    names->Insert(idx, YYStrDup(buf));
    items->Insert(idx, new CTimeLine());
    return idx;
}

bool TimeLine_Delete(int index)
{
    if (index < 0 || index >= items->GetLength())
    {
        return false;
    }

    if (items->Get(index) == NULL)
    {
        return false;
    }

    items->Remove(index);

    if (names->Array[index] != NULL)
    {
        MemoryManager::Free(names->Array[index]);
    }
    names->Array[index] = NULL;
    names->Remove(index);

    return true;
}

void FINALIZE_Timeline_Main()
{
    if (items != NULL)
    {
        delete items;
        items = NULL;
    }
    if (names != NULL)
    {
        delete names;
        names = NULL;
    }
}
