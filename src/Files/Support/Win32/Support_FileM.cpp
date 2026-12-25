// ============================================================================
// Files/Support/Win32/Support_FileM.cpp
// Win32 file, directory, path manipulation, shell execution, and temp helpers.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

#ifdef CreateDirectory
#undef CreateDirectory
#endif
#ifdef RemoveDirectory
#undef RemoveDirectory
#endif
#ifdef DeleteFile
#undef DeleteFile
#endif
#ifdef CopyFile
#undef CopyFile
#endif
#ifdef MoveFile
#undef MoveFile
#endif
#ifdef GetCurrentDirectory
#undef GetCurrentDirectory
#endif
#ifdef SetCurrentDirectory
#undef SetCurrentDirectory
#endif
#ifdef GetTempPath
#undef GetTempPath
#endif

#include <io.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <wchar.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Support/Support_File.h"

extern "C" const char* utf8_strrchr(const char* _fn, char _c, char _c1);

// ============================================================================
// File-scope globals
// ============================================================================

String tempmain = NULL;
String tempdir  = NULL;

// ============================================================================
// Process & shell execution
// ============================================================================

bool File_ShellExecute(String _filename, String _arguments, String _workingdir)
{
    wchar_t filename[1024];
    wchar_t arguments[1024];
    wchar_t workingdir[1024];

    memset(filename, 0, sizeof(filename));
    memset(arguments, 0, sizeof(arguments));
    memset(workingdir, 0, sizeof(workingdir));

    mbstowcs(filename, _filename, 1024);
    if (_arguments != NULL)
    {
        mbstowcs(arguments, _arguments, 1024);
    }
    mbstowcs(workingdir, _workingdir, 1024);

    return (int)(intptr_t)ShellExecuteW(NULL, L"open", filename, arguments, workingdir, SW_SHOW) > 32;
}

bool File_Execute(String _progname, String _arguments, String _workingdir, bool wait)
{
    PROCESS_INFORMATION pi;
    STARTUPINFOW        si;
    DWORD               iExit = 0;

    wchar_t progname[1024];
    wchar_t arguments[1024];
    wchar_t workingdir[1024];
    wchar_t args[2048];

    memset(&pi, 0, sizeof(pi));
    memset(&si, 0, sizeof(si));
    memset(progname, 0, sizeof(progname));
    memset(arguments, 0, sizeof(arguments));
    memset(workingdir, 0, sizeof(workingdir));

    if (_progname == NULL)
    {
        return false;
    }

    const char* pArgs = (_arguments != NULL) ? _arguments : "";
    const char* pDir  = (_workingdir != NULL) ? _workingdir : "";

    mbstowcs(progname, _progname, 1024);
    mbstowcs(arguments, pArgs, 1024);
    mbstowcs(workingdir, pDir, 1024);

    si.cb          = sizeof(STARTUPINFOW);
    si.dwFlags     = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_SHOW;

    memset(args, 0, sizeof(args));
    wsprintfW(args, L"%s %s", progname, arguments);

    if (!CreateProcessW(NULL, args, NULL, NULL, FALSE, 0, NULL, workingdir, &si, &pi))
    {
        return false;
    }

    if (wait)
    {
        do
        {
            GetExitCodeProcess(pi.hProcess, &iExit);
            ProcessMessages();
            Sleep(50);
        }
        while (iExit == STILL_ACTIVE);
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
}

// ============================================================================
// Temporary directory & file helpers
// ============================================================================

bool CreateTempDir(String mainname)
{
    if (tempmain != NULL)
    {
        YYFree(tempmain);
    }
    tempmain = YYStrDup(mainname);
    tempdir  = YYStrDup(tempmain);
    return true;
}

void MakeTempDir()
{
    wchar_t buf[256];
    char    b[256];

    memset(buf, 0, sizeof(buf));
    memset(b, 0, sizeof(b));

    const char* pPath = "C:\\temp";
    if (GetEnvironmentVariableW(L"temp", buf, 256) != 0 || GetEnvironmentVariableW(L"tmp", buf, 256) != 0)
    {
        wcstombs(b, buf, 256);
        pPath = b;
    }

    CreateTempDir(pPath);
}

void DestroyTempDir()
{
}

String File_TempDir()
{
    return YYStrDup(tempdir);
}

void INITIALIZE_Support_File()
{
    MakeTempDir();
}

void FINALIZE_Support_File()
{
}

// ============================================================================
// Recursive directory deletion & existence queries
// ============================================================================

BOOL IsDots(const wchar_t* str)
{
    return (wcscmp(str, L".") == 0) || (wcscmp(str, L"..") == 0);
}

BOOL DeleteDirectory(const wchar_t* sPath)
{
    WIN32_FIND_DATAW FindFileData;
    wchar_t          DirPath[MAX_PATH];
    wchar_t          FileName[MAX_PATH];

    wcscpy(FileName, sPath);
    wcscat(FileName, L"\\*");
    wcscpy(DirPath, sPath);
    wcscat(DirPath, L"\\");

    HANDLE hFind = FindFirstFileW(FileName, &FindFileData);
    if (hFind == INVALID_HANDLE_VALUE)
    {
        return FALSE;
    }

    wcscpy(FileName, DirPath);

    while (FindNextFileW(hFind, &FindFileData))
    {
        if (!IsDots(FindFileData.cFileName))
        {
            wcscat(DirPath, FindFileData.cFileName);
            if ((FindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
            {
                if (!DeleteDirectory(DirPath))
                {
                    FindClose(hFind);
                    return FALSE;
                }
                RemoveDirectoryW(DirPath);
                wcscpy(DirPath, FileName);
            }
            else
            {
                if ((FindFileData.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0)
                {
                    _wchmod(DirPath, _S_IWRITE);
                }
                if (!DeleteFileW(DirPath))
                {
                    FindClose(hFind);
                    return FALSE;
                }
                wcscpy(DirPath, FileName);
            }
        }
    }

    if (GetLastError() != ERROR_NO_MORE_FILES)
    {
        FindClose(hFind);
        return FALSE;
    }

    FindClose(hFind);
    return RemoveDirectoryW(sPath);
}

void DestroyDir(String dir)
{
    if (dir != NULL)
    {
        int len = MultiByteToWideChar(CP_UTF8, 0, dir, -1, NULL, 0);
        wchar_t* pWDir = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)len + 2);
        MultiByteToWideChar(CP_UTF8, 0, dir, -1, pWDir, len);
        DeleteDirectory(pWDir);
    }
}

String GetCurrentDir()
{
    DWORD wLen = GetCurrentDirectoryW(0, NULL);
    wchar_t* pWDir = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)wLen + 2);
    GetCurrentDirectoryW(wLen, pWDir);

    int utf8Len = WideCharToMultiByte(CP_UTF8, 0, pWDir, -1, NULL, 0, NULL, NULL);
    char* pOut = (char*)MemoryManager::Alloc((size_t)(utf8Len + 1), __FILE__, __LINE__, true);
    WideCharToMultiByte(CP_UTF8, 0, pWDir, -1, pOut, utf8Len, NULL, NULL);
    return pOut;
}

