// ============================================================================
// Files/Debug/Win32/InputQueryM.cpp
// Win32 synchronous and asynchronous modal dialog implementations for
// InputQuery (get_string, show_question, get_login_async, show_message_async).
// ============================================================================

#include "Win32/yoyo_typesM.h"

#include <malloc.h>
#include <stdlib.h>
#include <string.h>

#include "GameMaker.h"
#include "resource.h"
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Debug/InputQuery.h"
#include "Files/LLVM/YYStd.h"

extern void ExitFullScreen();
extern "C" yywchar utf8_extract_char(const char** _ppStr);

// ============================================================================
// Dynamic dialog vertical resize helper for multi-line prompts
// ============================================================================
void adjustDialog(HWND hDialog, const char* _pText, int textControlID, int textStyle, int controlIDs[], int numControls)
{
    RECT rect;
    GetWindowRect(hDialog, &rect);

    HWND hText = GetDlgItem(hDialog, textControlID);
    if (hText == NULL)
    {
        return;
    }

    RECT textR;
    GetWindowRect(hText, &textR);

    HDC hDC = GetDC(hText);
    if (hDC == NULL)
    {
        return;
    }

    HFONT hFont = (HFONT)SendMessageW(hText, WM_GETFONT, 0, 0);
    SelectObject(hDC, hFont);

    RECT outR = textR;
    int lineHeight = DrawTextW(hDC, L"W", -1, &outR, (UINT)(textStyle | DT_CALCRECT));
    if (lineHeight <= 0)
    {
        lineHeight = 1;
    }

    int totalLines = 0;
    const char* pS     = _pText;
    const char* pStart = _pText;
    if (pS != NULL && *pS != '\0')
    {
        do
        {
            while (utf8_extract_char(&pS) != '\r' && *pS != '\0')
            {
            }

            size_t segLen = (size_t)(pS - pStart);
            char* pSeg = (char*)malloc(segLen + 1);
            if (pSeg != NULL)
            {
                memcpy(pSeg, pStart, segLen);
                pSeg[segLen] = '\0';

                int wlen = MultiByteToWideChar(CP_UTF8, 0, pSeg, -1, NULL, 0);
                wchar_t* pBuffer = (wchar_t*)malloc((size_t)(wlen * 2 + 2));
                if (pBuffer != NULL)
                {
                    MultiByteToWideChar(CP_UTF8, 0, pSeg, -1, pBuffer, wlen);
                    outR = textR;
                    DrawTextW(hDC, pBuffer, -1, &outR, (UINT)(textStyle | DT_CALCRECT | DT_WORDBREAK));
                    totalLines += (outR.bottom - outR.top) / lineHeight + 1;
                    free(pBuffer);
                }
                free(pSeg);
            }

            pStart = pS;
        }
        while (*pS != '\0');
    }

    ReleaseDC(hText, hDC);

    int newTextH = lineHeight * totalLines;
    int deltaY   = newTextH - (textR.bottom - textR.top);

    SetWindowPos(
        hDialog,
        NULL,
        0,
        0,
        rect.right - rect.left,
        (rect.bottom - rect.top) + deltaY,
        SWP_NOMOVE | SWP_NOZORDER);

    SetWindowPos(
        hText,
        NULL,
        0,
        0,
        textR.right - textR.left,
        newTextH,
        SWP_NOMOVE | SWP_NOZORDER);

    for (int i = 0; i < numControls; ++i)
    {
        HWND hCtrl = GetDlgItem(hDialog, controlIDs[i]);
        if (hCtrl != NULL)
        {
            RECT r;
            GetWindowRect(hCtrl, &r);
            POINT pt;
            pt.x = r.left;
            pt.y = r.top;
            ScreenToClient(hDialog, &pt);
            SetWindowPos(hCtrl, NULL, pt.x, pt.y + deltaY, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        }
    }
}

// ============================================================================
// Dialog procedures
// ============================================================================

INT_PTR CALLBACK LoginAsyncMessageCallBack(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;

    if (iMsg == WM_INITDIALOG)
    {
        int lenUser = MultiByteToWideChar(CP_UTF8, 0, InputQuery::ms_InputText, -1, NULL, 0);
        wchar_t* pUserW = (wchar_t*)_alloca((size_t)(lenUser * 2 + 2));
        MultiByteToWideChar(CP_UTF8, 0, InputQuery::ms_InputText, -1, pUserW, lenUser);
        SetDlgItemTextW(hDlg, IDC_LOGIN_USERNAME, pUserW);

        int lenPass = MultiByteToWideChar(CP_UTF8, 0, InputQuery::ms_InputText2, -1, NULL, 0);
        wchar_t* pPassW = (wchar_t*)_alloca((size_t)(lenPass * 2 + 2));
        MultiByteToWideChar(CP_UTF8, 0, InputQuery::ms_InputText2, -1, pPassW, lenPass);
        SetDlgItemTextW(hDlg, IDC_LOGIN_PASSWORD, pPassW);
        return TRUE;
    }

    if (iMsg == WM_COMMAND)
    {
        WORD cmd = LOWORD(wParam);
        if (cmd == IDOK)
        {
            memset(InputQuery::ms_InputText, 0, sizeof(InputQuery::ms_InputText));
            memset(InputQuery::ms_InputText2, 0, sizeof(InputQuery::ms_InputText2));

            GetDlgItemTextW(hDlg, IDC_LOGIN_USERNAME, (LPWSTR)InputQuery::ms_InputText, 4097);
            int len = WideCharToMultiByte(CP_UTF8, 0, (LPCWSTR)InputQuery::ms_InputText, -1, NULL, 0, NULL, NULL);
            char* pUserUtf8 = (char*)_alloca((size_t)(len * 2 + 2));
            WideCharToMultiByte(CP_UTF8, 0, (LPCWSTR)InputQuery::ms_InputText, -1, pUserUtf8, len, NULL, NULL);

            size_t lenUserName = strlen(pUserUtf8);
            memcpy(InputQuery::ms_InputText, pUserUtf8, lenUserName);
            InputQuery::ms_InputText[lenUserName]     = '#';
            InputQuery::ms_InputText[lenUserName + 1] = '\0';

            GetDlgItemTextW(hDlg, IDC_LOGIN_PASSWORD, (LPWSTR)InputQuery::ms_InputText2, 4097);
            int passLen = WideCharToMultiByte(CP_UTF8, 0, (LPCWSTR)InputQuery::ms_InputText2, -1, NULL, 0, NULL, NULL);
            char* pPassUtf8 = (char*)_alloca((size_t)(passLen * 2 + 2));
            WideCharToMultiByte(CP_UTF8, 0, (LPCWSTR)InputQuery::ms_InputText2, -1, pPassUtf8, passLen, NULL, NULL);

            strcpy(&InputQuery::ms_InputText[lenUserName + 1], pPassUtf8);

            if (InputQuery::ms_Login_Async == eLIQ_ASyncDialog)
            {
                InputQuery::SetUserNamePassword(
                    InputQuery::ms_Login_ID,
                    (int)lenUserName,
                    _strdup(InputQuery::ms_InputText));
            }
            else
            {
                InputQuery::ms_Login_Async  = eLIQ_Complete;
                InputQuery::ms_Login_Dialog = NULL;
            }

            EndDialog(hDlg, 1);
            return TRUE;
        }

        if (cmd == IDCANCEL)
        {
            InputQuery::ms_InputText[0] = '\0';
            if (InputQuery::ms_Login_Async == eLIQ_ASyncDialog)
            {
                InputQuery::SetUserNamePassword(
                    InputQuery::ms_Login_ID,
                    0,
                    _strdup(InputQuery::ms_InputText));
            }
            else
            {
                InputQuery::ms_Login_Async  = eLIQ_Complete;
                InputQuery::ms_Login_Dialog = NULL;
            }

            EndDialog(hDlg, 0);
            return TRUE;
        }
    }

    return FALSE;
}

INT_PTR CALLBACK MessageDialogCallBack(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;

    if (iMsg == WM_INITDIALOG)
    {
        const char* pCap = (InputQuery::ms_pCaption != NULL) ? InputQuery::ms_pCaption : "";
        int capLen = MultiByteToWideChar(CP_UTF8, 0, pCap, -1, NULL, 0);
        wchar_t* pCapW = (wchar_t*)_alloca((size_t)(capLen * 2 + 2));
        MultiByteToWideChar(CP_UTF8, 0, pCap, -1, pCapW, capLen);
        SetWindowTextW(hDlg, pCapW);

        const char* pPrompt = (InputQuery::ms_pPrompt != NULL) ? InputQuery::ms_pPrompt : "";
        int promptLen = MultiByteToWideChar(CP_UTF8, 0, pPrompt, -1, NULL, 0);
        wchar_t* pPromptW = (wchar_t*)_alloca((size_t)(promptLen * 2 + 2));
        MultiByteToWideChar(CP_UTF8, 0, pPrompt, -1, pPromptW, promptLen);
        SetDlgItemTextW(hDlg, IDC_MESSAGE_STATIC, pPromptW);

        InputQuery::ms_InputText[0] = '\0';
        return TRUE;
    }

    if (iMsg == WM_COMMAND && LOWORD(wParam) == IDOK)
    {
        strcpy(InputQuery::ms_InputText, "OK");
        if (InputQuery::ms_Login_Async == eLIQ_ASyncDialog)
        {
            InputQuery::SetResult(InputQuery::ms_Login_ID, 1, _strdup(InputQuery::ms_InputText));
        }
        EndDialog(hDlg, 1);
        return TRUE;
    }

    return FALSE;
}

INT_PTR CALLBACK InputQueryMessageCallBack(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;

    if (iMsg == WM_INITDIALOG)
    {
        const char* pCap = (InputQuery::ms_pCaption != NULL) ? InputQuery::ms_pCaption : "";
        int capLen = MultiByteToWideChar(CP_UTF8, 0, pCap, -1, NULL, 0);
        wchar_t* pCapW = (wchar_t*)_alloca((size_t)(capLen * 2 + 2));
        MultiByteToWideChar(CP_UTF8, 0, pCap, -1, pCapW, capLen);
        SetWindowTextW(hDlg, pCapW);

        int textLen = MultiByteToWideChar(CP_UTF8, 0, InputQuery::ms_InputText, -1, NULL, 0);
        wchar_t* pTextW = (wchar_t*)_alloca((size_t)(textLen * 2 + 2));
        MultiByteToWideChar(CP_UTF8, 0, InputQuery::ms_InputText, -1, pTextW, textLen);
        SetDlgItemTextW(hDlg, IDC_EDITBOX, pTextW);

        const char* pPrompt = (InputQuery::ms_pPrompt != NULL) ? InputQuery::ms_pPrompt : "";
        int promptLen = MultiByteToWideChar(CP_UTF8, 0, pPrompt, -1, NULL, 0);
        wchar_t* pPromptW = (wchar_t*)_alloca((size_t)(promptLen * 2 + 2));
        MultiByteToWideChar(CP_UTF8, 0, pPrompt, -1, pPromptW, promptLen);
        SetDlgItemTextW(hDlg, IDC_PROMPT, pPromptW);

        int controls[3] = { IDOK, IDCANCEL, IDC_EDITBOX };
        adjustDialog(hDlg, pPrompt, IDC_PROMPT, DT_CENTER, controls, 3);

        SetFocus(GetDlgItem(hDlg, IDC_EDITBOX));
        return FALSE;
    }

    if (iMsg == WM_COMMAND)
    {
        WORD cmd = LOWORD(wParam);
        if (cmd == IDOK)
        {
            memset(InputQuery::ms_InputText, 0, sizeof(InputQuery::ms_InputText));
            GetDlgItemTextW(hDlg, IDC_EDITBOX, (LPWSTR)InputQuery::ms_InputText, 4097);

            int len = WideCharToMultiByte(CP_UTF8, 0, (LPCWSTR)InputQuery::ms_InputText, -1, NULL, 0, NULL, NULL);
            char* pUtf8 = (char*)_alloca((size_t)(len * 2 + 2));
            WideCharToMultiByte(CP_UTF8, 0, (LPCWSTR)InputQuery::ms_InputText, -1, pUtf8, len, NULL, NULL);
            strcpy(InputQuery::ms_InputText, pUtf8);

            if (InputQuery::ms_Login_Async == eLIQ_ASyncDialog)
            {
                InputQuery::SetResult(InputQuery::ms_Login_ID, 1, _strdup(InputQuery::ms_InputText));
            }
            EndDialog(hDlg, 1);
            return TRUE;
        }

        if (cmd == IDCANCEL)
        {
            InputQuery::ms_InputText[0] = '\0';
            if (InputQuery::ms_Login_Async == eLIQ_ASyncDialog)
            {
                InputQuery::SetResult(InputQuery::ms_Login_ID, 0, _strdup(InputQuery::ms_InputText));
            }
            EndDialog(hDlg, 0);
            return FALSE;
        }
    }

    return FALSE;
}

INT_PTR CALLBACK QuestionMessageCallBack(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;

    if (iMsg == WM_INITDIALOG)
    {
        const char* pCap = (InputQuery::ms_pCaption != NULL) ? InputQuery::ms_pCaption : "";
        int capLen = MultiByteToWideChar(CP_UTF8, 0, pCap, -1, NULL, 0);
        wchar_t* pCapW = (wchar_t*)_alloca((size_t)(capLen * 2 + 2));
        MultiByteToWideChar(CP_UTF8, 0, pCap, -1, pCapW, capLen);
        SetWindowTextW(hDlg, pCapW);

        const char* pPrompt = (InputQuery::ms_pPrompt != NULL) ? InputQuery::ms_pPrompt : "";
        int promptLen = MultiByteToWideChar(CP_UTF8, 0, pPrompt, -1, NULL, 0);
        wchar_t* pPromptW = (wchar_t*)_alloca((size_t)(promptLen * 2 + 2));
        MultiByteToWideChar(CP_UTF8, 0, pPrompt, -1, pPromptW, promptLen);
        SetDlgItemTextW(hDlg, QUESTION_IDC_PROMPT, pPromptW);

        int controls[2] = { QUESTION_IDOK, QUESTION_IDCANCEL };
        adjustDialog(hDlg, pPrompt, QUESTION_IDC_PROMPT, DT_CENTER, controls, 2);
        return TRUE;
    }

    if (iMsg == WM_COMMAND)
    {
        WORD cmd = LOWORD(wParam);
        if (cmd == QUESTION_IDOK)
        {
            memset(InputQuery::ms_InputText, 0, sizeof(InputQuery::ms_InputText));
            InputQuery::ms_InputText[0] = '1';
            if (InputQuery::ms_Login_Async == eLIQ_ASyncDialog)
            {
                InputQuery::SetResult(InputQuery::ms_Login_ID, 1, _strdup(InputQuery::ms_InputText));
            }
            EndDialog(hDlg, 1);
            dbg_csol.Output("Finished dialog - IDOK\n");
            return TRUE;
        }

        if (cmd == QUESTION_IDCANCEL)
        {
            InputQuery::ms_InputText[0] = '\0';
            if (InputQuery::ms_Login_Async == eLIQ_ASyncDialog)
            {
                InputQuery::SetResult(InputQuery::ms_Login_ID, 0, _strdup(InputQuery::ms_InputText));
            }
            EndDialog(hDlg, 0);
            dbg_csol.Output("Finished dialog - IDCANCEL\n");
            return TRUE;
        }
    }

    return FALSE;
}

// ============================================================================
// Synchronous modal dialogs (InputQuery::Input / InputQuery::Question)
// ============================================================================

bool InputQuery::Input(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue, char*& _pValue)
{
    ExitFullScreen();
    ms_pCaption = (char*)_pCaption;
    ms_pPrompt  = (char*)_pPrompt;

    if (_pInitialValue != NULL && *_pInitialValue != '\0')
    {
        size_t len = strlen(_pInitialValue) + 1;
        if (len > sizeof(ms_InputText))
        {
            len = sizeof(ms_InputText);
        }
        memcpy(ms_InputText, _pInitialValue, len);
        ms_InputText[sizeof(ms_InputText) - 1] = '\0';
    }
    else
    {
        ms_InputText[0] = '\0';
        ms_InputText[1] = '\0';
    }

    if (DialogBoxParamW(g_hInstance, L"IDD_INPUTQUERY", NULL, InputQueryMessageCallBack, 0) == 0)
    {
        return false;
    }

    if (_pValue != NULL)
    {
        YYFree(_pValue);
    }
    _pValue = (char*)YYStrDup(ms_InputText);
    return true;
}

int InputQuery::Question(const char* _pCaption, const char* _pPrompt)
{
    ExitFullScreen();
    ms_pCaption = (char*)_pCaption;
    ms_pPrompt  = (char*)_pPrompt;
    return (DialogBoxParamW(g_hInstance, L"IDD_QUESTION", NULL, QuestionMessageCallBack, 0) != 0) ? 1 : 0;
}

// ============================================================================
// Asynchronous platform dialog entry points
// ============================================================================

extern "C" void loginDialogAsync(const char* _username, const char* _password, int _id)
{
    InputQuery::ms_Login_Async = eLIQ_InProgress;

    size_t userLen = strlen(_username);
    if (userLen > sizeof(InputQuery::ms_InputText) - 1)
    {
        userLen = sizeof(InputQuery::ms_InputText) - 1;
    }
    memcpy(InputQuery::ms_InputText, _username, userLen);
    InputQuery::ms_InputText[userLen] = '\0';

    size_t passLen = strlen(_password);
    if (passLen > sizeof(InputQuery::ms_InputText2) - 1)
    {
        passLen = sizeof(InputQuery::ms_InputText2) - 1;
    }
    memcpy(InputQuery::ms_InputText2, _password, passLen);
    InputQuery::ms_InputText2[passLen] = '\0';

    InputQuery::ms_Login_ID    = _id;
    InputQuery::ms_Login_Async = eLIQ_ASyncDialog;

    HWND hDlg = CreateDialogParamW(g_hInstance, L"IDD_LOGIN_ASYNC", g_hWindow, LoginAsyncMessageCallBack, 0);
    ShowWindow(hDlg, SW_SHOWNORMAL);
}

extern "C" void inputDialogAsync(const char* _pCaption, const char* _prompt, const char* _initalValue, int _id)
{
    InputQuery::ms_pCaption = (char*)_pCaption;
    InputQuery::ms_pPrompt  = (char*)_prompt;

    if (_initalValue != NULL && *_initalValue != '\0')
    {
        size_t len = strlen(_initalValue) + 1;
        if (len > sizeof(InputQuery::ms_InputText))
        {
            len = sizeof(InputQuery::ms_InputText);
        }
        memcpy(InputQuery::ms_InputText, _initalValue, len);
        InputQuery::ms_InputText[sizeof(InputQuery::ms_InputText) - 1] = '\0';
    }
    else
    {
        InputQuery::ms_InputText[0] = '\0';
        InputQuery::ms_InputText[1] = '\0';
    }

    InputQuery::ms_Login_ID    = _id;
    InputQuery::ms_Login_Async = eLIQ_ASyncDialog;

    HWND hDlg = CreateDialogParamW(g_hInstance, L"IDD_INPUTQUERY", g_hWindow, InputQueryMessageCallBack, 0);
    int controls[3] = { IDOK, IDCANCEL, IDC_EDITBOX };
    adjustDialog(hDlg, _prompt, IDC_PROMPT, DT_LEFT, controls, 3);
    ShowWindow(hDlg, SW_SHOWNORMAL);
}

extern "C" void questionDialogAsync(const char* _title, const char* _prompt, int _id)
{
    InputQuery::ms_pCaption    = (char*)_title;
    InputQuery::ms_pPrompt     = (char*)_prompt;
    InputQuery::ms_Login_ID    = _id;
    InputQuery::ms_Login_Async = eLIQ_ASyncDialog;

    ProcessMessages();

    HWND hDlg = CreateDialogParamW(g_hInstance, L"IDD_QUESTION", g_hWindow, QuestionMessageCallBack, 0);
    int controls[2] = { QUESTION_IDOK, QUESTION_IDCANCEL };
    adjustDialog(hDlg, _prompt, QUESTION_IDC_PROMPT, DT_CENTER, controls, 2);
    ShowWindow(hDlg, SW_SHOWNORMAL);
}

extern "C" void showMessage(const char* _pCaption, const char* _pMessage, int _id)
{
    InputQuery::ms_pCaption    = (char*)_pCaption;
    InputQuery::ms_pPrompt     = (char*)_pMessage;
    InputQuery::ms_Login_ID    = _id;
    InputQuery::ms_Login_Async = eLIQ_ASyncDialog;

    HWND hDlg = CreateDialogParamW(g_hInstance, L"IDD_MESSAGE_ASYNC", g_hWindow, MessageDialogCallBack, 0);
    int controls[1] = { IDOK };
    adjustDialog(hDlg, _pMessage, IDC_MESSAGE_STATIC, DT_LEFT, controls, 1);
    ShowWindow(hDlg, SW_SHOWNORMAL);
}
