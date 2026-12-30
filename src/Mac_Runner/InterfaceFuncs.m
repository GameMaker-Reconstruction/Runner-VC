// ============================================================================
// Mac_Runner/InterfaceFuncs.m
// C-linkage Cocoa window, screen, mouse, filesystem, and graphics bridge.
// ============================================================================

#import <Cocoa/Cocoa.h>
#include <ApplicationServices/ApplicationServices.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

#import "Mac_Runner/InterfaceFuncs.h"
#import "Mac_Runner/Mac_RunnerAppDelegate.h"
#import "Mac_Runner/Mac/YYGLView.h"

extern bool g_Sync;
extern bool wind_fullscreen;
extern int  wind_regionwidth;
extern int  wind_regionheight;
extern int  g_InitialScreenSizeX;
extern int  g_InitialScreenSizeY;
extern int  g_WindowWidth;
extern int  g_WindowHeight;
extern int  g_ClientHeight;
extern bool g_NeedsResizeAfterFullScreen;

void DisplayMainWindow(void)
{
    [macRunnerDelegate setWindowOptions];
}

void HideMouseCursor(void)
{
    [macRunnerDelegate hideMouseCursor];
}

int Display_Get_Visible_Rects(double x1, double y1, double x2, double y2, double** res)
{
    NSArray* screens = [NSScreen screens];
    int numscreens = (int)[screens count];
    if (numscreens > 0)
    {
        double* lres = (double*)malloc(sizeof(double) * 8 * (size_t)numscreens);
        *res = lres;

        for (int i = 0; i < numscreens; ++i)
        {
            int j = i * 8;
            lres[j + 0] = 0.0;
            lres[j + 1] = 0.0;
            lres[j + 2] = 0.0;
            lres[j + 3] = 0.0;
            lres[j + 4] = 0.0;
            lres[j + 5] = 0.0;
            lres[j + 6] = 0.0;
            lres[j + 7] = 0.0;

            NSScreen* scr = screens[i];
            NSScreen* origscreen = screens[0];

            NSRect frame = [scr frame];
            NSRect flippedframe;
            flippedframe.origin.x    = frame.origin.x;
            flippedframe.origin.y    = ([origscreen frame].size.height - frame.origin.y) - frame.size.height;
            flippedframe.size.width  = frame.size.width;
            flippedframe.size.height = frame.size.height;

            lres[j + 4] = flippedframe.origin.x;
            lres[j + 3] = flippedframe.origin.y;
            lres[j + 6] = flippedframe.origin.x + flippedframe.size.width;
            lres[j + 7] = flippedframe.origin.y + flippedframe.size.height;

            if (x2 > flippedframe.origin.x &&
                flippedframe.origin.y < y2 &&
                flippedframe.origin.x + flippedframe.size.width > x1 &&
                flippedframe.origin.y + flippedframe.size.height > y1)
            {
                lres[j + 0] = fmax(flippedframe.origin.x, x1);
                lres[j + 1] = fmax(y1, flippedframe.origin.y);
                lres[j + 2] = fmin(flippedframe.origin.x + flippedframe.size.width, x2);
                lres[j + 3] = fmin(flippedframe.origin.y + flippedframe.size.height, y2);
            }
        }
    }
    return numscreens;
}

void ShowMouseCursor(void)
{
    [macRunnerDelegate showMouseCursor];
}

void iDeleteDirectory(const char* path)
{
    if (path != NULL)
    {
        NSString* dirpath = [NSString stringWithUTF8String:path];
        [[NSFileManager defaultManager] removeItemAtPath:dirpath error:nil];
    }
}

void SetWindowSize(int w, int h)
{
    if (g_WindowWidth != w || g_WindowHeight != h)
    {
        g_InitialScreenSizeX = w;
        g_InitialScreenSizeY = h;
        g_WindowWidth        = w;
        g_WindowHeight       = h;
        wind_regionwidth     = w;
        wind_regionheight    = h;

        [macRunnerDelegate updateRoomSize];

        NSWindow* window = [macRunnerDelegate window];
        NSView* contentView = [window contentView];
        float actw = (float)[contentView bounds].size.width;
        float acth = (float)[contentView bounds].size.height;

        g_InitialScreenSizeX = (int)actw;
        g_InitialScreenSizeY = (int)acth;
        g_WindowWidth        = (int)actw;
        g_WindowHeight       = (int)acth;
        wind_regionwidth     = (int)actw;
        wind_regionheight    = (int)acth;

        if (([[NSApplication sharedApplication] currentSystemPresentationOptions] & NSApplicationPresentationFullScreen) != 0)
        {
            g_NeedsResizeAfterFullScreen = true;
            NSLog(@"Setting needs resize flag in setwindowsize");
        }
    }
}

