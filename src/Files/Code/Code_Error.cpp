// ============================================================================
// Files/Code/Code_Error.cpp
// Compilation error formatting, modal error dialog presentation, console
// logging, stack trace formatting, and fatal action error reporting.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/IO/IO_Main.h"
#include "Files/Option/Option_Main.h"
#include "Files/Object/Object_Main.h"
#include "Files/TimeLine/TimeLine_Main.h"
#include "Files/Event/Event_Name.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Error.h"


#include "Files/Code/VM.h"
#include "Files/Run/Run_Global.h"


#if !defined(YYLLVM) && !defined(__YYLLVM__)
struct SYYStackTrace
{
    /* +0x0000 */ SYYStackTrace* pNext;
    /* +0x0004 */ const char*    pName;
    /* +0x0008 */ int            line;
};
YY_LAYOUT_ASSERT(sizeof(SYYStackTrace) == 12, "SYYStackTrace size mismatch");
#endif

// External runtime / debugger / platform globals and hooks
extern VMExec*         g_pCurrentExec;
extern SYYStackTrace** g_ppYYStackTrace;
extern bool            g_fNoErrorWindow;
extern bool            g_fSuppressErrors;
extern char*           g_pszDebuggerErrorMsg;

void ExitFullScreen();
void Terminate();
bool DebuggerIsConnected();
int  DebuggerMessageLoop();

// ============================================================================
// Global error state (Files/Code/Code_Error.cpp:35-43)
// ============================================================================

Code_Error* ErrorForm              = NULL;
bool        firsterror             = true;
bool        aborterror             = false;
bool        Code_Error_Occured     = false;
RefString*  Code_Error_String      = NULL;
bool        Code_Error::IgnoreButton = false;
RefString*  Display_Error_Message  = NULL;
bool        Display_Error_Occurred = false;

// ============================================================================
// Code_Report_Error (Files/Code/Code_Error.cpp:59)
// Formats a syntax/compile error location (line, column, source line text)
// into Code_Error_String.
// ============================================================================

void Code_Report_Error(CCode* code, int pos, String str)
{
    ExitFullScreen();
    if (Code_Error_Occured)
    {
        return;
    }

    Code_Error_Occured = true;
    MemoryManager::Free(Code_Error_String);
    Code_Error_String = NULL;

    String codestr = code->GetText();
    if (pos < 0)
    {
        pos = 0;
    }

    int len = (int)strlen(codestr);
    if (pos > len)
    {
        pos = len;
    }

    int sizeLineStr = (codestr != NULL) ? (len + 1) : 32;
    char* lineStr = (char*)alloca((size_t)sizeLineStr);
    memset(lineStr, 0, (size_t)sizeLineStr);

    int line = 1;
    int col  = 0;
    for (int i = 0; i < pos; ++i)
    {
        if (codestr[i] == '\r')
        {
            continue;
        }
        if (codestr[i] == '\n')
        {
            ++line;
            col = 0;
        }
        else
        {
            ++col;
        }
    }

    if (*codestr != '\0')
    {
        int start = pos;
        while ((start > 0) && (codestr[start - 1] != '\n'))
        {
            --start;
        }

        int outIdx = 0;
        for (int idx = start; idx < (int)strlen(codestr); ++idx)
        {
            char ch = codestr[idx];
            if (ch == '\n')
            {
                break;
            }
            if (outIdx < sizeLineStr)
            {
                lineStr[outIdx++] = ch;
            }
        }
    }

    if (code->i_kind == 1)
    {
        size_t bufSize = 2 * (strlen(lineStr) + strlen(str)) + 102;
        char* pBuf = (char*)alloca(bufSize);
        memset(pBuf, 0, bufSize);
        snprintf(pBuf, bufSize, "Error in code at line %d:\n   %s\n\nat position %d: %s", line, lineStr, col + 1, str);
        if (Code_Error_String != NULL)
        {
            delete Code_Error_String;
        }
        Code_Error_String = new RefString(pBuf);
    }
    else
    {
        size_t bufSize = 2 * (strlen(codestr) + strlen(str)) + 80;
        char* pBuf = (char*)alloca(bufSize);
        memset(pBuf, 0, bufSize);
        snprintf(pBuf, bufSize, "Error in expression: %s\n position %d: %s", codestr, col + 1, str);
        if (Code_Error_String != NULL)
        {
            delete Code_Error_String;
        }
        Code_Error_String = new RefString(pBuf);
    }
}

