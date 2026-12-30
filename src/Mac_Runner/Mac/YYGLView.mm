// ============================================================================
// Mac_Runner/Mac/YYGLView.mm
// Cocoa OpenGL view implementation: NSOpenGLContext setup, Retina backing
// resolution handling, render framing, mouse/keyboard/modifier event capture,
// virtual keycode translation, and C/C++ bridge helpers (MRC).
// ============================================================================

#import "YYGLView.h"
#import "YYOpenGLUtility.h"

#include <string.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>

#include "Platform/common.h"
#include "Files/IO/IO_InputEvents.h"

// ============================================================================
// App Delegate Forward Declaration & Informal Selector Interface
// ============================================================================

@class Mac_RunnerAppDelegate;

@interface NSObject (YYMacRunnerDelegateBridge)
- (void)mouseEntered:(NSEvent *)theEvent;
- (void)mouseExited:(NSEvent *)theEvent;
- (NSWindow *)window;
- (NSView *)view;
- (YYGLView *)glView;
@end

// ============================================================================
// External Engine & Platform Dependencies
// ============================================================================

extern Mac_RunnerAppDelegate *macRunnerDelegate;

extern int    g_WindowWidth;
extern int    g_WindowHeight;
extern int    g_ClientWidth;
extern int    g_ClientHeight;
extern int    g_DeviceWidth;
extern int    g_DeviceHeight;
extern int    g_DisplayWidth;
extern int    g_DisplayHeight;
extern int    g_WindowClientX;
extern int    g_WindowClientY;
extern double g_backingScaleFactor;

extern bool   g_CommandLineProcessed;
extern bool   g_ForceSleepTiming;
extern int    g_SyncInterval;

extern int    g_MouseX;
extern int    g_MouseY;
extern int    g_DoMouseButton[10];
extern bool   g_MouseWheelUp;
extern bool   g_MouseWheelDown;
extern int    g_IO_String_Curr;

extern void   ProcessCommandLine(char* _pCmdLine);
extern void   MacAppSteamInit(const char* _pAppId);
extern void   WaitForVBlank(int _interval);
extern bool   pushRenderBufferStack();
extern void   popRenderBufferStack();
extern void   bindFBO(int _fbo, int _width, int _height);
extern size_t yywcslen(const yywchar* _pStr);

extern "C" int cIO_Keymap_Get(int nKey);

// ============================================================================
// File-Scope Globals Owned by YYGLView.mm
// ============================================================================

GLuint  g_defaultFramebuffer   = (GLuint)-1;

bool    g_mac_keysDown[256]     = { false };
bool    g_mac_keysDownEdge[256] = { false };
bool    g_mac_keysUpEdge[256]   = { false };
int     g_mac_curkey            = 0;
int     g_mac_lastkey           = 0;
int     g_mac_lastchar          = 0;
yywchar g_mac_IO_String[1025]   = { 0 };

// ============================================================================
// YYGLView Implementation
// ============================================================================

@implementation YYGLView

@synthesize bTrackWindowSize;

- (id)initWithFrame:(NSRect)frame
{
    self = [super initWithFrame:frame];
    if (self != nil)
    {
        [self setRenderSize:frame.size];
        g_WindowWidth  = (int)frame.size.width;
        g_ClientWidth  = (int)frame.size.width;
        g_WindowHeight = (int)frame.size.height;
        g_ClientHeight = (int)frame.size.height;
        bRequiresClear = true;

        NSTrackingArea *trackingArea = [[NSTrackingArea alloc]
            initWithRect:[self visibleRect]
                 options:(NSTrackingMouseEnteredAndExited |
                          NSTrackingMouseMoved |
                          NSTrackingActiveInKeyWindow |
                          NSTrackingInVisibleRect)
                   owner:self
                userInfo:nil];
        [self addTrackingArea:trackingArea];

        bContextCreated = false;
        [self initOpenGL];
    }
    return self;
}

