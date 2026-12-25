// ============================================================================
// Files/Run/Win32/Run_ScoreM.cpp
// Win32 legacy high-score dialog implementation using IDD_HISCORE.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#ifdef GetMessage
#undef GetMessage
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Run/Run_Score.h"
#include "Win32/resource.h"

extern HINSTANCE g_hInstance;

INT_PTR CALLBACK HiScoreCallBack(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    (void)wParam;
    (void)lParam;

    if (iMsg != WM_INITDIALOG)
    {
        return FALSE;
    }

    for (int i = 0; i < 10; ++i)
    {
        String pName = NULL;
        int    Score = 0;
        char   scoretext[36];
        char   empty[1];

        scoretext[0] = '\0';
        empty[0]     = '\0';

        GetAll(i + 1, pName, Score);
        _ultoa((unsigned long)Score, scoretext, 10);

        if (newind == i + 1)
        {
            pName = empty;
        }

        const wchar_t* pWName = NULL;
        if (pName != NULL && pName[0] != '\0')
        {
            pWName = (const wchar_t*)ASCIIToUnicode(pName);
            SetDlgItemTextW(hDlg, g_Gadgets[2 * i], pWName);
        }
        else
        {
            SetDlgItemTextW(hDlg, g_Gadgets[2 * i], L"");
        }

        const wchar_t* pWScore = (const wchar_t*)ASCIIToUnicode(scoretext);
        SetDlgItemTextW(hDlg, g_Gadgets[2 * i + 1], pWScore);

        if (pWName != NULL)
        {
            MemoryManager::Free(pWName);
        }
        MemoryManager::Free(pWScore);
    }

    return TRUE;
}

void Run_Score::KeyPressM(void* _hW, uint32 Key)
{
    HWND hDlg = (HWND)_hW;
    char nm[1024];

    if (Key == VK_ESCAPE || Key == VK_RETURN)
    {
        EndDialog(hDlg, 0);
    }

    if (newind >= 0)
    {
        if (Key == VK_BACK)
        {
            if (newname == NULL || strlen(newname) == 0)
            {
                return;
            }
            ((char*)newname)[strlen(newname) - 1] = '\0';
        }
        else
        {
            if (Key < 0x20u)
            {
                return;
            }

            memset(nm, 0, sizeof(nm));
            sprintf_s(nm, sizeof(nm), "%c", Key);
            if (newname != NULL)
            {
                if (strlen(newname) != 0)
                {
                    sprintf_s(nm, sizeof(nm), "%s%c", newname, Key);
                }
                YYFree(newname);
            }
            newname = YYStrDup(nm);
        }

        if (newind >= 1 && newind <= 10)
        {
            const wchar_t* pWName = (const wchar_t*)ASCIIToUnicode(newname);
            SetDlgItemTextW(hDlg, g_Gadgets[(newind - 1) * 2], pWName);
            MemoryManager::Free(pWName);
        }
    }
}

void CopyScreen()
{
}

void RenderPause()
{
}

void Run_Score::ShowM()
{
    HWND hDlg = CreateDialogParamW(g_hInstance, L"IDD_HISCORE", NULL, HiScoreCallBack, 0);
    ShowWindow(hDlg, SW_SHOW);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0))
    {
        SHORT ctrlState = GetKeyState(VK_CONTROL);
        if (msg.message != WM_KEYDOWN || (ctrlState & 0xFF00) != 0)
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        else
        {
            ScoreForm->KeyPressM(hDlg, (uint32)msg.wParam);
            if (msg.wParam == VK_ESCAPE || msg.wParam == VK_RETURN)
            {
                return;
            }
        }
    }
}
