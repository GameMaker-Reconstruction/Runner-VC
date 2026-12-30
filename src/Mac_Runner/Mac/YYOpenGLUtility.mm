// ============================================================================
// Mac_Runner/Mac/YYOpenGLUtility.mm
// Cocoa OpenGL texture loading, proportional/fullscreen splash rendering,
// NSImage resizing, and PVRTC decompression/upload utility (MRC).
// ============================================================================

#import "YYOpenGLUtility.h"

#include <stdlib.h>
#include <string.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#include <OpenGL/glu.h>

#include "Files/Graphics_API/PNG_main.h"
#include "Mac_Runner/Mac/PVRTDecompression/PVRTDecompress.h"
#include "Mac_Runner/Mac/PVRTDecompression/PVRTTexture.h"

extern int    g_UsingGL2;
extern GLuint LoadShader(GLenum _type, const char* _shaderSrc, char** _pErrorOutput);

@implementation YYOpenGLUtility

+ (bool)loadTextureData:(char *)data width:(int)width height:(int)height bpp:(int)bpp into:(tTexture *)texture
{
    texture->tid    = 0;
    texture->width  = width;
    texture->height = height;

    GLenum format = GL_RGB;
    switch (bpp)
    {
        case 1: format = GL_LUMINANCE;       break;
        case 2: format = GL_LUMINANCE_ALPHA; break;
        case 3: format = GL_RGB;             break;
        case 4: format = GL_RGBA;            break;
        default: format = GL_RGB;            break;
    }

    glGenTextures(1, &texture->tid);
    glBindTexture(GL_TEXTURE_2D, texture->tid);
    glTexImage2D(GL_TEXTURE_2D, 0, 4, texture->width, texture->height, 0, format, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return true;
}

+ (bool)loadTextureImage:(NSImage *)image into:(tTexture *)texture
{
    NSBitmapImageRep *bitmap = [[NSBitmapImageRep alloc] initWithData:[image TIFFRepresentation]];
    int width  = (int)[bitmap pixelsWide];
    int height = (int)[bitmap pixelsHigh];
    int bpp    = (int)[bitmap samplesPerPixel];
    unsigned char *pixels = [bitmap bitmapData];

    bool res = [YYOpenGLUtility loadTextureData:(char *)pixels width:width height:height bpp:bpp into:texture];
    [bitmap release];
    return res;
}

+ (bool)loadTextureData:(NSData *)data into:(tTexture *)texture
{
    NSImage *image = [[NSImage alloc] initWithData:data];
    bool res = [YYOpenGLUtility loadTextureImage:image into:texture];
    [image release];
    return res;
}

+ (bool)loadTextureFile:(NSString *)filename into:(tTexture *)texture
{
    if (![[NSFileManager defaultManager] fileExistsAtPath:filename])
    {
        NSString *name = [filename stringByDeletingPathExtension];
        NSString *ext  = [filename pathExtension];
        filename = [[NSBundle mainBundle] pathForResource:name ofType:ext];
    }

    NSData *data = [NSData dataWithContentsOfFile:filename];
    int width  = 0;
    int height = 0;
    unsigned char *pngPixels = ReadPNGFile((void *)[data bytes], (int)[data length], &width, &height, true);

    bool res = false;
    if (pngPixels != NULL)
    {
        res = [YYOpenGLUtility loadTextureData:(char *)pngPixels width:width height:height bpp:4 into:texture];
    }
    else
    {
        NSImage *image = [[NSImage alloc] initWithData:data];
        res = [YYOpenGLUtility loadTextureImage:image into:texture];
        [image release];
    }

    FreePNGFile();
    return res;
}

+ (void)renderFullScreenProportional:(tTexture *)texture inView:(NSView *)view
{
    if (g_UsingGL2 == 1)
    {
        static GLuint vertexShader    = 0;
        static GLuint fragmentShader  = 0;
        static GLuint programObject   = 0;
        static GLint  linked          = 0;
        static GLint  position_attrib = -1;
        static GLint  texcoord_attrib = -1;
        static GLint  sampler_uniform = -1;

        const char *vShaderStr =
            "#version 120                                               \n"
            "attribute vec2 i_vPosition;\t\t\t\t\t\t\t\t\n"
            "attribute vec2 i_vTexcoord;\t\t\t\t\t\t\t\t\n"
            "varying vec2 o_vTexcoord;\t\t\t\t\t\t\t\t\t\n"
            "void main()\t\t\t\t\t\t\t\t\t\t\t\t\n"
            "{\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
            "   gl_Position = vec4(i_vPosition, 0.0, 1.0);\t\t\t\t\n"
            "   o_vTexcoord = i_vTexcoord;\t\t\t\t\t\t\t\t\n"
            "}\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n";

        const char *fShaderStr =
            "#version 120                                               \n"
            "varying vec2 o_vTexcoord;\t\t\t\t\t\t\t\t\t\n"
            "uniform sampler2D s_TexSampler;\t\t\t\t\t\t\t\n"
            "void main()\t\t\t\t\t\t\t\t\t\t\t\t\n"
            "{\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
            "\tgl_FragColor = texture2D( s_TexSampler, o_vTexcoord );\t\n"
            "}\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n";

        if (vertexShader == 0 || fragmentShader == 0 || programObject == 0 || linked == 0)
        {
            vertexShader   = LoadShader(GL_VERTEX_SHADER, vShaderStr, NULL);
            fragmentShader = LoadShader(GL_FRAGMENT_SHADER, fShaderStr, NULL);
            programObject  = glCreateProgram();
            if (programObject == 0)
            {
                return;
            }

            glAttachShader(programObject, vertexShader);
            glAttachShader(programObject, fragmentShader);
            glLinkProgram(programObject);
            glGetProgramiv(programObject, GL_LINK_STATUS, &linked);
            if (!linked)
            {
                GLint infoLen = 0;
                glGetProgramiv(programObject, GL_INFO_LOG_LENGTH, &infoLen);
                if (infoLen > 1)
                {
                    char *infoLog = (char *)malloc((size_t)infoLen);
                    glGetProgramInfoLog(programObject, infoLen, NULL, infoLog);
                    free(infoLog);
                }
                glDeleteProgram(programObject);
                return;
            }

            position_attrib = glGetAttribLocation(programObject, "i_vPosition");
            texcoord_attrib = glGetAttribLocation(programObject, "i_vTexcoord");
            sampler_uniform = glGetUniformLocation(programObject, "s_TexSampler");
        }

        glUseProgram(programObject);
        NSRect frame = (view != nil) ? [view frame] : NSZeroRect;
        glBindTexture(GL_TEXTURE_2D, texture->tid);

        float viewAspect = (float)frame.size.width / (float)frame.size.height;
        float texAspect  = (float)texture->width / (float)texture->height;

        struct SplashVertex
        {
            float x, y;
            float u, v;
        };

        SplashVertex verts[4];
        verts[0].u = 0.0f; verts[0].v = 0.0f;
        verts[1].u = 1.0f; verts[1].v = 0.0f;
        verts[2].u = 0.0f; verts[2].v = 1.0f;
        verts[3].u = 1.0f; verts[3].v = 1.0f;

        if (texAspect > viewAspect)
        {
            float ratio = viewAspect / texAspect;
            verts[0].x = -1.0f; verts[0].y =  ratio;
            verts[1].x =  1.0f; verts[1].y =  ratio;
            verts[2].x = -1.0f; verts[2].y = -ratio;
            verts[3].x =  1.0f; verts[3].y = -ratio;
        }
        else if (viewAspect > texAspect)
        {
            float ratio = texAspect / viewAspect;
            verts[0].x = -ratio; verts[0].y =  1.0f;
            verts[1].x =  ratio; verts[1].y =  1.0f;
            verts[2].x = -ratio; verts[2].y = -1.0f;
            verts[3].x =  ratio; verts[3].y = -1.0f;
        }
        else
        {
            verts[0].x = -1.0f; verts[0].y =  1.0f;
            verts[1].x =  1.0f; verts[1].y =  1.0f;
            verts[2].x = -1.0f; verts[2].y = -1.0f;
            verts[3].x =  1.0f; verts[3].y = -1.0f;
        }

        glVertexAttribPointer((GLuint)position_attrib, 2, GL_FLOAT, GL_FALSE, sizeof(SplashVertex), &verts[0].x);
        glVertexAttribPointer((GLuint)texcoord_attrib, 2, GL_FLOAT, GL_FALSE, sizeof(SplashVertex), &verts[0].u);
        glEnableVertexAttribArray((GLuint)position_attrib);
        glEnableVertexAttribArray((GLuint)texcoord_attrib);
        glUniform1i(sampler_uniform, 0);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    if (g_UsingGL2 == 0)
    {
        NSRect frame = (view != nil) ? [view frame] : NSZeroRect;
        double w = frame.size.width;
        double h = frame.size.height;

        glDisable(GL_DEPTH_TEST);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture->tid);

        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        gluOrtho2D(0.0, w, h, 0.0);

        float viewAspect = (float)w / (float)h;
        float texAspect  = (float)texture->width / (float)texture->height;

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        glBegin(GL_QUADS);

        if (texAspect > viewAspect)
        {
            int yOff = (int)((h - (double)(int)(viewAspect * h / texAspect)) * 0.5);
            glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, (GLfloat)yOff);
            glTexCoord2f(1.0f, 0.0f); glVertex2f((GLfloat)w, (GLfloat)yOff);
            glTexCoord2f(1.0f, 1.0f); glVertex2f((GLfloat)w, (GLfloat)(h - (double)yOff));
            glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, (GLfloat)(h - (double)yOff));
        }
        else if (viewAspect > texAspect)
        {
            int xOff = (int)((w - (double)(int)(texAspect * w / viewAspect)) * 0.5);
            glTexCoord2f(0.0f, 0.0f); glVertex2f((GLfloat)xOff, 0.0f);
            glTexCoord2f(1.0f, 0.0f); glVertex2f((GLfloat)(w - (double)xOff), 0.0f);
            glTexCoord2f(1.0f, 1.0f); glVertex2f((GLfloat)(w - (double)xOff), (GLfloat)h);
            glTexCoord2f(0.0f, 1.0f); glVertex2f((GLfloat)xOff, (GLfloat)h);
        }
        else
        {
            glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 0.0f);
            glTexCoord2f(1.0f, 0.0f); glVertex2f((GLfloat)w, 0.0f);
            glTexCoord2f(1.0f, 1.0f); glVertex2f((GLfloat)w, (GLfloat)h);
            glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, (GLfloat)h);
        }

        glEnd();
        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glMatrixMode(GL_MODELVIEW);
    }
}

