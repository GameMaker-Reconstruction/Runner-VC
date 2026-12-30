// ============================================================================
// Mac_Runner/Mac/GLRenderTarget.mm
// Cocoa OpenGL offscreen FBO render target implementation (MRC).
// ============================================================================

#import "GLRenderTarget.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GL_DEPTH_STENCIL_ATTACHMENT
#define GL_DEPTH_STENCIL_ATTACHMENT 0x821A
#endif
#ifndef GL_DEPTH24_STENCIL8_EXT
#define GL_DEPTH24_STENCIL8_EXT     0x88F0
#endif

extern void bindFBO(int _fbo, int _width, int _height);

@implementation GLRenderTarget

@synthesize isOk = bOk;
@synthesize textureName;
@synthesize depthTextureName;
@synthesize renderBuffer;

- (id)initWithCGSize:(CGSize)inSize
{
    self = [self init];
    if (self != nil)
    {
        size = inSize;
        [self create];
    }
    return self;
}

- (void)dealloc
{
    glDeleteFramebuffersEXT(1, &renderBuffer);
    glDeleteTextures(1, &textureName);
    bOk = false;
    [super dealloc];
}

- (bool)create
{
    glGenTextures(1, &textureName);
    glBindTexture(GL_TEXTURE_2D, textureName);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (GLfloat)GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (GLfloat)GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (GLfloat)GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (GLfloat)GL_LINEAR);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        (GLsizei)size.width,
        (GLsizei)size.height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        NULL);

    glGenRenderbuffersEXT(1, &depthTextureName);
    glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, depthTextureName);
    glRenderbufferStorageEXT(
        GL_RENDERBUFFER_EXT,
        GL_DEPTH24_STENCIL8_EXT,
        (GLsizei)size.width,
        (GLsizei)size.height);

    glGenFramebuffers(1, &renderBuffer);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, renderBuffer);
    glFramebufferTexture2DEXT(
        GL_FRAMEBUFFER_EXT,
        GL_COLOR_ATTACHMENT0_EXT,
        GL_TEXTURE_2D,
        textureName,
        0);

    GLenum status = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT);
    bOk = (status == GL_FRAMEBUFFER_COMPLETE_EXT);
    if (!bOk)
    {
        printf("Frame buffer error prior to depth generation 0x%04x (%d)\n", status, status);
    }

    glFramebufferRenderbufferEXT(
        GL_FRAMEBUFFER_EXT,
        GL_DEPTH_STENCIL_ATTACHMENT,
        GL_RENDERBUFFER_EXT,
        depthTextureName);

    status = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT);
    bOk = (status == GL_FRAMEBUFFER_COMPLETE_EXT);
    if (!bOk)
    {
        printf("Ooops frame buffer Kaput 0x%04x (%d)\n", status, status);
    }

    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
    return bOk;
}

- (void)bindRenderTarget
{
}

- (void)unbindRenderTarget
{
    if (bOk)
    {
        bindFBO(0, -1, -1);
    }
}

- (void)bindTexture
{
    if (bOk)
    {
        glBindTexture(GL_TEXTURE_2D, textureName);
    }
}

- (void)unbindTexture
{
    if (bOk)
    {
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

- (float)width
{
    return (float)size.width;
}

- (float)height
{
    return (float)size.height;
}

- (float)aspectWbyH
{
    return (float)(size.width / size.height);
}

- (void)saveToPNGNamed:(NSString *)name
{
    [self bindRenderTarget];

    int w = (int)size.width;
    int h = (int)size.height;
    size_t rowBytes = (size_t)w * 4;
    unsigned char* pPixels = (unsigned char*)malloc((size_t)h * rowBytes);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pPixels);

    NSBitmapImageRep* imageRep = [[[NSBitmapImageRep alloc]
        initWithBitmapDataPlanes:NULL
                      pixelsWide:w
                      pixelsHigh:h
                   bitsPerSample:8
                 samplesPerPixel:4
                        hasAlpha:YES
                        isPlanar:NO
                  colorSpaceName:NSCalibratedRGBColorSpace
                    bitmapFormat:0
                     bytesPerRow:(NSInteger)rowBytes
                    bitsPerPixel:32] autorelease];

    unsigned char* pDest = [imageRep bitmapData];
    for (int y = 0; y < h; ++y)
    {
        memcpy(pDest + (size_t)(h - 1 - y) * rowBytes, pPixels + (size_t)y * rowBytes, rowBytes);
    }

    NSData* pngData = [imageRep representationUsingType:NSPNGFileType properties:nil];
    [pngData writeToFile:name atomically:NO];

    free(pPixels);
    [self unbindRenderTarget];
}

@end
