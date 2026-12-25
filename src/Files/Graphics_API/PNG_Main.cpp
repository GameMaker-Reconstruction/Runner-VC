// ============================================================================
// Files/Graphics_API/PNG_Main.cpp
// Implements libpng in-memory decoding for textures and sprites, header
// inspection, preallocated decoding, and 2x2 box-filter texture downscaling.
// ============================================================================

#include <setjmp.h>
#include <stddef.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/PNG_main.h"

// ============================================================================
// External Texture Upload Helpers
// ============================================================================

extern void _InvalidateTextureState();
extern void _PNG_setTexture(Texture* _pTex, int _format, int _width, int _height, int _rowbytes, int _bitdepth, unsigned char* _pData);

// ============================================================================
// File-Scope Globals
// ============================================================================

int        g_TextureScale = 1;
yyPNGFile* g_pPNGFile     = NULL;

// ============================================================================
// Local Stream Reader Wrapper (sizeof == 8)
// ============================================================================

struct pngIOTexture
{
    /* +0x0000 */ Texture*       pTexture;
    /* +0x0004 */ unsigned char* pCurrFile;
};
YY_LAYOUT_ASSERT(sizeof(pngIOTexture) == 8, "pngIOTexture size mismatch");

struct pngIOFile
{
    /* +0x0000 */ yyPNGFile*     pPNG;
    /* +0x0004 */ unsigned char* pCurrFile;
};
YY_LAYOUT_ASSERT(sizeof(pngIOFile) == 8, "pngIOFile size mismatch");

// ============================================================================
// Texture Downscaling Helpers
// ============================================================================

void HalfTextureRGBA(int _destw, int _desth, uint32* _pDest, int _srcw, int _srch, uint32* _pTexture)
{
    if (_desth <= 0)
    {
        return;
    }

    int stepX = (_destw > 0) ? ((_srcw << 16) / _destw) : 0;
    int stepY = (_srch << 16) / _desth;

    int srcYFP = 0;
    int dstIdx = 0;
    int totalDst = _destw * _desth;

    for (int y = 0; y < _desth; ++y)
    {
        int row0 = _srcw * (srcYFP >> 16);
        int row1 = row0 + _srcw;
        int srcXFP = 0;

        for (int x = 0; x < _destw; ++x)
        {
            int sx = srcXFP >> 16;
            uint32 p00 = _pTexture[row0 + sx];
            uint32 p01 = _pTexture[row0 + sx + 1];
            uint32 p10 = _pTexture[row1 + sx];
            uint32 p11 = _pTexture[row1 + sx + 1];

            uint32 r = (((p00 & 0x000000FFu) + (p01 & 0x000000FFu) + (p10 & 0x000000FFu) + (p11 & 0x000000FFu)) >> 2) & 0x000000FFu;
            uint32 g = (((p00 & 0x0000FF00u) + (p01 & 0x0000FF00u) + (p10 & 0x0000FF00u) + (p11 & 0x0000FF00u)) >> 2) & 0x0000FF00u;
            uint32 b = (((p00 & 0x00FF0000u) + (p01 & 0x00FF0000u) + (p10 & 0x00FF0000u) + (p11 & 0x00FF0000u)) >> 2) & 0x00FF0000u;
            uint32 a = ((((p00 >> 8) & 0x00FF0000u) + ((p01 >> 8) & 0x00FF0000u) + ((p10 >> 8) & 0x00FF0000u) + ((p11 >> 8) & 0x00FF0000u)) << 6) & 0xFF000000u;

            _pDest[dstIdx + x] = r | g | b | a;
            srcXFP += stepX;
        }

        dstIdx += _destw;
        srcYFP += stepY;
        if (dstIdx > totalDst)
        {
            break;
        }
    }
}

