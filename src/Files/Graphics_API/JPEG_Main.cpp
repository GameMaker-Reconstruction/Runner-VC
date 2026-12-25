// ============================================================================
// Files/Graphics_API/JPEG_Main.cpp
// In-memory JPEG and GIF decoders returning 32-bit RGBA pixel buffers.
// ============================================================================

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Graphics_API/JPEG_Main.h"

// ============================================================================
// libjpeg Declarations (system header or DWARF-matched ABI fallback)
// ============================================================================

extern "C" {
#include <jpeglib.h>
}

// ============================================================================
// giflib Declarations (system header or DWARF-matched ABI fallback)
// Note: giflib was compiled as C++ in VC_Runner, so DGif* use C++ linkage.
// ============================================================================

#include <gif_lib.h>

// ============================================================================
// In-Memory JPEG Source Manager
// ============================================================================

struct jpeg_memory_src_mgr
{
    jpeg_source_mgr pub;
    const JOCTET*   buffer;
};
YY_LAYOUT_ASSERT(sizeof(jpeg_memory_src_mgr) == 32, "jpeg_memory_src_mgr size mismatch");

static void init_source(j_decompress_ptr cinfo)
{
    (void)cinfo;
}

static boolean fill_input_buffer(j_decompress_ptr cinfo)
{
    (void)cinfo;
    return TRUE;
}

static void skip_input_data(j_decompress_ptr cinfo, long int num_bytes)
{
    jpeg_source_mgr* src = cinfo->src;
    if (num_bytes > 0)
    {
        while (num_bytes > (long int)src->bytes_in_buffer)
        {
            num_bytes -= (long int)src->bytes_in_buffer;
            src->fill_input_buffer(cinfo);
        }
        src->next_input_byte += (size_t)num_bytes;
        src->bytes_in_buffer -= (size_t)num_bytes;
    }
    else
    {
        src->next_input_byte += num_bytes;
        src->bytes_in_buffer -= num_bytes;
    }
}

static void term_source(j_decompress_ptr cinfo)
{
    (void)cinfo;
}

void jpeg_memory_src(j_decompress_ptr cinfo, const unsigned char* buffer, size_t bufsize)
{
    if (cinfo->src == NULL)
    {
        cinfo->src = (jpeg_source_mgr*)cinfo->mem->alloc_small(
            (j_common_ptr)cinfo,
            JPOOL_PERMANENT,
            sizeof(jpeg_memory_src_mgr));
    }
    jpeg_source_mgr* src   = cinfo->src;
    src->init_source       = init_source;
    src->fill_input_buffer = fill_input_buffer;
    src->skip_input_data   = skip_input_data;
    src->resync_to_restart = jpeg_resync_to_restart;
    src->term_source       = term_source;
    src->next_input_byte   = buffer;
    src->bytes_in_buffer   = bufsize;
}

// ============================================================================
// JPEG Decoder
// ============================================================================