- (void)initOpenGL
{
    if (self != nil)
    {
        [self prepareGL:[self frame]];
        [[self window] setBackgroundColor:[NSColor blackColor]];

        NSRect frame = [self frame];
        [self setRenderSize:frame.size];
        bContextCreated = true;

        g_WindowWidth  = (int)frame.size.width;
        g_ClientWidth  = (int)frame.size.width;
        g_WindowHeight = (int)frame.size.height;
        g_ClientHeight = (int)frame.size.height;

        [[self window] setIsVisible:YES];
        [oglContext setView:self];

        [YYOpenGLUtility renderFullScreen:&splash inView:self];
        glFinish();
    }
}

- (void)updateTrackingAreas
{
    NSArray *areas = [self trackingAreas];
    for (NSTrackingArea *area in areas)
    {
        [self removeTrackingArea:area];
        [area release];
    }

    NSTrackingArea *trackingArea = [[NSTrackingArea alloc]
        initWithRect:[self visibleRect]
             options:(NSTrackingMouseEnteredAndExited |
                      NSTrackingMouseMoved |
                      NSTrackingActiveInKeyWindow |
                      NSTrackingInVisibleRect)
               owner:self
            userInfo:nil];
    [self addTrackingArea:trackingArea];
}

- (id)initWithCoder:(NSCoder *)coder
{
    self = [super initWithCoder:coder];
    if (self != nil)
    {
        NSRect frame = [self frame];
        [self prepareGL:frame];
        [self setRenderSize:frame.size];
        bRequiresClear = true;
    }
    return self;
}

- (void)mouseEntered:(NSEvent *)theEvent
{
    [(id)macRunnerDelegate mouseEntered:theEvent];
}

- (void)mouseExited:(NSEvent *)theEvent
{
    [(id)macRunnerDelegate mouseExited:theEvent];
}

- (void)prepareGL:(NSRect)frame
{
    (void)frame;

    if (!g_CommandLineProcessed)
    {
        NSArray *args = [[NSProcessInfo processInfo] arguments];
        NSMutableArray *quotedArgs = [[NSMutableArray alloc] init];
        for (NSString *arg in args)
        {
            [quotedArgs addObject:[NSString stringWithFormat:@"\"%@\" ", arg]];
        }
        NSString *cmdLine = [quotedArgs componentsJoinedByString:@" "];
        NSLog(@"Command Line = %@", cmdLine);
        ProcessCommandLine((char *)[cmdLine UTF8String]);
        [quotedArgs release];
        g_CommandLineProcessed = true;
    }

    NSString *steamId = [[[NSBundle mainBundle] infoDictionary] objectForKey:@"YYMacSteamId"];
    if (steamId != nil)
    {
        MacAppSteamInit([steamId UTF8String]);
    }

    if ([[[NSBundle mainBundle] infoDictionary] objectForKey:@"YYMacUseRetina"] != nil)
    {
        if ([self respondsToSelector:@selector(setWantsBestResolutionOpenGLSurface:)])
        {
            [self setWantsBestResolutionOpenGLSurface:YES];
        }
    }

    NSOpenGLPixelFormatAttribute attrs[] = {
        NSOpenGLPFANoRecovery,
        (NSOpenGLPixelFormatAttribute)80,
        NSOpenGLPFAAccelerated,
        NSOpenGLPFADoubleBuffer,
        NSOpenGLPFAColorSize, 24,
        NSOpenGLPFAAlphaSize, 8,
        0
    };

    NSOpenGLPixelFormat *pixelFormat = [[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];
    oglContext = [[NSOpenGLContext alloc] initWithFormat:pixelFormat shareContext:nil];
    [pixelFormat release];
    [oglContext makeCurrentContext];

    [YYOpenGLUtility loadTextureFile:@"splash.png" into:&splash];
    bRequiresClear = true;
    [self display];
}

- (void)setSplashData:(NSData *)data
{
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &splash.tid);
    [YYOpenGLUtility loadTextureData:data into:&splash];
}

