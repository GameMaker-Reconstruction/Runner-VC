// ============================================================================
// Files/Base/Mac/ConsoleM.cpp
// ============================================================================

#include <ctype.h>
#include <stdlib.h>

#include "Files/Base/Common.h"
#include "Files/Base/Mac/ConsoleM.h"

// Global debug and release console instances
TConsole  _dbg_csol(true);
IConsole& dbg_csol = _dbg_csol;
IConsole& rel_csol = _dbg_csol;

TConsole::~TConsole()
{
}

bool TConsole::Create(const wchar_t* szTitle, bool bNoClose)
{
    (void)szTitle;
    (void)bNoClose;
    return true;
}

char* _itoa(int value, char* result, int base)
{
    if (base < 2 || base > 36)
    {
        *result = '\0';
        return result;
    }

    char* ptr  = result;
    char* ptr1 = result;
    char  tmp_char;
    int   tmp_value;

    do
    {
        tmp_value = value;
        value /= base;
        *ptr++ = "zyxwvutsrqponmlkjihgfedcba9876543210123456789abcdefghijklmnopqrstuvwxyz"[35 + (tmp_value - value * base)];
    }
    while (value != 0);

    if (tmp_value < 0)
    {
        *ptr++ = '-';
    }
    *ptr-- = '\0';

    while (ptr1 < ptr)
    {
        tmp_char = *ptr;
        *ptr--   = *ptr1;
        *ptr1++  = tmp_char;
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
