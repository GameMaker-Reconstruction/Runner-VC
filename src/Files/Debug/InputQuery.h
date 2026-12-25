#ifndef __INPUTQUERY_H__
#define __INPUTQUERY_H__

// ============================================================================
// Files/Debug/InputQuery.h
// Synchronous and asynchronous modal user prompt interface (get_string,
// show_question, get_login_async, show_message_async, etc.).
// ============================================================================

#include "Platform/common.h"

enum eLoginIQ
{
    eLIQ_Error       = -1,
    eLIQ_Idle        = 0,
    eLIQ_InProgress  = 1,
    eLIQ_Complete    = 2,
    eLIQ_ASyncDialog = 3,
};

YY_LAYOUT_ASSERT(sizeof(eLoginIQ) == 4, "eLoginIQ size mismatch");

// ============================================================================
// InputQuery (Files/Debug/InputQuery.h:32, sizeof == 1)
// ============================================================================

class InputQuery
{
public:
    static char     ms_InputText[8194];
    static char     ms_InputText2[8194];
    static char*    ms_pCaption;
    static char*    ms_pPrompt;
    static eLoginIQ ms_Login_Async;
    static int      ms_Login_ID;
    static void*    ms_Login_Dialog;

    static bool Input(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue, char*& _pValue);
    static int  Question(const char* _pCaption, const char* _pPrompt);
    static int  InputAsync(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue);
    static int  QuestionAsync(const char* _pCaption, const char* _pPrompt);
    static int  LoginASync(const char* _username, const char* _password);
    static int  ShowMessageASync(const char* _pCaption, const char* _pPrompt);

    static void SetResult(int _id, int _result, const char* _pResultString);
    static void SetUserNamePassword(int _id, int _result, const char* _pResultString);
};

YY_LAYOUT_ASSERT(sizeof(InputQuery) == 1, "InputQuery size mismatch");

// Platform C hooks implemented in Files/Debug/Linux/InputQueryM.cpp
extern "C" {
void inputDialogAsync(const char* _pCaption, const char* _prompt, const char* _initalValue, int _id);
void questionDialogAsync(const char* _title, const char* _prompt, int _id);
void loginDialogAsync(const char* _username, const char* _password, int _id);
void showMessage(const char* _pCaption, const char* _pMessage, int _id);
}

#endif // __INPUTQUERY_H__
