#ifndef __MAC_RUNNER_APPDELEGATE_H__
#define __MAC_RUNNER_APPDELEGATE_H__

// ============================================================================
// Mac_Runner/Mac_RunnerAppDelegate.h
// Primary Cocoa application delegate, game loop state machine, window &
// fullscreen management, HTTP bridge, and legacy modal message renderer.
// ============================================================================

#include <stdbool.h>

#ifdef __OBJC__
#import <Cocoa/Cocoa.h>
#import <CoreVideo/CoreVideo.h>

@class MessageView;
@class QuestionView;
@class DownloadView;
@class DownloadSettings;
@class ASIHTTPRequest;
@class LoginPanel;
@class YYGLView;
@class WebView;
#endif // __OBJC__

#ifdef __cplusplus
#include "Platform/common.h"
class CBackground;
class CSprite;
#else
typedef struct CBackground CBackground;
typedef struct CSprite CSprite;
#endif

typedef enum
{
    eEngineState_WaitForFile        = 0,
    eEngineState_DownloadWait       = 1,
    eEngineState_DownloadSucceeded  = 2,
    eEngineState_DownloadSucceeded2 = 3,
    eEngineState_DownloadFailed     = 4,
    eEngineState_StartUp            = 5,
    eEngineState_YoYoSplash         = 6,
    eEngineState_YoYoSplash1        = 7,
    eEngineState_YoYoSplash2        = 8,
    eEngineState_InitRunner         = 9,
    eEngineState_LoadGame           = 10,
    eEngineState_Process            = 11,
    eEngineState_Shutdown           = 12,
    eEngineState_Terminate          = 13
} eEngineState;

typedef enum
{
    eMessageMode_Message   = 0,
    eMessageMode_GetString = 1
} eMessageWindowMode;

#ifdef __OBJC__
struct _windowMessage
{
    bool               bIsInMessageMode;
    eMessageWindowMode messageMode;
    int                positionX;
    int                positionY;
    int                width;
    int                height;
    void*              backgroundTexture;
    NSString*          message;
    NSString*          getStringText;
    void*              buttonSprite;
    struct _button
    {
        bool      bMouseWasDownOver;
        NSString* text;
    } button[3];
    int                nButtonHit;
};

@interface Mac_RunnerAppDelegate : NSObject <NSApplicationDelegate>
{
@public
    NSOperationQueue*          operationQueue;
    eEngineState               engineState;
    NSDate*                    dateStateEntered;
    IBOutlet NSWindow*         window;
    IBOutlet NSView*           view;
    IBOutlet NSMenuItem*       viewMenu;
    IBOutlet MessageView*      messagePanel;
    IBOutlet QuestionView*     questionPanel;
    IBOutlet DownloadView*     downloadPanel;
    IBOutlet DownloadSettings* downloadSettings;
    ASIHTTPRequest*            currentRequest;
    IBOutlet LoginPanel*       loginPanel;
    IBOutlet YYGLView*         glView;
    NSTimer*                   timer;
    IBOutlet NSWindow*         debugWindow;
    IBOutlet NSMenuItem*       oldSchoolFullScreenMenuItem;
    IBOutlet NSMenuItem*       fullScreenMenuItem;
    bool                       singleStep;
    IBOutlet NSWindow*         errorWindow;
    IBOutlet NSTextView*       errorWindowTextField;
    IBOutlet NSMenu*           mainMenu;
    IBOutlet NSMenuItem*       mainMenuItem;
    IBOutlet NSMenu*           gameMenu;
    IBOutlet NSMenuItem*       aboutMenuItem;
    IBOutlet NSMenuItem*       hideMenuItem;
    IBOutlet NSMenuItem*       quitMenuItem;
    NSString*                  executableGameFile;
    struct _windowMessage      windowMessage;
    bool                       bDoGameEngineStep;
    bool                       bExecutingGameStep;
    IBOutlet WebView*          webView;
    bool                       bHaveInternet;
    bool                       bWindowResizable;
    CVDisplayLinkRef           displayLink;
    CGDirectDisplayID          mainViewDisplayID;
}

