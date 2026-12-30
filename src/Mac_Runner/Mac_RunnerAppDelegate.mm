// ============================================================================
// Mac_Runner/Mac_RunnerAppDelegate.mm
// Primary macOS Cocoa application delegate, CoreVideo DisplayLink VSync
// synchronization, game state machine, fullscreen transitions, ASIHTTPRequest
// async HTTP bridge, and legacy modal message/highscore rendering.
// ============================================================================

#import <Cocoa/Cocoa.h>
#import <CoreServices/CoreServices.h>
#import <CoreVideo/CoreVideo.h>
#import <objc/message.h>
#include <OpenGL/gl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#import "Mac_Runner/Mac_RunnerAppDelegate.h"
#import "Mac_Runner/DownloadView.h"
#import "Mac_Runner/LoginPanel.h"
#import "Mac_Runner/MessageView.h"
#import "Mac_Runner/QuestionView.h"
#import "Mac_Runner/InterfaceFuncs.h"
#import "Mac_Runner/Mac/DownloadSettings.h"
#import "Mac_Runner/Mac/Reachability.h"
#import "Mac_Runner/Mac/YYGLView.h"
#import "iPad_Runner/AllSeeingEye/ASIHTTPRequest.h"

#include "GameMaker.h"
#include "Mac/misc.h"
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Background/Background_Class.h"
#include "Files/Debug/InputQuery.h"
#include "Files/Function/YoYo_Functions.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Graphics/Graphics_Text.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Support/Support_Timing.h"

// ============================================================================
// Cross-module externs
// ============================================================================

extern "C" {
extern void Mac_Startup(void);
extern void Mac_End(void);
extern void Mac_Process(void);
}

extern void* LoadHobbySplash(int& _splashSize);
extern void  httpResult(const char* _pResult, int _httpStatus, const char* _pHeaders, int _id, int _length, const char* _pUrl);

extern char  g_requestedExecutableFile[8192];
extern bool  g_fFlip;
extern int   g_idDialog;
extern int   g_MajorVersion;
extern int   g_MinorVersion;
extern int   g_BuildVersion;

// ============================================================================
// File-scope & exported globals
// ============================================================================

Mac_RunnerAppDelegate* macRunnerDelegate             = nil;
NSString*              gameName                      = @"YoYo Runner";
double                 g_backingScaleFactor          = 1.0;
bool                   g_PackageBuild                = true;
bool                   g_bIsEncryptedFile            = true;
bool                   g_NeedsResizeAfterFullScreen  = false;
bool                   g_FS_Flags_AllowDockAndMenuPopup = false;
bool                   g_CommandLineProcessed        = false;
bool                   g_CursorHidden                = false;
bool                   PassedInitialSetup            = false;
bool                   g_TransitioningToFullScreen   = false;
int                    g_CurrVSync                   = 0;
int                    g_LastVSync                   = 0;
NSString*              DisplayedGameName             = nil;
NSString*              DisplayedCopyright            = nil;

// ============================================================================
// C++ DisplayLink, VBlank, and Path Helpers
// ============================================================================

void WaitForVBlank(int _vblankstowait)
{
    int target = g_LastVSync + _vblankstowait;
    int64 startTime = Timing_Time();
    int64 frameTime = (g_DisplayRefresh > 0.0f) ? (int64)(1000000.0 / (double)g_DisplayRefresh) : 0;

    int remaining = target - g_CurrVSync;
    if (remaining >= 2)
    {
        Timing_Sleep(frameTime * (int64)(remaining - 1) - 2000);
    }

    while (g_CurrVSync < target)
    {
        if (Timing_Time() - startTime >= 100000000)
        {
            break;
        }
    }

    g_LastVSync = g_CurrVSync;
}

void GetFullPathName(const char* _pszFilename, char* _pDest, int _sizeof)
{
    NSString* path = [NSString stringWithUTF8String:_pszFilename];
    if (_pszFilename[0] != '/')
    {
        const char* base = (g_pWorkingDirectory != NULL) ? g_pWorkingDirectory : GetFilePrePend();
        NSString* basePath = [NSString stringWithUTF8String:base];
        path = [basePath stringByAppendingPathComponent:path];
    }
    NSString* stdPath = [path stringByStandardizingPath];
    const char* utf8 = [stdPath UTF8String];
    _pDest[_sizeof - 1] = '\0';
    strncpy(_pDest, utf8, (size_t)(_sizeof - 1));
}

String GetCurrentDir()
{
    NSString* curDir = [[NSFileManager defaultManager] currentDirectoryPath];
    const char* utf8 = [curDir UTF8String];
    size_t len = strlen(utf8);
    char* pBuf = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
    strcpy(pBuf, utf8);
    return pBuf;
}

CVReturn MyDisplayLinkCallback(
    CVDisplayLinkRef   displayLink,
    const CVTimeStamp* inNow,
    const CVTimeStamp* inOutputTime,
    CVOptionFlags      flagsIn,
    CVOptionFlags*     flagsOut,
    void*              displayLinkContext)
{
    (void)inNow;
    (void)inOutputTime;
    (void)flagsIn;
    (void)flagsOut;
    (void)displayLinkContext;

    double period = CVDisplayLinkGetActualOutputVideoRefreshPeriod(displayLink);
    if (period > 0.0)
    {
        g_DisplayRefresh = (float)(1.0 / period);
    }
    ++g_CurrVSync;
    return kCVReturnSuccess;
}

// ============================================================================
// Mac_RunnerAppDelegate Implementation
// ============================================================================

@implementation Mac_RunnerAppDelegate

@synthesize window;
@synthesize view;
@synthesize viewMenu;
@synthesize debugWindow;
@synthesize fullScreenMenuItem;
@synthesize errorWindow;
@synthesize errorWindowTextField;
@synthesize questionPanel;
@synthesize loginPanel;
@synthesize glView;
@synthesize timer;
@synthesize webView;
@synthesize downloadPanel;
@synthesize messagePanel;
@synthesize downloadSettings;
@synthesize mainMenu;
@synthesize mainMenuItem;
@synthesize gameMenu;
@synthesize aboutMenuItem;
@synthesize hideMenuItem;
@synthesize quitMenuItem;

- (void)propagateCopyright:(char*)argCopyright
{
    [DisplayedCopyright release];
    if (argCopyright != NULL)
    {
        NSString* s = [NSString stringWithUTF8String:argCopyright];
        DisplayedCopyright = [[NSString stringWithString:s] retain];
    }
    else
    {
        DisplayedCopyright = nil;
    }
}

- (void)propagateGameName:(char*)arggameName
{
    NSString* name = nil;
    if (arggameName != NULL)
    {
        name = [NSString stringWithUTF8String:arggameName];
    }
    else
    {
        NSBundle* bundle = [NSBundle mainBundle];
        name = [bundle objectForInfoDictionaryKey:@"CFBundleDisplayName"];
        if (name == nil)
        {
            name = [bundle objectForInfoDictionaryKey:@"CFBundleName"];
        }
    }

    [DisplayedGameName release];
    DisplayedGameName = [[NSString stringWithString:name] retain];

    [mainMenu setTitle:name];
    [mainMenuItem setTitle:name];
    [gameMenu setTitle:name];
    [aboutMenuItem setTitle:[NSString stringWithFormat:@"About %@", name]];
    [hideMenuItem setTitle:[NSString stringWithFormat:@"Hide %@", name]];
    [quitMenuItem setTitle:[NSString stringWithFormat:@"Quit %@", name]];
    [[self window] setTitle:name];
}

- (NSSize)window:(NSWindow*)_window willUseFullScreenContentSize:(NSSize)proposedSize
{
    (void)_window;
    return proposedSize;
}