- (void)setSplashFile:(NSString *)filename
{
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &splash.tid);
    [YYOpenGLUtility loadTextureFile:filename into:&splash];
}

- (void)setWaitForVBlank:(bool)wait
{
    GLint swapInt = wait ? 1 : 0;
    [oglContext setValues:&swapInt forParameter:NSOpenGLCPSwapInterval];
}

- (void)lockFocus
{
    [super lockFocus];
    if ([oglContext view] != self)
    {
        [oglContext setView:self];
    }
    [oglContext makeCurrentContext];
}

- (BOOL)isOpaque
{
    return YES;
}

- (void)drawRect:(NSRect)dirtyRect
{
    (void)dirtyRect;
    [oglContext makeCurrentContext];
    [oglContext update];
}

- (void)beginRender:(bool)drawSplash
{
    if (oglContext == nil)
    {
        return;
    }

    [oglContext makeCurrentContext];
    [oglContext update];

    if ([self respondsToSelector:@selector(convertRectToBacking:)])
    {
        NSRect backing = [self convertRectToBacking:[self bounds]];
        g_ClientWidth  = (int)backing.size.width;
        g_DeviceWidth  = (int)backing.size.width;
        g_ClientHeight = (int)backing.size.height;
        g_DeviceHeight = (int)backing.size.height;
    }
    else
    {
        NSRect bounds = [self bounds];
        g_ClientWidth  = (int)bounds.size.width;
        g_DeviceWidth  = (int)bounds.size.width;
        g_ClientHeight = (int)bounds.size.height;
        g_DeviceHeight = (int)bounds.size.height;
    }

    if (oglContext != nil)
    {
        pushRenderBufferStack();
        [primaryRenderTarget bindRenderTarget];

        glViewport(0, 0, g_DeviceWidth, g_DeviceHeight);
        glScissor(0, 0, g_DeviceWidth, g_DeviceHeight);
        glDepthMask(GL_TRUE);
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClearDepth(1.0);

        GLboolean colorMask[4];
        glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        if (bRequiresClear)
        {
            bRequiresClear = false;
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }

        if (drawSplash)
        {
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            [YYOpenGLUtility renderFullScreenProportional:&splash inView:self];
        }

        glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
        glEnable(GL_SCISSOR_TEST);
        glEnable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }
}

- (void)endRender:(CGSize)size shouldFlip:(bool)shouldFlip
{
    (void)size;

    if (oglContext == nil)
    {
        return;
    }

    popRenderBufferStack();
    bindFBO(0, -1, -1);
    glDrawBuffer(GL_BACK);

    if (shouldFlip)
    {
        GLboolean colorMask[4];
        glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        NSRect rect;
        if ([self respondsToSelector:@selector(convertRectToBacking:)])
        {
            rect = [self convertRectToBacking:[self bounds]];
        }
        else
        {
            rect = [self bounds];
        }

        GLsizei w = (GLsizei)rect.size.width;
        GLsizei h = (GLsizei)rect.size.height;
        glViewport(0, 0, w, h);
        glScissor(0, 0, w, h);
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClearDepth(1.0);
        glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
    }

    glFinish();
    if (!g_ForceSleepTiming)
    {
        WaitForVBlank(g_SyncInterval);
    }
    [oglContext flushBuffer];
}

- (void)reshape
{
    bRequiresClear = true;
}

- (BOOL)acceptsFirstResponder
{
    return YES;
}

- (BOOL)becomeFirstResponder
{
    return YES;
}

- (BOOL)resignFirstResponder
{
    return YES;
}