+ (void)renderFullScreen:(tTexture *)texture inView:(NSView *)view
{
    NSRect frame = (view != nil) ? [view frame] : NSZeroRect;
    double w = frame.size.width;
    double h = frame.size.height;

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture->tid);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, w, h, 0.0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 0.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex2f((GLfloat)w, 0.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex2f((GLfloat)w, (GLfloat)h);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, (GLfloat)h);
    glEnd();
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

+ (NSImage *)image:(NSImage *)image resizeTo:(NSSize)size
{
    NSImage *resized = [[NSImage alloc] initWithSize:size];
    [resized lockFocus];
    NSSize srcSize = [image size];
    [image drawInRect:NSMakeRect(0.0, 0.0, size.width, size.height)
             fromRect:NSMakeRect(0.0, 0.0, srcSize.width, srcSize.height)
            operation:NSCompositeCopy
             fraction:1.0];
    [resized unlockFocus];
    return resized;
}

+ (void)renderImage:(int)texID toRect:(NSRect)rect
{
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, (GLuint)texID);

    GLfloat x0 = (GLfloat)rect.origin.x;
    GLfloat y0 = (GLfloat)rect.origin.y;
    GLfloat x1 = (GLfloat)(rect.origin.x + rect.size.width);
    GLfloat y1 = (GLfloat)(rect.origin.y + rect.size.height);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(x0, y0);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(x1, y0);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(x1, y1);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(x0, y1);
    glEnd();
}

@end

// ============================================================================
// PVRTC Texture Decompression & OpenGL Upload
// ============================================================================

void GLUploadPVRTTexture(int _width, int _height, const void* _pData)
{
    (void)_width;
    (void)_height;

    const PVR_Texture_Header* pHeader = (const PVR_Texture_Header*)_pData;
    if (pHeader->dwPVR == PVRTEX_IDENTIFIER)
    {
        int height     = (int)pHeader->dwHeight;
        int width      = (int)pHeader->dwWidth;
        int do2bitMode = (pHeader->dwBitCount == 2) ? 1 : 0;

        unsigned char* pDecompressed = new unsigned char[(size_t)width * (size_t)height * 4];
        PVRTDecompressPVRTC(
            (const unsigned char*)_pData + pHeader->dwHeaderSize,
            do2bitMode,
            width,
            height,
            pDecompressed);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pDecompressed);
        delete[] pDecompressed;
    }
}