unsigned char* ReadJPEGFile(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling)
{
    (void)_bAllowScaling;

    jpeg_error_mgr jerr;
    jpeg_decompress_struct cinfo;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_CreateDecompress(&cinfo, JPEG_LIB_VERSION, sizeof(jpeg_decompress_struct));
    jpeg_memory_src(&cinfo, (const unsigned char*)_pFile, (size_t)_size);

    int headerStatus;
    do
    {
        headerStatus = jpeg_read_header(&cinfo, FALSE);
    }
    while (headerStatus == JPEG_HEADER_TABLES_ONLY);

    uint32* pOut = NULL;
    if (headerStatus != JPEG_SUSPENDED)
    {
        jpeg_start_decompress(&cinfo);

        *_pwidth  = (int)cinfo.output_width;
        *_pheight = (int)cinfo.output_height;

        unsigned char* pRowBuf = (unsigned char*)MemoryManager::Alloc(
            (size_t)(cinfo.num_components * cinfo.output_width),
            "Files/Graphics_API/JPEG_Main.cpp",
            111,
            true);

        pOut = (uint32*)MemoryManager::Alloc(
            (size_t)(4 * cinfo.output_height * cinfo.output_width),
            "Files/Graphics_API/JPEG_Main.cpp",
            114,
            true);

        uint32* pDst = pOut;
        while (cinfo.output_scanline < cinfo.image_height)
        {
            JSAMPROW rowPtr = pRowBuf;
            jpeg_read_scanlines(&cinfo, &rowPtr, 1);

            unsigned char* pSrc = pRowBuf;
            for (JDIMENSION x = 0; x < cinfo.image_width; ++x)
            {
                switch (cinfo.num_components)
                {
                    case 1:
                    {
                        uint32 g = pSrc[0];
                        *pDst = g | (g << 8) | (g << 16) | 0xFF000000u;
                        ++pSrc;
                        break;
                    }
                    case 3:
                    {
                        *pDst = (uint32)pSrc[0] | ((uint32)pSrc[1] << 8) | ((uint32)pSrc[2] << 16) | 0xFF000000u;
                        pSrc += 3;
                        break;
                    }
                    case 4:
                    {
                        *pDst = (uint32)pSrc[0] | ((uint32)pSrc[1] << 8) | ((uint32)pSrc[2] << 16) | ((uint32)pSrc[3] << 24);
                        pSrc += 4;
                        break;
                    }
                    default:
                        break;
                }
                ++pDst;
            }
        }

        jpeg_finish_decompress(&cinfo);
        jpeg_destroy_decompress(&cinfo);
        MemoryManager::Free(pRowBuf);
    }

    return (unsigned char*)pOut;
}

// ============================================================================
// GIF Decoder
// ============================================================================

int ReadGifData(GifFileType* _gif, GifByteType* _bytes, int _size)
{
    memcpy(_bytes, _gif->UserData, (size_t)_size);
    _gif->UserData = (char*)_gif->UserData + _size;
    return _size;
}

unsigned char* ReadGIFFile(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling)
{
    (void)_size;
    (void)_bAllowScaling;

    int error = 0;
    GifFileType* pGif = DGifOpen(_pFile, ReadGifData, &error);
    if (pGif == NULL)
    {
        return NULL;
    }

    if (DGifSlurp(pGif) != GIF_OK)
    {
        return NULL;
    }

    SavedImage* pImg = &pGif->SavedImages[0];
    int transIndex = -1;
    for (int i = 0; i < pImg->ExtensionBlockCount; ++i)
    {
        ExtensionBlock* pExt = &pImg->ExtensionBlocks[i];
        if ((pExt->Function == GRAPHICS_EXT_FUNC_CODE) && (pExt->ByteCount == 4))
        {
            if ((pExt->Bytes[0] & 1) != 0)
            {
                transIndex = (int)pExt->Bytes[3];
            }
        }
    }

    int width  = pGif->SWidth;
    int height = pGif->SHeight;
    *_pwidth   = width;
    *_pheight  = height;

    int totalPixels = width * height;
    unsigned char* pOut = (unsigned char*)MemoryManager::Alloc(
        (size_t)(4 * totalPixels),
        "Files/Graphics_API/JPEG_Main.cpp",
        200,
        true);

    if (totalPixels > 0)
    {
        ColorMapObject* pMap = pGif->SColorMap;
        GifByteType* pRaster = pImg->RasterBits;
        unsigned char* pDst  = pOut;

        for (int i = 0; i < totalPixels; ++i)
        {
            unsigned char idx = pRaster[i];
            GifColorType c = pMap->Colors[idx];
            pDst[0] = c.Red;
            pDst[1] = c.Green;
            pDst[2] = c.Blue;
            pDst[3] = ((int)idx == transIndex) ? 0x00u : 0xFFu;
            pDst += 4;
        }
    }

    DGifCloseFile(pGif);
    return pOut;
}
