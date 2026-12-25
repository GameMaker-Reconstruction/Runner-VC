// ============================================================================
// Files/Debug/Linux/InputQueryM.cpp
// ============================================================================

#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Debug/InputQuery.h"
#include "Files/Debug/Linux/DialogBoxM.h"

// File-scope modal dialog result state (Files/Debug/Linux/InputQueryM.cpp:25)
static int dialogResult = 0;

static void BlockingDialogCallback(int result)
{
    dialogResult = result;
}

// ----------------------------------------------------------------------------
// InputQuery::Input (0x0069fce0)
// ----------------------------------------------------------------------------
bool InputQuery::Input(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue, char*& _pValue)
{
    if ((_pInitialValue != NULL) && (*_pInitialValue != '\0'))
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

    g_pDialogBox->ShowInput(_pCaption, _pPrompt, ms_InputText, BlockingDialogCallback, true);
    _pValue = (char*)YYStrDup(ms_InputText);
    return (dialogResult != 0);
}

// ----------------------------------------------------------------------------
// InputQuery::Question (0x0069fdb0)
// ----------------------------------------------------------------------------
int InputQuery::Question(const char* _pCaption, const char* _pPrompt)
{
    g_pDialogBox->ShowQuestion(_pCaption, _pPrompt, BlockingDialogCallback, true);
    return dialogResult;
}

// ----------------------------------------------------------------------------
// Asynchronous dialog callbacks (0x0069fdf0 .. 0x0069ff30)
// ----------------------------------------------------------------------------
void MessageDialogCallback(int result)
{
    if (result != 0)
    {
        strcpy(InputQuery::ms_InputText, "OK");
        InputQuery::SetResult(InputQuery::ms_Login_ID, 1, strdup(InputQuery::ms_InputText));
    }
}

void InputDialogCallback(int result)
{
    if (result != 0)
    {
        InputQuery::SetResult(InputQuery::ms_Login_ID, 1, strdup(InputQuery::ms_InputText));
    }
    else
    {
        InputQuery::ms_InputText[0] = '\0';
        InputQuery::SetResult(InputQuery::ms_Login_ID, 0, strdup(InputQuery::ms_InputText));
    }
}

void QuestionDialogCallback(int result)
{
    if (result != 0)
    {
        memset(InputQuery::ms_InputText, 0, 1024);
        InputQuery::ms_InputText[0] = '1';
        InputQuery::SetResult(InputQuery::ms_Login_ID, 1, strdup(InputQuery::ms_InputText));
    }
    else
    {
        InputQuery::ms_InputText[0] = '\0';
        InputQuery::SetResult(InputQuery::ms_Login_ID, 0, strdup(InputQuery::ms_InputText));
    }
}

void LoginDialogCallback(int result)
{
    if (result != 0)
    {
        size_t len = strlen(InputQuery::ms_InputText);
        InputQuery::ms_InputText[len] = '#';
        strncpy(&InputQuery::ms_InputText[len + 1], InputQuery::ms_InputText2, 1023 - len);
        InputQuery::SetUserNamePassword(InputQuery::ms_Login_ID, (int)len, strdup(InputQuery::ms_InputText));
    }
    else
    {
        InputQuery::ms_InputText[0] = '\0';
        InputQuery::SetUserNamePassword(InputQuery::ms_Login_ID, 0, strdup(InputQuery::ms_InputText));
    }
}

// ----------------------------------------------------------------------------
// Platform C dialog entry points (0x0069ffd0 .. 0x006a0180)
// ----------------------------------------------------------------------------
extern "C" void inputDialogAsync(const char* _pCaption, const char* _prompt, const char* _initalValue, int _id)
{
    if ((_initalValue != NULL) && (*_initalValue != '\0'))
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
    g_pDialogBox->ShowInput(_pCaption, _prompt, InputQuery::ms_InputText, InputDialogCallback, false);
}

extern "C" void questionDialogAsync(const char* _title, const char* _prompt, int _id)
{
    InputQuery::ms_Login_ID    = _id;
    InputQuery::ms_Login_Async = eLIQ_ASyncDialog;
    g_pDialogBox->ShowQuestion(_title, _prompt, QuestionDialogCallback, false);
}

extern "C" void loginDialogAsync(const char* _username, const char* _password, int _id)
{
    InputQuery::ms_Login_Async = eLIQ_InProgress;

    size_t userLen = strlen(_username) + 1;
    if (userLen > 1025)
    {
        userLen = 1025;
    }
    memcpy(InputQuery::ms_InputText, _username, userLen);

    size_t passLen = strlen(_password) + 1;
    if (passLen > 1025)
    {
        passLen = 1025;
    }
    memcpy(InputQuery::ms_InputText2, _password, passLen);

    InputQuery::ms_Login_ID    = _id;
    InputQuery::ms_Login_Async = eLIQ_ASyncDialog;
    g_pDialogBox->ShowLogin(InputQuery::ms_InputText, InputQuery::ms_InputText2, LoginDialogCallback);
}

extern "C" void showMessage(const char* _pCaption, const char* _pMessage, int _id)
{
    InputQuery::ms_Login_ID    = _id;
    InputQuery::ms_Login_Async = eLIQ_ASyncDialog;
    g_pDialogBox->ShowMessage(_pCaption, _pMessage, MessageDialogCallback, false);
}
