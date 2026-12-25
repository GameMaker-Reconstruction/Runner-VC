// ============================================================================
// Files/Code/Linux/Code_ErrorM.cpp
// Linux X11 modal dialog implementation for Code_Error::Create and
// Code_Error::Show.
// ============================================================================

#include "Files/Code/Code_Error.h"

#include "Files/Debug/Linux/DialogBoxM.h"


// ============================================================================
// File-scope modal dialog callback state (Code_ErrorM.cpp:20-21)
// ============================================================================

static int dialogResult = 0;

static void BlockingDialogCallback(int result)
{
    dialogResult = result;
}

// ============================================================================
// Code_Error Linux platform methods (Code_Error.h:41-42)
// ============================================================================

void Code_Error::Create()
{
}

int Code_Error::Show()
{
    g_pDialogBox->ShowErrorForm(m_pText, BlockingDialogCallback, m_ShowIgnore);
    return (!m_ShowIgnore || (dialogResult != 0)) ? 1 : 0;
}
