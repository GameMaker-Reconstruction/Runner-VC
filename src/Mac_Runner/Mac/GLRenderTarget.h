#ifndef __GLRENDERTARGET_H__
#define __GLRENDERTARGET_H__

// ============================================================================
// Mac_Runner/Mac/GLRenderTarget.h
// Cocoa OpenGL offscreen FBO render target wrapper.
// ============================================================================

#include <stdbool.h>
#import <Cocoa/Cocoa.h>
#import <OpenGL/gl.h>
#import <OpenGL/glext.h>

@interface GLRenderTarget : NSObject
{
    CGSize size;
    GLuint textureName;
    GLuint depthTextureName;
    GLuint renderBuffer;
    bool   bOk;
}

@property (readonly) bool   isOk;
@property (readonly) GLuint textureName;
@property (readonly) GLuint depthTextureName;
@property (readonly) GLuint renderBuffer;
@property (readonly) float  width;
@property (readonly) float  height;
@property (readonly) float  aspectWbyH;

- (id)initWithCGSize:(CGSize)inSize;
- (void)dealloc;
- (bool)create;
- (void)bindRenderTarget;
- (void)unbindRenderTarget;
- (void)bindTexture;
- (void)unbindTexture;
- (float)width;
- (float)height;
- (float)aspectWbyH;
- (void)saveToPNGNamed:(NSString *)name;

@end

#endif // __GLRENDERTARGET_H__