void HalfTextureRGB(int _destw, int _desth, uint8* _pDest, int _srcw, int _srch, uint8* _pTexture)
{
    dbg_csol.Output("HalfTextureRGB( %d, %d, 0x%X, %d,%d, 0x%X\n", _destw, _desth, _pDest, _srcw, _srch, _pTexture);

    if (_desth <= 0)
    {
        return;
    }

    int stepX = (_destw > 0) ? ((_srcw << 16) / _destw) : 0;
    int stepY = (_srch << 16) / _desth;
    int srcPitch = 3 * _srcw;
    int srcYFP = 0;
    int dstCount = 0;
    int totalDst = _destw * _desth;
    uint8* pDstRow = _pDest;

    for (int y = 0; y < _desth; ++y)
    {
        int rowOff = srcPitch * (srcYFP >> 16);
        int srcXFP = 0;
        uint8* pDst = pDstRow;

        for (int x = 0; x < _destw; x += 3)
        {
            int sx = srcXFP >> 16;
            int idx00 = rowOff + 3 * sx;
            int idx01 = idx00 + 3;
            int idx10 = rowOff + 3 * (_srcw + sx);
            int idx11 = rowOff + srcPitch + 3 * sx + 3;

            uint8 avg = (uint8)(((unsigned int)_pTexture[idx00] + (unsigned int)_pTexture[idx01]
                               + (unsigned int)_pTexture[idx10] + (unsigned int)_pTexture[idx11]) >> 2);
            pDst[0] = avg;
            pDst[1] = avg;
            pDst[2] = avg;
            pDst += 3;
            srcXFP += stepX;
            ++dstCount;
        }

        srcYFP += stepY;
        pDstRow += 3 * _destw;
        if (dstCount > totalDst)
        {
            break;
        }
    }
}

// ============================================================================
// libpng Memory Read Callbacks
// ============================================================================

static void textureReadFn(png_structp png_ptr, png_bytep outBytes, png_size_t byteCountToRead)
{
    pngIOTexture* pIO = (pngIOTexture*)png_get_io_ptr(png_ptr);
    memcpy(outBytes, pIO->pCurrFile, byteCountToRead);
    pIO->pCurrFile += byteCountToRead;
}

static void pngReadFn(png_structp png_ptr, png_bytep outBytes, png_size_t byteCountToRead)
{
    pngIOFile* pIO = (pngIOFile*)png_get_io_ptr(png_ptr);
    memcpy(outBytes, pIO->pCurrFile, byteCountToRead);
    pIO->pCurrFile += byteCountToRead;
}

// ============================================================================
// Texture Direct PNG Loader & Header Query
// ============================================================================

int loadTexture(Texture* pTexture)
{
    _InvalidateTextureState();

    if (png_sig_cmp((png_bytep)pTexture->m_pFile, 0, 8) != 0)
    {
        dbg_csol.Output("Not a PNG");
        dbg_csol.Output("a PNG error occured");
        return -1;
    }

    png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (png_ptr == NULL)
    {
        dbg_csol.Output("a PNG error occured");
        return -1;
    }

    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL)
    {
        png_destroy_read_struct(&png_ptr, (png_infopp)NULL, (png_infopp)NULL);
        dbg_csol.Output("a PNG error occured");
        return -1;
    }

    png_infop end_info = png_create_info_struct(png_ptr);
    if (end_info == NULL)
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
        dbg_csol.Output("a PNG error occured");
        return -1;
    }

    if (setjmp(png_jmpbuf(png_ptr)) != 0)
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);
        dbg_csol.Output("a PNG error occured");
        return -1;
    }

    pngIOTexture io;
    io.pTexture  = pTexture;
    io.pCurrFile = (unsigned char*)pTexture->m_pFile + 8;

    png_set_read_fn(png_ptr, &io, textureReadFn);
    png_set_sig_bytes(png_ptr, 8);
    png_read_info(png_ptr, info_ptr);

    int bit_depth  = png_get_bit_depth(png_ptr, info_ptr);
    int color_type = png_get_color_type(png_ptr, info_ptr);

    bool hasTRNS = false;
    if (color_type == PNG_COLOR_TYPE_PALETTE)
    {
        int numTrans = 0;
        if ((png_get_tRNS(png_ptr, info_ptr, NULL, &numTrans, NULL) != 0) && (numTrans != 0))
        {
            hasTRNS = true;
        }
    }

    if ((color_type == PNG_COLOR_TYPE_GRAY) || (color_type == PNG_COLOR_TYPE_RGB)
        || ((color_type == PNG_COLOR_TYPE_PALETTE) && !hasTRNS))
    {
        png_set_add_alpha(png_ptr, 0xFF, PNG_FILLER_AFTER);
    }

    if ((color_type == PNG_COLOR_TYPE_GRAY) || (color_type == PNG_COLOR_TYPE_GRAY_ALPHA))
    {
        png_set_gray_to_rgb(png_ptr);
    }

    png_uint_32 width  = 0;
    png_uint_32 height = 0;
    png_get_IHDR(png_ptr, info_ptr, &width, &height, &bit_depth, &color_type, NULL, NULL, NULL);

    pTexture->width  = (int)width;
    pTexture->height = (int)height;

    if (color_type == PNG_COLOR_TYPE_PALETTE)
    {
        png_set_palette_to_rgb(png_ptr);
    }

    png_read_update_info(png_ptr, info_ptr);

    png_size_t rowbytes = png_get_rowbytes(png_ptr, info_ptr);
    png_byte*  image_data   = new png_byte[height * rowbytes];
    png_bytep* row_pointers = new png_bytep[height];

    for (png_uint_32 i = 0; i < height; ++i)
    {
        row_pointers[i] = image_data + i * rowbytes;
    }

    png_read_image(png_ptr, row_pointers);
    _PNG_setTexture(pTexture, eTextureFormat_A8R8G8B8, (int)width, (int)height, (int)rowbytes, bit_depth, image_data);

    png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);
    delete[] image_data;
    delete[] row_pointers;

    pTexture->TextureType = eTextureFormat_A8R8G8B8;
    return (int)pTexture->m_pTextureID;
}

