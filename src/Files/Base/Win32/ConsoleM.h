#ifndef __CONSOLEM_H__
#define __CONSOLEM_H__

// ============================================================================
// Files/Base/Win32/ConsoleM.h
// Win32 console implementation of IConsole.
// ============================================================================

#include <stddef.h>
#include "Files/Base/Common.h"

struct HWND__;
typedef HWND__* HWND;

class TConsole : public IConsole
{
public:
    void* hConsole;
    bool  Debug;

    TConsole(bool _debug);
    virtual ~TConsole();

    virtual bool Create(const wchar_t* szTitle, bool bNoClose = true);
    virtual void Output(const char* szOutput, ...);

    void     Color(unsigned short wColor);
    void     SetTitle(const wchar_t* title);
    wchar_t* GetTitle();
    HWND     GetHWND();
    void     Show(bool bShow);
    void     DisableClose();
    void     Clear();
    void*    GetHandle();
    void     Close();
};

#endif // __CONSOLEM_H__
