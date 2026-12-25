// ============================================================================
// Files/Base/Linux/UtilsM.cpp
// ============================================================================

#include "Files/Base/Common.h"
#include "Files/Base/Utils.h"

// External dependencies owned by later layers:
// - DialogBox (Files/Debug/Linux/DialogBoxM.h)
// - g_pDialogBox (Files/Platform/Linux/TFormM.cpp)
// - g_pWindowCaption (Files/Function/Function_Interaction.cpp)
typedef void (*DialogCallbackFn)(int);

class DialogBox
{
public:
    void ShowMessage(const char* _pszTitle, const char* _pszMsg, DialogCallbackFn _pCallback, bool _bWait);
};

extern DialogBox* g_pDialogBox;
extern char*      g_pWindowCaption;

void ShowMessage(String msg)
{
    if (g_pDialogBox != NULL)
    {
        g_pDialogBox->ShowMessage(g_pWindowCaption, msg, NULL, true);
    }
    else
    {
        dbg_csol.Output("ShowMessage: %s\n", msg);
    }
}
