// ============================================================================
// Files/Function/Win32/Function_FileM.cpp
// Win32 file enumeration and attribute query helpers for file_find_* and
// file_attributes.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <io.h>
#include <malloc.h>
#include <string.h>

#include "Files/Function/Function_File.h"

// ============================================================================
// CheckAttrib
// ============================================================================

bool CheckAttrib(struct _wfinddata_t* pData, unsigned int val)
{
    if ((pData->attrib & _A_SUBDIR) != 0)
    {
        return (val & _A_SUBDIR) != 0;
    }

    if ((val & ~0x10u) != 0)
    {
        return ((unsigned char)val & pData->attrib & 0x37u) != 0;
    }

    return true;
}

// ============================================================================
// CreateFindData
// ============================================================================

static void EnumerateMatchingFiles(yyFindData* _pFindData, const char* _pPattern, unsigned int _attrib)
{
    int wLen = MultiByteToWideChar(CP_UTF8, 0, _pPattern, -1, NULL, 0);
    wchar_t* pWPattern = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)wLen + 2);
    MultiByteToWideChar(CP_UTF8, 0, _pPattern, -1, pWPattern, wLen);

    struct _wfinddata_t finddata;
    intptr_t hFile = _wfindfirst(pWPattern, &finddata);
    if (hFile == -1)
    {
        return;
    }

    char utf8Name[1024];
    do
    {
        if (CheckAttrib(&finddata, _attrib))
        {
            int utf8Len = WideCharToMultiByte(CP_UTF8, 0, finddata.name, -1, utf8Name, sizeof(utf8Name) - 1, NULL, NULL);
            if (utf8Len > 0)
            {
                utf8Name[utf8Len] = '\0';
                _pFindData->AddFile(utf8Name);
            }
        }
    }
    while (_wfindnext(hFile, &finddata) != -1);

    _findclose(hFile);
}

void CreateFindData(yyFindData* _pFindData, const char* _pSaveFileName, const char* _pBundleFileName, double _attrib)
{
    unsigned int attrib = (unsigned int)(int64)_attrib;
    EnumerateMatchingFiles(_pFindData, _pSaveFileName, attrib);
    EnumerateMatchingFiles(_pFindData, _pBundleFileName, attrib);
}

// ============================================================================
// YYGetFileAttributes
// ============================================================================

int YYGetFileAttributes(const char* _filename, bool _saveArea)
{
    (void)_saveArea;

    struct _finddata_t finddata;
    int result = 0;
    intptr_t hFile = _findfirst(_filename, &finddata);
    if (hFile != -1)
    {
        result = (int)(finddata.attrib & 0x37u);
        _findclose(hFile);
    }
    return result;
}
