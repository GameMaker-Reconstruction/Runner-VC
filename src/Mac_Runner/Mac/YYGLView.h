#ifndef __YYGLVIEW_H__
#define __YYGLVIEW_H__

// ============================================================================
// Mac_Runner/Mac/YYGLView.h
// Cocoa OpenGL view (YYGLView), splash texture descriptor (tTexture), and
// C/C++ bridge functions for key, context, window, and VBlank control.
// ============================================================================

#include <stdbool.h>
#import <Cocoa/Cocoa.h>
#import "GLRenderTarget.h"

#ifndef _TTEXTURE_DEFINED
#define _TTEXTURE_DEFINED
typedef struct _tTexture
{
    int          width;
    int          height;
    unsigned int tid;
} tTexture;
#endif

@interface YYGLView : NSView
{
@public
    NSOpenGLContext *oglContext;
    bool             bNewMouseDown;
    bool             bTrackWindowSize;
    bool             bRequiresClear;
    bool             bContextCreated;
    CGRect           renderArea;
    CGSize           renderSize;
    GLRenderTarget  *primaryRenderTarget;
    tTexture         splash;
}

@property (assign) CGSize renderSize;
@property (assign) bool   bTrackWindowSize;

- (id)initWithFrame:(NSRect)frame;
- (void)initOpenGL;
- (void)updateTrackingAreas;
- (id)initWithCoder:(NSCoder *)coder;
- (void)mouseEntered:(NSEvent *)theEvent;
- (void)mouseExited:(NSEvent *)theEvent;
- (void)prepareGL:(NSRect)frame;
- (void)setSplashData:(NSData *)data;
- (void)setSplashFile:(NSString *)filename;
- (void)setWaitForVBlank:(bool)wait;
- (void)lockFocus;
- (BOOL)isOpaque;
- (void)drawRect:(NSRect)dirtyRect;
- (void)beginRender:(bool)drawSplash;
- (void)endRender:(CGSize)size shouldFlip:(bool)shouldFlip;
- (void)reshape;
- (BOOL)acceptsFirstResponder;
- (BOOL)becomeFirstResponder;
- (BOOL)resignFirstResponder;
- (void)updateMousePos:(CGPoint)point;
- (void)setMousePos:(NSEvent *)theEvent;
- (void)mouseMoved:(NSEvent *)theEvent;
- (void)rightMouseDown:(NSEvent *)theEvent;
- (void)rightMouseDragged:(NSEvent *)theEvent;
- (void)rightMouseUp:(NSEvent *)theEvent;
- (void)mouseDown:(NSEvent *)theEvent;
- (void)mouseDragged:(NSEvent *)theEvent;
- (void)mouseUp:(NSEvent *)theEvent;
- (void)scrollWheel:(NSEvent *)theEvent;
- (void)createSimpleKeyLookUps:(int *)keys;
- (void)createVKeyLookUps:(int *)keys;
- (int)getVirtualKeyEquivalent:(char)key;
- (void)appendToIOString:(int)ch;
- (void)flagsChanged:(NSEvent *)theEvent;
- (void)keyDown:(NSEvent *)theEvent;
- (void)keyUp:(NSEvent *)theEvent;
- (void)updateMouseEvents;
- (void)updateKeyEvents;
- (void)updateEvents;
- (void)clearKeys;
- (CGSize)renderSize;
- (void)setRenderSize:(CGSize)size;
- (CGRect)getTrackingFillRect;
- (void *)getContext;
- (void)fakeKeyDown:(int)key;
- (void)fakeKeyUp:(int)key;

@end

#ifdef __cplusplus
extern "C" {
#endif

void  FakeKeyDown(int _key);
void  FakeKeyUp(int _key);
void  setWaitForVBlank(bool _wait);
void *GetWindow(void);
void *GetOglContext(void);

#ifdef __cplusplus
}

void clearkey(int _key);
#endif

#endif // __YYGLVIEW_H__
