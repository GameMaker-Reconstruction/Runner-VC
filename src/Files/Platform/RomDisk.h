#ifndef __ROMDISK_H__
#define __ROMDISK_H__

// ============================================================================
// Files/Platform/RomDisk.h
// Embedded ROM-disk asset accessor (static class interface).
// ============================================================================

#include "Platform/common.h"

class RomDisk
{
public:
    static unsigned char* ms_pRomDiskBase;
    static unsigned int   ms_nRomDiskSize;

    static void           Init(unsigned char* _pRomDisk);
    static unsigned char* Load(int _FileID);
    static int            Size(int _FileID);
    static void*          LoadTexture(int _FileID);
    static bool           MemoryInRomDisk(void* _pMem);
};

YY_LAYOUT_ASSERT(sizeof(RomDisk) == 1, "RomDisk size mismatch");

#endif // __ROMDISK_H__
