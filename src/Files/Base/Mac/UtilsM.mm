// ============================================================================
// Files/Base/Mac/UtilsM.mm
// macOS Cocoa message/login dialog helpers and TConsole::Output implementation.
// ============================================================================

#import <Cocoa/Cocoa.h>

#include <stdarg.h>
#include <stdio.h>

#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Base/Utils.h"
#include "Files/Base/Mac/ConsoleM.h"
#include "Files/Debug/InputQuery.h"
#import "Mac_Runner/LoginPanel.h"
#import "Mac_Runner/Mac_RunnerAppDelegate.h"

extern bool  g_bSendDebuggerOutput;
extern void  Debug_BufferOutput(const char* pszString);
extern char* g_pWindowCaption;
extern int   g_idDialog;

void ShowMessage(String msg)
{
    NSString* message = [NSString stringWithCString:msg encoding:NSUTF8StringEncoding];
    NSString* title   = (g_pWindowCaption != NULL)
        ? [NSString stringWithCString:g_pWindowCaption encoding:NSUTF8StringEncoding]
        : @"";

    [[macRunnerDelegate errorWindow] setTitle:title];
    [macRunnerDelegate errorWindowOpenWithMessage:message];
    NSLog(@"GameMaker: %@\n", message);
}

extern "C" void showMessage(const char* _pCaption, const char* _pMessage, int _id)
{
    g_idDialog = _id;
    NSString* message = [NSString stringWithCString:_pMessage encoding:NSUTF8StringEncoding];
    NSString* title   = [NSString stringWithCString:_pCaption encoding:NSUTF8StringEncoding];

    [[macRunnerDelegate errorWindow] setTitle:title];
    [macRunnerDelegate errorWindowOpenWithMessage:message];
}

extern "C" void loginDialogAsync(const char* _userName, const char* _password, int _id)
{
    g_idDialog = _id;
    NSString* pass = [NSString stringWithUTF8String:_password];
    NSString* user = [NSString stringWithUTF8String:_userName];

    LoginPanel* panel = [macRunnerDelegate loginPanel];
    [panel setUsername:user];
    [panel setPassword:pass];
    [panel setIsVisible:YES];
    [panel center];
    [panel update];
}

void TConsole::Output(const char* szOutput, ...)
{
    char    out[4096];
    va_list va;

    if (szOutput != NULL)
    {
        va_start(va, szOutput);
        if (!g_fInhibitDefaultOutput)
        {
            vprintf(szOutput, va);
        }
        va_end(va);

        va_start(va, szOutput);
        vsnprintf(out, sizeof(out), szOutput, va);
        va_end(va);

        fflush(stdout);

        if (g_bSendDebuggerOutput)
        {
            Debug_BufferOutput(out);
        }

        if (Debug)
        {
            if (g_DebugConsoleOutput)
            {
                FILE* f = fopen(g_DebugConsoleOutputFileName, "a+");
                if (f != NULL)
                {
                    fprintf(f, "%s", out);
                    fclose(f);
                }
            }
        }
        else if (g_ConsoleOutput)
        {
            FILE* f = fopen(g_ConsoleOutputFileName, "a+");
            if (f != NULL)
            {
                fprintf(f, "%s", out);
                fclose(f);
            }
        }
    }
    else
    {
        snprintf(out, sizeof(out), "\n");
    }
}