@property (assign) IBOutlet NSWindow*         window;
@property (assign) IBOutlet NSView*           view;
@property (assign) IBOutlet NSMenuItem*       viewMenu;
@property (assign) IBOutlet NSWindow*         debugWindow;
@property (assign) IBOutlet NSMenuItem*       fullScreenMenuItem;
@property (assign) IBOutlet NSWindow*         errorWindow;
@property (assign) IBOutlet NSTextView*       errorWindowTextField;
@property (assign) IBOutlet QuestionView*     questionPanel;
@property (assign) IBOutlet LoginPanel*       loginPanel;
@property (assign) IBOutlet MessageView*      messagePanel;
@property (assign) IBOutlet DownloadView*     downloadPanel;
@property (assign) IBOutlet DownloadSettings* downloadSettings;
@property (assign) IBOutlet YYGLView*         glView;
@property (assign) NSTimer*                   timer;
@property (assign) IBOutlet NSMenu*           mainMenu;
@property (assign) IBOutlet NSMenuItem*       mainMenuItem;
@property (assign) IBOutlet NSMenu*           gameMenu;
@property (assign) IBOutlet NSMenuItem*       aboutMenuItem;
@property (assign) IBOutlet NSMenuItem*       hideMenuItem;
@property (assign) IBOutlet NSMenuItem*       quitMenuItem;
@property (assign) IBOutlet WebView*          webView;

- (void)propagateCopyright:(char*)argCopyright;
- (void)propagateGameName:(char*)arggameName;
- (NSSize)window:(NSWindow*)window willUseFullScreenContentSize:(NSSize)proposedSize;
- (NSApplicationPresentationOptions)window:(NSWindow*)window willUseFullScreenPresentationOptions:(NSApplicationPresentationOptions)proposedOptions;
- (bool)useOldSchoolFullScreenSwitching;

- (void)applicationDidFinishLaunching:(NSNotification*)aNotification;
- (void)windowChangedScreen:(NSNotification*)inNotification;
- (void)applicationWillTerminate:(NSNotification*)notification;
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)theApplication;
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)theApplication;

- (void)setWindowOptions;
- (void)safeToggleFullScreen;
- (void)toggleFullScreen;
- (void)startGame;
- (IBAction)oldSchoolToggleFullScreen:(id)sender;
- (void)toggleFullScreen:(id)sender;

- (void)windowWillExitFullScreen:(NSNotification*)notification;
- (void)windowDidExitFullScreen:(NSNotification*)notification;
- (void)applicationWillBecomeActive:(NSNotification*)notification;
- (void)applicationWillResignActive:(NSNotification*)notification;
- (void)windowWillMiniaturize:(NSNotification*)notification;
- (void)windowDidResignKey:(NSNotification*)notification;
- (void)windowDidBecomeKey:(NSNotification*)notification;
- (void)windowDidBecomeMain:(NSNotification*)notification;
- (void)windowDidEnterFullScreen:(NSNotification*)notification;
- (void)windowWillEnterFullScreen:(NSNotification*)notification;
- (void)makeFullScreen:(id)pId;

- (void)beginFrame;
- (void)endFrame;
- (void)performMessageStep;

- (void)requestFinished:(ASIHTTPRequest*)request;
- (void)requestFailed:(ASIHTTPRequest*)request;
- (void)restartDownload;
- (void)request:(ASIHTTPRequest*)request didReceiveBytes:(long long)bytes;
- (void)httpGet:(NSString*)urlString withID:(int)ID;
- (void)httpPost:(NSString*)urlString withPostString:(NSString*)postString withID:(int)ID;
- (void)httpRequest:(NSString*)urlString withMethod:(NSString*)method withHeaders:(NSString*)headers withPostData:(NSString*)postString withID:(int)ID;

- (void)performGameStep;
- (BOOL)windowShouldClose:(id)sender;
- (void)windowWillClose:(NSNotification*)_notification;
- (void)doGameEngine;
- (void)timerFunc:(id)data;
- (void)setupDisplayLink;
- (void)enterState:(eEngineState)newState;
- (bool)beenInStateForSecs:(float)secs;
- (NSString*)findGamekMakerFileIn:(NSURL*)path;
- (void)selectPlaceFolderPanelDidEnd:(NSOpenPanel*)panel returnCode:(int)returnCode contextInfo:(void*)contextInfo;

