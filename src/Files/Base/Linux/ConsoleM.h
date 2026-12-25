#ifndef __CONSOLEM_H__
#define __CONSOLEM_H__

#include "Files/Base/Common.h"

// ============================================================================
// Linux stdout / remote debugger console implementation
// ============================================================================

class TConsole : public IConsole
{
public:
    TConsole()
    {
    }

    virtual bool Create(const wchar_t* szTitle, bool bNoClose = true);
    virtual void Output(const char* szOutput, ...);
};
YY_LAYOUT_ASSERT(sizeof(TConsole) == 4, "TConsole size mismatch");

#endif // __CONSOLEM_H__
