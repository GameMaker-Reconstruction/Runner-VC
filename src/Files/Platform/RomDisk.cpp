// ============================================================================
// Files/Platform/RomDisk.cpp
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Platform/RomDisk.h"

#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"


// ----------------------------------------------------------------------------
// Static storage
// ----------------------------------------------------------------------------

unsigned char* RomDisk::ms_pRomDiskBase = NULL;
unsigned int   RomDisk::ms_nRomDiskSize = 0;

// ----------------------------------------------------------------------------
// Methods
// ----------------------------------------------------------------------------

void RomDisk::Init(unsigned char* _pRomDisk)
{
    ms_pRomDiskBase = _pRomDisk;
    ms_nRomDiskSize = 0;

    int  count  = *(int*)_pRomDisk;
    int* pEntry = (int*)(_pRomDisk + 4);
    for (int i = 0; i < count; ++i)
    {
        ms_nRomDiskSize += (unsigned int)pEntry[0];
        pEntry += 2;
    }
}

unsigned char* RomDisk::Load(int _FileID)
{
    int* pHeader = (int*)ms_pRomDiskBase;
    if (_FileID < pHeader[0])
    {
        return ms_pRomDiskBase + pHeader[_FileID * 2 + 2];
    }
    return NULL;
}

int RomDisk::Size(int _FileID)
{
    int* pHeader = (int*)ms_pRomDiskBase;
    if (_FileID < pHeader[0])
    {
        return pHeader[_FileID * 2 + 1];
    }
    return 0;
}

void* RomDisk::LoadTexture(int _FileID)
{
    unsigned char* pData = Load(_FileID);
    uint32         size  = (uint32)Size(_FileID);
    ImageInfo      info;
    return Graphics::CreateTextureFromFile(pData, size, &info, eTextureFormat_UnknownFormat, true);
}

bool RomDisk::MemoryInRomDisk(void* _pMem)
{
    unsigned char* pMem = (unsigned char*)_pMem;
    if ((pMem >= ms_pRomDiskBase) && (pMem < (ms_pRomDiskBase + ms_nRomDiskSize)))
    {
        return true;
    }
    return false;
}
