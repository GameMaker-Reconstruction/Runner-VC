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
    /* +0x0000 */ bool           error;
    /* +0x0004 */ unsigned char* pFile;
    /* +0x0008 */ int            size;
    /* +0x000c */ int            width;
    /* +0x0010 */ int            height;
    /* +0x0014 */ png_structp    png_ptr;
    /* +0x0018 */ png_infop      info_ptr;
    /* +0x001c */ png_infop      end_info;
    /* +0x0020 */ png_byte*      image_data;
    /* +0x0024 */ png_bytep*     row_pointers;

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

YY_LAYOUT_ASSERT(sizeof(yyPNGFile) == 40, "yyPNGFile size mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, error)        == 0x00, "yyPNGFile::error offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, pFile)        == 0x04, "yyPNGFile::pFile offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, size)         == 0x08, "yyPNGFile::size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, width)        == 0x0c, "yyPNGFile::width offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, height)       == 0x10, "yyPNGFile::height offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, png_ptr)      == 0x14, "yyPNGFile::png_ptr offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, info_ptr)     == 0x18, "yyPNGFile::info_ptr offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, end_info)     == 0x1c, "yyPNGFile::end_info offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, image_data)   == 0x20, "yyPNGFile::image_data offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyPNGFile, row_pointers) == 0x24, "yyPNGFile::row_pointers offset mismatch");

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
