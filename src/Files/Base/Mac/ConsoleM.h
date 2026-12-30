#ifndef __CONSOLEM_H__
#define __CONSOLEM_H__

#include "Files/Base/Common.h"

// ============================================================================
// macOS stdout, file log, and remote debugger console implementation
// ============================================================================

class TConsole : public IConsole
{
public:
    bool Debug;

    TConsole(bool _debug = false)
        : Debug(_debug)
    {
    }

    virtual ~TConsole();
    virtual bool Create(const wchar_t* szTitle, bool bNoClose = true);
    virtual void Output(const char* szOutput, ...);
};

#endif // __CONSOLEM_H__