- (void)updateMousePos:(CGPoint)point
{
    NSPoint local = [self convertPoint:NSPointFromCGPoint(point) fromView:self];
    NSRect bounds = [self bounds];
    float flippedY = (float)(bounds.size.height - local.y);

    [[(id)macRunnerDelegate view] isInFullScreenMode];

    g_MouseX = (int)((double)g_DeviceWidth * local.x / bounds.size.width);
    g_MouseY = (int)((double)((float)g_DeviceHeight * flippedY) / bounds.size.height);
    g_WindowClientX = 0;
    g_WindowClientY = 0;
}

- (void)setMousePos:(NSEvent *)theEvent
{
    NSPoint pt = [theEvent locationInWindow];
    [self updateMousePos:NSPointToCGPoint(pt)];
}

- (void)mouseMoved:(NSEvent *)theEvent
{
    [self setMousePos:theEvent];
}

- (void)rightMouseDown:(NSEvent *)theEvent
{
    [self setMousePos:theEvent];
    g_DoMouseButton[0] |= 2;
    bNewMouseDown = true;
}

- (void)rightMouseDragged:(NSEvent *)theEvent
{
    [self setMousePos:theEvent];
    g_DoMouseButton[0] |= 2;
}

- (void)rightMouseUp:(NSEvent *)theEvent
{
    [self setMousePos:theEvent];
    g_DoMouseButton[0] &= ~2;
    bNewMouseDown = false;
}

- (void)mouseDown:(NSEvent *)theEvent
{
    if (([theEvent modifierFlags] & NSControlKeyMask) != 0)
    {
        [self rightMouseDown:theEvent];
    }
    else
    {
        [self setMousePos:theEvent];
        g_DoMouseButton[0] |= 1;
        bNewMouseDown = true;
    }
}

- (void)mouseDragged:(NSEvent *)theEvent
{
    [self setMousePos:theEvent];
    g_DoMouseButton[0] |= 1;
}

- (void)mouseUp:(NSEvent *)theEvent
{
    if (([theEvent modifierFlags] & NSControlKeyMask) != 0)
    {
        [self rightMouseUp:theEvent];
    }
    else
    {
        [self setMousePos:theEvent];
        g_DoMouseButton[0] &= ~1;
        bNewMouseDown = false;
    }
}

- (void)scrollWheel:(NSEvent *)theEvent
{
    if ([theEvent deltaY] > 0.0)
    {
        g_MouseWheelUp = true;
    }
    else if ([theEvent deltaY] < 0.0)
    {
        g_MouseWheelDown = true;
    }
}

- (void)createSimpleKeyLookUps:(int *)keys
{
    for (int i = 0; i < 256; ++i)
    {
        keys[i] = i;
    }
    for (int i = '0'; i <= '9'; ++i)
    {
        keys[i] = i;
    }
    for (int i = 'a'; i <= 'z'; ++i)
    {
        keys[i] = i - 'a' + 'A';
    }
    for (int i = 'A'; i <= 'Z'; ++i)
    {
        keys[i] = i;
    }
    keys[' '] = ' ';
}

