#ifndef __PNG_MAIN_H__
#define __PNG_MAIN_H__

// ============================================================================
// Files/Graphics_API/PNG_main.h
// Defines the yyPNGFile reader wrapper (40 bytes) and PNG/image decoding APIs.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/JPEG_Main.h"

#include <png.h>

// ============================================================================
// yyPNGFile Reader Context (sizeof == 40)
// ============================================================================

class yyPNGFile
{
public:
    bool           error;
    unsigned char* pFile;
    int            size;
    int            width;
    int            height;
    png_structp    png_ptr;
    png_infop      info_ptr;
    png_infop      end_info;
    png_byte*      image_data;
    png_bytep*     row_pointers;

    yyPNGFile()
    {
        error        = false;
        pFile        = NULL;
        size         = 0;
        width        = 0;
        height       = 0;
        png_ptr      = NULL;
        info_ptr     = NULL;
        end_info     = NULL;
        image_data   = NULL;
        row_pointers = NULL;
    }

    void SetError() { error = true; }
    bool IsError() const { return error; }
};

// ============================================================================
// PNG Decoding & Downscaling Functions
// ============================================================================

extern int        g_TextureScale;
extern yyPNGFile* g_pPNGFile;

void           HalfTextureRGBA(int _destw, int _desth, uint32* _pDestTexture, int _srcw, int _srch, uint32* _pTexture);
void           HalfTextureRGB(int _destw, int _desth, uint8* _pDestTexture, int _srcw, int _srch, uint8* _pTexture);
int            loadTexture(Texture* pTexture);
void           getTextureInfo(Texture* pTexture);
void           FreePNG(yyPNGFile* _pFile);
bool           ReadPNGHeader(yyPNGFile* _pFile);
bool           ReadPNG(yyPNGFile* _pFile);
bool           ReadPNGFileHeader(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling);
unsigned char* ReadPNGFile(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling);
unsigned char* ReadPNGFilePreallocated(void* _pFile, int _size, int* _pwidth, int* _pheight, void* _pBuff, bool _bAllowScaling);
void           FreePNGFile();

#endif // __PNG_MAIN_H__