void SetWindowPosition(int x, int y)
{
    if (!wind_fullscreen)
    {
        float wht = (float)[[macRunnerDelegate window] frame].size.height;
        NSArray* screens = [NSScreen screens];
        float targety = (float)([screens[0] frame].size.height - (wht + (float)y));
        NSPoint cpt = NSMakePoint((CGFloat)x, (CGFloat)targety);
        [[macRunnerDelegate window] setFrameOrigin:cpt];
        [macRunnerDelegate updateMousePos];
    }
}

void Window_Center(void)
{
    if (!wind_fullscreen)
    {
        NSScreen* screen = [[macRunnerDelegate window] screen];
        float wid = (float)[screen frame].size.width;
        float ht  = (float)[[[macRunnerDelegate window] screen] frame].size.height;
        NSPoint cpt = NSMakePoint((CGFloat)((wid - (float)g_WindowWidth) * 0.5f),
                                  (CGFloat)((ht  - (float)g_WindowHeight) * 0.5f));
        [[macRunnerDelegate window] setFrameOrigin:cpt];
    }
}

void RemoveBeginingAndEndQuotes(const char* Src, char* Dst)
{
    char first = *Src;
    const char* p = (first == '"') ? (Src + 1) : Src;
    while (*p != '\0')
    {
        *Dst++ = *p++;
    }
    if (first == '"')
    {
        --Dst;
    }
    *Dst = '\0';
}

void PropagateCopyright(const char* CRight)
{
    char name[512];
    RemoveBeginingAndEndQuotes(CRight, name);
    [macRunnerDelegate propagateCopyright:name];
}

void PropagateGameName(const char* GameName)
{
    char name[512];
    RemoveBeginingAndEndQuotes(GameName, name);
    [macRunnerDelegate propagateGameName:name];
}

int GetWindowX(void)
{
    NSRect frame = [[macRunnerDelegate window] frame];
    return (int)frame.origin.x;
}

int GetWindowY(void)
{
    NSWindow* window = [macRunnerDelegate window];
    float ht = (float)[[window screen] frame].size.height;
    double orig = (double)ht - [window frame].origin.y - [window frame].size.height + [[window screen] frame].origin.y;
    return (int)orig;
}

void SetMousePosition(int x, int y)
{
    NSWindow* window = [macRunnerDelegate window];
    NSResponder* firstResponder = [window firstResponder];
    NSView* view = [macRunnerDelegate glView];
    if (firstResponder == [macRunnerDelegate window] || firstResponder == view)
    {
        if (([[NSApplication sharedApplication] currentSystemPresentationOptions] & NSApplicationPresentationFullScreen) != 0)
        {
            CGPoint p = CGPointMake((CGFloat)x, (CGFloat)y);
            CGEventRef mousesetevent = CGEventCreateMouseEvent(NULL, kCGEventMouseMoved, p, kCGMouseButtonLeft);
            CGEventPost(kCGHIDEventTap, mousesetevent);
        }
        else
        {
            CGFloat origX = [window frame].origin.x;
            float scrH = (float)[[window screen] frame].size.height;
            CGFloat winY = [window frame].origin.y;
            CGPoint p = CGPointMake(origX + (CGFloat)x,
                                    (CGFloat)scrH + (CGFloat)y - winY - (CGFloat)g_ClientHeight);
            CGEventRef mousesetevent = CGEventCreateMouseEvent(NULL, kCGEventMouseMoved, p, kCGMouseButtonLeft);
            CGEventPost(kCGHIDEventTap, mousesetevent);
        }
    }
}

void MacExitFullScreen(void)
{
    bool isFullScreen = (([[NSApplication sharedApplication] currentSystemPresentationOptions] & NSApplicationPresentationFullScreen) != 0);
    if ((wind_fullscreen && !isFullScreen) || (!wind_fullscreen && isFullScreen))
    {
        [macRunnerDelegate safeToggleFullScreen];
    }
}

void GraphicsResetM(void)
{
    bool isFullScreen = (([[NSApplication sharedApplication] currentSystemPresentationOptions] & NSApplicationPresentationFullScreen) != 0);
    if ((wind_fullscreen && !isFullScreen) || (!wind_fullscreen && isFullScreen))
    {
        [macRunnerDelegate safeToggleFullScreen];
    }
    NSLog(@"Calling GraphicsResetM");
    setWaitForVBlank(g_Sync);
}

void CreateOpenGLContext(void)
{
}

void CallExtensionFunction(
    char*   classname,
    char*   _methodname,
    int     id,
    int     anumb,
    char**  strargs,
    double* dblargs,
    int*    argtypes)
{
    (void)classname;
    (void)id;
    (void)strargs;
    (void)dblargs;
    (void)argtypes;

    NSString* methodname = [[NSString alloc] initWithUTF8String:_methodname];
    for (int argid = 1; argid < anumb; ++argid)
    {
        methodname = [methodname stringByAppendingString:
            [[NSString alloc] initWithFormat:@":%@%d", @"Arg", argid]];
    }
    if (anumb > 0)
    {
        methodname = [methodname stringByAppendingString:@":"];
    }
}