- (NSApplicationPresentationOptions)window:(NSWindow*)_window willUseFullScreenPresentationOptions:(NSApplicationPresentationOptions)proposedOptions
{
    (void)_window;
    (void)proposedOptions;

    NSApplicationPresentationOptions opts = [[NSApplication sharedApplication] presentationOptions];
    if ((g_InitialScreenFlags & 0x81) != 0)
    {
        opts &= ~(NSApplicationPresentationFullScreen |
                  NSApplicationPresentationHideDock |
                  NSApplicationPresentationAutoHideDock |
                  NSApplicationPresentationHideMenuBar |
                  NSApplicationPresentationAutoHideMenuBar);
        if (g_FS_Flags_AllowDockAndMenuPopup)
        {
            opts |= (NSApplicationPresentationFullScreen |
                     NSApplicationPresentationAutoHideDock |
                     NSApplicationPresentationAutoHideMenuBar);
        }
        else
        {
            opts |= (NSApplicationPresentationFullScreen |
                     NSApplicationPresentationHideDock |
                     NSApplicationPresentationHideMenuBar);
        }
    }
    return opts;
}

- (bool)useOldSchoolFullScreenSwitching
{
    bool useOld = true;
    SInt32 major = 0;
    SInt32 minor = 0;
    SInt32 bugfix = 0;

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    if (Gestalt(gestaltSystemVersionMajor, &major) == noErr &&
        Gestalt(gestaltSystemVersionMinor, &minor) == noErr &&
        Gestalt(gestaltSystemVersionBugFix, &bugfix) == noErr)
#pragma clang diagnostic pop
    {
        if (major >= 11 || (major == 10 && minor >= 7))
        {
            useOld = false;
        }
        [NSString stringWithFormat:@"%u.%u.%u", (unsigned int)major, (unsigned int)minor, (unsigned int)bugfix];
    }

    return useOld;
}

- (void)applicationDidFinishLaunching:(NSNotification*)aNotification
{
    (void)aNotification;
    macRunnerDelegate = self;

    [[self window] setBackgroundColor:[NSColor blackColor]];

    if ([[self window] respondsToSelector:@selector(setTabbingMode:)])
    {
        ((void (*)(id, SEL, NSInteger))objc_msgSend)([self window], @selector(setTabbingMode:), 2);
    }

    if (!g_CommandLineProcessed)
    {
        NSArray* args = [[NSProcessInfo processInfo] arguments];
        NSString* cmdLine = [args componentsJoinedByString:@" "];
        NSLog(@"Command Line = %@", cmdLine);
        ProcessCommandLine((char*)[cmdLine UTF8String]);
        g_CommandLineProcessed = true;
    }

    g_backingScaleFactor = 1.0;
    if ([window respondsToSelector:@selector(backingScaleFactor)])
    {
        g_backingScaleFactor = (double)[window backingScaleFactor];
    }

    NSLog(@"Data path = <%@>\n", pathForDataFile());

    [window setBackgroundColor:[NSColor darkGrayColor]];
    [self propagateGameName:NULL];

    bWindowResizable = true;
    [window setShowsResizeIndicator:YES];

    [[self window] setCollectionBehavior:([[self window] collectionBehavior] ^ NSWindowCollectionBehaviorFullScreenPrimary)];

    Reachability* reach = [Reachability reachabilityForInternetConnection];
    int status = [reach currentReachabilityStatus];
    bHaveInternet = (status != 0);
    NSLog(@"Reachable = %@\n", bHaveInternet ? @"have internet" : @"no internet");

    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(mainWindowResized:)
                                                 name:NSWindowDidResizeNotification
                                               object:[self window]];

    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(mainWindowIsClosing:)
                                                 name:NSWindowWillCloseNotification
                                               object:[self window]];

    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(windowChangedScreen:)
                                                 name:NSWindowDidMoveNotification
                                               object:[self window]];

    [[self window] setAcceptsMouseMovedEvents:YES];

    [self startGame];

    if ([self useOldSchoolFullScreenSwitching])
    {
        [fullScreenMenuItem setAction:@selector(oldSchoolToggleFullScreen:)];
        [fullScreenMenuItem setTarget:self];
    }
}

- (void)windowChangedScreen:(NSNotification*)inNotification
{
    (void)inNotification;
    NSScreen* screen = [[glView window] screen];
    NSDictionary* desc = [screen deviceDescription];
    CGDirectDisplayID dispID = (CGDirectDisplayID)[[desc objectForKey:@"NSScreenNumber"] intValue];
    if (dispID != 0 && mainViewDisplayID != dispID)
    {
        CVDisplayLinkSetCurrentCGDisplay(displayLink, dispID);
        mainViewDisplayID = dispID;
    }
}

- (void)applicationWillTerminate:(NSNotification*)notification
{
    (void)notification;
    if (g_bLaunchedFromPlayer)
    {
        [self enterState:eEngineState_Shutdown];
        return;
    }

    if (Run_Running || engineState != eEngineState_Terminate)
    {
        Run_Running = false;
        engineState = eEngineState_Shutdown;
    }

    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)theApplication
{
    (void)theApplication;
    return YES;
}

- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)theApplication
{
    (void)theApplication;
    if (g_ReStart || g_bLaunchedFromPlayer)
    {
        Run_Running = false;
        engineState = eEngineState_Shutdown;
        return NSTerminateCancel;
    }

    if (Run_Running)
    {
        Run_Running = false;
        Mac_End();
    }
    engineState = eEngineState_Terminate;
    return NSTerminateNow;
}

- (void)setWindowOptions
{
    if ((g_InitialScreenFlags & 0x100) != 0)
    {
        g_FS_Flags_AllowDockAndMenuPopup = true;
    }

    if (![self useOldSchoolFullScreenSwitching])
    {
        [window setRestorable:NO];
    }

    Window_Center();

    g_InterpolatePixels = ((g_InitialScreenFlags & 0x08) != 0);
    for (int i = 0; i < 8; ++i)
    {
        set_texlinear[i] = g_InterpolatePixels;
    }

    if ((g_InitialScreenFlags & 0x20) == 0)
    {
        [self hideMouseCursor];
    }

    if ((g_InitialScreenFlags & 0x02) != 0)
    {
        [[self glView] setWaitForVBlank:true];
        g_Sync = true;
    }
    else
    {
        [[self glView] setWaitForVBlank:false];
        g_Sync = false;
    }

    if ((g_InitialScreenFlags & 0x40) == 0)
    {
        [[window standardWindowButton:NSWindowZoomButton] setEnabled:NO];
        [window setShowsResizeIndicator:NO];
        [window setStyleMask:([window styleMask] ^ NSResizableWindowMask)];
    }
    else
    {
        if (g_FS_Flags_AllowDockAndMenuPopup)
        {
            [[window standardWindowButton:NSWindowZoomButton] setEnabled:YES];
        }
        else
        {
            [[window standardWindowButton:NSWindowZoomButton] setEnabled:NO];
        }
        [window setShowsResizeIndicator:YES];
    }

    if ((g_InitialScreenFlags & 0x80) == 0)
    {
        [fullScreenMenuItem setEnabled:NO];
        [fullScreenMenuItem setHidden:YES];
        [viewMenu setHidden:YES];
        [[window standardWindowButton:NSWindowFullScreenButton] setHidden:YES];
    }

    [glView addCursorRect:[glView visibleRect] cursor:[NSCursor arrowCursor]];
    [window makeFirstResponder:window];

    PassedInitialSetup = true;

    [[self window] makeKeyAndOrderFront:self];
    [[self window] makeFirstResponder:glView];
}

- (void)safeToggleFullScreen
{
    if ((g_InitialScreenFlags & 0x80) != 0)
    {
        [self toggleFullScreen];
    }
}

- (void)toggleFullScreen
{
    if ([macRunnerDelegate useOldSchoolFullScreenSwitching])
    {
        [macRunnerDelegate oldSchoolToggleFullScreen:nil];
    }
    else
    {
        [[macRunnerDelegate window] toggleFullScreen:nil];
    }
}

