// ============================================================================
// Files/Graphics/Graphics_D3DX.cpp
// Implements the D3DXVector3 vector construction helper.
// ============================================================================

#include "Files/Graphics/Graphics_D3DX.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#endif

void D3DXVector3(float _x, float _y, float _z, TD3DXVector3& Result)
{
    Result.x = _x;
    Result.y = _y;
    Result.z = _z;
}

#if defined(_WIN32)
void D3DError(long hID, wchar_t* pString, ...)
{
    wchar_t errorBuf[1024];
    wchar_t msgBuf[1024];
    wchar_t outBuf[1024];
    memset(errorBuf, 0, sizeof(errorBuf));

    va_list args;
    va_start(args, pString);
    vswprintf_s(msgBuf, 1024, pString, args);
    va_end(args);

    LPWSTR pErr = NULL;
    if (FormatMessageW(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL,
            (DWORD)hID,
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (LPWSTR)&pErr,
            0,
            NULL) != 0 && pErr != NULL)
    {
        swprintf_s(outBuf, 1024, L"D3DError  :  %s  :  %s\n", pErr, msgBuf);
        LocalFree(pErr);
    }
    else
    {
        swprintf_s(outBuf, 1024, L"D3DError  :  %08x  :  %s\n", (unsigned int)hID, msgBuf);
    }
    OutputDebugStringW(outBuf);
}
#endif
