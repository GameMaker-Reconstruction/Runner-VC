// ============================================================================
// Files/Code/Win32/Code_ErrorM.cpp
// Win32 modal error dialog implementation for Code_Error::Create and
// Code_Error::Show using the IDD_ERROR_CODE dialog resource.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <malloc.h>
#include <string.h>

#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Error.h"
#include "Win32/resource.h"

extern HINSTANCE g_hInstance;

INT_PTR CALLBACK CodeErrorMessageCallBack(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;

    if (iMsg == WM_INITDIALOG)
    {
        HWND hIgnore = GetDlgItem(hDlg, IDC_IGNORE);
        ShowWindow(hIgnore, ErrorForm->m_ShowIgnore ? SW_SHOWNORMAL : SW_HIDE);

        int len = MultiByteToWideChar(CP_UTF8, 0, ErrorForm->m_pText, -1, NULL, 0);
        wchar_t* pBuffer = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)len + 2);
        MultiByteToWideChar(CP_UTF8, 0, ErrorForm->m_pText, -1, pBuffer, len);

        SetDlgItemTextW(hDlg, IDC_ERROR_TEXT, pBuffer);
        ShowWindow(hDlg, SW_SHOWNORMAL);
        return TRUE;
    }

    if (iMsg == WM_COMMAND)
    {
        switch (LOWORD(wParam))
        {
            case IDC_ABORT:
                EndDialog(hDlg, 1);
                return TRUE;

            case IDC_IGNORE:
                EndDialog(hDlg, 0);
                return TRUE;

            case IDC_COPY:
                if (ErrorForm->m_pText != NULL)
                {
                    size_t len = strlen(ErrorForm->m_pText) + 1;
                    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, len);
                    if (hMem != NULL)
                    {
                        void* pMem = GlobalLock(hMem);
                        if (pMem != NULL)
                        {
                            memcpy(pMem, ErrorForm->m_pText, len);
                            GlobalUnlock(hMem);
                        }
                        OpenClipboard(NULL);
                        EmptyClipboard();
                        SetClipboardData(CF_TEXT, hMem);
                        CloseClipboard();
                    }
                    return TRUE;
                }
                return FALSE;

            case IDC_CLEAR:
                ErrorForm->m_pText = NULL;
                SetDlgItemTextA(hDlg, IDC_ERROR_TEXT, " ");
                return TRUE;

            default:
                return FALSE;
        }
    }

    return FALSE;
}

void Code_Error::Create()
{
}

int Code_Error::Show()
{
    Sleep(100);
    ProcessMessages();
    Sleep(100);
    ProcessMessages();
    return (int)DialogBoxParamW(g_hInstance, L"IDD_ERROR_CODE", NULL, CodeErrorMessageCallBack, 0);
}