- (void)startGame
{
    g_requestedExecutableFile[0] = '\0';

    NSString* gamePath = nil;
    if (g_pGameName != NULL)
    {
        gamePath = [NSString stringWithUTF8String:g_pGameName];
    }
    else
    {
        NSString* bundlePath = [[NSBundle mainBundle] bundlePath];
        gamePath = [NSString stringWithFormat:@"%@/Contents/Resources/game.ios", bundlePath];
    }

    if ([[NSFileManager defaultManager] fileExistsAtPath:gamePath])
    {
        strcpy(g_requestedExecutableFile, [[gamePath lastPathComponent] UTF8String]);
        NSString* ext = [gamePath pathExtension];
        NSLog(@"requested file - %@", gamePath);

        if ([ext compare:@"zip"] != NSOrderedSame)
        {
            strcpy(g_requestedExecutableFile, [gamePath cStringUsingEncoding:NSUTF8StringEncoding]);
            g_pGameName = (char*)YYStrDup(g_requestedExecutableFile);
            g_InitFilePathBuffer = false;
            [self enterState:eEngineState_StartUp];
        }
        else
        {
            [self enterState:eEngineState_DownloadSucceeded2];
        }
    }
    else
    {
        g_PackageBuild = false;
        [self enterState:eEngineState_WaitForFile];
        [self setWindowOptions];
    }

    [self setupDisplayLink];

    NSTimer* t = [NSTimer scheduledTimerWithTimeInterval:(1.0f / 6000.0f)
                                                  target:self
                                                selector:@selector(timerFunc:)
                                                userInfo:nil
                                                 repeats:YES];
    [self setTimer:t];
    [self useOldSchoolFullScreenSwitching];
    CVDisplayLinkStart(displayLink);
}

- (IBAction)oldSchoolToggleFullScreen:(id)sender
{
    (void)sender;
    if ([[self view] isInFullScreenMode])
    {
        [[self view] exitFullScreenModeWithOptions:nil];
        [[glView window] makeFirstResponder:glView];
        NSSize frameSize = [glView frame].size;
        [[self window] setContentSize:frameSize];
    }
    else
    {
        [[self view] enterFullScreenMode:[[self window] screen] withOptions:nil];
        [[glView window] makeFirstResponder:glView];
    }
}

- (void)toggleFullScreen:(id)sender
{
    (void)sender;
}

- (void)windowWillExitFullScreen:(NSNotification*)notification
{
    (void)notification;
    [self setContentSize];
    g_TransitioningToFullScreen = true;
}

- (void)windowDidExitFullScreen:(NSNotification*)notification
{
    (void)notification;
    g_TransitioningToFullScreen = false;
    if (g_NeedsResizeAfterFullScreen)
    {
        NSLog(@"Call to updateRoomSize as we exited full screen");
        [self updateRoomSize];
    }
    [window setStyleMask:([window styleMask] ^ NSMiniaturizableWindowMask)];
    [window setStyleMask:([window styleMask] | NSMiniaturizableWindowMask)];
    wind_fullscreen = false;
}

- (void)applicationWillBecomeActive:(NSNotification*)notification
{
    (void)notification;
}

- (void)applicationWillResignActive:(NSNotification*)notification
{
    (void)notification;
}

- (void)windowWillMiniaturize:(NSNotification*)notification
{
    (void)notification;
}

- (void)windowDidResignKey:(NSNotification*)notification
{
    (void)notification;
    g_OSPauseEventRaised = true;
}

- (void)windowDidBecomeKey:(NSNotification*)notification
{
    (void)notification;
    g_OSPauseEventRaised = false;
}

- (void)windowDidBecomeMain:(NSNotification*)notification
{
    (void)notification;
}

- (void)windowDidEnterFullScreen:(NSNotification*)notification
{
    (void)notification;
    g_TransitioningToFullScreen = false;
    wind_fullscreen = true;
    NSLog(@"windowDidEnterFullScreen");
}

- (void)windowWillEnterFullScreen:(NSNotification*)notification
{
    (void)notification;
    NSRect screenFrame = [[NSScreen mainScreen] frame];
    [glView setFrame:screenFrame];
    NSLog(@"window will enter setting glView frame to width %d height %d",
          (int)screenFrame.size.width,
          (int)screenFrame.size.height);
    g_TransitioningToFullScreen = true;

    if (g_CursorHidden || gMainWindowCursor == crNone)
    {
        [self hideMouseCursor];
    }
    else
    {
        [self showMouseCursor];
    }
}

- (void)makeFullScreen:(id)pId
{
    (void)pId;
}

- (void)beginFrame
{
    [[self glView] beginRender:false];
    [glView updateEvents];
    GR_D3D_Start_Frame();
}

- (void)endFrame
{
    GR_D3D_Finish_Frame(true);
    CGSize sz = CGSizeMake((CGFloat)(float)GR_Window_Get_Region_Width(),
                           (CGFloat)(float)GR_Window_Get_Region_Height());
    [[self glView] endRender:sz shouldFlip:true];
}

- (void)performMessageStep
{
    [self beginFrame];
    [self updateRenderMessageWindow];
    [self endFrame];
}

- (void)requestFinished:(ASIHTTPRequest*)request
{
    NSError* err = [request error];
    if (err != nil)
    {
        NSLog(@"Download Error : %@", [err localizedDescription]);
        [downloadPanel mySetMessage:[err localizedDescription]];
    }

    if (currentRequest != nil)
    {
        currentRequest = nil;
        [self enterState:eEngineState_DownloadSucceeded];
    }
    else
    {
        int statusCode = [request responseStatusCode];
        NSData* data = [request responseData];
        NSString* urlStr = [[request url] absoluteString];

        NSString* headersStr = [[[NSString alloc] init] autorelease];
        NSDictionary* respHeaders = [request responseHeaders];
        for (NSString* key in respHeaders)
        {
            NSString* val = [[request responseHeaders] valueForKey:key];
            headersStr = [headersStr stringByAppendingString:[NSString stringWithFormat:@"%@: %@\r\n", key, val]];
        }

        httpResult(
            (const char*)[data bytes],
            statusCode,
            [headersStr UTF8String],
            (int)[request tag],
            (int)[data length],
            [urlStr UTF8String]);
    }
}

- (void)requestFailed:(ASIHTTPRequest*)request
{
    NSError* err = [request error];
    NSLog(@"Download Error : %@", [err localizedDescription]);

    if (currentRequest != nil)
    {
        [downloadPanel mySetMessage:[err localizedDescription]];
        [self enterState:eEngineState_DownloadFailed];
        currentRequest = nil;
    }
    else
    {
        int statusCode = [request responseStatusCode];
        NSString* respStr = [request responseString];
        const char* pResp = ([respStr length] != 0) ? [respStr UTF8String] : [@"unknown error" UTF8String];
        NSString* urlStr = [[request url] absoluteString];
        NSString* emptyHeaders = [NSString stringWithFormat:@""];

        httpResult(
            pResp,
            statusCode,
            [emptyHeaders UTF8String],
            (int)[request tag],
            (int)strlen(pResp),
            [urlStr UTF8String]);
    }
}

- (void)restartDownload
{
    if (currentRequest != nil)
    {
        [currentRequest clearDelegatesAndCancel];
    }
    [self enterState:eEngineState_WaitForFile];
}

- (void)request:(ASIHTTPRequest*)request didReceiveBytes:(long long)bytes
{
    HTTP_REQ_CONTEXT* pCurr = g_pHttpHead;
    while (pCurr != NULL)
    {
        if (pCurr->fInUse && pCurr->ID == (int)[request tag])
        {
            if (pCurr->State == HTTP_STATE_IN_PROGRESS)
            {
                pCurr->State = HTTP_STATE_DOWNLOADING;
            }
            pCurr->nDownloadOffset += (int)bytes;

            NSString* pContentLength = [[request responseHeaders] objectForKey:@"Content-Length"];
            if (pContentLength != nil)
            {
                pCurr->contentLength = [pContentLength intValue];
                if (pCurr->nDownloadBufferSize < pCurr->contentLength)
                {
                    void* pOld = pCurr->pDownloadBuffer;
                    pCurr->pDownloadBuffer = MemoryManager::Alloc((size_t)pCurr->contentLength, __FILE__, __LINE__, true);
                    pCurr->nDownloadBufferSize = pCurr->contentLength;
                    memcpy(pCurr->pDownloadBuffer, pOld, (size_t)pCurr->nDownloadOffset);
                    if (pOld != NULL)
                    {
                        MemoryManager::Free(pOld);
                    }
                }
            }
        }
        pCurr = pCurr->pNext;
    }
}

