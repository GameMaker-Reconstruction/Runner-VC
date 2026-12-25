// ============================================================================
// Files/Debug/InputQuery.cpp
// ============================================================================

#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"
#include "Files/IO/LoadSave.h"
#include "Files/Debug/InputQuery.h"

// External display & async ds_map helpers
extern void ExitFullScreen();
extern int  CreateDsMap(int _num, ...);

// ============================================================================
// InputQuery static state (Files/Debug/InputQuery.h:35-41)
// ============================================================================

char     InputQuery::ms_InputText[8194];
char     InputQuery::ms_InputText2[8194];
char*    InputQuery::ms_pCaption     = NULL;
char*    InputQuery::ms_pPrompt      = NULL;
eLoginIQ InputQuery::ms_Login_Async  = eLIQ_Idle;
int      InputQuery::ms_Login_ID     = 0;
void*    InputQuery::ms_Login_Dialog = NULL;

// ============================================================================
// Asynchronous dialog request queue (DIALOG_REQ_CONTEXT, sizeof == 88 / 0x58)
// ============================================================================

enum eDialogTypes
{
    eDT_Input       = 0,
    eDT_Question    = 1,
    eDT_ShowMessage = 2,
    eDT_Login       = 3,
};

YY_LAYOUT_ASSERT(sizeof(eDialogTypes) == 4, "eDialogTypes size mismatch");

struct DIALOG_REQ_CONTEXT;
DIALOG_REQ_CONTEXT* g_pFirstDialog = NULL;

int InputDialogASync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap);
int QuestionDialogASync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap);
int LoginDialogASync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap);
int MessageDialogASync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap);

struct DIALOG_REQ_CONTEXT : public HTTP_REQ_CONTEXT
{
    /* +0x0044 */ DIALOG_REQ_CONTEXT* pNextDialog;
    /* +0x0048 */ const char*         pTitle;
    /* +0x004c */ const char*         pPrompt;
    /* +0x0050 */ const char*         pInitialValue;
    /* +0x0054 */ eDialogTypes        type;

    DIALOG_REQ_CONTEXT(const char* _pTitle, const char* _pPrompt, const char* _pInitialValue, eDialogTypes _type, PFUNC_async _pFunc)
        : HTTP_REQ_CONTEXT(NULL, 0, _pFunc, NULL, NULL, false)
    {
        pTitle        = (_pTitle != NULL)        ? strdup(_pTitle)        : NULL;
        pPrompt       = (_pPrompt != NULL)       ? strdup(_pPrompt)       : NULL;
        pInitialValue = (_pInitialValue != NULL) ? strdup(_pInitialValue) : NULL;
        type          = _type;
        typeContext   = eACT_Dialog;

        bool bWasEmpty = (g_pFirstDialog == NULL);
        pNextDialog    = g_pFirstDialog;
        g_pFirstDialog = this;
        if (bWasEmpty)
        {
            Kick();
        }
    }

    virtual ~DIALOG_REQ_CONTEXT();

    static void Kick();
    static int  AddInputDialog(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue);
    static int  AddQuestionDialog(const char* _pCaption, const char* _pPrompt);
    static int  AddLoginDialog(const char* _pUserName, const char* _pPassword);
    static int  AddMessageDialog(const char* _pCaption, const char* _pMessage);
};

YY_LAYOUT_ASSERT(sizeof(DIALOG_REQ_CONTEXT) == 88,                                 "DIALOG_REQ_CONTEXT size mismatch");
YY_LAYOUT_ASSERT(offsetof(DIALOG_REQ_CONTEXT, pNextDialog)   == 0x44,              "DIALOG_REQ_CONTEXT::pNextDialog offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIALOG_REQ_CONTEXT, pTitle)        == 0x48,              "DIALOG_REQ_CONTEXT::pTitle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIALOG_REQ_CONTEXT, pPrompt)       == 0x4c,              "DIALOG_REQ_CONTEXT::pPrompt offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIALOG_REQ_CONTEXT, pInitialValue) == 0x50,              "DIALOG_REQ_CONTEXT::pInitialValue offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIALOG_REQ_CONTEXT, type)          == 0x54,              "DIALOG_REQ_CONTEXT::type offset mismatch");

// ----------------------------------------------------------------------------
// DIALOG_REQ_CONTEXT::~DIALOG_REQ_CONTEXT (0x0069dc90 / 0x0069dcf0)
// ----------------------------------------------------------------------------
DIALOG_REQ_CONTEXT::~DIALOG_REQ_CONTEXT()
{
    if (pTitle != NULL)
    {
        free((void*)pTitle);
        pTitle = NULL;
    }
    if (pPrompt != NULL)
    {
        free((void*)pPrompt);
        pPrompt = NULL;
    }
    if (pInitialValue != NULL)
    {
        free((void*)pInitialValue);
        pInitialValue = NULL;
    }
}

