#ifndef __CODE_ERROR_H__
#define __CODE_ERROR_H__

// ============================================================================
// Files/Code/Code_Error.h
// Runtime/compilation error dialog wrapper (`Code_Error`) and error reporting
// state & entry points (`Code_Report_Error`, `ShowForm`, `Error_Show`,
// `Error_Show_Action`).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/LLVM/Ref.h"

class CCode;

// ============================================================================
// Platform error dialog wrapper (Files/Code/Code_Error.h:35, sizeof == 8)
// ============================================================================

class Code_Error
{
public:
    /* +0x0000 */ char* m_pText;
    /* +0x0004 */ bool  m_ShowIgnore;

    static bool IgnoreButton;

    void Create();
    int  Show();

    void SetText(const char* _pText)
    {
        m_pText = (char*)_pText;
    }

    void SetIgnore(bool _showIgnore)
    {
        m_ShowIgnore = _showIgnore;
    }
};

YY_LAYOUT_ASSERT(sizeof(Code_Error) == 8, "Code_Error size mismatch");
YY_LAYOUT_ASSERT(offsetof(Code_Error, m_pText)      == 0x00, "Code_Error::m_pText offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Code_Error, m_ShowIgnore) == 0x04, "Code_Error::m_ShowIgnore offset mismatch");

// ============================================================================
// Global error reporting state (defined in Files/Code/Code_Error.cpp)
// ============================================================================

extern Code_Error* ErrorForm;
extern bool        firsterror;
extern bool        aborterror;
extern bool        Code_Error_Occured;
extern RefString*  Code_Error_String;
extern RefString*  Display_Error_Message;
extern bool        Display_Error_Occurred;

// ============================================================================
// Error reporting entry points (Files/Code/Code_Error.cpp)
// ============================================================================

void Code_Report_Error(CCode* code, int pos, String str);
bool ShowForm(String msg, bool showignore);
void Error_Show(String errstr, bool serious);
void Error_Show_Action(String errstr, bool serious);

#endif // __CODE_ERROR_H__