- (void)createVKeyLookUps:(int *)keys
{
    static const int equiv[88][2] = {
        { 29,  48 }, { 18,  49 }, { 19,  50 }, { 20,  51 }, { 21,  52 },
        { 23,  53 }, { 22,  54 }, { 26,  55 }, { 28,  56 }, { 25,  57 },
        {  0,  65 }, {  1,  83 }, {  2,  68 }, {  3,  70 }, {  4,  72 },
        {  5,  71 }, {  6,  90 }, {  7,  88 }, {  8,  67 }, {  9,  86 },
        { 11,  66 }, { 12,  81 }, { 13,  87 }, { 14,  69 }, { 15,  82 },
        { 16,  89 }, { 17,  84 }, { 27, 109 }, { 30, 221 }, { 31,  79 },
        { 32,  85 }, { 33, 219 }, { 34,  73 }, { 35,  80 }, { 37,  76 },
        { 38,  74 }, { 39, 222 }, { 40,  75 }, { 41, 186 }, { 42, 220 },
        { 43, 188 }, { 44, 191 }, { 45,  78 }, { 46,  77 }, { 47, 190 },
        { 65, 110 }, { 67, 106 }, { 69, 107 }, { 75, 111 }, { 78, 109 },
        { 82,  96 }, { 83,  97 }, { 84,  98 }, { 85,  99 }, { 86, 100 },
        { 87, 101 }, { 88, 102 }, { 89, 103 }, { 91, 104 }, { 92, 105 },
        { 121, 34 }, { 116, 33 }, { 51,  46 }, { 76,  13 }, { 115, 36 },
        { 119, 35 }, { 114, 45 }, { 49,  32 }, { 126, 38 }, { 124, 39 },
        { 123, 37 }, { 125, 40 }, { 53,  27 }, { 51,   8 }, { 48,   9 },
        { 36,  13 }, { 122, 112 }, { 120, 113 }, { 99, 114 }, { 118, 115 },
        { 96, 116 }, { 97, 117 }, { 98, 118 }, { 100, 119 }, { 101, 120 },
        { 109, 121 }, { 103, 128 }, { 111, 129 }
    };

    [self createSimpleKeyLookUps:keys];
    for (int i = 0; i < 88; ++i)
    {
        keys[equiv[i][0]] = equiv[i][1];
    }
}

- (int)getVirtualKeyEquivalent:(char)key
{
    static bool bCreateKeyEquivs = false;
    static int VKeys[256];

    if (!bCreateKeyEquivs)
    {
        bCreateKeyEquivs = true;
        [self createVKeyLookUps:VKeys];
    }
    return VKeys[(unsigned char)key];
}

- (void)appendToIOString:(int)ch
{
    if (ch >= 32 && ch <= 255)
    {
        g_mac_lastchar = ch;
        if (g_IO_String_Curr > 1022)
        {
            yywchar lastCh = g_mac_IO_String[1023];
            memset(g_mac_IO_String, 0, sizeof(g_mac_IO_String));
            g_IO_String_Curr = 1;
            g_mac_IO_String[0] = lastCh;
        }

        if ((ch == 127 || ch == 40) && yywcslen(g_mac_IO_String) != 0)
        {
            if (g_IO_String_Curr > 0)
            {
                --g_IO_String_Curr;
            }
        }
        else if ((ch & 0xE0) > 0x1F)
        {
            g_mac_IO_String[g_IO_String_Curr++] = (yywchar)ch;
        }

        g_mac_IO_String[g_IO_String_Curr] = 0;
    }
    else
    {
        g_mac_lastchar = 0;
    }
}

