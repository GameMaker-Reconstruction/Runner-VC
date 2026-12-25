#ifndef __JPEG_MAIN_H__
#define __JPEG_MAIN_H__

// ============================================================================
// Files/Graphics_API/JPEG_Main.h
// Declares in-memory JPEG and GIF image decoders returning 32-bit RGBA pixel
// buffers.
// ============================================================================

#include "Platform/common.h"

unsigned char* ReadJPEGFile(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling);
unsigned char* ReadGIFFile(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling);

#endif // __JPEG_MAIN_H__
