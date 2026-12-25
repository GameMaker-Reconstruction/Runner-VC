// ============================================================================
// Files/Base/Win32/ConsoleM.cpp
// Win32 stdout, file log, and remote debugger console implementation.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <stdio.h>
#include <stdarg.h>

#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Base/Win32/ConsoleM.h"

extern bool  g_isZeus;
extern bool  g_bSendDebuggerOutput;
extern void  Debug_BufferOutput(const char* pszString);
extern FILE* YYFOPEN(const char* _pFilename, const char* _pMode);

// Global debug and release console instances
TConsole  _dbg_csol(true);
TConsole  _rel_csol(false);
IConsole& dbg_csol = _dbg_csol;
IConsole& rel_csol = _rel_csol;

TConsole::TConsole(bool _debug)
{
    hConsole = NULL;
    Debug    = _debug;
}

TConsole::~TConsole()
{
}

bool TConsole::Create(const wchar_t* szTitle, bool bNoClose)
{
    (void)szTitle;
    (void)bNoClose;
    return true;
}

void TConsole::Color(unsigned short wColor)
{
    (void)wColor;
}

void TConsole::Output(const char* szOutput, ...)
{
    char out[4096];
    char pout[4096];
    va_list va;

    if (szOutput == NULL)
    {
        sprintf_s(out, sizeof(out), "\n");
        return;
    }

    va_start(va, szOutput);
    if (!g_isZeus && !g_fInhibitDefaultOutput)
    {
        vprintf(szOutput, va);
    }
    va_end(va);

    va_start(va, szOutput);
    vsnprintf(out, sizeof(out), szOutput, va);
    va_end(va);

    if (g_bSendDebuggerOutput)
    {
        Debug_BufferOutput(out);
    }

    if (Debug)
    {
        if (g_DebugConsoleOutput)
        {
            FILE* f = YYFOPEN(g_DebugConsoleOutputFileName, "a+");
            if (f != NULL)
            {
                fputs(out, f);
                fclose(f);
            }
        }
    }
    else
    {
        if (g_ConsoleOutput)
        {
            FILE* f = YYFOPEN(g_ConsoleOutputFileName, "a+");
            if (f != NULL)
            {
                fputs(out, f);
                fclose(f);
            }
        }
    }

    if (!g_fInhibitDefaultOutput && g_isZeus)
    {
        char* pDst = pout;
        char* pSrc = out;
        while (*pSrc != '\0')
        {
            char next = pSrc[1];
            if (next == '\0')
            {
                *pDst++ = *pSrc;
                break;
            }

            char cur = *pSrc;
            if ((cur == '\r' && next == '\n') || (cur == '\n' && next == '\r'))
            {
                *pDst++ = '\n';
                pSrc += 2;
            }
            else
            {
                *pDst++ = cur;
                ++pSrc;
            }
        }
        *pDst = '\0';
        fputs(pout, stdout);
    }

    fflush(stdout);
}

void TConsole::SetTitle(const wchar_t* title)
{
    (void)title;
}

wchar_t* TConsole::GetTitle()
{
    return NULL;
}

HWND TConsole::GetHWND()
{
    return NULL;
}

void TConsole::Show(bool bShow)
{
    (void)bShow;
}

void TConsole::DisableClose()
{
}

void TConsole::Clear()
{
}

void* TConsole::GetHandle()
{
    return NULL;
}

void TConsole::Close()
{
}