- (void)httpGet:(NSString*)urlString withID:(int)ID
{
    NSURL* url = [NSURL URLWithString:urlString];
    ASIHTTPRequest* request = [ASIHTTPRequest requestWithURL:url];
    [request setCachePolicy:ASIDoNotReadFromCacheCachePolicy];
    [request setTag:ID];
    [request setShowAccurateProgress:YES];
    [request setDelegate:self];
    [request setDownloadProgressDelegate:self];
    [request startAsynchronous];
}

- (void)httpPost:(NSString*)urlString withPostString:(NSString*)postString withID:(int)ID
{
    NSURL* url = [NSURL URLWithString:urlString];
    ASIHTTPRequest* request = [ASIHTTPRequest requestWithURL:url];
    [request setCachePolicy:ASIDoNotReadFromCacheCachePolicy];
    [request setDelegate:self];
    [request setShowAccurateProgress:YES];
    [request appendPostData:[postString dataUsingEncoding:NSUTF8StringEncoding]];
    [request addRequestHeader:@"Content-Type" value:@"application/x-www-form-urlencoded"];
    [request setTag:ID];
    [request setRequestMethod:@"POST"];
    [request startAsynchronous];
}

- (void)httpRequest:(NSString*)urlString
         withMethod:(NSString*)method
        withHeaders:(NSString*)headers
       withPostData:(NSString*)postString
             withID:(int)ID
{
    NSURL* url = [NSURL URLWithString:urlString];
    ASIHTTPRequest* request = [ASIHTTPRequest requestWithURL:url];
    [request setCachePolicy:ASIDoNotReadFromCacheCachePolicy];
    [request setDelegate:self];
    [request appendPostData:[postString dataUsingEncoding:NSUTF8StringEncoding]];

    NSArray* lines = [headers componentsSeparatedByString:@"\r\n"];
    for (NSString* line in lines)
    {
        NSArray* parts = [line componentsSeparatedByString:@": "];
        if ([parts count] == 2)
        {
            [request addRequestHeader:[parts objectAtIndex:0] value:[parts objectAtIndex:1]];
        }
    }

    [request setTag:ID];
    [request setRequestMethod:method];
    [request startAsynchronous];
}

- (void)performGameStep
{
    if (engineState == eEngineState_Terminate)
    {
        return;
    }

    if (engineState >= eEngineState_LoadGame)
    {
        g_fFlip = true;
        [[self glView] beginRender:false];
    }

    CGSize frameSize = CGSizeMake(0.0, 0.0);

    if (windowMessage.bIsInMessageMode)
    {
        [self performMessageStep];
    }
    else
    {
        switch (engineState)
        {
        case eEngineState_WaitForFile:
        {
            NSString* pHost = [[NSUserDefaults standardUserDefaults] stringForKey:@"host_ip_address_preference"];
            NSString* pPort = [[NSUserDefaults standardUserDefaults] stringForKey:@"host_port_preference"];
            currentRequest = nil;

            if ([pHost length] != 0 && [pPort length] != 0)
            {
                [downloadPanel setIsVisible:YES];
                [downloadPanel center];
                [downloadPanel update];

                char destPath[1024];
                strcpy(destPath, GetSavePrePend());
                strcat(destPath, "game/GameAssetsMac.zip");
                NSString* destStr = [NSString stringWithUTF8String:destPath];

                NSString* urlStr = [NSString stringWithFormat:@"http://%@:%@/GameAssetsMac.zip", pHost, pPort];
                NSURL* url = [NSURL URLWithString:urlStr];
                ASIHTTPRequest* request = [ASIHTTPRequest requestWithURL:url];

                [downloadPanel mySetLabel:[NSString stringWithFormat:@"%@ port %@", [url host], [url port]]];
                [downloadPanel mySetMessage:@"Connecting..."];

                [request setDownloadDestinationPath:destStr];
                [request setCachePolicy:ASIDoNotReadFromCacheCachePolicy];
                [request setDelegate:self];
                [request setShowAccurateProgress:YES];
                [request setDownloadProgressDelegate:downloadPanel->progress];
                [request startAsynchronous];

                [self enterState:eEngineState_DownloadWait];
                currentRequest = request;
            }
            else
            {
                [[NSUserDefaults standardUserDefaults] setValue:@"127.0.0.1" forKey:@"host_ip_address_preference"];
                [[NSUserDefaults standardUserDefaults] setValue:@"51268" forKey:@"host_port_preference"];
                [[NSUserDefaults standardUserDefaults] synchronize];
                [downloadSettings showContents];
            }
            break;
        }

        case eEngineState_DownloadWait:
        case eEngineState_LoadGame:
            break;

        case eEngineState_DownloadSucceeded:
            [downloadPanel mySetMessage:@"Downloaded: Expanding..."];
            [self enterState:eEngineState_DownloadSucceeded2];
            break;

        case eEngineState_DownloadSucceeded2:
        {
            char gameDir[1024];
            char zipFile[1024];

            strcpy(gameDir, GetSavePrePend());
            strcat(gameDir, "game");

            if (g_pGameName != NULL)
            {
                strcpy(zipFile, g_pGameName);
            }
            else
            {
                strcpy(zipFile, gameDir);
                strcat(zipFile, "/GameAssetsMac.zip");
            }

            NSString* gameDirStr = [NSString stringWithUTF8String:gameDir];
            if (![[NSFileManager defaultManager] fileExistsAtPath:gameDirStr])
            {
                [[NSFileManager defaultManager] createDirectoryAtPath:gameDirStr
                                          withIntermediateDirectories:YES
                                                           attributes:nil
                                                                error:nil];
            }

            NSString* assetsDirStr = [gameDirStr stringByAppendingString:@"/assets"];
            if (![[NSFileManager defaultManager] fileExistsAtPath:assetsDirStr])
            {
                [[NSFileManager defaultManager] createDirectoryAtPath:assetsDirStr
                                          withIntermediateDirectories:YES
                                                           attributes:nil
                                                                error:nil];
            }

            NSLog(@"game name - %s", zipFile);
            NSLog(@"game dir name - %@", gameDirStr);
            NSLog(@"assets dir name - %@", assetsDirStr);

            if (LoadSave::_ExpandCompressedFile(gameDir, zipFile, NULL, 0, 0) <= 0)
            {
                [downloadPanel mySetMessage:@"Error on Expand, will retry..."];
                [self enterState:eEngineState_WaitForFile];
                break;
            }

            NSString* gameIosPath = [assetsDirStr stringByAppendingString:@"/game.ios"];
            if (![[NSFileManager defaultManager] fileExistsAtPath:gameIosPath])
            {
                [downloadPanel mySetMessage:@"Not an iOS package, will retry..."];
                [self enterState:eEngineState_WaitForFile];
                break;
            }

            strcpy(g_requestedExecutableFile, [gameIosPath cStringUsingEncoding:NSUTF8StringEncoding]);
            g_pGameName = (char*)YYStrDup(g_requestedExecutableFile);
            g_InitFilePathBuffer = false;

            NSString* splashPath = [assetsDirStr stringByAppendingString:@"/splash.png"];
            if ([[NSFileManager defaultManager] fileExistsAtPath:splashPath])
            {
                [glView setSplashFile:splashPath];
            }

            [downloadPanel setIsVisible:NO];
            [downloadPanel update];
            [self enterState:eEngineState_StartUp];
            break;
        }

        case eEngineState_DownloadFailed:
            [self enterState:eEngineState_WaitForFile];
            break;

        case eEngineState_StartUp:
        {
            Mac_Startup();

            if ((g_InitialScreenFlags & 0x10000) != 0)
            {
                int splashSize = 0;
                void* pSplash = LoadHobbySplash(splashSize);
                NSData* data = [NSData dataWithBytes:pSplash length:(NSUInteger)splashSize];
                [glView setSplashData:data];
            }

            if ((g_InitialScreenFlags & 0x01) != 0)
            {
                [[self window] setCollectionBehavior:([[self window] collectionBehavior] | NSWindowCollectionBehaviorFullScreenPrimary)];
                [self toggleFullScreen];
                wind_fullscreen = true;
            }
            else if ((g_InitialScreenFlags & 0x80) != 0)
            {
                [[self window] setCollectionBehavior:([[self window] collectionBehavior] | NSWindowCollectionBehaviorFullScreenPrimary)];
            }

            [self enterState:eEngineState_YoYoSplash];
            break;
        }

        case eEngineState_YoYoSplash:
            if ([self beenInStateForSecs:0.2f])
            {
                [[self glView] beginRender:true];
                frameSize = [[[self window] contentView] frame].size;
                [[self glView] endRender:frameSize shouldFlip:false];
                [[self glView] setHidden:NO];
                [self enterState:eEngineState_YoYoSplash1];
            }
            break;

        case eEngineState_YoYoSplash1:
            [[self glView] beginRender:true];
            frameSize = [[[self window] contentView] frame].size;
            [[self glView] endRender:frameSize shouldFlip:false];
            if ([self beenInStateForSecs:0.2f])
            {
                [self enterState:eEngineState_YoYoSplash2];
            }
            break;

        case eEngineState_YoYoSplash2:
            if ([self beenInStateForSecs:3.0f])
            {
                [[self glView] beginRender:false];
                frameSize = [[[self window] contentView] frame].size;
                [[self glView] endRender:frameSize shouldFlip:false];
                [self enterState:eEngineState_InitRunner];
            }
            else
            {
                [[self glView] beginRender:true];
                frameSize = [[[self window] contentView] frame].size;
                [[self glView] endRender:frameSize shouldFlip:false];
            }
            break;

        case eEngineState_InitRunner:
            g_ReStart = false;
            [self enterState:eEngineState_Process];
            [[self glView] beginRender:false];
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClearDepth(1.0);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            frameSize = [[[self window] contentView] frame].size;
            [[self glView] endRender:frameSize shouldFlip:false];
            BeginToEnd();
            [self honourInitialOptions];
            if (!Run_Running)
            {
                Mac_End();
                [self enterState:eEngineState_Terminate];
            }
            break;

        case eEngineState_Process:
        {
            g_fFlip = false;
            bool bRunPauseState = Run_Paused;
            if (singleStep)
            {
                Run_Paused = false;
            }

            [glView updateEvents];
            Mac_Process();

            if (!Run_Running)
            {
                Mac_End();
                if (g_ReStart)
                {
                    [self enterState:eEngineState_InitRunner];
                    g_FirstRun = false;
                }
                else
                {
                    [self enterState:eEngineState_Terminate];
                }
            }

            frameSize = [[[self window] contentView] frame].size;

            if (singleStep)
            {
                singleStep = false;
                Run_Paused = bRunPauseState;
            }
            break;
        }

        case eEngineState_Shutdown:
            Mac_End();
            if (g_ReStart || g_bLaunchedFromPlayer)
            {
                [self enterState:eEngineState_InitRunner];
                g_FirstRun = false;
            }
            else
            {
                bDoGameEngineStep = false;
            }
            break;

        default:
            break;
        }
    }

    if (engineState >= eEngineState_LoadGame && [self glView]->bContextCreated)
    {
        [[self glView] endRender:frameSize shouldFlip:g_fFlip];
    }
}

