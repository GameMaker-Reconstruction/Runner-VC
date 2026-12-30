// ============================================================================
// Files/Debug/Mac/InputQueryM.cpp
// macOS modal and asynchronous input/question dialog bridge.
// ============================================================================

#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Debug/InputQuery.h"
#include "Mac_Runner/MessageView.h"
#include "Mac_Runner/QuestionView.h"

char** g_InputReturnPtr = NULL;
bool   g_QuestionReturn = false;
int    g_idDialog       = -1;

extern "C" void InputQueryHandleReturn(const char* retvalue)
{
    if (g_idDialog >= 0)
    {
        int result = (retvalue != NULL && *retvalue != '\0') ? 1 : 0;
        InputQuery::SetResult(g_idDialog, result, strdup((retvalue != NULL) ? retvalue : ""));
        g_idDialog = -1;
    }

    if (g_InputReturnPtr != NULL && *g_InputReturnPtr != NULL)
    {
        *g_InputReturnPtr = (char*)YYStrDup(retvalue);
    }
}

extern "C" void InputQueryQuestionHandleReturn(bool ret)
{
    if (g_idDialog >= 0)
    {
        const char* pResultStr = ret ? "1" : "0";
        InputQuery::SetResult(g_idDialog, ret ? 1 : 0, strdup(pResultStr));
        g_idDialog = -1;
    }

    g_QuestionReturn = ret;
}

bool InputQuery::Input(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue, char*& _pValue)
{
    _pValue = (char*)YYStrDup(_pInitialValue);
    DisplayMessageView(_pCaption, _pPrompt, _pInitialValue);
    g_InputReturnPtr = &_pValue;

    while (InputQueryVisible())
    {
        SleepThread();
    }

    return true;
}

int InputQuery::Question(const char* _pCaption, const char* _pPrompt)
{
    (void)_pCaption;
    DisplayQuestionView(_pPrompt);

    while (QuestionQueryVisible())
    {
        SleepThread();
    }

    return g_QuestionReturn ? 1 : 0;
}

extern "C" void inputDialogAsync(const char* _pCaption, const char* _prompt, const char* _initalValue, int _id)
{
    g_idDialog = _id;
    DisplayMessageView(_pCaption, _prompt, _initalValue);
}

extern "C" void questionDialogAsync(const char* _title, const char* _prompt, int _id)
{
    (void)_title;
    g_idDialog = _id;
    DisplayQuestionView(_prompt);
}