// ----------------------------------------------------------------------------
// DIALOG_REQ_CONTEXT::Kick (0x0069dbd0)
// ----------------------------------------------------------------------------
void DIALOG_REQ_CONTEXT::Kick()
{
    DIALOG_REQ_CONTEXT* pCurr = g_pFirstDialog;
    DIALOG_REQ_CONTEXT* pLast = NULL;
    while (pCurr != NULL)
    {
        pLast = pCurr;
        pCurr = pCurr->pNextDialog;
    }

    if (pLast != NULL)
    {
        switch (pLast->type)
        {
            case eDT_Input:
                inputDialogAsync(pLast->pTitle, pLast->pPrompt, pLast->pInitialValue, pLast->ID);
                break;

            case eDT_Question:
                questionDialogAsync(pLast->pTitle, pLast->pPrompt, pLast->ID);
                break;

            case eDT_ShowMessage:
                showMessage(pLast->pTitle, pLast->pPrompt, pLast->ID);
                break;

            case eDT_Login:
                loginDialogAsync(pLast->pTitle, pLast->pPrompt, pLast->ID);
                break;

            default:
                break;
        }
    }
}

// ----------------------------------------------------------------------------
// DIALOG_REQ_CONTEXT::Add*Dialog (0x0069d6c0 .. 0x0069d940)
// ----------------------------------------------------------------------------
int DIALOG_REQ_CONTEXT::AddInputDialog(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue)
{
    DIALOG_REQ_CONTEXT* pCtx = new DIALOG_REQ_CONTEXT(_pCaption, _pPrompt, _pInitialValue, eDT_Input, InputDialogASync);
    return pCtx->ID;
}

int DIALOG_REQ_CONTEXT::AddQuestionDialog(const char* _pCaption, const char* _pPrompt)
{
    DIALOG_REQ_CONTEXT* pCtx = new DIALOG_REQ_CONTEXT(_pCaption, _pPrompt, NULL, eDT_Question, QuestionDialogASync);
    return pCtx->ID;
}

int DIALOG_REQ_CONTEXT::AddLoginDialog(const char* _pUserName, const char* _pPassword)
{
    DIALOG_REQ_CONTEXT* pCtx = new DIALOG_REQ_CONTEXT(_pUserName, _pPassword, NULL, eDT_Login, LoginDialogASync);
    return pCtx->ID;
}

int DIALOG_REQ_CONTEXT::AddMessageDialog(const char* _pCaption, const char* _pMessage)
{
    DIALOG_REQ_CONTEXT* pCtx = new DIALOG_REQ_CONTEXT(_pCaption, _pMessage, NULL, eDT_ShowMessage, MessageDialogASync);
    return pCtx->ID;
}

// ----------------------------------------------------------------------------
// RemoveDialogAndKick (0x0069d1e0)
// ----------------------------------------------------------------------------
void RemoveDialogAndKick(HTTP_REQ_CONTEXT* _pContext)
{
    DIALOG_REQ_CONTEXT* pCurr = g_pFirstDialog;
    DIALOG_REQ_CONTEXT* pPrev = NULL;

    while (pCurr != NULL)
    {
        if (pCurr->ID == _pContext->ID)
        {
            if (pPrev != NULL)
            {
                pPrev->pNextDialog = pCurr->pNextDialog;
            }
            else
            {
                g_pFirstDialog = pCurr->pNextDialog;
            }
            break;
        }
        pPrev = pCurr;
        pCurr = pCurr->pNextDialog;
    }

    DIALOG_REQ_CONTEXT::Kick();
}

// ----------------------------------------------------------------------------
// Async completion handlers (0x0069d230 .. 0x0069d620)
// ----------------------------------------------------------------------------
int InputDialogASync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;
    char* pBuf = (char*)MemoryManager::Alloc((uint32)(_pContext->nDownloadOffset + 1), "Files/Debug/InputQuery.cpp", 130, true);
    memcpy(pBuf, _pContext->pDownloadBuffer, (size_t)_pContext->nDownloadOffset);
    pBuf[_pContext->nDownloadOffset] = '\0';

    double dVal = strtod(pBuf, NULL);
    *_pMap = CreateDsMap(
        4,
        "id",     (double)_pContext->ID,         NULL,
        "result", 0.0,                           pBuf,
        "value",  dVal,                          NULL,
        "status", (double)_pContext->httpStatus, NULL);

    MemoryManager::Free(pBuf);
    RemoveDialogAndKick(_pContext);
    return 63; // ev_web_image_load / ev_async_dialog
}