- (BOOL)windowShouldClose:(id)sender
{
    (void)sender;
    if (g_ReStart || g_bLaunchedFromPlayer)
    {
        Run_Running = false;
        engineState = eEngineState_Shutdown;
        return NO;
    }
    return YES;
}

- (void)windowWillClose:(NSNotification*)_notification
{
    (void)_notification;
    Run_Running = false;
    engineState = eEngineState_Shutdown;
}

- (void)doGameEngine
{
    for (;;)
    {
        NSAutoreleasePool* pool = [[NSAutoreleasePool alloc] init];
        if (bDoGameEngineStep)
        {
            @synchronized(self)
            {
                bDoGameEngineStep = false;
                bExecutingGameStep = true;
            }

            if (![window isMiniaturized])
            {
                [self performGameStep];
            }

            if (engineState == eEngineState_Terminate)
            {
                [[NSApplication sharedApplication] terminate:nil];
            }

            @synchronized(self)
            {
                bExecutingGameStep = false;
            }
        }
        [pool release];
    }
}

- (void)timerFunc:(id)data
{
    (void)data;
    bDoGameEngineStep = false;
    if (![window isMiniaturized])
    {
        [self performGameStep];
    }
    if (engineState == eEngineState_Terminate)
    {
        [[NSApplication sharedApplication] terminate:nil];
    }
}

- (void)setupDisplayLink
{
    mainViewDisplayID = CGMainDisplayID();
    CVReturn err = CVDisplayLinkCreateWithCGDisplay(mainViewDisplayID, &displayLink);
    if (err != kCVReturnSuccess)
    {
        NSLog(@"DisplayLink created with error:%d", err);
        displayLink = NULL;
    }
    else
    {
        CVDisplayLinkSetOutputCallback(displayLink, MyDisplayLinkCallback, self);
    }
}

- (void)enterState:(eEngineState)newState
{
    engineState = newState;
    [dateStateEntered release];
    dateStateEntered = [[NSDate date] retain];
}

- (bool)beenInStateForSecs:(float)secs
{
    double elapsed = -[dateStateEntered timeIntervalSinceNow];
    return ((double)secs <= elapsed);
}

- (NSString*)findGamekMakerFileIn:(NSURL*)path
{
    NSString* filePath = [[path standardizedURL] path];
    if ([[filePath pathExtension] compare:@"app" options:NSCaseInsensitiveSearch] != NSOrderedSame)
    {
        return filePath;
    }

    NSString* baseName = [[filePath lastPathComponent] stringByDeletingPathExtension];
    NSString* relPath = [NSString stringWithFormat:@"/Contents/Resources/%@.g70", baseName];
    return [filePath stringByAppendingPathComponent:relPath];
}

- (void)selectPlaceFolderPanelDidEnd:(NSOpenPanel*)panel returnCode:(int)returnCode contextInfo:(void*)contextInfo
{
    (void)contextInfo;
    [panel orderOut:self];
    if (returnCode == NSFileHandlingPanelOKButton)
    {
        NSURL* url = [[panel URLs] objectAtIndex:0];
        NSString* found = [self findGamekMakerFileIn:url];
        [executableGameFile release];
        executableGameFile = [[NSString stringWithFormat:@"%@", found] retain];
        g_bIsEncryptedFile = false;
        strcpy(g_requestedExecutableFile, [executableGameFile UTF8String]);
        [[self window] setTitle:gameName];
        [self enterState:eEngineState_StartUp];
    }
    else if (returnCode == NSFileHandlingPanelCancelButton)
    {
        [self enterState:eEngineState_Terminate];
    }
    [panel release];
}

- (void)setContentSize
{
    NSSize contentSize;
    contentSize.width  = (CGFloat)g_InitialScreenSizeX;
    contentSize.height = (CGFloat)g_InitialScreenSizeY;

    NSRect visibleFrame = [[NSScreen mainScreen] visibleFrame];
    visibleFrame.size.height -= [window minSize].height;

    if (contentSize.width > visibleFrame.size.width)
    {
        float ratio = (float)(contentSize.width / visibleFrame.size.width);
        contentSize.width = visibleFrame.size.width;
        contentSize.height /= ratio;
    }

    if (contentSize.height > visibleFrame.size.height)
    {
        float ratio = (float)(contentSize.height / visibleFrame.size.height);
        contentSize.height = visibleFrame.size.height;
        contentSize.width /= ratio;
    }

    printf("Setting content size to %f %f\n", contentSize.width, contentSize.height);
    [[self window] setContentSize:contentSize];
}

- (void)hideMouseCursor
{
    if (!g_CursorHidden)
    {
        g_CursorHidden = true;
        [NSCursor hide];
    }
}

- (void)showMouseCursor
{
    if (g_CursorHidden)
    {
        g_CursorHidden = false;
        [NSCursor unhide];
    }
}