- (void)setContentSize;
- (void)hideMouseCursor;
- (void)showMouseCursor;
- (void)updateRoomSize;
- (void)mouseEntered:(NSEvent*)evt;
- (void)mouseExited:(NSEvent*)evt;
- (void)mainWindowResized:(NSNotification*)notification;
- (NSSize)windowWillResize:(NSWindow*)_window toSize:(NSSize)newSize;
- (BOOL)windowShouldZoom:(NSWindow*)_window toFrame:(NSRect)newFrame;
- (IBAction)showAboutWindow:(id)sender;
- (void)mainWindowIsClosing:(id)sender;
- (void)honourInitialOptions;

- (IBAction)debugWindowOpen:(id)sender;
- (IBAction)debugWindowOKClicked:(id)sender;
- (IBAction)debugWindowRun:(id)sender;
- (IBAction)debugWindowPause:(id)sender;
- (IBAction)debugWindowSingleStep:(id)sender;
- (IBAction)debugWindowSingleStop:(id)sender;

- (void)errorWindowWillClose:(NSNotification*)notification;
- (void)errorWindowOpenWithMessage:(NSString*)msg;
- (IBAction)errorWindowOKClicked:(id)sender;

- (void)beginFrameHighScore;
- (void)endFrameHighScore;
- (void)processHighScoreChars;

- (void)enterMessageWindowMode:(eMessageWindowMode)mode;
- (void)exitMessageWindowMode;
- (int)showMessageWindow;
- (void)showGetStringWindow;
- (void)releaseOldMessageData;
- (int)Message_ShowMessage:(NSString*)msg but1:(NSString*)but1 but2:(NSString*)but2 but3:(NSString*)but3;
- (NSString*)Message_GetString:(NSString*)msg def:(NSString*)def;
- (void)Message_SetBackground:(CBackground*)backgroundImage;
- (void)Message_SetButtonSprite:(CSprite*)spr;

- (CGRect)getMesageWindowRect;
- (void)messageRenderBackground:(CGRect)rect;
- (bool)messageRenderButton:(int)nButton at:(CGRect)rect;
- (void)messageRenderMessage:(CGRect)rect;
- (int)messageGetButtonWidth:(int)nButtons inWidth:(int)messageWidth withSpacing:(int)buttonSpacing;
- (int)messageGetInterButtonDist:(int)nButtons inWidth:(int)messageWidth;
- (int)messageGetButtonCentreX:(int)nButton nButtons:(int)nButtons inWidth:(int)messageWidth;
- (int)messageGetButtonHeight;
- (bool)messageRenderButtons:(CGRect)pos;
- (void)messageRenderGetString:(CGRect)windowPos;
- (bool)messageUpdateGetStringChars;
- (void)updateRenderMessageWindow;
- (void)updateMousePos;

@end

extern Mac_RunnerAppDelegate* macRunnerDelegate;
#endif // __OBJC__

extern double g_backingScaleFactor;
extern bool   g_PackageBuild;
extern bool   g_bIsEncryptedFile;
extern bool   g_NeedsResizeAfterFullScreen;

#ifdef __cplusplus
void   WaitForVBlank(int _vblankstowait);
void   GetFullPathName(const char* _pszFilename, char* _pDest, int _sizeof);
String GetCurrentDir();
void   httpGet(const char* _url, int _id);
void   httpPost(const char* _url, const char* _postString, int _id);
void   httpRequest(const char* _url, const char* _method, const char* _headers, const char* _body, int _id);
void   beginFrameHighScore();
void   endFrameHighScore();
void   processHighScoreChars();
int    Message_ShowMessage(String msg, String but1, String but2, String but3);
void   Message_GetString(String msg, String def, String result);
void   Message_SetBackground(CBackground* backgroundImage);
void   Message_SetButtonSprite(CSprite* buttonSprite);
#endif // __cplusplus

#endif // __MAC_RUNNER_APPDELEGATE_H__