- (void)flagsChanged:(NSEvent *)theEvent
{
    @synchronized(self)
    {
        NSUInteger flags = [theEvent modifierFlags];
        unsigned short keyCode = [theEvent keyCode];

        // Shift (VK_SHIFT = 16, VK_LSHIFT = 160, VK_RSHIFT = 161)
        if ((flags & NSShiftKeyMask) != 0)
        {
            g_mac_lastkey = 16;
            g_mac_curkey  = 16;
            if (!g_mac_keysDown[16])
                g_mac_keysDownEdge[16] = true;
            g_mac_keysDown[16] = true;

            if (keyCode == 56)
            {
                g_mac_lastkey = 160;
                g_mac_curkey  = 160;
                if (!g_mac_keysDown[160])
                    g_mac_keysDownEdge[160] = true;
                g_mac_keysDown[160] = true;
            }
            else if (keyCode == 60)
            {
                g_mac_lastkey = 161;
                g_mac_curkey  = 161;
                if (!g_mac_keysDown[161])
                    g_mac_keysDownEdge[161] = true;
                g_mac_keysDown[161] = true;
            }
        }
        else
        {
            if (g_mac_keysDown[16])
                g_mac_keysUpEdge[16] = true;
            g_mac_keysDown[16] = false;
            if (g_mac_curkey == 16)
                g_mac_curkey = 0;

            if (keyCode == 56)
            {
                if (g_mac_keysDown[160])
                    g_mac_keysUpEdge[160] = true;
                g_mac_keysDown[160] = false;
                if (g_mac_curkey == 160)
                    g_mac_curkey = 0;
            }
            else if (keyCode == 60)
            {
                if (g_mac_keysDown[161])
                    g_mac_keysUpEdge[161] = true;
                g_mac_keysDown[161] = false;
                if (g_mac_curkey == 161)
                    g_mac_curkey = 0;
            }
        }

        // Control (VK_CONTROL = 17, VK_LCONTROL = 162, VK_RCONTROL = 163)
        if ((flags & NSControlKeyMask) != 0)
        {
            g_mac_lastkey = 17;
            g_mac_curkey  = 17;
            if (!g_mac_keysDown[17])
                g_mac_keysDownEdge[17] = true;
            g_mac_keysDown[17] = true;

            if (keyCode == 62)
            {
                g_mac_lastkey = 163;
                g_mac_curkey  = 163;
                if (!g_mac_keysDown[163])
                    g_mac_keysDownEdge[163] = true;
                g_mac_keysDown[163] = true;
            }
            else if (keyCode == 59)
            {
                g_mac_lastkey = 162;
                g_mac_curkey  = 162;
                if (!g_mac_keysDown[162])
                    g_mac_keysDownEdge[162] = true;
                g_mac_keysDown[162] = true;
            }
        }
        else
        {
            if (g_mac_keysDown[17])
                g_mac_keysUpEdge[17] = true;
            g_mac_keysDown[17] = false;
            if (g_mac_curkey == 17)
                g_mac_curkey = 0;

            if (keyCode == 62)
            {
                if (g_mac_keysDown[163])
                    g_mac_keysUpEdge[163] = true;
                g_mac_keysDown[163] = false;
                if (g_mac_curkey == 163)
                    g_mac_curkey = 0;
            }
            else if (keyCode == 59)
            {
                if (g_mac_keysDown[162])
                    g_mac_keysUpEdge[162] = true;
                g_mac_keysDown[162] = false;
                if (g_mac_curkey == 162)
                    g_mac_curkey = 0;
            }
        }

        // Option / Alt (VK_MENU = 18, VK_LMENU = 164, VK_RMENU = 165)
        if ((flags & NSAlternateKeyMask) != 0)
        {
            g_mac_lastkey = 18;
            g_mac_curkey  = 18;
            if (!g_mac_keysDown[18])
                g_mac_keysDownEdge[18] = true;
            g_mac_keysDown[18] = true;

            if (keyCode == 58)
            {
                g_mac_lastkey = 164;
                g_mac_curkey  = 164;
                if (!g_mac_keysDown[164])
                    g_mac_keysDownEdge[164] = true;
                g_mac_keysDown[164] = true;
            }
            else if (keyCode == 61)
            {
                g_mac_lastkey = 165;
                g_mac_curkey  = 165;
                if (!g_mac_keysDown[165])
                    g_mac_keysDownEdge[165] = true;
                g_mac_keysDown[165] = true;
            }
        }
        else
        {
            if (g_mac_keysDown[18])
                g_mac_keysUpEdge[18] = true;
            g_mac_keysDown[18] = false;
            if (g_mac_curkey == 18)
                g_mac_curkey = 0;

            if (keyCode == 58)
            {
                if (g_mac_keysDown[164])
                    g_mac_keysUpEdge[164] = true;
                g_mac_keysDown[164] = false;
                if (g_mac_curkey == 164)
                    g_mac_curkey = 0;
            }
            else if (keyCode == 61)
            {
                if (g_mac_keysDown[165])
                    g_mac_keysUpEdge[165] = true;
                g_mac_keysDown[165] = false;
                if (g_mac_curkey == 165)
                    g_mac_curkey = 0;
            }
        }

        // Command (VK_LWIN = 91, VK_RWIN = 92)
        if ((flags & NSCommandKeyMask) != 0)
        {
            if (keyCode == 54)
            {
                g_mac_lastkey = 91;
                g_mac_curkey  = 91;
                if (!g_mac_keysDown[91])
                    g_mac_keysDownEdge[91] = true;
                g_mac_keysDown[91] = true;
            }
            else if (keyCode == 55)
            {
                g_mac_lastkey = 92;
                g_mac_curkey  = 92;
                if (!g_mac_keysDown[92])
                    g_mac_keysDownEdge[92] = true;
                g_mac_keysDown[92] = true;
            }
        }
        else
        {
            if (keyCode == 54)
            {
                if (g_mac_keysDown[91])
                    g_mac_keysUpEdge[91] = true;
                g_mac_keysDown[91] = false;
                if (g_mac_curkey == 91)
                    g_mac_curkey = 0;
            }
            else if (keyCode == 55)
            {
                if (g_mac_keysDown[92])
                    g_mac_keysUpEdge[92] = true;
                g_mac_keysDown[92] = false;
                if (g_mac_curkey == 92)
                    g_mac_curkey = 0;
            }
        }
    }
}