- (void)updateRoomSize
{
    CGSize renderSz = CGSizeMake((CGFloat)g_InitialScreenSizeX, (CGFloat)g_InitialScreenSizeY);
    [self setContentSize];

    NSRect winFrame = [[self window] frame];
    winFrame.size.width  = (CGFloat)g_InitialScreenSizeX;
    winFrame.size.height = (CGFloat)g_InitialScreenSizeY;
    (void)winFrame;

    if (g_CursorHidden || gMainWindowCursor == crNone)
    {
        [self hideMouseCursor];
    }
    else
    {
        [self showMouseCursor];
    }

    [glView updateTrackingAreas];

    if ([macRunnerDelegate useOldSchoolFullScreenSwitching])
    {
        if (wind_fullscreen)
        {
            [[self view] enterFullScreenMode:[[self window] screen] withOptions:nil];
            [[glView window] makeFirstResponder:glView];

            NSRect scrFrame = [[NSScreen mainScreen] frame];
            [glView setFrame:scrFrame];
            [glView setBounds:scrFrame];
            [[self window] setContentSize:scrFrame.size];
        }
        else
        {
            NSLog(@"Not updating glView as not fullscreen (2)");
        }
    }
    else
    {
        if (([[NSApplication sharedApplication] currentSystemPresentationOptions] & NSApplicationPresentationFullScreen) != 0)
        {
            NSRect scrFrame = [[NSScreen mainScreen] frame];
            NSLog(@"updateRoomSize setting new style glView frame to width %d height %d",
                  (int)scrFrame.size.width,
                  (int)scrFrame.size.height);
            [glView setFrame:scrFrame];
            [[self window] setFrame:scrFrame display:NO];
            [[self window] setStyleMask:([[self window] styleMask] | NSFullScreenWindowMask)];
        }
        else
        {
            NSLog(@"Not updating glView as not fullscreen (1)");
        }
    }

    [[self glView] setRenderSize:renderSz];
}

- (void)mouseEntered:(NSEvent*)evt
{
    (void)evt;
    if (g_CursorHidden || gMainWindowCursor == crNone)
    {
        [self hideMouseCursor];
    }
    else
    {
        [self showMouseCursor];
    }
}

- (void)mouseExited:(NSEvent*)evt
{
    (void)evt;
    [self showMouseCursor];
}

- (void)mainWindowResized:(NSNotification*)notification
{
    (void)notification;
    if (bWindowResizable)
    {
        NSRect frame = [[[self window] contentView] frame];
        NSLog(@"window width = %f, window height = %f", frame.size.width, frame.size.height);
        if (frame.size.width > 0.0 && frame.size.height > 0.0)
        {
            float w = (float)frame.size.width;
            float h = (float)frame.size.height;
            [glView setFrame:NSMakeRect(0.0, 0.0, (CGFloat)w, (CGFloat)h)];
        }
    }
}

- (NSSize)windowWillResize:(NSWindow*)_window toSize:(NSSize)newSize
{
    float titleH  = (float)([_window frame].size.height - [[_window contentView] frame].size.height);
    float borderW = (float)([_window frame].size.width  - [[_window contentView] frame].size.width);

    if (PassedInitialSetup && (g_InitialScreenFlags & 0x40) == 0)
    {
        return [_window frame].size;
    }

    NSSize result = newSize;
    result.width = fmax((double)(float)((float)g_WindowMinWidth + borderW), result.width);
    if (g_WindowMaxWidth > 0)
    {
        result.width = fmin(result.width, (double)(float)((float)g_WindowMaxWidth + borderW));
    }

    result.height = fmax((double)(float)((float)g_WindowMinHeight + titleH), result.height);
    if (g_WindowMaxHeight > 0)
    {
        result.height = fmin(result.height, (double)(float)((float)g_WindowMaxHeight + titleH));
    }

    return result;
}

- (BOOL)windowShouldZoom:(NSWindow*)_window toFrame:(NSRect)newFrame
{
    (void)_window;
    (void)newFrame;
    return ((g_InitialScreenFlags & 0x40) != 0) ? YES : NO;
}

- (IBAction)showAboutWindow:(id)sender
{
    (void)sender;
    if (DisplayedGameName != nil)
    {
        NSImage* icon = [NSImage imageNamed:@"Icon.icns"];
        NSAttributedString* credits = [[[NSAttributedString alloc] initWithString:@""] autorelease];
        NSString* copyright = (DisplayedCopyright != nil)
            ? DisplayedCopyright
            : @"Copyright 2013, YoYo Games Ltd. All rights reserved.";
        NSString* verStr = [NSString stringWithFormat:@"%d.%d.%d",
                            g_MajorVersion, g_MinorVersion, g_BuildVersion];

        NSDictionary* opts = [NSDictionary dictionaryWithObjectsAndKeys:
            DisplayedGameName, @"ApplicationName",
            verStr,            @"Version",
            verStr,            @"ApplicationVersion",
            icon,              @"ApplicationIcon",
            copyright,         @"Copyright",
            credits,           @"Credits",
            nil];

        [[NSApplication sharedApplication] orderFrontStandardAboutPanelWithOptions:opts];
    }
    else
    {
        [[NSApplication sharedApplication] orderFrontStandardAboutPanel:nil];
    }
}

- (void)mainWindowIsClosing:(id)sender
{
    (void)sender;
    [[NSApplication sharedApplication] terminate:nil];
}

- (void)honourInitialOptions
{
}

- (IBAction)debugWindowOpen:(id)sender
{
    [[self debugWindow] makeKeyAndOrderFront:sender];
}

- (IBAction)debugWindowOKClicked:(id)sender
{
    (void)sender;
    [[self debugWindow] close];
}

- (IBAction)debugWindowRun:(id)sender
{
    (void)sender;
    Run_Paused = false;
}

- (IBAction)debugWindowPause:(id)sender
{
    (void)sender;
    if (!windowMessage.bIsInMessageMode)
    {
        Run_Paused = true;
    }
}

- (IBAction)debugWindowSingleStep:(id)sender
{
    (void)sender;
    if (!windowMessage.bIsInMessageMode)
    {
        Run_Paused = true;
        singleStep = true;
    }
}

- (IBAction)debugWindowSingleStop:(id)sender
{
    (void)sender;
    [self enterState:eEngineState_Terminate];
}

- (void)errorWindowWillClose:(NSNotification*)notification
{
    (void)notification;
    [[NSApplication sharedApplication] stopModal];
}

- (void)errorWindowOpenWithMessage:(NSString*)msg
{
    NSAttributedString* attrStr = [[[NSAttributedString alloc] initWithString:msg] autorelease];
    [[[self errorWindowTextField] textStorage] setAttributedString:attrStr];
    [[self errorWindow] setLevel:NSScreenSaverWindowLevel];

    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(errorWindowWillClose:)
                                                 name:NSWindowWillCloseNotification
                                               object:errorWindow];

    [[NSApplication sharedApplication] runModalForWindow:errorWindow];
}

- (IBAction)errorWindowOKClicked:(id)sender
{
    (void)sender;
    if (g_idDialog >= 0)
    {
        InputQuery::SetResult(g_idDialog, 1, strdup("OK"));
        g_idDialog = -1;
    }
    [[self errorWindow] orderOut:[self errorWindow]];
    [[NSApplication sharedApplication] stopModal];
}

- (void)beginFrameHighScore
{
    [self beginFrame];
}

- (void)endFrameHighScore
{
    [self endFrame];
}

- (void)processHighScoreChars
{
    char* pInput = (char*)_IO_InputString;
    for (int i = 28; i < 128; ++i)
    {
        if (g_mac_keysDownEdge[i])
        {
            g_mac_keysDownEdge[i] = false;
            int len = (int)strlen(pInput);
            if (i == 46)
            {
                if (len > 0)
                {
                    pInput[len - 1] = '\0';
                }
            }
            else if (len < 1024)
            {
                char ch[2];
                ch[0] = (char)i;
                ch[1] = '\0';
                strcat(pInput, ch);
            }
        }
    }
}

- (void)enterMessageWindowMode:(eMessageWindowMode)mode
{
    windowMessage.messageMode      = mode;
    windowMessage.bIsInMessageMode = true;
    Run_Paused                     = true;
}

