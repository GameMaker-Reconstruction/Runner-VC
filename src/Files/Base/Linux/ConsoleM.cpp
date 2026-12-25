// ============================================================================
// Files/Base/Linux/ConsoleM.cpp
// ============================================================================

#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include "Files/Base/Common.h"
#include "Files/Base/Linux/ConsoleM.h"

// External debugger output hooks owned by Files/Debug/Debug_NetworkInterface.cpp
extern bool g_bSendDebuggerOutput;
extern void Debug_BufferOutput(const char* pszString);

// Global debug / release console instances (ConsoleM.cpp:6-8)
TConsole  _dbg_csol;
IConsole& dbg_csol = _dbg_csol;
IConsole& rel_csol = _dbg_csol;

bool TConsole::Create(const wchar_t* szTitle, bool bNoClose)
{
    return true;
}

void TConsole::Output(const char* szOutput, ...)
{
    char out[4096];
    va_list va;

    va_start(va, szOutput);
    vfprintf(stdout, szOutput, va);
    va_end(va);

    if (g_bSendDebuggerOutput)
    {
        va_start(va, szOutput);
        vsnprintf(out, sizeof(out), szOutput, va);
        va_end(va);
        Debug_BufferOutput(out);
    }
}

char* _itoa(int value, char* result, int base)
{
    // Validate radix range [2, 36]
    if (base < 2 || base > 36)
    {
        *result = '\0';
        return result;
    }

    char* ptr = result;
    char* ptr1 = result;
    char tmp_char;
    int tmp_value;

    do
    {
        tmp_value = value;
        value /= base;
        *ptr++ = "zyxwvutsrqponmlkjihgfedcba9876543210123456789abcdefghijklmnopqrstuvwxyz"[35 + (tmp_value - value * base)];
    }
    while (value);

    // Append negative sign for negative inputs
    if (tmp_value < 0)
    {
        *ptr++ = '-';
    }
    *ptr-- = '\0';

    while (ptr1 < ptr)
    {
        tmp_char = *ptr;
        *ptr-- = *ptr1;
        *ptr1++ = tmp_char;
    }

    return result;
}

char* strlwr(char* _pS)
{
    char* pS = _pS;
    while (*pS != '\0')
    {
        if (isupper((int)*pS))
        {
            *pS = (char)tolower((int)*pS);
        }
        pS++;
    }
    return _pS;
}

char* strupr(char* _pS)
{
    char* pS = _pS;
    while (*pS != '\0')
    {
        if (islower((int)*pS))
        {
            *pS = (char)toupper((int)*pS);
        }
        pS++;
    }
    return _pS;
}
