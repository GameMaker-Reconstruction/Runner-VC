#ifndef __EVENT_CLASS_H__
#define __EVENT_CLASS_H__

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Object and timeline event representation
// ============================================================================

class CCode;
class CInstance;
struct YYEvent;

// ----------------------------------------------------------------------------
// CEvent (Files/Event/Event_Class.h:25, sizeof == 12)
// ----------------------------------------------------------------------------
class CEvent
{
public:
    /* +0x0004 */ CCode* e_code;
    /* +0x0008 */ String e_codeString;

    CEvent();
    virtual ~CEvent();

    void Free();
    void Execute(CInstance* _self, CInstance* _other);
    void Clear();
    bool LoadFromChunk(YYEvent* _pEvent, uint8* _pBase);
    bool Compile();
};

YY_LAYOUT_ASSERT(sizeof(CEvent) == 12, "CEvent size mismatch");
YY_LAYOUT_ASSERT(offsetof(CEvent, e_code) == 4, "CEvent::e_code offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEvent, e_codeString) == 8, "CEvent::e_codeString offset mismatch");

// ----------------------------------------------------------------------------
// DynamicArrayOfCEvent (Files/Event/Event_Class.h:87, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfCEvent
{
    /* +0x0000 */ int      length;
    /* +0x0004 */ CEvent** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCEvent) == 8, "DynamicArrayOfCEvent size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCEvent, length) == 0, "DynamicArrayOfCEvent::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCEvent, arr) == 4, "DynamicArrayOfCEvent::arr offset mismatch");

#endif // __EVENT_CLASS_H__
