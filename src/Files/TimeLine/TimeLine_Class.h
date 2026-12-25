#ifndef __TIMELINE_CLASS_H__
#define __TIMELINE_CLASS_H__

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Platform/cARRAY_STRUCTURE.h"
#include "Files/Event/Event_Class.h"

// ============================================================================
// Timeline resource definition
// ============================================================================

struct YYTimeline;

// ----------------------------------------------------------------------------
// CTimeLine (Files/TimeLine/TimeLine_Class.h:40, sizeof == 24)
// Holds ordered step moments (s_step) paired with either CEvent* actions or
// tagged script indices ((script << 1) | 1) in s_event.
// ----------------------------------------------------------------------------
class CTimeLine
{
    friend struct CTimeLine_LayoutCheck;

private:
    CTimeLine* instance_handle;

public:
    cARRAY_CLASS<CEvent*> s_event;
    cARRAY_STRUCTURE<int> s_step;

    CTimeLine()
    {
        Clear();
        instance_handle = this;
    }

    virtual ~CTimeLine();
    void Free();

    CEvent* GetEvent(int index);
    int     GetStep(int index);
    int     GetCount();

    void Clear();
    bool LoadFromChunk(YYTimeline* _pTL, uint8* _pBase);
    bool Compile();
    int  Find(int step);
    int  FindLarger(double step);
    int  FindSmaller(double step);
    void AddMoment(int step);
    void DeleteMoment(int step);
    void AddMomentScript(int step, int script);
    void MakeMomentScript(int step, int script);
};

struct CTimeLine_LayoutCheck
{
};

#endif // __TIMELINE_CLASS_H__
