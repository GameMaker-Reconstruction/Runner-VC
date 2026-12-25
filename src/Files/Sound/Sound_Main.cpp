// ============================================================================
// Files/Sound/Sound_Main.cpp
// Legacy sound asset list management (Sound_Init, Sound_Load, Sound_WAVs,
// Sound_Prepare, Sound_Add/Replace/Delete, and lookup helpers).
// ============================================================================

#include <string.h>
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Platform/cARRAY_MEMORY.h"
#include "Files/Runner/YYFile.h"
#include "Files/Sound/CSound.h"
#include "Files/Sound/Sound_Main.h"

static cARRAY_CLASS<CSound*>      items;
static cARRAY_MEMORY<const char*> names;
static int                        number = 0;

void Sound_Init()
{
    items.setLength(0);
    names.setLength(0);
    number = 0;
}

void FINALIZE_Sound()
{
    int len = items.Length;
    for (int i = 0; i < len; ++i)
    {
        CSound* pSound = items.Get(i);
        if (pSound != NULL)
        {
            delete pSound;
        }
        items.Array[i] = NULL;
    }
    items.setLength(0);
}

bool Sound_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    dbg_csol.Output("Sound_Init()\n");

    uint32 count = *(uint32*)_pChunk;
    number = (int)count;
    items.setLength((int)count);
    names.setLength((int)count);

    for (uint32 i = 0; i < count; ++i)
    {
        uint32 offset = *(uint32*)(_pChunk + 4 + i * 4);
        CSound* pSound = NULL;
        char* pNameCopy = NULL;

        if (offset != 0)
        {
            YYSound* pEntry = (YYSound*)(g_pWADBaseAddress + offset);
            if (pEntry != NULL)
            {
                pSound = new CSound();
                pSound->LoadFromChunk(pEntry, _pBase);

                const char* pName = (pEntry->pName != 0) ? (const char*)(g_pWADBaseAddress + pEntry->pName) : NULL;
                size_t len = strlen(pName);
                pNameCopy = (char*)MemoryManager::Alloc((uint32)(len + 1), "Files/Sound/Sound_Main.cpp", 95, true);
                strcpy(pNameCopy, pName);
            }
        }

        if (names.Array[i] != NULL)
        {
            MemoryManager::Free(names.Array[i]);
        }
        items.Array[i] = pSound;
        names.Array[i] = pNameCopy;
    }

    return true;
}

bool Sound_WAVs(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;
    dbg_csol.Output("Wave_Init()\n");

    int len = items.Length;
    for (int i = 0; i < len; ++i)
    {
        CSound* pSound = items.Array[i];
        if (pSound != NULL)
        {
            uint32 offset = *(uint32*)(_pChunk + 4 + pSound->m_WAVindex * 4);
            pSound->m_pBuffer = (offset != 0) ? (void*)(g_pWADBaseAddress + offset) : NULL;
        }
    }

    return true;
}

bool Sound_Prepare()
{
    for (int i = 0; i < number; ++i)
    {
        if (i < items.Length && items.Array[i] != NULL)
        {
            items.Array[i]->Prepare();
        }
    }
    return true;
}

int Sound_Number()
{
    return number;
}

void Sound_End()
{
    items.setLength(0);
}

bool Sound_Exists(int index)
{
    if (index >= 0 && index < number && index < items.Length)
    {
        return items.Array[index] != NULL;
    }
    return false;
}

String Sound_Name(int index)
{
    if (index >= 0 && index < number && index < items.Length && items.Array[index] != NULL)
    {
        return names.Array[index];
    }
    return "<undefined>";
}

int Sound_Find(String name)
{
    for (int i = 0; i < number; ++i)
    {
        if (i < items.Length && items.Array[i] != NULL && strcmp(names.Array[i], name) == 0)
        {
            return i;
        }
    }
    return -1;
}

CSound* Sound_Data(int index)
{
    if (index >= 0 && index < number && index < items.Length)
    {
        return items.Array[index];
    }
    return NULL;
}

int Sound_Add(String fname, int kind, bool preload)
{
    number++;
    items.setLength(number);
    names.setLength(number);

    names.Array[number - 1] = YYStrDup(fname);
    items.Array[number - 1] = new CSound();

    CSound* pSound = items.Get(number - 1);
    if (pSound->LoadFromFile(fname, kind, preload))
    {
        return number - 1;
    }
    return -1;
}

bool Sound_Replace(int numb, String fname, int kind, bool preload)
{
    if (numb < 0 || numb >= number)
    {
        return false;
    }

    CSound* pOld = items.Get(numb);
    if (pOld != NULL)
    {
        delete pOld;
    }

    items.Array[numb] = new CSound();
    CSound* pNew = items.Get(numb);
    return pNew->LoadFromFile(fname, kind, preload);
}

bool Sound_Delete(int numb)
{
    if (numb < 0 || numb >= number || numb >= items.Length)
    {
        return false;
    }

    CSound* pSound = items.Array[numb];
    if (pSound == NULL)
    {
        return false;
    }

    delete pSound;
    items.Array[numb] = NULL;

    if (names.Array[numb] != NULL)
    {
        MemoryManager::Free(names.Array[numb]);
    }
    names.Array[numb] = NULL;
    return true;
}
