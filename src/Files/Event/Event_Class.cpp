// ============================================================================
// Files/Event/Event_Class.cpp
// ============================================================================

#include "Files/Event/Event_Class.h"
#include "Files/LLVM/YYGML.h"

#include "Files/Runner/YYFile.h"


#include "Files/Code/Code_Main.h"


// WAD / compilation mode globals defined in Files/Runner/Runner_Form.cpp
extern uint8* g_pWADBaseAddress;
extern bool   g_fCompiledToVM;
extern bool   g_fYYC;

// ============================================================================
// CEvent implementation (Event_Class.cpp:40-193)
// ============================================================================

CEvent::CEvent()
{
    e_code = NULL;
    e_codeString = NULL;
}

void CEvent::Clear()
{
}

bool CEvent::LoadFromChunk(YYEvent* _pEvent, uint8* _pBase)
{
    (void)_pBase;

    uint32* ppAction = (uint32*)(_pEvent + 1);
    YYAction* pAction = (ppAction[0] != 0) ? (YYAction*)(g_pWADBaseAddress + ppAction[0]) : NULL;

    if (g_fCompiledToVM || g_fYYC)
    {
        e_codeString = "";
        e_code = new CCode((int)pAction->code, false);
    }

    return true;
}

bool CEvent::Compile()
{
    bool Result = true;
    return Result;
}

CEvent::~CEvent()
{
}

void CEvent::Free()
{
    delete this;
}

void CEvent::Execute(CInstance* _self, CInstance* _other)
{
    RValue res;
    bool oldrel = Argument_Relative;
    Argument_Relative = false;
    Code_Execute(_self, _other, e_code, &res, 1);
    Argument_Relative = oldrel;
}
