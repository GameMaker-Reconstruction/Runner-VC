// ============================================================================
// Platform/Win32/MemTraceSys.cpp
// Win32 system primitives for the memory tracer subsystem (string copy,
// high-resolution timer, file I/O, and vsnprintf wrapper).
// ============================================================================

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"

namespace MemTrace
{
    extern const char kPlatformName[] = "Windows";

    void Strcpy(char* dest, unsigned int dest_size, const char* src)
    {
        if (dest_size == 0)
        {
            return;
        }

        unsigned int remaining = dest_size - 1;
        char* pDst = dest;
        if (dest_size != 1)
        {
            do
            {
                char ch = *src++;
                --remaining;
                if (ch == '\0')
                {
                    break;
                }
                *pDst++ = ch;
            }
            while (remaining != 0);
        }
        *pDst = '\0';
    }

    int64 TimerGetSystemFrequencyInt()
    {
        static int64 s_TimerFrequency = 0;
        if (s_TimerFrequency == 0)
        {
            LARGE_INTEGER freq;
            freq.QuadPart = 0;
            QueryPerformanceFrequency(&freq);
            s_TimerFrequency = freq.QuadPart;
        }
        return s_TimerFrequency;
    }

    int64 TimerGetSystemCounter()
    {
        LARGE_INTEGER ticks;
        ticks.QuadPart = 0;
        QueryPerformanceCounter(&ticks);
        return ticks.QuadPart;
    }

    void* FileOpenForReadWrite(const char* fn)
    {
        return (void*)CreateFileA(
            fn,
            FILE_GENERIC_WRITE,
            FILE_SHARE_READ,
            NULL,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            NULL);
    }

    void FileWrite(void* fh, const void* data, unsigned int size)
    {
        DWORD bytesWritten = 0;
        WriteFile((HANDLE)fh, data, size, &bytesWritten, NULL);
    }

    void FileClose(void* fh)
    {
        CloseHandle((HANDLE)fh);
    }

    void FileSeekTo(void* fh, int64 pos)
    {
        LARGE_INTEGER li;
        li.QuadPart = pos;
        SetFilePointerEx((HANDLE)fh, li, NULL, FILE_BEGIN);
    }

    int64 FileSize(void* fh)
    {
        LARGE_INTEGER val;
        val.QuadPart = 0;
        GetFileSizeEx((HANDLE)fh, &val);
        return val.QuadPart;
    }

    void FileRead(void* fh, void* buffer, unsigned int size)
    {
        DWORD bytes_read = 0;
        ReadFile((HANDLE)fh, buffer, size, &bytes_read, NULL);
    }

    int Vsnprintf(char* buffer, unsigned int buffer_size, const char* fmt, va_list args)
    {
        int result = _vsnprintf(buffer, buffer_size, fmt, args);
        if (result < 0)
        {
            return (int)strlen(buffer);
        }
        return result;
    }
}