void getTextureInfo(Texture* pTexture)
{
    if (png_sig_cmp((png_bytep)pTexture->m_pFile, 0, 8) != 0)
    {
        dbg_csol.Output("Not a PNG");
        dbg_csol.Output("getTextureInfo :: a PNG error occured");
        return;
    }

    png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (png_ptr == NULL)
    {
        dbg_csol.Output("getTextureInfo :: a PNG error occured");
        return;
    }

    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL)
    {
        png_destroy_read_struct(&png_ptr, (png_infopp)NULL, (png_infopp)NULL);
        dbg_csol.Output("getTextureInfo :: a PNG error occured");
        return;
    }

    png_infop end_info = png_create_info_struct(png_ptr);
    if (end_info == NULL)
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
        dbg_csol.Output("getTextureInfo :: a PNG error occured");
        return;
    }

    if (setjmp(png_jmpbuf(png_ptr)) != 0)
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);
        dbg_csol.Output("getTextureInfo :: a PNG error occured");
        return;
    }

    pngIOTexture io;
    io.pTexture  = pTexture;
    io.pCurrFile = (unsigned char*)pTexture->m_pFile + 8;

    png_set_read_fn(png_ptr, &io, textureReadFn);
    png_set_sig_bytes(png_ptr, 8);
    png_read_info(png_ptr, info_ptr);

    png_uint_32 width  = 0;
    png_uint_32 height = 0;
    int bit_depth  = 0;
    int color_type = 0;
    png_get_IHDR(png_ptr, info_ptr, &width, &height, &bit_depth, &color_type, NULL, NULL, NULL);

    pTexture->width       = (int)width;
    pTexture->height      = (int)height;
    pTexture->TextureType = eTextureFormat_A8R8G8B8;
}

// ============================================================================
// yyPNGFile Decoding & Lifecycle
// ============================================================================

void FreePNG(yyPNGFile* _pPNG)
{
    png_destroy_read_struct(&_pPNG->png_ptr, &_pPNG->end_info, &_pPNG->info_ptr);
    if (_pPNG->image_data != NULL)
    {
        delete[] _pPNG->image_data;
    }
    if (_pPNG->row_pointers != NULL)
    {
        delete[] _pPNG->row_pointers;
    }
}

