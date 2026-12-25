#ifndef __TSTRINGLIST_H__
#define __TSTRINGLIST_H__

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

// ============================================================================
// Singly linked list of UTF-16 (yywchar) string slices
// ============================================================================

typedef struct SPointerLinks
{
    SPointerLinks* pNext;
    yywchar*       pString;
} SPointerLinks;
YY_LAYOUT_ASSERT(sizeof(SPointerLinks) == 8, "SPointerLinks size mismatch");
YY_LAYOUT_ASSERT(offsetof(SPointerLinks, pNext) == 0, "SPointerLinks::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SPointerLinks, pString) == 4, "SPointerLinks::pString offset mismatch");

class TStringList
{
public:
    SPointerLinks* pFirst;
    SPointerLinks* pLast;
    int            Count;
    yywchar*       pBaseString;

    TStringList()
    {
        pFirst = NULL;
        pLast = NULL;
        Count = 0;
        pBaseString = NULL;
    }

    ~TStringList()
    {
        Clear();
    }

    int GetCount()
    {
        return Count;
    }

    void Clear()
    {
        SPointerLinks* pCurrent = pFirst;
        while (pCurrent != NULL)
        {
            SPointerLinks* pNext = pCurrent->pNext;
            MemoryManager::Free(pCurrent);
            pCurrent = pNext;
        }
        Count = 0;
        pFirst = NULL;
        pLast = NULL;
        if (pBaseString != NULL)
        {
            MemoryManager::Free(pBaseString);
        }
        pBaseString = NULL;
    }

    void Add(yywchar* _pStr)
    {
        Count++;
        SPointerLinks* pLink = (SPointerLinks*)MemoryManager::Alloc(sizeof(SPointerLinks), __FILE__, __LINE__, true);
        pLink->pNext = NULL;
        pLink->pString = _pStr;
        if (pFirst != NULL)
        {
            pLast->pNext = pLink;
        }
        else
        {
            pFirst = pLink;
            pLast = pLink;
        }
        pLast = pLink;
    }

    yywchar* GetLine(int idx)
    {
        SPointerLinks* pCurrent = pFirst;
        int i = 0;
        while (pCurrent != NULL)
        {
            if (i == idx)
            {
                return pCurrent->pString;
            }
            pCurrent = pCurrent->pNext;
            i++;
        }
        return NULL;
    }
};
YY_LAYOUT_ASSERT(sizeof(TStringList) == 16, "TStringList size mismatch");
YY_LAYOUT_ASSERT(offsetof(TStringList, pFirst) == 0, "TStringList::pFirst offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TStringList, pLast) == 4, "TStringList::pLast offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TStringList, Count) == 8, "TStringList::Count offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TStringList, pBaseString) == 12, "TStringList::pBaseString offset mismatch");

#endif // __TSTRINGLIST_H__