- (void)keyDown:(NSEvent *)theEvent
{
    @synchronized(self)
    {
        NSString *chars = [theEvent characters];
        char keyCode = (char)[theEvent keyCode];

        for (NSUInteger i = 0; i < [chars length]; ++i)
        {
            unichar ch = [chars characterAtIndex:i];
            int vk = [self getVirtualKeyEquivalent:keyCode];
            g_mac_lastkey = cIO_Keymap_Get(vk);
            g_mac_curkey  = g_mac_lastkey;

            if (!g_mac_keysDown[g_mac_lastkey])
            {
                [self appendToIOString:(int)ch];
                g_mac_keysDownEdge[g_mac_lastkey] = true;
            }
            g_mac_keysDown[g_mac_lastkey] = true;
        }
    }
}

- (void)keyUp:(NSEvent *)theEvent
{
    @synchronized(self)
    {
        NSString *chars = [theEvent characters];
        char keyCode = (char)[theEvent keyCode];

        for (NSUInteger i = 0; i < [chars length]; ++i)
        {
            int vk = [self getVirtualKeyEquivalent:keyCode];
            int mapped = cIO_Keymap_Get(vk);
            g_mac_keysUpEdge[mapped] = true;
            g_mac_keysDown[mapped]   = false;
            if (g_mac_curkey == mapped)
            {
                g_mac_curkey = 0;
            }
        }
    }
}

- (void)updateMouseEvents
{
    if (g_DoMouseButton[0] != 0)
    {
        g_InputEvents[0].Flags = (int)(0x80000002u | (bNewMouseDown ? 1u : 0u));
    }
    else
    {
        g_InputEvents[0].Flags = 0;
    }
    g_InputEvents[0].x = g_MouseX;
    g_InputEvents[0].y = g_MouseY;
    bNewMouseDown = false;
}

- (void)updateKeyEvents
{
}

- (void)updateEvents
{
    @synchronized(self)
    {
        [self updateMouseEvents];
        [self updateKeyEvents];
    }
}

- (void)clearKeys
{
    memset(g_mac_keysDown, 0, sizeof(g_mac_keysDown));
    memset(g_mac_keysDownEdge, 0, sizeof(g_mac_keysDownEdge));
    memset(g_mac_keysUpEdge, 0, sizeof(g_mac_keysUpEdge));
}

- (CGSize)renderSize
{
    return renderSize;
}