- (void)exitMessageWindowMode
{
    windowMessage.bIsInMessageMode = false;
    Run_Paused                     = false;
}

- (int)showMessageWindow
{
    [self enterMessageWindowMode:eMessageMode_Message];
    while (windowMessage.bIsInMessageMode)
    {
        [NSThread sleepForTimeInterval:0.05f];
        [self performMessageStep];
    }
    return 0;
}

- (void)showGetStringWindow
{
    [self enterMessageWindowMode:eMessageMode_GetString];
    while (windowMessage.bIsInMessageMode)
    {
        [NSThread sleepForTimeInterval:0.05f];
        [self performMessageStep];
    }
    NSLog(@"Exiting message loop");
}

- (void)releaseOldMessageData
{
    [windowMessage.message release];
    windowMessage.message = @"";

    [windowMessage.getStringText release];
    windowMessage.getStringText = @"";

    [windowMessage.button[0].text release];
    windowMessage.button[0].text = @"";

    [windowMessage.button[1].text release];
    windowMessage.button[1].text = @"";

    [windowMessage.button[2].text release];
    windowMessage.button[2].text = @"";
}

- (int)Message_ShowMessage:(NSString*)msg but1:(NSString*)but1 but2:(NSString*)but2 but3:(NSString*)but3
{
    [self releaseOldMessageData];
    windowMessage.message        = [msg retain];
    windowMessage.button[0].text = [but1 retain];
    windowMessage.button[1].text = [but2 retain];
    windowMessage.button[2].text = [but3 retain];
    return [self showMessageWindow];
}

- (NSString*)Message_GetString:(NSString*)msg def:(NSString*)def
{
    [self releaseOldMessageData];
    windowMessage.message        = [msg retain];
    windowMessage.button[0].text = @"Ok";
    windowMessage.getStringText  = [def retain];
    [self showGetStringWindow];
    return @"some text";
}

- (void)Message_SetBackground:(CBackground*)backgroundImage
{
    windowMessage.backgroundTexture = backgroundImage;
}

- (void)Message_SetButtonSprite:(CSprite*)spr
{
    windowMessage.buttonSprite = spr;
}

- (CGRect)getMesageWindowRect
{
    CGSize rs = [[self glView] renderSize];
    float w = (float)(rs.width * 0.5);
    float h = (float)(rs.height * 0.5);
    float x = (windowMessage.positionX != 0) ? (float)windowMessage.positionX : (w - w * 0.5f);
    float y = (windowMessage.positionY != 0) ? (float)windowMessage.positionY : (h - h * 0.5f);

    if (windowMessage.width != 0)
    {
        w = (float)windowMessage.width;
    }
    if (windowMessage.height != 0)
    {
        h = (float)windowMessage.height;
    }

    return CGRectMake((CGFloat)x, (CGFloat)y, (CGFloat)w, (CGFloat)h);
}

- (void)messageRenderBackground:(CGRect)rect
{
    if (windowMessage.backgroundTexture != NULL)
    {
        CBackground* pBg = (CBackground*)windowMessage.backgroundTexture;
        int tex = (int)pBg->GetTexture();
        GR_Texture_Draw_Stretched(
            tex,
            (float)rect.origin.x,
            (float)rect.origin.y,
            (float)rect.size.width,
            (float)rect.size.height,
            (TColor)-1,
            1.0f);
    }
    else
    {
        GR_Draw_Set_Color4(128, 128, 128, 1.0f);
        YYGML_draw_rectangle(
            (float)rect.origin.x,
            (float)rect.origin.y,
            (float)(rect.origin.x + rect.size.width),
            (float)(rect.origin.y + rect.size.height),
            false);
    }
}

- (bool)messageRenderButton:(int)nButton at:(CGRect)rect
{
    bool bOver = CGRectContainsPoint(rect, CGPointMake((CGFloat)g_MouseX, (CGFloat)g_MouseY));
    bool bClicked = (g_DoMouseButton[0] == 0) && bOver && windowMessage.button[nButton].bMouseWasDownOver;

    if (windowMessage.buttonSprite != NULL)
    {
        CSprite* pSpr = (CSprite*)windowMessage.buttonSprite;
        int subimg = 0;
        if (bOver)
        {
            subimg = (g_DoMouseButton[0] != 0) ? 2 : 1;
        }
        if (subimg >= pSpr->GetCount())
        {
            subimg = 0;
        }
        int tex = (int)pSpr->GetTexture(subimg);
        GR_Texture_Draw_Stretched(
            tex,
            (float)rect.origin.x,
            (float)rect.origin.y,
            (float)rect.size.width,
            (float)rect.size.height,
            (TColor)-1,
            1.0f);
    }
    else
    {
        if (bOver)
        {
            if (g_DoMouseButton[0] != 0)
            {
                GR_Draw_Set_Color4(192, 192, 192, 1.0f);
            }
            else
            {
                GR_Draw_Set_Color4(192, 192, 255, 1.0f);
            }
        }
        else
        {
            GR_Draw_Set_Color4(64, 64, 64, 1.0f);
        }

        float x1 = (float)rect.origin.x;
        float y1 = (float)rect.origin.y;
        float x2 = (float)(rect.origin.x + rect.size.width);
        float y2 = (float)(rect.origin.y + rect.size.height);

        YYGML_draw_rectangle(x1, y1, x2, y2, false);
        GR_Draw_Set_Color4(0, 0, 0, 1.0f);
        YYGML_draw_rectangle(x1, y1, x2, y2, true);
    }

    char buf[128];
    [windowMessage.button[nButton].text getCString:buf maxLength:100 encoding:NSUTF8StringEncoding];

    float tx = (float)(rect.origin.x + rect.size.width * 0.5 - (double)(GR_Text_Width(buf, 10, (int)rect.size.width) / 2));
    float ty = (float)rect.origin.y;
    GR_Text_Draw(tx, ty, buf, 10, (int)rect.size.width);

    windowMessage.button[nButton].bMouseWasDownOver = (g_DoMouseButton[0] != 0);
    return bClicked;
}

- (void)messageRenderMessage:(CGRect)rect
{
    char buf[300];
    [windowMessage.message getCString:buf maxLength:250 encoding:NSUTF8StringEncoding];

    GR_Draw_Set_Color4(0, 0, 0, 1.0f);
    float tx = (float)(rect.origin.x + rect.size.width * 0.5 - (double)(GR_Text_Width(buf, 20, (int)rect.size.width) / 2));
    float ty = (float)rect.origin.y;
    GR_Text_Draw(tx, ty, buf, 20, (int)rect.size.width);
}

- (int)messageGetButtonWidth:(int)nButtons inWidth:(int)messageWidth withSpacing:(int)buttonSpacing
{
    if (windowMessage.buttonSprite != NULL)
    {
        return ((CSprite*)windowMessage.buttonSprite)->GetWidth();
    }
    return (messageWidth - buttonSpacing * (nButtons + 1)) / nButtons;
}

- (int)messageGetInterButtonDist:(int)nButtons inWidth:(int)messageWidth
{
    if (nButtons == 1)
    {
        return messageWidth / 4;
    }
    return messageWidth / (nButtons + 1);
}

- (int)messageGetButtonCentreX:(int)nButton nButtons:(int)nButtons inWidth:(int)messageWidth
{
    if (windowMessage.messageMode == eMessageMode_GetString)
    {
        return (3 * messageWidth) / 4;
    }

    int start = 0;
    int step  = 0;
    if (nButtons == 3)
    {
        start = messageWidth / 4;
        step  = start;
    }
    else if (nButtons == 2)
    {
        start = messageWidth / 3;
        step  = start;
    }
    else if (nButtons == 1)
    {
        start = messageWidth / 2;
        step  = 0;
    }

    return start + nButton * step;
}

- (int)messageGetButtonHeight
{
    if (windowMessage.buttonSprite != NULL)
    {
        return ((CSprite*)windowMessage.buttonSprite)->GetHeight();
    }
    return 20;
}

