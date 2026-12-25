// ============================================================================
// Files/Buffer/IBuffer.cpp
// Core binary buffer implementation: aligned allocation, typed read/write,
// peek/poke, seek, wrap/grow/fixed modes, file I/O, base64, MD5, SHA1,
// zlib compress/decompress, fill, copy, and GPU surface transfer.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Hash.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Async.h"


#include "Files/Support/Support_MD5.h"


#include "Files/Support/Support_SHA1.h"


#include "Files/Graphics/Graphics_Surface.h"


#include "Files/Graphics_API/Texture.h"


#include "Files/Graphics_API/Graphics.h"


#include <zlib.h>


// Base64 helpers declared in Files/Support
void base64_encode(const char* bytes_to_encode, unsigned int in_len, char* pBuffer);
void base64_decode(const char* _encoded_string, size_t _out_len, char* _pBuffer, bool _add_null = false);

// Buffer file header magic ('BUFF' little-endian = 0x46465542) and version
static const unsigned int BUFFER_FILE_MAGIC   = 0x46465542u;
static const unsigned int BUFFER_FILE_VERSION = 1u;

// ============================================================================
// Constructors & Destructor
// ============================================================================

IBuffer::IBuffer()
{
    m_pRawMemory      = NULL;
    m_pMemory         = NULL;
    m_Alignment       = 1;
    m_Type            = eBuffer_Format_Grow;
    m_Size            = 0;
    m_RealSize        = 0;
    m_BufferIndex     = 0;
    m_UsedSize        = 0;
    m_AlignmentOffset = 0;
    m_Val.kind        = VALUE_REAL;
    m_Val.v64         = 0;
    m_FreeMemory      = true;
    m_RefCount        = 0;
}

IBuffer::IBuffer(int _size, eBuffer_Format _type, int _alignment)
{
    int align = GetPOW2Alignment(_alignment & 0x1ff);
    m_RealSize        = (unsigned int)(align + _size);
    m_pRawMemory      = MemoryManager::Alloc(m_RealSize, __FILE__, __LINE__, true);
    m_pMemory         = (unsigned char*)(((uintptr_t)m_pRawMemory + (uintptr_t)(align - 1)) & ~(uintptr_t)(align - 1));
    m_Type            = _type;
    m_Size            = _size;
    m_Alignment       = align;
    m_BufferIndex     = 0;
    m_UsedSize        = _size;
    m_AlignmentOffset = 0;
    m_Val.kind        = VALUE_REAL;
    m_Val.v64         = 0;
    m_FreeMemory      = true;
    m_RefCount        = 0;
}

IBuffer::IBuffer(void* _pBuffer, int _size, eBuffer_Format _type, int _alignment, bool _free)
{
    int align = GetPOW2Alignment(_alignment & 0x1ff);
    m_RealSize        = (unsigned int)(align + _size);
    m_pRawMemory      = _pBuffer;
    m_pMemory         = (unsigned char*)_pBuffer;
    m_Type            = _type;
    m_Size            = _size;
    m_Alignment       = align;
    m_BufferIndex     = 0;
    m_UsedSize        = _size;
    m_AlignmentOffset = 0;
    m_Val.kind        = VALUE_REAL;
    m_Val.v64         = 0;
    m_FreeMemory      = _free;
    m_RefCount        = 0;
}

IBuffer::~IBuffer()
{
    if (m_FreeMemory)
    {
        MemoryManager::Free(m_pRawMemory);
    }
    m_pRawMemory = NULL;
    m_pMemory    = NULL;
}

// ============================================================================
// Static Utilities
// ============================================================================

int IBuffer::GetPOW2Alignment(int _size)
{
    int align = 1;
    while (align < _size)
    {
        align *= 2;
        if (align > 1024)
        {
            return 1024;
        }
    }
    return align;
}

int IBuffer::SizeOf(eBuffer_Type _type)
{
    switch (_type)
    {
    case eBuffer_U8:
    case eBuffer_S8:
    case eBuffer_Bool:
        return 1;

    case eBuffer_U16:
    case eBuffer_S16:
    case eBuffer_F16:
        return 2;

    case eBuffer_U32:
    case eBuffer_S32:
    case eBuffer_F32:
        return 4;

    case eBuffer_D64:
    case eBuffer_U64:
        return 8;

    default:
        return 0;
    }
}

int IBuffer::CopyMemoryToBuffer(
    IBuffer*       _pDest,
    unsigned char* _pSrcMem,
    int            _src_mem_size,
    int            _src_offset,
    int            _src_size,
    int            _dest_offset,
    bool           _grow,
    bool           _wrap,
    bool           _src_wrap)
{
    if ((_pDest == NULL) || (_pSrcMem == NULL) || (_src_mem_size <= 0))
    {
        return -1;
    }

    int  srcOffset = _src_offset;
    int  srcSize   = (_src_size < 0) ? _src_mem_size : _src_size;
    bool srcWrap   = _src_wrap;

    if (srcWrap)
    {
        while (srcOffset < 0)
        {
            srcOffset += _src_mem_size;
        }
        while (srcOffset >= _src_mem_size)
        {
            srcOffset -= _src_mem_size;
        }
        if ((srcOffset + srcSize) <= _src_mem_size)
        {
            srcWrap = false;
        }
    }
    else
    {
        if (srcOffset < 0)
        {
            srcOffset = 0;
        }
        if (srcOffset >= _src_mem_size)
        {
            srcOffset = _src_mem_size - 1;
        }
        if ((srcOffset + srcSize) > _src_mem_size)
        {
            srcSize = _src_mem_size - srcOffset;
        }
    }

    int  destOffset = _dest_offset;
    bool destWrap   = _wrap;

    if (_grow)
    {
        if (destOffset < 0)
        {
            destOffset = 0;
        }
        if ((destOffset + srcSize) > _pDest->m_Size)
        {
            _pDest->Resize(destOffset + srcSize);
        }
    }
    else
    {
        if (_pDest->m_Size <= 0)
        {
            return -1;
        }
        if (destWrap)
        {
            while (destOffset < 0)
            {
                destOffset += _pDest->m_Size;
            }
            while (destOffset >= _pDest->m_Size)
            {
                destOffset -= _pDest->m_Size;
            }
            if ((destOffset + srcSize) <= _pDest->m_Size)
            {
                destWrap = false;
            }
        }
        else
        {
            if (destOffset < 0)
            {
                destOffset = 0;
            }
            if (destOffset >= _pDest->m_Size)
            {
                return -1;
            }
            if ((destOffset + srcSize) > _pDest->m_Size)
            {
                srcSize = _pDest->m_Size - destOffset;
            }
        }
    }

    if (srcWrap || destWrap)
    {
        int remaining = srcSize;
        while (remaining > 0)
        {
            int chunk = _pDest->m_Size - destOffset;
            if (remaining < chunk)
            {
                chunk = remaining;
            }
            int srcAvail = _src_mem_size - srcOffset;
            if (srcAvail < chunk)
            {
                chunk = srcAvail;
            }

            memcpy(&_pDest->m_pMemory[destOffset], &_pSrcMem[srcOffset], (size_t)chunk);
            destOffset += chunk;
            srcOffset  += chunk;
            _pDest->UpdateUsedSize(destOffset);

            destOffset %= _pDest->m_Size;
            srcOffset  %= _src_mem_size;
            remaining  -= chunk;
        }
        return destOffset;
    }

    memcpy(&_pDest->m_pMemory[destOffset], &_pSrcMem[srcOffset], (size_t)srcSize);
    int endOffset = destOffset + srcSize;
    _pDest->UpdateUsedSize(endOffset);
    return endOffset;
}