- (void)setRenderSize:(CGSize)size
{
    if (oglContext == nil)
    {
        NSLog(@"Nil context detected ");
        return;
    }

    if (size.width != renderSize.width || size.height != renderSize.height)
    {
        bRequiresClear = true;
        [oglContext makeCurrentContext];
        [primaryRenderTarget release];

        renderSize = size;
        CGSize scaledSize;
        scaledSize.width  = size.width  * g_backingScaleFactor;
        scaledSize.height = size.height * g_backingScaleFactor;

        if ([self respondsToSelector:@selector(convertRectToBacking:)])
        {
            NSRect backing = [self convertRectToBacking:[self bounds]];
            g_ClientWidth  = (int)backing.size.width;
            g_DeviceWidth  = (int)backing.size.width;
            g_ClientHeight = (int)backing.size.height;
            g_DeviceHeight = (int)backing.size.height;
        }
        else
        {
            g_DeviceWidth  = (int)scaledSize.width;
            g_ClientWidth  = (int)scaledSize.width;
            g_DeviceHeight = (int)scaledSize.height;
            g_ClientHeight = (int)scaledSize.height;
        }

        NSRect screenFrame = [[NSScreen mainScreen] frame];
        g_DisplayWidth  = (int)screenFrame.size.width;
        g_DisplayHeight = (int)screenFrame.size.height;

        NSLog(@"!!!!########  rendersize=(%f,%f) - displayWidthHeight(%d,%d)",
              scaledSize.width, scaledSize.height, g_DeviceWidth, g_DeviceHeight);

        primaryRenderTarget = [[GLRenderTarget alloc] initWithCGSize:scaledSize];
    }
}

- (CGRect)getTrackingFillRect
{
    NSRect bounds = [self bounds];
    if (bTrackWindowSize)
    {
        return CGRectMake(0.0, 0.0, bounds.size.width, bounds.size.height);
    }

    float viewAspect = (float)(bounds.size.width / bounds.size.height);
    float rtAspect   = [primaryRenderTarget aspectWbyH];

    if (viewAspect > rtAspect)
    {
        float h = (float)bounds.size.height;
        float w = rtAspect * h;
        float x = (float)((bounds.size.width - w) * 0.5);
        return CGRectMake(x, 0.0, w, h);
    }
    else
    {
        float w = (float)bounds.size.width;
        float h = w / rtAspect;
        float y = (float)((bounds.size.height - h) * 0.5);
        return CGRectMake(0.0, y, w, h);
    }
}

- (void *)getContext
{
    return (void *)oglContext;
}

- (void)fakeKeyDown:(int)key
{
    int mapped = cIO_Keymap_Get(key);
    g_mac_lastkey = mapped;
    g_mac_curkey  = mapped;
    if (!g_mac_keysDown[mapped])
    {
        g_mac_keysDownEdge[mapped] = true;
    }
    g_mac_keysDown[mapped] = true;
}

- (void)fakeKeyUp:(int)key
{
    int mapped = cIO_Keymap_Get(key);
    g_mac_keysUpEdge[mapped] = true;
    g_mac_keysDown[mapped]   = false;
}

@end

// ============================================================================
// C / C++ Bridge Functions
// ============================================================================

void clearkey(int _key)
{
    if (g_mac_keysDown[_key])
    {
        g_mac_keysUpEdge[_key] = true;
    }
    g_mac_keysDown[_key] = false;
    if (g_mac_curkey == _key)
    {
        g_mac_curkey = 0;
    }
}

extern "C" void FakeKeyDown(int _key)
{
    [[(id)macRunnerDelegate glView] fakeKeyDown:_key];
}

extern "C" void FakeKeyUp(int _key)
{
    [[(id)macRunnerDelegate glView] fakeKeyUp:_key];
}

extern "C" void setWaitForVBlank(bool _wait)
{
    [[(id)macRunnerDelegate glView] setWaitForVBlank:_wait];
}

extern "C" void *GetWindow(void)
{
    return (void *)[(id)macRunnerDelegate window];
}

extern "C" void *GetOglContext(void)
{
    return [[(id)macRunnerDelegate glView] getContext];
}