- (bool)messageRenderButtons:(CGRect)pos
{
    int btnIndices[3] = { -1, -1, -1 };
    int count = 0;

    if ([windowMessage.button[0].text length] != 0)
    {
        btnIndices[count++] = 0;
    }
    if ([windowMessage.button[1].text length] != 0)
    {
        btnIndices[count++] = 1;
    }
    if ([windowMessage.button[2].text length] != 0)
    {
        btnIndices[count++] = 2;
    }

    int nButtons = (count != 0) ? count : 1;
    int spacing = [self messageGetInterButtonDist:nButtons inWidth:(int)pos.size.width];
    int btnW    = [self messageGetButtonWidth:nButtons inWidth:(int)pos.size.width withSpacing:spacing];
    int btnH    = [self messageGetButtonHeight];

    bool bHit = false;
    double btnY = pos.origin.y + pos.size.height - (double)btnH - 20.0;
    for (int i = 0; i < nButtons; ++i)
    {
        int cx = [self messageGetButtonCentreX:i nButtons:nButtons inWidth:(int)pos.size.width];
        double btnX = pos.origin.x + (double)cx - (double)(btnW / 2);
        CGRect btnRect = CGRectMake((CGFloat)btnX, (CGFloat)btnY, (CGFloat)btnW, (CGFloat)btnH);
        if ([self messageRenderButton:btnIndices[i] at:btnRect])
        {
            bHit = true;
        }
    }

    return bHit;
}

- (void)messageRenderGetString:(CGRect)windowPos
{
    static int nFrame = 0;

    if (windowMessage.messageMode == eMessageMode_GetString)
    {
        float x = (float)(windowPos.origin.x + 40.0);
        float y = (float)(windowPos.origin.y + windowPos.size.height * 0.5 - 10.0);
        float w = (float)(windowPos.size.width - 80.0);

        GR_Draw_Set_Color4(192, 192, 192, 1.0f);
        YYGML_draw_rectangle(x, y, x + w, y + 20.0f, false);

        char buf[300];
        [windowMessage.getStringText getCString:buf maxLength:250 encoding:NSUTF8StringEncoding];

        int textW = GR_Text_Width(buf, 20, (int)((double)w - 20.0));
        GR_Draw_Set_Color4(0, 0, 0, 1.0f);
        double textX = (double)x + 10.0;
        GR_Text_Draw((float)textX, y, buf, 20, (int)((double)w - 20.0));

        ++nFrame;
        GR_Draw_Set_Color4(0, 0, 0, 1.0f);
        if ((nFrame % 3) == 0)
        {
            float cursorX = (float)(textX + (double)textW);
            YYGML_draw_rectangle(cursorX, y + 2.0f, cursorX + 2.0f, y + 18.0f, false);
        }
    }
}

- (bool)messageUpdateGetStringChars
{
    if (windowMessage.messageMode != eMessageMode_GetString)
    {
        return false;
    }

    if (g_mac_keysDownEdge[46])
    {
        NSUInteger len = [windowMessage.getStringText length];
        if ((int)len > 0)
        {
            NSString* sub = [windowMessage.getStringText substringToIndex:(NSUInteger)((int)len - 1)];
            [windowMessage.getStringText release];
            windowMessage.getStringText = [sub retain];
        }
    }

    for (int ch = 'A'; ch <= 'Z'; ++ch)
    {
        if (g_mac_keysDownEdge[ch])
        {
            NSString* appended = [windowMessage.getStringText stringByAppendingFormat:@"%c", ch];
            [windowMessage.getStringText release];
            windowMessage.getStringText = [appended retain];
        }
    }

    for (int ch = '0'; ch <= '9'; ++ch)
    {
        if (g_mac_keysDownEdge[ch])
        {
            NSString* appended = [windowMessage.getStringText stringByAppendingFormat:@"%c", ch];
            [windowMessage.getStringText release];
            windowMessage.getStringText = [appended retain];
        }
    }

    if (g_mac_keysDownEdge[' '])
    {
        NSString* appended = [windowMessage.getStringText stringByAppendingFormat:@"%c", ' '];
        [windowMessage.getStringText release];
        windowMessage.getStringText = [appended retain];
    }

    return g_mac_keysDownEdge[13];
}

- (void)updateRenderMessageWindow
{
    if (windowMessage.bIsInMessageMode)
    {
        CGRect rect = [self getMesageWindowRect];
        [self messageRenderBackground:rect];

        CGRect msgRect = CGRectInset(rect, 30.0, 50.0);
        [self messageRenderMessage:msgRect];

        bool bDoneChars = false;
        if (windowMessage.messageMode == eMessageMode_GetString)
        {
            [self messageRenderGetString:rect];
            bDoneChars = [self messageUpdateGetStringChars];
        }

        bool bDoneBtn = [self messageRenderButtons:rect];
        if (bDoneChars || bDoneBtn)
        {
            [self exitMessageWindowMode];
            [[self glView] clearKeys];
        }
    }
}

- (void)updateMousePos
{
    NSPoint pt = [window mouseLocationOutsideOfEventStream];
    [glView updateMousePos:NSPointToCGPoint(pt)];
}

@end

// ============================================================================
// C++ Wrapper Functions Forwarding to Mac_RunnerAppDelegate
// ============================================================================

void httpGet(const char* _url, int _id)
{
    NSString* urlStr = [NSString stringWithCString:_url encoding:NSUTF8StringEncoding];
    [macRunnerDelegate httpGet:urlStr withID:_id];
}

void httpPost(const char* _url, const char* _postString, int _id)
{
    NSString* urlStr  = [NSString stringWithCString:_url encoding:NSUTF8StringEncoding];
    NSString* postStr = [NSString stringWithCString:_postString encoding:NSUTF8StringEncoding];
    [macRunnerDelegate httpPost:urlStr withPostString:postStr withID:_id];
}

void httpRequest(const char* _url, const char* _method, const char* _headers, const char* _body, int _id)
{
    NSString* urlStr    = [NSString stringWithCString:_url encoding:NSUTF8StringEncoding];
    NSString* methodStr = [NSString stringWithCString:_method encoding:NSUTF8StringEncoding];
    NSString* headerStr = (_headers != NULL) ? [NSString stringWithCString:_headers encoding:NSUTF8StringEncoding] : nil;
    NSString* bodyStr   = (_body != NULL)    ? [NSString stringWithCString:_body encoding:NSUTF8StringEncoding]    : nil;
    [macRunnerDelegate httpRequest:urlStr withMethod:methodStr withHeaders:headerStr withPostData:bodyStr withID:_id];
}

void beginFrameHighScore()
{
    [macRunnerDelegate beginFrameHighScore];
}

void endFrameHighScore()
{
    [macRunnerDelegate endFrameHighScore];
}

void processHighScoreChars()
{
    [macRunnerDelegate processHighScoreChars];
}

int Message_ShowMessage(String msg, String but1, String but2, String but3)
{
    if (!Run_Running)
    {
        NSLog(@"Messages are disabled whilst game is quitting on Mac (%s)", msg);
        return 0;
    }

    NSString* sMsg  = [NSString stringWithCString:msg  encoding:NSUTF8StringEncoding];
    NSString* sBut1 = [NSString stringWithCString:but1 encoding:NSUTF8StringEncoding];
    NSString* sBut2 = [NSString stringWithCString:but2 encoding:NSUTF8StringEncoding];
    NSString* sBut3 = [NSString stringWithCString:but3 encoding:NSUTF8StringEncoding];
    return [macRunnerDelegate Message_ShowMessage:sMsg but1:sBut1 but2:sBut2 but3:sBut3];
}

void Message_GetString(String msg, String def, String result)
{
    NSString* sMsg = [NSString stringWithCString:msg encoding:NSUTF8StringEncoding];
    NSString* sDef = [NSString stringWithCString:def encoding:NSUTF8StringEncoding];
    NSString* res  = [macRunnerDelegate Message_GetString:sMsg def:sDef];
    strcpy((char*)result, [res UTF8String]);
}

void Message_SetBackground(CBackground* backgroundImage)
{
    [macRunnerDelegate Message_SetBackground:backgroundImage];
}

void Message_SetButtonSprite(CSprite* buttonSprite)
{
    [macRunnerDelegate Message_SetButtonSprite:buttonSprite];
}
