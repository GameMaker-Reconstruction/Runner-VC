// ============================================================================
// Files/Object/Object_Main.cpp
// ============================================================================

#include <stdlib.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Hash.h"
#include "Files/Base/Common.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"


#include "Files/Runner/YYFile.h"


// ----------------------------------------------------------------------------
// External runtime globals
// ----------------------------------------------------------------------------
extern uint8* g_pWADBaseAddress;
extern int    Current_Object;

// ----------------------------------------------------------------------------
// Module globals (Files/Object/Object_Main.cpp:28-29)
// ----------------------------------------------------------------------------
Hash<CObjectGM>* g_ObjectHash   = NULL;
int              g_ObjectNumber = 0;

// ============================================================================
// Object subsystem lifecycle, loading, preparation, and lookup
// ============================================================================

void Object_Init()
{
    g_ObjectNumber = 0;
    g_ObjectHash   = new Hash<CObjectGM>(512);
}

void PatchParents()
{
    Hash<CObjectGM>::iterator iter = g_ObjectHash->GetIterator();
    for (CObjectGM* pObj = *iter; pObj != NULL; pObj = iter.Next())
    {
        int parent = pObj->GetParent();
        if ((parent >= 0) && (parent < 100000))
        {
            CObjectGM* pParent = g_ObjectHash->Find((unsigned int)parent);
            if (pParent != NULL)
            {
                pObj->SetParentPointer(pParent);
            }
        }
    }
}

bool Object_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;

    int* pData     = (int*)_pChunk;
    g_ObjectNumber = pData[0];

    for (int i = 0; i < g_ObjectNumber; ++i)
    {
        uint32 offset = (uint32)pData[i + 1];
        if (offset != 0)
        {
            YYObject* pObjData = (YYObject*)(g_pWADBaseAddress + offset);
            if (pObjData != NULL)
            {
                CObjectGM* pObj = new CObjectGM(i);
                pObj->LoadFromChunk(pObjData, _pBase);

                char* pName = (pObjData->pName != 0)
                                  ? (char*)(g_pWADBaseAddress + pObjData->pName)
                                  : NULL;
                pObj->SetName(pName);

                g_ObjectHash->Add((unsigned int)i, pObj);
            }
        }
    }

    PatchParents();
    return true;
}

bool Object_Prepare()
{
    init_csol.Output("Preparing %d objects:\n", g_ObjectNumber);

    Hash<CObjectGM>::iterator iter = g_ObjectHash->GetIterator();
    for (CObjectGM* pObj = *iter; pObj != NULL; pObj = iter.Next())
    {
        init_csol.Output("\tObjects %d: %s\n", pObj->GetID(), pObj->GetName());
        Current_Object = pObj->GetID();
        if (!pObj->Compile())
        {
            return false;
        }
    }

    PatchParents();
    return true;
}

bool Object_Exists(int _index)
{
    return g_ObjectHash->Find((unsigned int)_index) != NULL;
}

String Object_Name(int _index)
{
    if (g_ObjectHash != NULL)
    {
        CObjectGM* pObj = g_ObjectHash->Find((unsigned int)_index);
        if (pObj != NULL)
        {
            return pObj->GetName();
        }
    }
    return "<undefined>";
}

int Object_Find(String name)
{
    Hash<CObjectGM>::iterator iter = g_ObjectHash->GetIterator();
    for (CObjectGM* pObj = *iter; pObj != NULL; pObj = iter.Next())
    {
        if ((pObj->GetName() != NULL) && (strcmp(pObj->GetName(), name) == 0))
        {
            return pObj->GetID();
        }
    }
    return -1;
}

int Object_Add()
{
    char numBuf[256];
    _itoa(g_ObjectNumber, numBuf, 10);

    CObjectGM* pObj  = new CObjectGM(g_ObjectNumber);
    size_t     len   = strlen(numBuf) + 12; // strlen("__newobject") + 1
    char*      pName = (char*)MemoryManager::Alloc(len, __FILE__, __LINE__, true);
    strcpy(pName, "__newobject");
    strcpy(pName + 11, numBuf);
    pObj->SetNameRef(pName);

    g_ObjectHash->Add((unsigned int)g_ObjectNumber, pObj);
    return g_ObjectNumber++;
}

bool Object_Delete(int _index)
{
    g_ObjectHash->Delete((unsigned int)_index, eDelete_delete);
    return true;
}

void FINALIZE_Object_Main()
{
    g_ObjectNumber = 0;
    if (g_ObjectHash != NULL)
    {
        g_ObjectHash->Clear(eDelete_delete);
        delete g_ObjectHash;
        g_ObjectHash = NULL;
    }
}

void Object_ClearAllInstanceInfo()
{
    Hash<CObjectGM>::iterator iter = g_ObjectHash->GetIterator();
    for (CObjectGM* pObj = *iter; pObj != NULL; pObj = iter.Next())
    {
        pObj->ClearInstanceInfo();
    }
}
