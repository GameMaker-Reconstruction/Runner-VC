// ============================================================================
// Files/Code/iPad/Code_ErrorM.cpp
// macOS/iOS implementation for Code_Error::Create and Code_Error::Show.
// ============================================================================

#include "Files/Base/Utils.h"
#include "Files/Code/Code_Error.h"

void Code_Error::Create()
{
}

int Code_Error::Show()
{
    ShowMessage(m_pText);
    return 1;
}
