#ifndef __YYOPENGLUTILITY_H__
#define __YYOPENGLUTILITY_H__

// ============================================================================
// Mac_Runner/Mac/YYOpenGLUtility.h
// Cocoa OpenGL texture loading, splash rendering, image resizing, and PVRTC
// texture upload helpers.
// ============================================================================

#include <stdbool.h>
#import <Cocoa/Cocoa.h>
#import "YYGLView.h"

@interface YYOpenGLUtility : NSObject

+ (bool)loadTextureData:(char *)data width:(int)width height:(int)height bpp:(int)bpp into:(tTexture *)texture;
+ (bool)loadTextureImage:(NSImage *)image into:(tTexture *)texture;
+ (bool)loadTextureData:(NSData *)data into:(tTexture *)texture;
+ (bool)loadTextureFile:(NSString *)filename into:(tTexture *)texture;
+ (void)renderFullScreenProportional:(tTexture *)texture inView:(NSView *)view;
+ (void)renderFullScreen:(tTexture *)texture inView:(NSView *)view;
+ (NSImage *)image:(NSImage *)image resizeTo:(NSSize)size;
+ (void)renderImage:(int)texID toRect:(NSRect)rect;

@end

#ifdef __cplusplus
void GLUploadPVRTTexture(int _width, int _height, const void* _pData);
#endif

#endif // __YYOPENGLUTILITY_H__
