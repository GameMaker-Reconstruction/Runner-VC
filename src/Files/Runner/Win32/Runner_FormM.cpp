// ============================================================================
// Files/Runner/Win32/Runner_FormM.cpp
// Win32 runner platform helpers: file open dialog (GetFileName / YYGetFileName),
// WAD decryption hook, and Windows INI configuration parsing (Platform_SetupM).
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
#include <unknwn.h>
#include <commdlg.h>

#include "Win32/yoyo_typesM.h"

#include <stdlib.h>
#include <string.h>

#include "GameMaker.h"
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/Option/Option_Main.h"
#include "Files/Runner/Runner_Form.h"

// Texture creation flag defined in Files/Graphics_API/Win32/TexturesM.cpp
extern bool g_CreateTexturesOnDemand;

// ============================================================================
// Globals
// ============================================================================

char         FileName[4096];
unsigned int GetFileFlags = OFN_FILEMUSTEXIST;

// ============================================================================
// Functions
// ============================================================================

void DecryptWad(char* _pFileBuffer, int _size)
{
    (void)_pFileBuffer;
    (void)_size;
}

bool GetFileName(HWND hwnd, char* pNameFilter, char* pFile, int StringSize)
{
    OPENFILENAMEW ofn;
    char szDirName[256];
    char szFileTitle[256];
    char path[260];
    char dir[256];
    char drive[4];
    char ext[256];

    memset(szDirName, 0, sizeof(szDirName));
    memset(szFileTitle, 0, sizeof(szFileTitle));
    memset(pFile, 0, (size_t)StringSize);
    memset(&ofn, 0, sizeof(ofn));

    ofn.lStructSize     = sizeof(OPENFILENAMEW);
    ofn.hwndOwner       = hwnd;
    ofn.lpstrFilter     = (LPCWSTR)pNameFilter;
    ofn.nFilterIndex    = 1;
    ofn.lpstrFile       = (LPWSTR)pFile;
    ofn.nMaxFile        = (DWORD)StringSize;
    ofn.lpstrFileTitle  = (LPWSTR)szFileTitle;
    ofn.nMaxFileTitle   = 256;
    ofn.lpstrInitialDir = (LPCWSTR)szDirName;
    ofn.Flags           = GetFileFlags;

    if (GetOpenFileNameW(&ofn))
    {
        char fname[260];
        _splitpath((const char*)ofn.lpstrFile, drive, dir, fname, ext);
        strcpy(path, drive);
        strcat(path, dir);
        return true;
    }

    return false;
}

char* YYGetFileName()
{
    if (GetFileName(NULL, (char*)L"All Files (*.*)\0*.*\0\0", FileName, 2048))
    {
        return UnicodeToASCII(FileName);
    }
    return NULL;
}

void Platform_SetupM(IniFile* _pIni)
{
    if (_pIni == NULL)
    {
        return;
    }

    Key* pKey = _pIni->GetKey("Windows", "CreateTexturesOnDemand");
    if (pKey != NULL && pKey->m_pValue != NULL)
    {
        g_CreateTexturesOnDemand = (atoi(pKey->m_pValue) != 0);
    }

    if (!g_OverrideVBmethod)
    {
        pKey = _pIni->GetKey("Windows", "VertexBufferMethod");
        if (pKey != NULL && pKey->m_pValue != NULL)
        {
            int method = atoi(pKey->m_pValue);
            switch (method)
            {
                case 0:
                    g_UseSingleDynamicVB = true;
                    g_UseDrawPrimitiveUP = false;
                    break;
                case 1:
                    g_UseSingleDynamicVB = false;
                    g_UseDrawPrimitiveUP = false;
                    break;
                case 2:
                    g_UseSingleDynamicVB = false;
                    g_UseDrawPrimitiveUP = true;
                    break;
                default:
                    break;
            }
        }
    }

    if (!g_ManualVSync)
    {
        pKey = _pIni->GetKey("Windows", "AlternateSyncMethod");
        if (pKey != NULL && pKey->m_pValue != NULL)
        {
            g_ManualVSync = (atoi(pKey->m_pValue) != 0);
        }
    }

    if (!g_OverrideSleepMargin)
    {
        pKey = _pIni->GetKey("Windows", "SleepMargin");
        if (pKey != NULL && pKey->m_pValue != NULL)
        {
            int margin = atoi(pKey->m_pValue);
            g_SleepMargin = (margin <= 0) ? 0u : (unsigned int)margin;
        }
    }
}