int IBuffer::CopyMemoryToMemory(
    unsigned char* _pDestMem,
    int            _dest_mem_size,
    unsigned char* _pSrcMem,
    int            _src_mem_size,
    int            _src_offset,
    int            _src_size,
    int            _dest_offset,
    bool           _wrap,
    bool           _src_wrap)
{
    if ((_pDestMem == NULL) || (_dest_mem_size <= 0) || (_pSrcMem == NULL) || (_src_mem_size <= 0))
    {
        return -1;
    }

    int  srcOffset = _src_offset;
    int  srcSize   = (_src_size < 0) ? _src_mem_size : _src_size;
    bool srcWrap   = _src_wrap;

    if (srcWrap)
    {
        while (srcOffset < 0)
        {
            srcOffset += _src_mem_size;
        }
        while (srcOffset >= _src_mem_size)
        {
            srcOffset -= _src_mem_size;
        }
        if ((srcOffset + srcSize) <= _src_mem_size)
        {
            srcWrap = false;
        }
    }
    else
    {
        if (srcOffset < 0)
        {
            srcOffset = 0;
        }
        if (srcOffset >= _src_mem_size)
        {
            srcOffset = _src_mem_size - 1;
        }
        if ((srcOffset + srcSize) > _src_mem_size)
        {
            srcSize = _src_mem_size - srcOffset;
        }
    }

    int  destOffset = _dest_offset;
    bool destWrap   = _wrap;

    if (destWrap)
    {
        while (destOffset < 0)
        {
            destOffset += _dest_mem_size;
        }
        while (destOffset >= _dest_mem_size)
        {
            destOffset -= _dest_mem_size;
        }
        if ((destOffset + srcSize) <= _dest_mem_size)
        {
            destWrap = false;
        }
    }
    else
    {
        if (destOffset < 0)
        {
            destOffset = 0;
        }
        if (destOffset >= _dest_mem_size)
        {
            return -1;
        }
        if ((destOffset + srcSize) > _dest_mem_size)
        {
            srcSize = _dest_mem_size - destOffset;
        }
    }

    if (srcWrap || destWrap)
    {
        int remaining = srcSize;
        while (remaining > 0)
        {
            int chunk = _dest_mem_size - destOffset;
            if (remaining < chunk)
            {
                chunk = remaining;
            }
            int srcAvail = _src_mem_size - srcOffset;
            if (srcAvail < chunk)
            {
                chunk = srcAvail;
            }

            memcpy(&_pDestMem[destOffset], &_pSrcMem[srcOffset], (size_t)chunk);
            destOffset = (destOffset + chunk) % _dest_mem_size;
            srcOffset  = (srcOffset + chunk) % _src_mem_size;
            remaining -= chunk;
        }
        return destOffset;
    }

    memcpy(&_pDestMem[destOffset], &_pSrcMem[srcOffset], (size_t)srcSize);
    return destOffset + srcSize;
}

int IBuffer::GetBufferFileHeader(const char* _pURI, BufferFileHeader& _header)
{
    if ((strncmp("http://", _pURI, 7) != 0) && (strncmp("https://", _pURI, 8) != 0))
    {
        int   fileSize = 0;
        char* pData    = NULL;

        if (LoadSave::SaveFileExists(_pURI))
        {
            pData = LoadSave::ReadSaveFile(_pURI, &fileSize);
        }
        else if (LoadSave::BundleFileExists(_pURI))
        {
            pData = LoadSave::ReadBundleFile(_pURI, &fileSize);
        }
        else
        {
            return 0;
        }

        if (pData != NULL)
        {
            BufferFileHeader* pHdr = (BufferFileHeader*)pData;
            if ((pHdr->m_nFileType == BUFFER_FILE_MAGIC) && (pHdr->m_nVersion == BUFFER_FILE_VERSION))
            {
                _header = *pHdr;
                MemoryManager::Free(pData);
                return 1;
            }
            MemoryManager::Free(pData);
        }
    }
    return 0;
}

int IBuffer::GetBufferFileHeaderFromBase64(const char* _pBASE64, BufferFileHeader& _header)
{
    if (_pBASE64 != NULL)
    {
        size_t outLen = ((3 * strlen(_pBASE64)) / 4) + 4;
        char*  pBuf   = (char*)MemoryManager::Alloc(outLen, __FILE__, __LINE__, true);
        base64_decode(_pBASE64, outLen, pBuf, false);
        if (pBuf != NULL)
        {
            BufferFileHeader* pHdr = (BufferFileHeader*)pBuf;
            if ((pHdr->m_nFileType == BUFFER_FILE_MAGIC) && (pHdr->m_nVersion == BUFFER_FILE_VERSION))
            {
                _header = *pHdr;
                MemoryManager::Free(pBuf);
                return 1;
            }
            MemoryManager::Free(pBuf);
        }
    }
    return 0;
}

// ============================================================================
// Core Virtual Read / Write / Peek / Poke / Seek
// ============================================================================