bool FileExists(String fname)
{
    int len = MultiByteToWideChar(CP_UTF8, 0, fname, -1, NULL, 0);
    wchar_t* pWName = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)len + 2);
    MultiByteToWideChar(CP_UTF8, 0, fname, -1, pWName, len);

    DWORD attr = GetFileAttributesW(pWName);
    return (attr != INVALID_FILE_ATTRIBUTES) && ((attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_DEVICE)) == 0);
}

bool DirectoryExists(const String directory)
{
    int len = MultiByteToWideChar(CP_UTF8, 0, directory, -1, NULL, 0);
    wchar_t* pWDir = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)len + 2);
    MultiByteToWideChar(CP_UTF8, 0, directory, -1, pWDir, len);

    DWORD attr = GetFileAttributesW(pWDir);
    return (attr != INVALID_FILE_ATTRIBUTES) && ((attr & FILE_ATTRIBUTE_DIRECTORY) != 0);
}

// ============================================================================
// Path extraction & directory creation
// ============================================================================

String ExtractFilePath(String fn)
{
    const char* pSlash = utf8_strrchr(fn, '\\', '/');
    if (pSlash != NULL)
    {
        int len = (int)(pSlash - fn);
        if (len > 0)
        {
            char* dest = (char*)MemoryManager::Alloc((size_t)(len + 1), __FILE__, __LINE__, true);
            strncpy(dest, fn, (size_t)len);
            dest[len] = '\0';
            if (dest != NULL)
            {
                return dest;
            }
        }
    }
    return YYStrDup("");
}

String ExtractFileDrive(String fn)
{
    char drive[4];
    char dir[256];
    char fname[256];
    char ext[256];

    _splitpath(fn, drive, dir, fname, ext);
    return YYStrDup(drive);
}

String ExtractFileName(String fn)
{
    const char* pSlash = utf8_strrchr(fn, '\\', '/');
    if (pSlash != NULL)
    {
        return YYStrDup(pSlash + 1);
    }
    return YYStrDup(fn);
}

String ExtractFileExt(String fn)
{
    const char* pDot = utf8_strrchr(fn, '.', '.');
    if (pDot != NULL)
    {
        return YYStrDup(pDot);
    }
    return YYStrDup("");
}

bool IsPathDelimiter(String S, int Index)
{
    return (Index > 0) && (Index < (int)strlen(S)) && (S[Index] == '\\');
}

String ExcludeTrailingPathDelimiter(String S)
{
    char* p   = (char*)S;
    int   idx = (int)strlen(p) - 1;
    if (IsPathDelimiter(p, idx))
    {
        p[strlen(p) - 1] = '\0';
    }
    return p;
}

BOOL YYCreateDirectory(const char* _Dir)
{
    int len = MultiByteToWideChar(CP_UTF8, 0, _Dir, -1, NULL, 0);
    wchar_t* pWDir = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)len + 2);
    MultiByteToWideChar(CP_UTF8, 0, _Dir, -1, pWDir, len);
    return CreateDirectoryW(pWDir, NULL);
}

bool ForceDirectories(String Dir)
{
    if (Dir == NULL || strlen(Dir) == 0)
    {
        return false;
    }

    String dir = ExcludeTrailingPathDelimiter(Dir);
    if (strlen(dir) < 3 || DirectoryExists(dir))
    {
        return true;
    }

    String parent = ExtractFilePath(dir);
    if (strcmp(parent, dir) == 0)
    {
        return true;
    }

    return ForceDirectories(ExtractFilePath(dir)) && (YYCreateDirectory(dir) != 0);
}

String File_TempFile(String ext)
{
    char fn[1024];

    do
    {
        unsigned int r = YYRandom(100000);
        sprintf_s(fn, sizeof(fn), "%s\\a%d%s", tempdir, r, ext);
    }
    while (FileExists(fn));

    return YYStrDup(fn);
}
