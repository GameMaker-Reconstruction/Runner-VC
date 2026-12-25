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
    CCode* e_code;
    String e_codeString;

    CEvent();
    virtual ~CEvent();

    void Free();
    void Execute(CInstance* _self, CInstance* _other);
    void Clear();
    bool LoadFromChunk(YYEvent* _pEvent, uint8* _pBase);
    bool Compile();
};

// ----------------------------------------------------------------------------
// DynamicArrayOfCEvent (Files/Event/Event_Class.h:87, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfCEvent
{
    int      length;
    CEvent** arr;
};

#endif // __EVENT_CLASS_H__