bool ReadPNGHeader(yyPNGFile* _pPNG)
{
    if (png_sig_cmp(_pPNG->pFile, 0, 8) != 0)
    {
        dbg_csol.Output("Not a PNG");
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    _pPNG->png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (_pPNG->png_ptr == NULL)
    {
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    _pPNG->info_ptr = png_create_info_struct(_pPNG->png_ptr);
    if (_pPNG->info_ptr == NULL)
    {
        png_destroy_read_struct(&_pPNG->png_ptr, (png_infopp)NULL, (png_infopp)NULL);
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    _pPNG->end_info = png_create_info_struct(_pPNG->png_ptr);
    if (_pPNG->end_info == NULL)
    {
        png_destroy_read_struct(&_pPNG->png_ptr, &_pPNG->info_ptr, (png_infopp)NULL);
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    if (setjmp(png_jmpbuf(_pPNG->png_ptr)) != 0)
    {
        png_destroy_read_struct(&_pPNG->png_ptr, &_pPNG->info_ptr, &_pPNG->end_info);
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    pngIOFile io;
    io.pPNG      = _pPNG;
    io.pCurrFile = _pPNG->pFile + 8;

    png_set_read_fn(_pPNG->png_ptr, &io, pngReadFn);
    png_set_sig_bytes(_pPNG->png_ptr, 8);
    png_read_info(_pPNG->png_ptr, _pPNG->info_ptr);

    int bit_depth  = png_get_bit_depth(_pPNG->png_ptr, _pPNG->info_ptr);
    int color_type = png_get_color_type(_pPNG->png_ptr, _pPNG->info_ptr);

    bool hasTRNS = false;
    if (color_type == PNG_COLOR_TYPE_PALETTE)
    {
        int numTrans = 0;
        if ((png_get_tRNS(_pPNG->png_ptr, _pPNG->info_ptr, NULL, &numTrans, NULL) != 0) && (numTrans != 0))
        {
            hasTRNS = true;
        }
    }

    if ((color_type == PNG_COLOR_TYPE_GRAY) || (color_type == PNG_COLOR_TYPE_GRAY_ALPHA))
    {
        png_set_gray_to_rgb(_pPNG->png_ptr);
    }

    if ((color_type == PNG_COLOR_TYPE_GRAY) || (color_type == PNG_COLOR_TYPE_RGB)
        || ((color_type == PNG_COLOR_TYPE_PALETTE) && !hasTRNS))
    {
        png_set_add_alpha(_pPNG->png_ptr, 0xFF, PNG_FILLER_AFTER);
    }

    png_uint_32 width  = 0;
    png_uint_32 height = 0;
    png_get_IHDR(_pPNG->png_ptr, _pPNG->info_ptr, &width, &height, &bit_depth, &color_type, NULL, NULL, NULL);

    _pPNG->width  = (int)width;
    _pPNG->height = (int)height;

    if (color_type == PNG_COLOR_TYPE_PALETTE)
    {
        png_set_palette_to_rgb(_pPNG->png_ptr);
    }

    png_read_update_info(_pPNG->png_ptr, _pPNG->info_ptr);
    return true;
}

bool ReadPNG(yyPNGFile* _pPNG)
{
    if (png_sig_cmp(_pPNG->pFile, 0, 8) != 0)
    {
        dbg_csol.Output("Not a PNG");
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    _pPNG->png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (_pPNG->png_ptr == NULL)
    {
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    _pPNG->info_ptr = png_create_info_struct(_pPNG->png_ptr);
    if (_pPNG->info_ptr == NULL)
    {
        png_destroy_read_struct(&_pPNG->png_ptr, (png_infopp)NULL, (png_infopp)NULL);
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    _pPNG->end_info = png_create_info_struct(_pPNG->png_ptr);
    if (_pPNG->end_info == NULL)
    {
        png_destroy_read_struct(&_pPNG->png_ptr, &_pPNG->info_ptr, (png_infopp)NULL);
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    if (setjmp(png_jmpbuf(_pPNG->png_ptr)) != 0)
    {
        png_destroy_read_struct(&_pPNG->png_ptr, &_pPNG->info_ptr, &_pPNG->end_info);
        _pPNG->error = true;
        dbg_csol.Output("ReadPNG :: a PNG error occured");
        return false;
    }

    pngIOFile io;
    io.pPNG      = _pPNG;
    io.pCurrFile = _pPNG->pFile + 8;

    png_set_read_fn(_pPNG->png_ptr, &io, pngReadFn);
    png_set_sig_bytes(_pPNG->png_ptr, 8);
    png_read_info(_pPNG->png_ptr, _pPNG->info_ptr);

    int bit_depth  = png_get_bit_depth(_pPNG->png_ptr, _pPNG->info_ptr);
    int color_type = png_get_color_type(_pPNG->png_ptr, _pPNG->info_ptr);

    bool hasTRNS = false;
    if (color_type == PNG_COLOR_TYPE_PALETTE)
    {
        int numTrans = 0;
        if ((png_get_tRNS(_pPNG->png_ptr, _pPNG->info_ptr, NULL, &numTrans, NULL) != 0) && (numTrans != 0))
        {
            hasTRNS = true;
        }
    }

    if ((color_type == PNG_COLOR_TYPE_GRAY) || (color_type == PNG_COLOR_TYPE_GRAY_ALPHA))
    {
        png_set_gray_to_rgb(_pPNG->png_ptr);
    }

    if ((color_type == PNG_COLOR_TYPE_GRAY) || (color_type == PNG_COLOR_TYPE_RGB)
        || ((color_type == PNG_COLOR_TYPE_PALETTE) && !hasTRNS))
    {
        png_set_add_alpha(_pPNG->png_ptr, 0xFF, PNG_FILLER_AFTER);
    }

    png_uint_32 width  = 0;
    png_uint_32 height = 0;
    png_get_IHDR(_pPNG->png_ptr, _pPNG->info_ptr, &width, &height, &bit_depth, &color_type, NULL, NULL, NULL);

    _pPNG->width  = (int)width;
    _pPNG->height = (int)height;

    if (color_type == PNG_COLOR_TYPE_PALETTE)
    {
        png_set_palette_to_rgb(_pPNG->png_ptr);
    }

    png_read_update_info(_pPNG->png_ptr, _pPNG->info_ptr);

    png_size_t rowbytes = png_get_rowbytes(_pPNG->png_ptr, _pPNG->info_ptr);
    if (_pPNG->image_data == NULL)
    {
        _pPNG->image_data = new png_byte[rowbytes * height];
    }

    _pPNG->row_pointers = new png_bytep[height];
    for (png_uint_32 i = 0; i < height; ++i)
    {
        _pPNG->row_pointers[i] = _pPNG->image_data + i * rowbytes;
    }

    png_read_image(_pPNG->png_ptr, _pPNG->row_pointers);
    return true;
}

bool ReadPNGFileHeader(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling)
{
    int scale = _bAllowScaling ? g_TextureScale : 1;

    if (g_pPNGFile == NULL)
    {
        g_pPNGFile               = new yyPNGFile();
        g_pPNGFile->pFile        = (unsigned char*)_pFile;
        g_pPNGFile->size         = _size;
        g_pPNGFile->image_data   = NULL;
        g_pPNGFile->row_pointers = NULL;

        if (!ReadPNGHeader(g_pPNGFile))
        {
            delete g_pPNGFile;
            g_pPNGFile = NULL;
            *_pwidth   = -1;
            *_pheight  = -1;
            return false;
        }
    }

    *_pwidth  = g_pPNGFile->width / scale;
    *_pheight = g_pPNGFile->height / scale;

    FreePNGFile();
    return true;
}

unsigned char* ReadPNGFile(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling)
{
    if (g_pPNGFile == NULL)
    {
        int scale = _bAllowScaling ? g_TextureScale : 1;

        g_pPNGFile               = new yyPNGFile();
        g_pPNGFile->image_data   = NULL;
        g_pPNGFile->row_pointers = NULL;
        g_pPNGFile->pFile        = (unsigned char*)_pFile;
        g_pPNGFile->size         = _size;

        if (!ReadPNG(g_pPNGFile))
        {
            delete g_pPNGFile;
            g_pPNGFile = NULL;
            *_pwidth   = -1;
            *_pheight  = -1;
            return NULL;
        }

        while ((scale >= 2) && (g_pPNGFile->width >= 2) && (g_pPNGFile->height >= 2))
        {
            HalfTextureRGBA(
                g_pPNGFile->width / 2,
                g_pPNGFile->height / 2,
                (uint32*)g_pPNGFile->image_data,
                g_pPNGFile->width,
                g_pPNGFile->height,
                (uint32*)g_pPNGFile->image_data);
            g_pPNGFile->width  /= 2;
            g_pPNGFile->height /= 2;
            scale >>= 1;
        }
    }

    *_pwidth  = g_pPNGFile->width;
    *_pheight = g_pPNGFile->height;
    return g_pPNGFile->image_data;
}

unsigned char* ReadPNGFilePreallocated(void* _pFile, int _size, int* _pwidth, int* _pheight, void* _pBuff, bool _bAllowScaling)
{
    if (g_pPNGFile == NULL)
    {
        int scale = _bAllowScaling ? g_TextureScale : 1;

        g_pPNGFile               = new yyPNGFile();
        g_pPNGFile->row_pointers = NULL;
        g_pPNGFile->pFile        = (unsigned char*)_pFile;
        g_pPNGFile->size         = _size;
        g_pPNGFile->image_data   = (png_byte*)_pBuff;

        if (!ReadPNG(g_pPNGFile))
        {
            delete g_pPNGFile;
            g_pPNGFile = NULL;
            *_pwidth   = -1;
            *_pheight  = -1;
            return NULL;
        }

        while ((scale >= 2) && (g_pPNGFile->width >= 2) && (g_pPNGFile->height >= 2))
        {
            HalfTextureRGBA(
                g_pPNGFile->width / 2,
                g_pPNGFile->height / 2,
                (uint32*)g_pPNGFile->image_data,
                g_pPNGFile->width,
                g_pPNGFile->height,
                (uint32*)g_pPNGFile->image_data);
            g_pPNGFile->width  /= 2;
            g_pPNGFile->height /= 2;
            scale >>= 1;
        }
    }

    *_pwidth  = g_pPNGFile->width;
    *_pheight = g_pPNGFile->height;
    return g_pPNGFile->image_data;
}

void FreePNGFile()
{
    if (g_pPNGFile != NULL)
    {
        FreePNG(g_pPNGFile);
        delete g_pPNGFile;
        g_pPNGFile = NULL;
    }
}