int IBuffer::Write(eBuffer_Type _type, RValue* _pIn)
{
    m_BufferIndex = ((m_BufferIndex + m_AlignmentOffset + m_Alignment - 1) & -m_Alignment) - m_AlignmentOffset;

    if ((m_BufferIndex >= m_Size) && (m_Type == eBuffer_Format_Wrap))
    {
        do
        {
            CalcNextAlignmentOffset();
            m_BufferIndex -= m_Size;
        }
        while (m_BufferIndex >= m_Size);
    }

    if ((m_BufferIndex >= m_Size) && (m_Type != eBuffer_Format_Grow))
    {
        return eBuffer_OutOfSpace;
    }

    unsigned char        localBuf[16];
    const unsigned char* pSrc = localBuf;
    int                  len  = 0;

    switch (_type)
    {
    case eBuffer_U8:
    case eBuffer_S8:
    {
        if (m_BufferIndex >= m_Size)
        {
            if (m_Type == eBuffer_Format_Grow)
            {
                int oldSize = m_Size;
                m_Size = m_BufferIndex;
                Resize(oldSize * 2);
            }
            else if (m_Type == eBuffer_Format_Wrap)
            {
                do
                {
                    CalcNextAlignmentOffset();
                    m_BufferIndex -= m_Size;
                }
                while (m_BufferIndex >= m_Size);
            }
            else
            {
                return eBuffer_OutOfSpace;
            }
        }

        m_pMemory[m_BufferIndex++] = (unsigned char)YYGetInt32(_pIn, 0);
        UpdateUsedSize(m_BufferIndex);
        return 0;
    }

    case eBuffer_U16:
    {
        uint16 v = (uint16)YYGetUint32(_pIn, 0);
        memcpy(localBuf, &v, 2);
        len = 2;
        break;
    }

    case eBuffer_S16:
    {
        int16 v = (int16)YYGetInt32(_pIn, 0);
        memcpy(localBuf, &v, 2);
        len = 2;
        break;
    }

    case eBuffer_U32:
    {
        uint32 v = YYGetUint32(_pIn, 0);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_S32:
    {
        int32 v = YYGetInt32(_pIn, 0);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_F32:
    {
        float v = YYGetFloat(_pIn, 0);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_D64:
    {
        double v = YYGetReal(_pIn, 0);
        memcpy(localBuf, &v, 8);
        len = 8;
        break;
    }

    case eBuffer_Bool:
    {
        localBuf[0] = YYGetBool(_pIn, 0) ? 1 : 0;
        len = 1;
        break;
    }

    case eBuffer_String:
    {
        const char* pStr = YYGetString(_pIn, 0);
        if (pStr == NULL)
        {
            return eBuffer_GeneralError;
        }
        pSrc = (const unsigned char*)pStr;
        len  = (int)strlen(pStr) + 1;
        break;
    }

    case eBuffer_U64:
    {
        int64 v = YYGetInt64(_pIn, 0);
        memcpy(localBuf, &v, 8);
        len = 8;
        break;
    }

    case eBuffer_Text:
    {
        const char* pStr = YYGetString(_pIn, 0);
        if (pStr == NULL)
        {
            return eBuffer_GeneralError;
        }
        pSrc = (const unsigned char*)pStr;
        len  = (int)strlen(pStr);
        break;
    }

    default:
        return eBuffer_GeneralError;
    }

    if (((m_BufferIndex + len) > m_Size) && (m_Type != eBuffer_Format_Wrap))
    {
        if (m_Type != eBuffer_Format_Grow)
        {
            return eBuffer_OutOfSpace;
        }
        int newSize = m_Size;
        while ((m_BufferIndex + len) > newSize)
        {
            newSize *= 2;
        }
        Resize(newSize);
    }

    if (m_Type == eBuffer_Format_Wrap)
    {
        unsigned char* pDst = &m_pMemory[m_BufferIndex];
        for (int i = 0; i < len; ++i)
        {
            *pDst = pSrc[i];
            m_BufferIndex++;
            if (m_BufferIndex < m_Size)
            {
                ++pDst;
            }
            else
            {
                CalcNextAlignmentOffset();
                m_BufferIndex = 0;
                pDst          = m_pMemory;
            }
        }
    }
    else
    {
        if (len > 0)
        {
            unsigned char* pDst = &m_pMemory[m_BufferIndex];
            for (int i = 0; i < len; ++i)
            {
                pDst[i] = pSrc[i];
            }
        }
        m_BufferIndex += len;
    }

    UpdateUsedSize(m_BufferIndex);
    return 0;
}

int IBuffer::Read(eBuffer_Type _type, RValue* _pOut)
{
    _pOut->kind = VALUE_REAL;
    _pOut->val  = 0.0;

    m_BufferIndex = ((m_BufferIndex + m_AlignmentOffset + m_Alignment - 1) & -m_Alignment) - m_AlignmentOffset;

    if ((m_BufferIndex >= m_Size) && (m_Type == eBuffer_Format_Wrap))
    {
        do
        {
            CalcNextAlignmentOffset();
            m_BufferIndex -= m_Size;
        }
        while (m_BufferIndex >= m_Size);
    }

    if (m_BufferIndex >= m_Size)
    {
        _pOut->val = (double)eBuffer_OutOfBounds;
        return eBuffer_GeneralError;
    }

    int len = SizeOf(_type);

    if ((_type == eBuffer_String) || (_type == eBuffer_Text))
    {
        _pOut->kind = VALUE_STRING;
        int   n     = YYstrnlen((const char*)&m_pMemory[m_BufferIndex], m_UsedSize - m_BufferIndex);
        char* pTemp = (char*)MemoryManager::Alloc((size_t)(n + 1), __FILE__, __LINE__, true);
        memcpy(pTemp, &m_pMemory[m_BufferIndex], (size_t)n);
        pTemp[n] = '\0';
        YYCreateString(_pOut, pTemp);
        MemoryManager::Free(pTemp);
        m_BufferIndex += n + 1;
        return 0;
    }

    if (((m_BufferIndex + len) > m_Size) && (m_Type != eBuffer_Format_Wrap))
    {
        _pOut->val = (double)eBuffer_OutOfBounds;
        return eBuffer_GeneralError;
    }

    unsigned char localBuf[16];
    memset(localBuf, 0, sizeof(localBuf));

    if (m_Type == eBuffer_Format_Wrap)
    {
        unsigned char* pSrc = &m_pMemory[m_BufferIndex];
        for (int i = 0; i < len; ++i)
        {
            localBuf[i] = *pSrc;
            m_BufferIndex++;
            if (m_BufferIndex >= m_Size)
            {
                CalcNextAlignmentOffset();
                m_BufferIndex = 0;
                pSrc          = m_pMemory;
            }
            else
            {
                ++pSrc;
            }
        }
    }
    else
    {
        unsigned char* pSrc = &m_pMemory[m_BufferIndex];
        for (int i = 0; i < len; ++i)
        {
            localBuf[i] = pSrc[i];
        }
        m_BufferIndex += len;
    }

    switch (_type)
    {
    case eBuffer_U8:
    case eBuffer_Bool:
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = (int32)(uint8)localBuf[0];
        return 0;

    case eBuffer_S8:
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = (int32)(int8)localBuf[0];
        return 0;

    case eBuffer_U16:
    {
        uint16 v = 0;
        memcpy(&v, localBuf, 2);
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = (int32)v;
        return 0;
    }

    case eBuffer_S16:
    {
        int16 v = 0;
        memcpy(&v, localBuf, 2);
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = (int32)v;
        return 0;
    }

    case eBuffer_U32:
    {
        uint32 v = 0;
        memcpy(&v, localBuf, 4);
        _pOut->kind = VALUE_INT64;
        _pOut->v64  = (int64)(uint64)v;
        return 0;
    }

    case eBuffer_S32:
    {
        int32 v = 0;
        memcpy(&v, localBuf, 4);
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = v;
        return 0;
    }

    case eBuffer_F32:
    {
        float v = 0.0f;
        memcpy(&v, localBuf, 4);
        _pOut->val = (double)v;
        return 0;
    }

    case eBuffer_D64:
    {
        double v = 0.0;
        memcpy(&v, localBuf, 8);
        _pOut->val = v;
        return 0;
    }

    case eBuffer_U64:
    {
        int64 v = 0;
        memcpy(&v, localBuf, 8);
        _pOut->kind = VALUE_INT64;
        _pOut->v64  = v;
        return 0;
    }

    default:
        return eBuffer_GeneralError;
    }
}

void IBuffer::Peek(int _offset, eBuffer_Type _type, RValue* _pOut)
{
    int len = SizeOf(_type);

    if (_offset < 0)
    {
        return;
    }

    unsigned char localBuf[16];
    memset(localBuf, 0, sizeof(localBuf));

    if (m_Type == eBuffer_Format_Wrap)
    {
        int off = _offset;
        while (off >= m_Size)
        {
            off -= m_Size;
        }
        _pOut->kind = VALUE_REAL;

        unsigned char* pSrc = &m_pMemory[off];
        for (int i = 0; i < len; ++i)
        {
            localBuf[i] = *pSrc;
            if (++off >= m_Size)
            {
                off  = 0;
                pSrc = m_pMemory;
            }
            else
            {
                ++pSrc;
            }
        }
    }
    else
    {
        if ((m_Size - len) < _offset)
        {
            return;
        }
        _pOut->kind = VALUE_REAL;

        unsigned char* pSrc = &m_pMemory[_offset];
        for (int i = 0; i < len; ++i)
        {
            localBuf[i] = pSrc[i];
        }
    }

    switch (_type)
    {
    case eBuffer_U8:
    case eBuffer_Bool:
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = (int32)(uint8)localBuf[0];
        break;

    case eBuffer_S8:
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = (int32)(int8)localBuf[0];
        break;

    case eBuffer_U16:
    {
        uint16 v = 0;
        memcpy(&v, localBuf, 2);
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = (int32)v;
        break;
    }

    case eBuffer_S16:
    {
        int16 v = 0;
        memcpy(&v, localBuf, 2);
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = (int32)v;
        break;
    }

    case eBuffer_U32:
    {
        uint32 v = 0;
        memcpy(&v, localBuf, 4);
        _pOut->kind = VALUE_INT64;
        _pOut->v64  = (int64)(uint64)v;
        break;
    }

    case eBuffer_S32:
    {
        int32 v = 0;
        memcpy(&v, localBuf, 4);
        _pOut->kind = VALUE_INT32;
        _pOut->v32  = v;
        break;
    }

    case eBuffer_F32:
    {
        float v = 0.0f;
        memcpy(&v, localBuf, 4);
        _pOut->val = (double)v;
        break;
    }

    case eBuffer_D64:
    {
        double v = 0.0;
        memcpy(&v, localBuf, 8);
        _pOut->val = v;
        break;
    }

    case eBuffer_U64:
    {
        int64 v = 0;
        memcpy(&v, localBuf, 8);
        _pOut->kind = VALUE_INT64;
        _pOut->v64  = v;
        break;
    }

    default:
        _pOut->val = 0.0;
        break;
    }
}

void IBuffer::Poke(int _offset, eBuffer_Type _type, RValue* _pIn)
{
    if (_offset < 0)
    {
        return;
    }

    unsigned char        localBuf[16];
    const unsigned char* pSrc = localBuf;
    int                  len  = 0;

    switch (_type)
    {
    case eBuffer_U8:
    case eBuffer_S8:
    {
        int off = _offset;
        if (m_Type == eBuffer_Format_Wrap)
        {
            while (off >= m_Size)
            {
                off -= m_Size;
            }
        }
        else if (off >= m_Size)
        {
            return;
        }
        m_pMemory[off] = (unsigned char)YYGetInt32(_pIn, 0);
        UpdateUsedSize(off + 1);
        return;
    }

    case eBuffer_U16:
    {
        uint16 v = (uint16)YYGetUint32(_pIn, 0);
        memcpy(localBuf, &v, 2);
        len = 2;
        break;
    }

    case eBuffer_S16:
    {
        int16 v = (int16)YYGetInt32(_pIn, 0);
        memcpy(localBuf, &v, 2);
        len = 2;
        break;
    }

    case eBuffer_U32:
    {
        uint32 v = YYGetUint32(_pIn, 0);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_S32:
    {
        int32 v = YYGetInt32(_pIn, 0);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_F32:
    {
        float v = YYGetFloat(_pIn, 0);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_D64:
    {
        // Preserves original GMS 1.4.9999 Runner behavior: Poke uses YYGetInt64
        // for eBuffer_D64 (and leaves eBuffer_U64 unhandled).
        int64 v = YYGetInt64(_pIn, 0);
        memcpy(localBuf, &v, 8);
        len = 8;
        break;
    }

    case eBuffer_Bool:
    {
        localBuf[0] = YYGetBool(_pIn, 0) ? 1 : 0;
        len = 1;
        break;
    }

    case eBuffer_String:
    {
        const char* pStr = YYGetString(_pIn, 0);
        pSrc = (const unsigned char*)pStr;
        len  = (int)strlen(pStr) + 1;
        break;
    }

    case eBuffer_Text:
    {
        const char* pStr = YYGetString(_pIn, 0);
        pSrc = (const unsigned char*)pStr;
        len  = (int)strlen(pStr);
        break;
    }

    default:
        return;
    }

    int off = _offset;
    if (m_Type == eBuffer_Format_Wrap)
    {
        while (off >= m_Size)
        {
            off -= m_Size;
        }
    }
    else if ((m_Size - len) < off)
    {
        return;
    }

    UpdateUsedSize(off + len);

    if (m_Type == eBuffer_Format_Wrap)
    {
        unsigned char* pDst = &m_pMemory[off];
        for (int i = 0; i < len; ++i)
        {
            *pDst = pSrc[i];
            if (++off < m_Size)
            {
                ++pDst;
            }
            else
            {
                off  = 0;
                pDst = m_pMemory;
            }
        }
    }
    else if (len > 0)
    {
        unsigned char* pDst = &m_pMemory[off];
        for (int i = 0; i < len; ++i)
        {
            pDst[i] = pSrc[i];
        }
    }
}

int IBuffer::Seek(eBuffer_Seek _type, int _val)
{
    switch (_type)
    {
    case eBuffer_Start:
    {
        int pos = (_val >= 0) ? _val : 0;
        m_BufferIndex     = pos;
        m_AlignmentOffset = 0;
        return pos;
    }

    case eBuffer_Relative:
    {
        int pos = m_BufferIndex + _val;
        if (m_Type != eBuffer_Format_Wrap)
        {
            if (pos < 0)
            {
                pos = 0;
            }
            m_BufferIndex = pos;
            return pos;
        }

        while (pos < 0)
        {
            CalcPrevAlignmentOffset();
            pos += m_Size;
        }
        while (pos >= m_Size)
        {
            CalcNextAlignmentOffset();
            pos -= m_Size;
        }
        m_BufferIndex = pos;
        return pos;
    }

    case eBuffer_End:
    {
        int delta = (_val >= 0) ? _val : 0;
        if (delta > m_Size)
        {
            delta = m_Size;
        }
        int pos = m_Size - delta;
        m_BufferIndex     = pos;
        m_AlignmentOffset = 0;
        return pos;
    }

    default:
        return m_BufferIndex;
    }
}

// ============================================================================
// File I/O, Compression, Base64, and Hashing
// ============================================================================

int IBuffer::SaveToFileInMemory(char** _pOutBuffer, int* _pOutFileSize, int _offset, int _size, int _wrap)
{
    if ((_pOutBuffer == NULL) || (_pOutFileSize == NULL))
    {
        return 0;
    }

    int off = _offset;
    int len = _size;

    if (_wrap != 0)
    {
        while (off < 0)
        {
            off += m_Size;
        }
        while (off >= m_Size)
        {
            off -= m_Size;
        }
        if (len < 0)
        {
            len = m_Size;
        }

        char* pOut = (char*)MemoryManager::Alloc((size_t)len, __FILE__, __LINE__, true);
        if (len >= m_Size)
        {
            int written   = 0;
            int remaining = len;
            while (remaining > 0)
            {
                int chunk = m_Size - off;
                if (remaining < chunk)
                {
                    chunk = remaining;
                }
                memcpy(&pOut[written], &m_pMemory[off], (size_t)chunk);
                written   += chunk;
                remaining -= chunk;
                off        = 0;
            }
        }
        else
        {
            memcpy(pOut, &m_pMemory[off], (size_t)len);
        }

        *_pOutBuffer   = pOut;
        *_pOutFileSize = len;
        return 1;
    }

    if (off < 0)
    {
        off = 0;
    }
    if (off >= m_Size)
    {
        off = m_Size - 1;
    }
    if (len < 0)
    {
        len = m_Size;
    }
    if ((off + len) > m_Size)
    {
        len = m_Size - off;
    }

    char* pOut = (char*)MemoryManager::Alloc((size_t)len, __FILE__, __LINE__, true);
    memcpy(pOut, &m_pMemory[off], (size_t)len);

    *_pOutBuffer   = pOut;
    *_pOutFileSize = len;
    return 1;
}

int IBuffer::LoadFromFileInMemory(char* _pBuffer, int _filesize, int _src_offset, int _src_size, int _dest_offset)
{
    if (_pBuffer == NULL)
    {
        return 0;
    }

    bool grow = (m_Type == eBuffer_Format_Grow) || (m_Size == 0);
    CopyMemoryToBuffer(
        this,
        (unsigned char*)_pBuffer,
        _filesize,
        _src_offset,
        _src_size,
        _dest_offset,
        grow,
        m_Type == eBuffer_Format_Wrap,
        false);
    return 1;
}

int IBuffer::Save(const char* _pURI, int _offset, int _size)
{
    char* pData    = NULL;
    int   fileSize = 0;

    SaveToFileInMemory(&pData, &fileSize, _offset, _size, 0);
    bool ok = LoadSave::WriteFile(_pURI, pData, fileSize);
    MemoryManager::Free(pData);
    return ok ? 1 : 0;
}

int IBuffer::Load(const char* _pURI, int _src_offset, int _src_size, int _dest_offset)
{
    if ((strncmp("http://", _pURI, 7) != 0) && (strncmp("https://", _pURI, 8) != 0))
    {
        int   fileSize = 0;
        char* pData    = NULL;

        if (LoadSave::SaveFileExists(_pURI))
        {
            pData = LoadSave::ReadSaveFile(_pURI, &fileSize);
        }
        else if (LoadSave::BundleFileExists(_pURI))
        {
            pData = LoadSave::ReadBundleFile(_pURI, &fileSize);
        }
        else
        {
            return 0;
        }

        if (pData != NULL)
        {
            LoadFromFileInMemory(pData, fileSize, _src_offset, _src_size, _dest_offset);
            MemoryManager::Free(pData);
            return 1;
        }
    }
    return 0;
}

unsigned char* IBuffer::Compress(int _offset, int _size, uint32& _resultSize)
{
    char* pSrcData = NULL;
    int   srcSize  = 0;

    SaveToFileInMemory(&pSrcData, &srcSize, _offset, _size, 0);
    if ((pSrcData == NULL) || (srcSize <= 0))
    {
        return NULL;
    }

    uLongf destLen = (uLongf)(srcSize + (srcSize / 100) + 12);
    Bytef* pOut    = (Bytef*)MemoryManager::Alloc((size_t)destLen, __FILE__, __LINE__, true);
    if (compress(pOut, &destLen, (const Bytef*)pSrcData, (uLong)srcSize) == Z_OK)
    {
        _resultSize = (uint32)destLen;
        return (unsigned char*)pOut;
    }
    return NULL;
}

unsigned char* IBuffer::Decompress(uint32& _resultSize)
{
    _resultSize = 0;
    if ((m_pMemory == NULL) || (m_UsedSize <= 0))
    {
        return NULL;
    }

    z_stream strm;
    strm.zalloc   = NULL;
    strm.zfree    = NULL;
    strm.opaque   = NULL;
    strm.next_in  = (Bytef*)m_pMemory;
    strm.avail_in = (uInt)m_UsedSize;

    int ret = inflateInit(&strm);
    if (ret != Z_OK)
    {
        dbg_csol.Output("inflateInit failed with error:{0}\n", ret);
        return NULL;
    }

    size_t chunkSize = (size_t)(m_UsedSize * 2);
    if (chunkSize < 0x2000u)
    {
        chunkSize = 0x2000u;
    }

    size_t         allocSize = chunkSize;
    unsigned char* pOut      = (unsigned char*)MemoryManager::Alloc(allocSize, __FILE__, __LINE__, true);
    strm.next_out  = (Bytef*)pOut;
    strm.avail_out = (uInt)allocSize;

    for (;;)
    {
        ret = inflate(&strm, Z_NO_FLUSH);
        if ((ret != Z_OK) && (ret != Z_STREAM_END))
        {
            dbg_csol.Output("inflate failed with error:{0}\n", ret);
            inflateEnd(&strm);
            return NULL;
        }

        if (strm.avail_out == 0)
        {
            size_t used = (size_t)(strm.next_out - (Bytef*)pOut);
            allocSize  += chunkSize;
            pOut        = (unsigned char*)MemoryManager::ReAlloc(pOut, allocSize, __FILE__, __LINE__, false);
            strm.next_out  = (Bytef*)(pOut + used);
            strm.avail_out = (uInt)(allocSize - used);
        }

        if (ret == Z_STREAM_END)
        {
            inflateEnd(&strm);
            _resultSize = (uint32)strm.total_out;
            return pOut;
        }
    }
}

void IBuffer::Base64encode(RValue* _pOut, int _offset, int _size)
{
    if (_pOut == NULL)
    {
        return;
    }

    char* pData    = NULL;
    int   fileSize = 0;

    SaveToFileInMemory(&pData, &fileSize, _offset, _size, 0);
    char* pEncoded = (char*)MemoryManager::Alloc((size_t)(((4 * fileSize) / 3) + 4), __FILE__, __LINE__, true);
    base64_encode(pData, (unsigned int)fileSize, pEncoded);
    YYCreateString(_pOut, pEncoded);
    MemoryManager::Free(pEncoded);
    MemoryManager::Free(pData);
}

int IBuffer::Base64decode(const char* _pBASE64, int _offset, int _size)
{
    int result = 0;
    if (_pBASE64 != NULL)
    {
        int   outLen = ((int)(3 * strlen(_pBASE64)) / 4) + 4;
        char* pBuf   = (char*)MemoryManager::Alloc((size_t)outLen, __FILE__, __LINE__, true);
        base64_decode(_pBASE64, (size_t)outLen, pBuf, false);
        result = LoadFromFileInMemory(pBuf, outLen, 0, _size, _offset);
        MemoryManager::Free(pBuf);
    }
    return result;
}

void IBuffer::MD5(RValue* _pOut, int _offset, int _size)
{
    if ((_pOut == NULL) || (m_Size == 0))
    {
        return;
    }

    int off = _offset;
    int len = (_size < 0) ? m_Size : _size;

    if (m_Type == eBuffer_Format_Wrap)
    {
        while (off < 0)
        {
            off += m_Size;
        }
        while (off >= m_Size)
        {
            off -= m_Size;
        }
    }
    else
    {
        if (off < 0)
        {
            off = 0;
        }
        if (off >= m_Size)
        {
            off = m_Size - 1;
        }
        if ((off + len) > m_Size)
        {
            len = m_Size - off;
        }
    }

    MD5_CTX ctx;
    MD5Init(&ctx);
    while (len > 0)
    {
        int chunk = m_Size - off;
        if (len < chunk)
        {
            chunk = len;
        }
        MD5Update(&ctx, &m_pMemory[off], (unsigned int)chunk);
        len -= chunk;
        off  = 0;
    }
    MD5Final(&ctx);

    char* pHex = (char*)MemoryManager::Alloc(33, __FILE__, __LINE__, true);
    for (int i = 0; i < 16; ++i)
    {
        sprintf(&pHex[i * 2], "%02x", ctx.digest[i]);
    }
    YYCreateString(_pOut, pHex);
    MemoryManager::Free(pHex);
}

void IBuffer::SHA1(RValue* _pOut, int _offset, int _size)
{
    if (_pOut == NULL)
    {
        return;
    }

    int off = _offset;
    int len = (_size < 0) ? m_Size : _size;

    if (m_Type == eBuffer_Format_Wrap)
    {
        while (off < 0)
        {
            off += m_Size;
        }
        while (off >= m_Size)
        {
            off -= m_Size;
        }
    }
    else
    {
        if (off < 0)
        {
            off = 0;
        }
        if (off >= m_Size)
        {
            off = m_Size - 1;
        }
        if ((off + len) > m_Size)
        {
            len = m_Size - off;
        }
    }

    _pOut->kind = VALUE_STRING;

    SHA1Context ctx;
    SHA1Reset(&ctx);
    while (len > 0)
    {
        int chunk = m_Size - off;
        if (len < chunk)
        {
            chunk = len;
        }
        SHA1Input(&ctx, &m_pMemory[off], (unsigned int)chunk);
        len -= chunk;
        off  = 0;
    }
    SHA1Result(&ctx);

    char* pHex = (char*)MemoryManager::Alloc(45, __FILE__, __LINE__, true);
    sprintf(pHex + 0,  "%08x", ctx.Message_Digest[0]);
    sprintf(pHex + 8,  "%08x", ctx.Message_Digest[1]);
    sprintf(pHex + 16, "%08x", ctx.Message_Digest[2]);
    sprintf(pHex + 24, "%08x", ctx.Message_Digest[3]);
    sprintf(pHex + 32, "%08x", ctx.Message_Digest[4]);
    YYCreateString(_pOut, pHex);
    MemoryManager::Free(pHex);
}

// ============================================================================
// Resize / Copy / Fill
// ============================================================================

void IBuffer::Resize(int _size)
{
    int copyLen = m_Size;
    m_Size     = _size;
    m_RealSize = (unsigned int)(m_Alignment + _size);

    void*          pRaw = MemoryManager::Alloc(m_RealSize, __FILE__, __LINE__, false);
    unsigned char* pNew = (unsigned char*)(((uintptr_t)pRaw + (uintptr_t)(m_Alignment - 1)) & ~(uintptr_t)(m_Alignment - 1));

    if (copyLen > m_Size)
    {
        copyLen = m_Size;
    }
    if (copyLen <= 0)
    {
        memset(pNew, 0, (size_t)m_Size);
    }
    else
    {
        memcpy(pNew, m_pMemory, (size_t)copyLen);
        memset(pNew + copyLen, 0, (size_t)(m_Size - copyLen));
    }

    MemoryManager::Free(m_pRawMemory);
    m_pRawMemory = pRaw;
    m_pMemory    = pNew;

    if (m_BufferIndex >= m_Size)
    {
        m_BufferIndex     = 0;
        m_AlignmentOffset = 0;
    }
    UpdateUsedSize(m_BufferIndex);
}

void IBuffer::Copy(int _src_offset, int _src_size, IBuffer* _pDest, int _dest_off)
{
    if (_pDest == NULL)
    {
        return;
    }

    bool grow = (_pDest->m_Type == eBuffer_Format_Grow) || (_pDest->m_Size == 0);
    CopyMemoryToBuffer(
        _pDest,
        m_pMemory,
        m_Size,
        _src_offset,
        _src_size,
        _dest_off,
        grow,
        _pDest->m_Type == eBuffer_Format_Wrap,
        m_Type == eBuffer_Format_Wrap);
}

void IBuffer::Fill(int _offset, int _size, eBuffer_Type _type, RValue* _pIn, int _stride, bool _fillgaps)
{
    if (m_Size == 0)
    {
        return;
    }

    unsigned char        localBuf[16];
    const unsigned char* pSrc    = localBuf;
    int                  valSize = 0;

    switch (_type)
    {
    case eBuffer_U8:
    case eBuffer_S8:
        localBuf[0] = (unsigned char)YYGetInt32(_pIn, 0);
        valSize     = 1;
        break;

    case eBuffer_U16:
    case eBuffer_S16:
    {
        int16 v = (int16)YYGetInt32(_pIn, 0);
        memcpy(localBuf, &v, 2);
        valSize = 2;
        break;
    }

    case eBuffer_U32:
    case eBuffer_S32:
    {
        int32 v = YYGetInt32(_pIn, 0);
        memcpy(localBuf, &v, 4);
        valSize = 4;
        break;
    }

    case eBuffer_F32:
    {
        float v = YYGetFloat(_pIn, 0);
        memcpy(localBuf, &v, 4);
        valSize = 4;
        break;
    }

    case eBuffer_D64:
    {
        // Preserves original GMS 1.4.9999 Runner behavior: Fill uses YYGetInt64 for eBuffer_D64
        int64 v = YYGetInt64(_pIn, 0);
        memcpy(localBuf, &v, 8);
        valSize = 8;
        break;
    }

    case eBuffer_Bool:
        localBuf[0] = YYGetBool(_pIn, 0) ? 1 : 0;
        valSize     = 1;
        break;

    case eBuffer_String:
    {
        const char* pStr = YYGetString(_pIn, 0);
        pSrc    = (const unsigned char*)pStr;
        valSize = (int)strlen(pStr) + 1;
        break;
    }

    case eBuffer_Text:
    {
        const char* pStr = YYGetString(_pIn, 0);
        pSrc    = (const unsigned char*)pStr;
        valSize = (int)strlen(pStr);
        break;
    }

    default:
        return;
    }

    int fillSize = (_size < 0) ? m_Size : _size;
    int startOff = _offset;

    if (m_Type == eBuffer_Format_Wrap)
    {
        while (startOff < 0)
        {
            startOff += m_Size;
        }
        while (startOff >= m_Size)
        {
            startOff -= m_Size;
        }
    }
    else
    {
        if ((startOff < 0) || (startOff >= m_Size))
        {
            return;
        }
        if ((startOff + fillSize) > m_Size)
        {
            fillSize = m_Size - startOff;
        }
    }

    if (fillSize <= 0)
    {
        return;
    }

    int  endPos    = startOff + fillSize;
    int  curStart  = startOff;
    int  elemSize  = valSize;
    bool useAlign  = (_stride <= 0);
    bool canWrite  = false;

    if (useAlign)
    {
        if (((startOff % m_Alignment) == 0) && (elemSize <= fillSize))
        {
            canWrite = true;
        }
    }
    else
    {
        if (elemSize > _stride)
        {
            elemSize = _stride;
        }
        canWrite = (elemSize <= fillSize);
    }

    int bytesProcessed = 0;
    while (bytesProcessed < fillSize)
    {
        int curPos = curStart;
        int bufOff = curPos % m_Size;

        if (canWrite)
        {
            if (elemSize > 0)
            {
                if ((bufOff + elemSize) <= m_Size)
                {
                    unsigned char* pDst = &m_pMemory[bufOff];
                    for (int i = 0; i < elemSize; ++i)
                    {
                        pDst[i] = pSrc[i];
                    }
                    UpdateUsedSize(bufOff + elemSize);
                }
                else
                {
                    int            wOff = bufOff;
                    unsigned char* pDst = &m_pMemory[wOff];
                    for (int i = 0; i < elemSize; ++i)
                    {
                        *pDst = pSrc[i];
                        ++wOff;
                        if (wOff >= m_Size)
                        {
                            UpdateUsedSize(m_Size);
                            wOff = 0;
                            pDst = m_pMemory;
                        }
                        else
                        {
                            ++pDst;
                        }
                    }
                }
            }
            else if ((bufOff + elemSize) <= m_Size)
            {
                UpdateUsedSize(bufOff + elemSize);
            }

            curPos         += elemSize;
            bytesProcessed += elemSize;
            if (bytesProcessed >= fillSize)
            {
                return;
            }
            bufOff = curPos % m_Size;
        }

        int nextStart = useAlign
            ? ((curPos + m_Alignment - 1) & -m_Alignment)
            : (curStart + _stride);

        if (nextStart > endPos)
        {
            nextStart = endPos;
        }

        int gapLen = nextStart - curPos;
        curStart   = nextStart;

        if (_fillgaps)
        {
            if ((bufOff + gapLen) <= m_Size)
            {
                memset(&m_pMemory[bufOff], 0, (size_t)gapLen);
                UpdateUsedSize(bufOff + gapLen);
            }
            else
            {
                int rem  = gapLen;
                int wOff = bufOff;
                while (rem > 0)
                {
                    int chunk = m_Size - wOff;
                    if (rem < chunk)
                    {
                        chunk = rem;
                    }
                    memset(&m_pMemory[wOff], 0, (size_t)chunk);
                    UpdateUsedSize(wOff + chunk);
                    wOff = (wOff + chunk) % m_Size;
                    rem -= chunk;
                }
            }
        }
        else
        {
            UpdateUsedSize(bufOff + gapLen);
        }

        bytesProcessed += gapLen;
        canWrite        = ((bytesProcessed + elemSize) <= fillSize);
    }
}

// ============================================================================
// Surface <-> Buffer Transfer
// ============================================================================

void IBuffer::GetSurface(int _surface, int _mode, int _offset, int _modulo)
{
    (void)_mode;
    if (!GR_Surface_Exists(_surface))
    {
        return;
    }

    int width  = GR_Surface_Get_Width(_surface);
    int height = GR_Surface_Get_Height(_surface);
    int rowBytes = width * 4;

    if (m_Size < (_offset + (rowBytes * height)))
    {
        return;
    }

    RSurface* pSurf = g_surfaces.Find((unsigned int)_surface);
    void*     pNativeSurf = GR_Texture_Get_Surface(pSurf->tex);
    unsigned char* pPixels = Graphics::Surface_GrabRect(pNativeSurf, 0, 0, width, height);

    if (height > 0)
    {
        unsigned char* pDst = &m_pMemory[_offset];
        unsigned char* pSrc = pPixels;
        int            dstStep = rowBytes + _modulo;
        for (int y = 0; y < height; ++y)
        {
            memcpy(pDst, pSrc, (size_t)rowBytes);
            pDst += dstStep;
            pSrc += rowBytes;
        }
    }

    MemoryManager::Free(pPixels);
}

void IBuffer::SetSurface(int _surface, int _offset, int _modulo)
{
    (void)_modulo;
    if (!GR_Surface_Exists(_surface))
    {
        return;
    }

    int width  = GR_Surface_Get_Width(_surface);
    int height = GR_Surface_Get_Height(_surface);

    if (m_Size < (_offset + (4 * width * height)))
    {
        return;
    }

    RSurface* pSurf       = g_surfaces.Find((unsigned int)_surface);
    void*     pNativeSurf = GR_Texture_Get_Surface(pSurf->tex);
    Graphics::Surface_SetRect(&m_pMemory[_offset], pNativeSurf, 0, 0, width, height);
}

// ============================================================================
// String & Raw Block I/O
// ============================================================================

int IBuffer::Write(const char* _pIn)
{
    if (_pIn == NULL)
    {
        // Original Runner writes a 1-byte EOT sentinel string ("\x04") when NULL
        char* pSentinel = (char*)alloca(2);
        pSentinel[0] = 0x04;
        pSentinel[1] = 0x00;
        _pIn = pSentinel;
    }

    YYCreateString(&m_Val, _pIn);
    int ret = Write(eBuffer_String, &m_Val);
    FREE_RValue(&m_Val);
    return ret;
}

const char* IBuffer::ReadString()
{
    Read(eBuffer_String, &m_Val);
    const char* pRet = NULL;
    if (((m_Val.kind & MASK_KIND_RVALUE) == VALUE_STRING) && (m_Val.pRefString != NULL))
    {
        const char* pStr = m_Val.pRefString->get();
        if (pStr != NULL)
        {
            pRet = YYStrDup(pStr);
        }
    }
    FREE_RValue(&m_Val);
    return pRet;
}

size_t IBuffer::Write(const void* _ptr, size_t _size, size_t _count)
{
    if (_ptr == NULL)
    {
        return 0;
    }

    int totalBytes = (int)(_size * _count);
    if (totalBytes <= 0)
    {
        return 0;
    }

    const unsigned char* pSrc = (const unsigned char*)_ptr;
    int pos = m_BufferIndex;

    if (m_Type == eBuffer_Format_Grow)
    {
        if (pos < 0)
        {
            pos = 0;
        }
        if ((pos + totalBytes) > m_Size)
        {
            Resize(pos + totalBytes);
        }
        memcpy(&m_pMemory[pos], pSrc, (size_t)totalBytes);
        pos += totalBytes;
        UpdateUsedSize(pos);
        m_BufferIndex = pos;
        return (size_t)totalBytes;
    }

    if (m_Size <= 0)
    {
        return 0;
    }

    if (m_Type == eBuffer_Format_Wrap)
    {
        while (pos < 0)
        {
            pos += m_Size;
        }
        while (pos >= m_Size)
        {
            pos -= m_Size;
        }

        if ((pos + totalBytes) > m_Size)
        {
            int written   = 0;
            int remaining = totalBytes;
            while (remaining > 0)
            {
                int chunk = m_Size - pos;
                if (remaining < chunk)
                {
                    chunk = remaining;
                }
                int srcLeft = totalBytes - written;
                if (srcLeft < chunk)
                {
                    chunk = srcLeft;
                }
                memcpy(&m_pMemory[pos], &pSrc[written], (size_t)chunk);
                pos += chunk;
                UpdateUsedSize(pos);
                pos       %= m_Size;
                written   += chunk;
                remaining -= chunk;
            }
            m_BufferIndex = pos;
            return (size_t)totalBytes;
        }

        memcpy(&m_pMemory[pos], pSrc, (size_t)totalBytes);
        pos += totalBytes;
        UpdateUsedSize(pos);
        m_BufferIndex = pos;
        return (size_t)totalBytes;
    }

    if (pos < 0)
    {
        pos = 0;
    }
    if (pos >= m_Size)
    {
        return 0;
    }

    if ((pos + totalBytes) > m_Size)
    {
        totalBytes = m_Size - pos;
    }
    memcpy(&m_pMemory[pos], pSrc, (size_t)totalBytes);
    pos += totalBytes;
    UpdateUsedSize(pos);
    m_BufferIndex = pos;
    return (size_t)totalBytes;
}

size_t IBuffer::Read(const void* _ptr, size_t _size, size_t _count)
{
    if (_ptr == NULL)
    {
        return 0;
    }

    int totalBytes = (int)(_size * _count);
    if (totalBytes <= 0)
    {
        return 0;
    }

    unsigned char* pDst = (unsigned char*)_ptr;
    int pos = m_BufferIndex;

    if (m_Type == eBuffer_Format_Wrap)
    {
        while (pos < 0)
        {
            pos += m_Size;
        }
        while (pos >= m_Size)
        {
            pos -= m_Size;
        }

        if ((pos + totalBytes) > m_Size)
        {
            int readOff   = 0;
            int remaining = totalBytes;
            while (remaining > 0)
            {
                int chunk = m_Size - pos;
                if (remaining < chunk)
                {
                    chunk = remaining;
                }
                memcpy(&pDst[readOff], &m_pMemory[pos], (size_t)chunk);
                readOff   += chunk;
                pos        = (pos + chunk) % m_Size;
                remaining -= chunk;
            }
            m_BufferIndex = pos;
            return (size_t)totalBytes;
        }

        memcpy(pDst, &m_pMemory[pos], (size_t)totalBytes);
        pos += totalBytes;
        m_BufferIndex = pos;
        return (size_t)totalBytes;
    }

    if (pos < 0)
    {
        pos = 0;
    }
    if (pos >= m_Size)
    {
        return 0;
    }

    if ((pos + totalBytes) > m_Size)
    {
        totalBytes = m_Size - pos;
    }
    memcpy(pDst, &m_pMemory[pos], (size_t)totalBytes);
    pos += totalBytes;
    m_BufferIndex = pos;
    return (size_t)totalBytes;
}