// ============================================================================
// ShowForm (Files/Code/Code_Error.cpp:162)
// Normalizes newlines/tabs into CRLF-delimited error text and displays the
// error dialog (or forwards to the connected debugger).
// ============================================================================

bool ShowForm(String msg, bool showignore)
{
    ExitFullScreen();

    int sizeMsg = (int)(2 * strlen(msg) + 256);
    char* pOut  = (char*)alloca((size_t)sizeMsg);
    char* pLine = (char*)alloca((size_t)sizeMsg);
    char* pTmp  = (char*)alloca((size_t)sizeMsg);

    memset(pOut, 0, (size_t)sizeMsg);
    memset(pLine, 0, (size_t)sizeMsg);
    snprintf(pOut, (size_t)sizeMsg, "\r\n%s\r\n", "___________________________________________");

    for (int i = 0; i < (int)strlen(msg); ++i)
    {
        char c = msg[i];
        if ((c == '\n') || (c == '\r'))
        {
            strncpy(pTmp, pOut, (size_t)sizeMsg);
            snprintf(pOut, (size_t)sizeMsg, "%s%s\r\n", pTmp, pLine);
            memset(pLine, 0, (size_t)sizeMsg);
            char next = msg[i + 1];
            if ((next == '\n') || (next == '\r'))
            {
                ++i;
            }
        }
        else
        {
            strncpy(pTmp, pLine, (size_t)sizeMsg);
            if (c == '\t')
            {
                snprintf(pLine, (size_t)sizeMsg, "%s       ", pTmp);
            }
            else
            {
                snprintf(pLine, (size_t)sizeMsg, "%s%c", pTmp, c);
            }
        }
    }

    strncpy(pTmp, pOut, (size_t)sizeMsg);
    snprintf(pOut, (size_t)sizeMsg, "%s%s", pTmp, pLine);

    ErrorForm->SetIgnore(showignore);
    ErrorForm->SetText(pOut);

    if (DebuggerIsConnected())
    {
        g_pszDebuggerErrorMsg = pOut;
        DebuggerMessageLoop();
        g_pszDebuggerErrorMsg = NULL;
        return false;
    }

    return ErrorForm->Show() == 1;
}

// ============================================================================
// Error_Show (Files/Code/Code_Error.cpp:253)
// Displays an error message, logs it to dbg_csol, records Display_Error_Message,
// and aborts execution if fatal or if the user chose Abort.
// ============================================================================

void Error_Show(String errstr, bool serious)
{
    if (aborterror)
    {
        return;
    }

    bool bAbort = option_aborterrors || serious;
    if (!g_fNoErrorWindow)
    {
        ExitFullScreen();
        if (!g_fNoErrorWindow && option_displayerrors)
        {
            if (bAbort)
            {
                ShowForm(errstr, false);
            }
            else
            {
                bAbort = ShowForm(errstr, true);
            }
        }
    }

    IO_Clear();

    if (Display_Error_Message != NULL)
    {
        Display_Error_Message->dec();
    }
    Display_Error_Message = new RefString(errstr);

    if (!g_fSuppressErrors)
    {
        dbg_csol.Output("ERROR!!! :: %s\n", errstr);
    }

    Display_Error_Occurred = true;

    if (bAbort)
    {
        aborterror = true;
        New_Room   = ROOM_ABORTGAME;
        Terminate();
    }
}

// ============================================================================
// Error_Show_Action (Files/Code/Code_Error.cpp:342)
// Builds a detailed contextual action/event/shader error banner with VM debug
// line info and call stack trace, then forwards to Error_Show.
// ============================================================================