int QuestionDialogASync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;
    char* pBuf = (char*)MemoryManager::Alloc((uint32)(_pContext->nDownloadOffset + 1), "Files/Debug/InputQuery.cpp", 148, true);
    memcpy(pBuf, _pContext->pDownloadBuffer, (size_t)_pContext->nDownloadOffset);
    pBuf[_pContext->nDownloadOffset] = '\0';

    double dVal = strtod(pBuf, NULL);
    *_pMap = CreateDsMap(
        4,
        "id",     (double)_pContext->ID,         NULL,
        "result", 0.0,                           pBuf,
        "value",  dVal,                          NULL,
        "status", (double)_pContext->httpStatus, NULL);

    MemoryManager::Free(pBuf);
    RemoveDialogAndKick(_pContext);
    return 63;
}

int LoginDialogASync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;
    char* pUser = (char*)MemoryManager::Alloc((uint32)(_pContext->nDownloadOffset + 1), "Files/Debug/InputQuery.cpp", 167, true);
    memcpy(pUser, _pContext->pDownloadBuffer, (size_t)_pContext->nDownloadOffset);
    pUser[_pContext->nDownloadOffset] = '\0';

    const char* pPassSrc = (const char*)_pContext->pDownloadBuffer + strlen(pUser) + 1;
    char* pPass = (char*)MemoryManager::Alloc((uint32)(strlen(pPassSrc) + 1), "Files/Debug/InputQuery.cpp", 173, true);
    strcpy(pPass, pPassSrc);

    *_pMap = CreateDsMap(
        4,
        "id",       (double)_pContext->ID,         NULL,
        "username", 0.0,                           pUser,
        "password", 0.0,                           pPass,
        "status",   (double)_pContext->httpStatus, NULL);

    MemoryManager::Free(pUser);
    RemoveDialogAndKick(_pContext);
    return 63;
}

int MessageDialogASync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;
    *_pMap = CreateDsMap(
        2,
        "id",     (double)_pContext->ID,         NULL,
        "status", (double)_pContext->httpStatus, NULL);

    RemoveDialogAndKick(_pContext);
    return 63;
}

// ----------------------------------------------------------------------------
// InputQuery static async entry points (0x0069da10 .. 0x0069db00)
// ----------------------------------------------------------------------------
int InputQuery::InputAsync(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue)
{
    ExitFullScreen();
    return DIALOG_REQ_CONTEXT::AddInputDialog(_pCaption, _pPrompt, _pInitialValue);
}

int InputQuery::QuestionAsync(const char* _pCaption, const char* _pPrompt)
{
    ExitFullScreen();
    return DIALOG_REQ_CONTEXT::AddQuestionDialog(_pCaption, _pPrompt);
}

int InputQuery::LoginASync(const char* _username, const char* _password)
{
    ExitFullScreen();
    return DIALOG_REQ_CONTEXT::AddLoginDialog(_username, _password);
}

int InputQuery::ShowMessageASync(const char* _pCaption, const char* _pPrompt)
{
    ExitFullScreen();
    return DIALOG_REQ_CONTEXT::AddMessageDialog(_pCaption, _pPrompt);
}

void InputQuery::SetResult(int _id, int _result, const char* _pResultString)
{
    HTTP_AutoMutex lock;

    HTTP_REQ_CONTEXT* pCurr = g_pHttpHead;
    while (pCurr != NULL)
    {
        if (pCurr->ID == _id)
        {
            pCurr->State               = HTTP_STATE_COMPLETE;
            pCurr->httpStatus          = _result;
            int len                    = (int)strlen(_pResultString) + 1;
            pCurr->nDownloadBufferSize = len;
            pCurr->pDownloadBuffer     = (void*)_pResultString;
            pCurr->nDownloadOffset     = len;
            break;
        }
        pCurr = pCurr->pNext;
    }
}

void InputQuery::SetUserNamePassword(int _id, int _result, const char* _pResultString)
{
    HTTP_AutoMutex lock;

    HTTP_REQ_CONTEXT* pCurr = g_pHttpHead;
    while (pCurr != NULL)
    {
        if (pCurr->ID == _id)
        {
            pCurr->State               = HTTP_STATE_COMPLETE;
            pCurr->httpStatus          = _result;
            int len                    = (_pResultString != NULL) ? ((int)strlen(_pResultString) + 1) : 1;
            pCurr->nDownloadBufferSize = len;
            pCurr->pDownloadBuffer     = (void*)_pResultString;
            pCurr->nDownloadOffset     = _result;
            if (_result != 0)
            {
                ((char*)_pResultString)[_result] = '\0';
                pCurr->httpStatus                = _result + 1;
            }
            break;
        }
        pCurr = pCurr->pNext;
    }
}
