// ============================================================================
// Files/TimeLine/TimeLine_Class.cpp
// ============================================================================

#include <stdint.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/TimeLine/TimeLine_Class.h"


#include "Files/Runner/YYFile.h"


extern int Current_Event_Type;
extern int Current_Event_Number;

// ============================================================================
// CTimeLine implementation
// ============================================================================

CTimeLine::~CTimeLine()
{
    Clear();
}

void CTimeLine::Free()
{
    delete this;
}

CEvent* CTimeLine::GetEvent(int index)
{
    if (index >= 0 && index < s_event.GetLength())
    {
        return s_event.Get(index);
    }
    return NULL;
}

int CTimeLine::GetStep(int index)
{
    if (index >= 0 && index < s_event.GetLength())
    {
        return *s_step.Get(index);
    }
    return 0;
}

int CTimeLine::GetCount()
{
    return s_event.GetLength();
}

void CTimeLine::Clear()
{
    for (int i = s_event.GetLength() - 1; i >= 0; --i)
    {
        // Clear tagged script-moment pointers before cARRAY_CLASS deletes elements.
        if (((intptr_t)s_event.Get(i) & 1) != 0)
        {
            s_event.Set(i, NULL);
        }
    }
    s_event.Reset();
    s_step.Reset();
}

bool CTimeLine::LoadFromChunk(YYTimeline* _pTL, uint8* _pBase)
{
    Clear();
    s_event.setLength(_pTL->count);
    s_step.setLength(_pTL->count);

    YYTimelineEntry* pEntries = (YYTimelineEntry*)(_pTL + 1);
    for (int i = 0; i < _pTL->count; ++i)
    {
        s_step.Set(i, pEntries[i].key);

        CEvent* pEv = new CEvent();
        YYEvent* pYYEv = (pEntries[i].value != 0)
            ? (YYEvent*)(g_pWADBaseAddress + pEntries[i].value)
            : NULL;
        pEv->LoadFromChunk(pYYEv, _pBase);
        s_event.Set(i, pEv);
    }

    return true;
}

bool CTimeLine::Compile()
{
    Current_Event_Type = 100000;
    for (int i = 0; i < s_event.GetLength(); ++i)
    {
        Current_Event_Number = *s_step.Get(i);
        if (!s_event.Get(i)->Compile())
        {
            return false;
        }
    }
    return true;
}

int CTimeLine::Find(int step)
{
    int len = s_step.GetLength();
    for (int i = 0; i < len; ++i)
    {
        if (*s_step.Get(i) == step)
        {
            return i;
        }
    }
    return -1;
}

int CTimeLine::FindLarger(double step)
{
    int len = s_step.GetLength();
    if (len == 0)
    {
        return 0;
    }
    if (step > (double)*s_step.Get(len - 1))
    {
        return len;
    }
    for (int i = 0; i < len; ++i)
    {
        if ((double)*s_step.Get(i) >= step)
        {
            return i;
        }
    }
    return len;
}

int CTimeLine::FindSmaller(double step)
{
    int len = s_step.GetLength();
    if (len == 0)
    {
        return -1;
    }
    if ((double)*s_step.Get(0) > step)
    {
        return -1;
    }
    for (int i = len - 1; i >= 0; --i)
    {
        if (step >= (double)*s_step.Get(i))
        {
            return i;
        }
    }
    return -1;
}

void CTimeLine::AddMoment(int step)
{
    int len = s_step.GetLength();
    int idx = len;
    for (int i = 0; i < len; ++i)
    {
        if (*s_step.Get(i) >= step)
        {
            idx = i;
            break;
        }
    }

    if (idx < len && *s_step.Get(idx) == step)
    {
        return;
    }

    s_step.Insert(idx, step);
    s_event.Insert(idx, new CEvent());
}

void CTimeLine::DeleteMoment(int step)
{
    int len = s_step.GetLength();
    if (len == 0)
    {
        return;
    }

    int idx = len - 1;
    for (int i = 0; i < len; ++i)
    {
        if (*s_step.Get(i) >= step)
        {
            idx = i;
            break;
        }
    }

    if (*s_step.Get(idx) == step)
    {
        if (((intptr_t)s_event.Get(idx) & 1) != 0)
        {
            s_event.Set(idx, NULL);
        }
        s_event.Remove(idx);
        s_step.Remove(idx);
    }
}

void CTimeLine::AddMomentScript(int step, int script)
{
    int idx = FindSmaller((double)step);
    if (idx != -1 && idx < s_step.GetLength() && *s_step.Get(idx) == step)
    {
        return;
    }

    s_step.Insert(idx + 1, step);
    s_event.Insert(idx + 1, (CEvent*)(intptr_t)((script << 1) | 1));
}

void CTimeLine::MakeMomentScript(int step, int script)
{
    int idx = FindSmaller((double)step);
    if (idx < 0)
    {
        idx = 0;
    }
    else if (idx < s_step.GetLength() && *s_step.Get(idx) == step)
    {
        return;
    }

    s_event.Set(idx, (CEvent*)(intptr_t)((script << 1) | 1));
}