void Error_Show_Action(String errstr, bool serious)
{
    char dest[0x8000];
    memset(dest, 0, sizeof(dest));

    VMExec*      pExec      = g_pCurrentExec;
    char*        pScriptName = NULL;
    int          actionNum  = Current_Action_Index + 1;
    int          lineNum    = 0;
    VMDebugInfo* pDebugInfo = NULL;

    if ((pExec != NULL) && (pExec->pDebugInfo != NULL))
    {
        pDebugInfo = VM::DebugInfo(pExec->pDebugInfo, pExec->offs);
        lineNum    = VM::DebugLineNumber(pDebugInfo, pExec->pScript, &pScriptName);

        if ((pScriptName != NULL) && (strncmp(pScriptName, "gml_Object_", 10) == 0))
        {
            const char* pEnd = pScriptName + strlen(pScriptName);
            while ((unsigned int)(*(pEnd - 1) - '0') < 10u)
            {
                --pEnd;
            }
            actionNum = (int)strtol(pEnd, NULL, 10);
        }
    }

    TErrStreamConsole stackConsole;
    stackConsole.Output("--------------------------------------------------------------------------------------------\n");
    if (g_ppYYStackTrace != NULL)
    {
        for (SYYStackTrace* pFrame = *g_ppYYStackTrace; pFrame != NULL; pFrame = pFrame->pNext)
        {
            if (pFrame->line >= 0)
            {
                stackConsole.Output("called from - %s (line %d)\n", pFrame->pName, pFrame->line);
            }
            else
            {
                stackConsole.Output("called from - %s\n", pFrame->pName);
            }
        }
    }

    const char* pFatalPrefix = serious ? "FATAL " : "";
    const char* pSafeErrStr  = (errstr != NULL) ? errstr : "";

    if (Current_Event_Type == 100000)
    {
        String tlName = TimeLine_Name(Current_Object);
        snprintf(
            dest,
            0x7FFF,
            "%sERROR in\naction number %d\nat time step%d\nof time line %s:\n\n\n%s",
            pFatalPrefix,
            actionNum,
            Current_Event_Number,
            tlName,
            pSafeErrStr);
    }
    else if (Current_Event_Type == -1)
    {
        const char* pShaderBanner = g_ShaderVorP
            ? "FATAL ERROR in Fragment Shader compilation\n\nShaderName: "
            : "FATAL ERROR in Vertex Shader compilation\n\nShaderName: ";
        snprintf(
            dest,
            0x7FFF,
            "%s%s\n\n\n%s\n",
            pShaderBanner,
            g_ShaderErrorName,
            pSafeErrStr);
    }
    else
    {
        String eventName  = Get_Event_Name(Current_Event_Type, Current_Event_Number);
        String objectName = Object_Name(Current_Object);
        snprintf(
            dest,
            0x7FFF,
            "%sERROR in\naction number %d\nof %s\nfor object %s:\n\n\n%s",
            pFatalPrefix,
            actionNum,
            eventName,
            objectName,
            pSafeErrStr);
    }

    TErrStreamConsole msgConsole;
    msgConsole.Output("############################################################################################\n");
    msgConsole.Output("%s\n", dest);
    if (pExec != NULL)
    {
        if (pExec->pDebugInfo != NULL)
        {
            const char* pName = (pScriptName != NULL) ? pScriptName : pExec->pName;
            const char* pLine = VM::DebugLine(pDebugInfo, pExec->pScript);
            msgConsole.Output(" at %s (line %d) - %s\n", pName, lineNum, pLine);
        }
        else
        {
            msgConsole.Output("at %s\n", pExec->pName);
        }
    }
    msgConsole.Output("############################################################################################\n");
    msgConsole.Output(stackConsole.GetOutputBuffer());

    if (pScriptName != NULL)
    {
        free(pScriptName);
    }

    if (!aborterror)
    {
        Error_Show(msgConsole.GetOutputBuffer(), serious);
    }
}
