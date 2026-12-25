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
    /* +0x0004 */ void* hConsole;
    /* +0x0008 */ bool  Debug;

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

YY_LAYOUT_ASSERT(sizeof(TConsole) == 12, "TConsole size mismatch");
YY_LAYOUT_ASSERT(offsetof(TConsole, hConsole) == 0x04, "TConsole::hConsole offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TConsole, Debug)    == 0x08, "TConsole::Debug offset mismatch");

#endif // __CONSOLEM_H__
