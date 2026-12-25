// ============================================================================
// Files/Support/Support_Stream.cpp
// In-memory stream (CStream) implementation, zlib stream compression/
// decompression, legacy GM8 encryption/decryption, and hex serialization.
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/IO/LoadSave.h"
#include "Files/Platform/IBitmap.h"
#include "Files/Support/Support_Stream.h"

#include <zlib.h>

// ============================================================================
// Legacy cipher lookup tables (Files/Support/Support_Stream.cpp)
// ============================================================================

namespace Support_Stream
{
    Byte map1[256];
    Byte map2[256];
}

static const char g_StreamHexChars[] = "0123456789ABCDEF";

// ============================================================================
// CStream construction / destruction / memory management
// ============================================================================

CStream::CStream(int _size)
{
    m_ReadOnly                = false;
    internal_buffer_size      = (int64)(unsigned int)_size;
    internal_current_position = 0;
    internal_buffer           = NULL;
    if (_size != 0)
    {
        internal_buffer = MemoryManager::ReAlloc(NULL, (size_t)_size);
    }
}

CStream::~CStream()
{
    Clear();
}

void CStream::Clear()
{
    if (!m_ReadOnly && internal_buffer != NULL)
    {
        MemoryManager::Free(internal_buffer);
        internal_buffer      = NULL;
        internal_buffer_size = 0;
    }
}

void CStream::Free()
{
    CStream* volatile pSelf = this;
    if (pSelf != NULL)
    {
        delete pSelf;
    }
}

void CStream::SetPosition(const int Value)
{
    internal_current_position = (int64)(unsigned int)Value;
}

void* CStream::GetMemory()
{
    return internal_buffer;
}

int CStream::GetPosition()
{
    return (int)internal_current_position;
}

int CStream::GetSize()
{
    return (int)internal_buffer_size;
}

// ============================================================================
// CStream::_AllocExtraSpace (0x0066ba10)
// ============================================================================

int CStream::_AllocExtraSpace(int count)
{
    if (count <= 0)
    {
        return 0;
    }

    int64 avail = internal_buffer_size - internal_current_position;
    if ((int64)count <= avail)
    {
        return count;
    }

    int64 newSize = internal_current_position + (int64)(unsigned int)count;
    int64 doubled = internal_buffer_size * 2;
    if (newSize < doubled)
    {
        newSize = doubled;
    }

    void* pNew = MemoryManager::ReAlloc(internal_buffer, (size_t)newSize);
    internal_buffer      = pNew;
    internal_buffer_size = (int64)(unsigned int)newSize;
    if (pNew == NULL)
    {
        return 0;
    }
    return count;
}

// ============================================================================
// CStream::CopyFrom (0x0066b2c0, 0x0066b690)
// ============================================================================

int64 CStream::CopyFrom(CStream* _pSource, int64 Count, bool _readonly)
{
    m_ReadOnly = _readonly;
    if (Count == 0)
    {
        _pSource->internal_current_position = 0;
        int   srcSize = (int)_pSource->internal_buffer_size;
        int64 written = 0;
        if (srcSize > 0 && _pSource->internal_buffer != NULL)
        {
            written = (int64)Write(_pSource->internal_buffer, srcSize);
        }
        _pSource->internal_current_position = (int64)(unsigned int)_pSource->internal_buffer_size;
        return written;
    }

    int64 copied = 0;
    if (_readonly)
    {
        internal_buffer           = (char*)_pSource->internal_buffer + (unsigned int)_pSource->internal_current_position;
        internal_buffer_size      = (int64)(unsigned int)Count;
        internal_current_position = (int64)(unsigned int)Count;
        copied                    = (int64)(unsigned int)Count;
    }
    else
    {
        int64 avail = (int64)((int)_pSource->internal_buffer_size - (int)_pSource->internal_current_position);
        int64 toCopy = Count;
        if (avail < toCopy)
        {
            toCopy = avail;
        }
        int nCopy = (int)toCopy;
        if (nCopy > 0)
        {
            char* pSrc = (char*)_pSource->internal_buffer + (unsigned int)_pSource->internal_current_position;
            if (pSrc != NULL)
            {
                copied = (int64)Write(pSrc, nCopy);
            }
        }
        Count = (int64)(unsigned int)nCopy;
    }

    _pSource->internal_current_position = (int64)(unsigned int)((unsigned int)_pSource->internal_current_position + (unsigned int)Count);
    return copied;
}

int64 CStream::CopyFrom(CStream* _pSource, int64 Count)
{
    return CopyFrom(_pSource, Count, false);
}

// ============================================================================
// CStream::LoadFromMemory / LoadFromFile / SaveToFile
// ============================================================================

void CStream::LoadFromMemory(void* _pMemory, int64 _size)
{
    internal_buffer           = _pMemory;
    internal_buffer_size      = (int64)(unsigned int)_size;
    internal_current_position = 0;
}

void CStream::LoadFromFile(const String FileName, int _fileoffset)
{
    if (internal_buffer != NULL && !m_ReadOnly)
    {
        MemoryManager::Free(internal_buffer);
        internal_buffer      = NULL;
        internal_buffer_size = 0;
    }

    int   fileSize = 0;
    char* pData    = NULL;
    if (LoadSave::SaveFileExists(FileName))
    {
        pData = LoadSave::ReadSaveFile(FileName, &fileSize);
    }
    else if (LoadSave::BundleFileExists(FileName))
    {
        pData = LoadSave::ReadBundleFile(FileName, &fileSize);
    }
    else
    {
        return;
    }

    if (pData != NULL)
    {
        size_t copyLen = (size_t)(fileSize - _fileoffset);
        internal_buffer_size = (int64)(unsigned int)copyLen;
        void* pDest = MemoryManager::Alloc(copyLen, __FILE__, __LINE__, true);
        internal_buffer = pDest;
        memcpy(pDest, pData + _fileoffset, copyLen);
        MemoryManager::Free(pData);
    }
}

void CStream::SaveToFile(const String FileName)
{
    if (internal_buffer != NULL)
    {
        FILE* f = fopen(FileName, "wb");
        if (f != NULL)
        {
            fwrite(internal_buffer, (size_t)internal_current_position, 1, f);
            fclose(f);
        }
    }
}

// ============================================================================
// CStream::ReadBuffer / Seek / WriteBuffer / Read / Write
// ============================================================================

int CStream::ReadBuffer(void* Buffer, int Count)
{
    if (Buffer == NULL)
    {
        return 0;
    }

    int   n     = Count;
    int64 avail = internal_buffer_size - internal_current_position;
    if ((int64)Count > avail)
    {
        n = (int)internal_buffer_size - (int)internal_current_position;
    }

    if (n > 0)
    {
        memcpy(Buffer, (char*)internal_buffer + (unsigned int)internal_current_position, (size_t)n);
        internal_current_position = (int64)(unsigned int)((unsigned int)internal_current_position + (unsigned int)n);
        return n;
    }
    return 0;
}

int CStream::Seek(int Offset, short Origin)
{
    switch (Origin)
    {
    case soFromBeginning:
        internal_current_position = (int64)(unsigned int)Offset;
        return Offset;
    case soFromCurrent:
        internal_current_position += (int64)Offset;
        return (int)internal_current_position;
    case soFromEnd:
    {
        unsigned int pos = (unsigned int)internal_buffer_size + (unsigned int)Offset;
        internal_current_position = (int64)pos;
        return (int)pos;
    }
    default:
        return (int)internal_current_position;
    }
}

int CStream::WriteBuffer(void* Buffer, int Count)
{
    if (Count <= 0 || Buffer == NULL)
    {
        return 0;
    }

    if (_AllocExtraSpace(Count) == 0)
    {
        return 0;
    }

    memcpy((char*)internal_buffer + (unsigned int)internal_current_position, Buffer, (size_t)Count);
    internal_current_position += (int64)Count;
    return Count;
}

int CStream::Write(void* Buffer, int Count)
{
    return WriteBuffer(Buffer, Count);
}

int CStream::Read(void* Buffer, int Count)
{
    return ReadBuffer(Buffer, Count);
}

// ============================================================================
// Typed readers (0x0066bb50 .. 0x0066bee0)
// ============================================================================

int CStream::ReadInteger()
{
    int pos = (int)internal_current_position;
    if (pos >= (int)internal_buffer_size)
    {
        return 0;
    }

    const unsigned char* p = (const unsigned char*)internal_buffer + pos;
    int val = ((int)p[0]) | ((int)p[1] << 8) | ((int)p[2] << 16) | ((int)p[3] << 24);
    internal_current_position += 4;
    return val;
}

int64 CStream::ReadInteger64()
{
    int pos = (int)internal_current_position;
    if (pos >= (int)internal_buffer_size)
    {
        return 0;
    }

    const unsigned char* p = (const unsigned char*)internal_buffer + pos;
    uint32 lo = ((uint32)p[0]) | ((uint32)p[1] << 8) | ((uint32)p[2] << 16) | ((uint32)p[3] << 24);
    uint32 hi = ((uint32)p[4]) | ((uint32)p[5] << 8) | ((uint32)p[6] << 16) | ((uint32)p[7] << 24);
    internal_current_position += 8;
    return (int64)(((uint64)hi << 32) | (uint64)lo);
}

double CStream::ReadReal()
{
    int pos = (int)internal_current_position;
    if (pos >= (int)internal_buffer_size)
    {
        return 0.0;
    }

    double val = 0.0;
    memcpy(&val, (const char*)internal_buffer + pos, sizeof(double));
    internal_current_position += 8;
    return val;
}

void CStream::ReadString(String& Result)
{
    int len = 0;
    if (Read(&len, 4) > 0 && len == 0)
    {
        Result = NULL;
        return;
    }

    char* pStr = (char*)MemoryManager::Alloc((size_t)(len + 1), __FILE__, __LINE__, true);
    if (pStr != NULL)
    {
        Read(pStr, len);
    }
    Result = pStr;
}

char* CStream::ReadString()
{
    int len = 0;
    if (Read(&len, 4) > 0 && len == 0)
    {
        return NULL;
    }

    char* pStr = (char*)MemoryManager::Alloc((size_t)(len + 1), __FILE__, __LINE__, true);
    if (pStr != NULL)
    {
        Read(pStr, len);
    }
    return pStr;
}

bool CStream::ReadBoolean()
{
    int pos = (int)internal_current_position;
    if (pos >= (int)internal_buffer_size)
    {
        return false;
    }

    const unsigned char* p = (const unsigned char*)internal_buffer + pos;
    int val = ((int)p[0]) | ((int)p[1] << 8) | ((int)p[2] << 16) | ((int)p[3] << 24);
    internal_current_position += 4;
    return val != 0;
}

CStream* CStream::ReadStream()
{
    CStream* pSub = new CStream(0);
    int      len  = ReadInteger();
    pSub->CopyFrom(this, (int64)len, false);
    pSub->internal_current_position = 0;
    return pSub;
}

// ============================================================================
// Typed writers (0x0066bfa0 .. 0x0066c430)
// ============================================================================

void CStream::WriteInteger(int val)
{
    _AllocExtraSpace(4);
    int pos = (int)internal_current_position;
    if (pos < (int)internal_buffer_size)
    {
        memcpy((char*)internal_buffer + pos, &val, sizeof(int));
        internal_current_position += 4;
    }
}

void CStream::WriteInteger64(int64 val)
{
    _AllocExtraSpace(8);
    int pos = (int)internal_current_position;
    if (pos < (int)internal_buffer_size)
    {
        memcpy((char*)internal_buffer + pos, &val, sizeof(int64));
        internal_current_position += 8;
    }
}

void CStream::WriteReal(double val)
{
    _AllocExtraSpace(8);
    int pos = (int)internal_current_position;
    if (pos < (int)internal_buffer_size)
    {
        memcpy((char*)internal_buffer + pos, &val, sizeof(double));
        internal_current_position += 8;
    }
}

void CStream::WriteString(String val)
{
    int len = (val != NULL) ? (int)strlen(val) : 0;
    WriteBuffer(&len, 4);
    if (len > 0 && val != NULL)
    {
        WriteBuffer((void*)val, len);
    }
}

void CStream::WriteBoolean(bool val)
{
    _AllocExtraSpace(4);
    int pos = (int)internal_current_position;
    if (pos < (int)internal_buffer_size)
    {
        unsigned char* p = (unsigned char*)internal_buffer + pos;
        p[0] = val ? 1 : 0;
        p[1] = 0;
        p[2] = 0;
        p[3] = 0;
        internal_current_position += 4;
    }
}

void CStream::WriteStream(CStream* str)
{
    (void)str;
}

void CStream::WriteBitmap(IBitmap* bbb)
{
    (void)bbb;
}

// ============================================================================
// CStream::ReadBitmap (0x0066c500)
// ============================================================================

IBitmap* CStream::ReadBitmap()
{
    int hasBitmap = ReadInteger();
    if (hasBitmap == 0)
    {
        return NULL;
    }

    IBitmap* pBmp = IBitmap::Create();
    CStream* pSub = ReadCompressedStream();
    pBmp->LoadFromStream(pSub);
    if (pSub != NULL)
    {
        delete pSub;
    }
    return pBmp;
}

// ============================================================================
// Zlib allocation & stream compression/decompression (0x0066c730 .. 0x0066d040)
// ============================================================================

void* MyZAlloc(void* pOpaque, unsigned int items, unsigned int size)
{
    (void)pOpaque;
    return MemoryManager::Alloc((size_t)(items * size), __FILE__, __LINE__, true);
}

void MyZFree(void* pOpaque, void* p)
{
    (void)pOpaque;
    MemoryManager::Free(p);
}

int ZDecompressStream(CStream& source, CStream& dest)
{
    const int CHUNK = 16384;
    unsigned char in[CHUNK];
    unsigned char out[CHUNK];

    z_stream strm;
    strm.zalloc   = MyZAlloc;
    strm.zfree    = MyZFree;
    strm.opaque   = NULL;
    strm.avail_in = 0;
    strm.next_in  = NULL;

    int ret = inflateInit_(&strm, ZLIB_VERSION, (int)sizeof(z_stream));
    if (ret != Z_OK)
    {
        return ret;
    }

    do
    {
        memset(in, 0, sizeof(in));
        memset(out, 0, sizeof(out));

        strm.avail_in = (uInt)source.Read(in, CHUNK);
        if (strm.avail_in == 0)
        {
            break;
        }
        strm.next_in = in;

        do
        {
            strm.avail_out = CHUNK;
            strm.next_out  = out;
            ret = inflate(&strm, Z_NO_FLUSH);
            switch (ret)
            {
            case Z_NEED_DICT:
                ret = Z_DATA_ERROR;
                // fall through
            case Z_DATA_ERROR:
            case Z_MEM_ERROR:
                inflateEnd(&strm);
                return ret;
            default:
                break;
            }

            int have = CHUNK - (int)strm.avail_out;
            if (dest.Write(out, have) != have)
            {
                inflateEnd(&strm);
                return Z_ERRNO;
            }
        }
        while (strm.avail_out == 0);
    }
    while (ret != Z_STREAM_END);

    inflateEnd(&strm);
    return (ret == Z_STREAM_END) ? Z_OK : Z_DATA_ERROR;
}

int ZCompressStream(CStream& source, CStream& dest, int level)
{
    const int CHUNK = 16384;
    unsigned char in[CHUNK];
    unsigned char out[CHUNK];

    z_stream strm;
    strm.zalloc = NULL;
    strm.zfree  = NULL;
    strm.opaque = NULL;

    int ret = deflateInit_(&strm, level, ZLIB_VERSION, (int)sizeof(z_stream));
    if (ret != Z_OK)
    {
        return ret;
    }

    int flush = Z_NO_FLUSH;
    do
    {
        strm.avail_in = (uInt)source.Read(in, CHUNK);
        flush = (source.GetPosition() >= source.GetSize()) ? Z_FINISH : Z_NO_FLUSH;
        strm.next_in = in;

        do
        {
            strm.avail_out = CHUNK;
            strm.next_out  = out;
            ret = deflate(&strm, flush);
            (void)ret;

            int have = CHUNK - (int)strm.avail_out;
            if (dest.Write(out, have) != have)
            {
                deflateEnd(&strm);
                return Z_ERRNO;
            }
        }
        while (strm.avail_out == 0);
    }
    while (flush != Z_FINISH);

    deflateEnd(&strm);
    return Z_OK;
}

void CStream::SkipCompressedStream()
{
    int len = ReadInteger();
    internal_current_position = (int64)(unsigned int)((unsigned int)internal_current_position + (unsigned int)len);
}

CStream* CStream::ReadCompressedStream()
{
    CStream* pDest = new CStream(0);
    CStream* pSrc  = new CStream(0);
    int      len   = ReadInteger();

    pSrc->CopyFrom(this, (int64)len, true);
    pSrc->internal_current_position = 0;

    dbg_csol.Output("ZDecompressStream %d\n", len);
    if (ZDecompressStream(*pSrc, *pDest) == Z_OK)
    {
        dbg_csol.Output("Done ZDecompressStream\n");
        delete pSrc;
        pDest->internal_current_position = 0;
        return pDest;
    }

    return NULL;
}

void CStream::WriteCompressedStream(CStream* str)
{
    int savedPos = (int)str->internal_current_position;
    str->internal_current_position = 0;

    CStream* pComp = new CStream(0);
    ZCompressStream(*str, *pComp, Z_DEFAULT_COMPRESSION);
    pComp->internal_current_position = 0;

    int compSize = (int)pComp->internal_buffer_size;
    WriteInteger(compSize);
    CopyFrom(pComp, (int64)compSize, false);

    delete pComp;
    str->internal_current_position = (int64)(unsigned int)savedPos;
}

// ============================================================================
// Legacy GM8 stream decryption (0x0066cae0, 0x0066d1f0 .. 0x0066d6c0)
// ============================================================================

CStream* CStream::ReadEncryptedStream()
{
    int skip1 = ReadInteger();
    int skip2 = ReadInteger();

    for (int i = 0; i < skip1; ++i)
    {
        ReadInteger();
    }

    Byte table1[256];
    Read(table1, 256);

    for (int i = 0; i < skip2; ++i)
    {
        ReadInteger();
    }

    Byte table2[256];
    for (int i = 0; i < 256; ++i)
    {
        table2[table1[i]] = (Byte)i;
    }

    int      length = ReadInteger();
    CStream* pOut   = new CStream(0);
    pOut->CopyFrom(this, (int64)length, false);

    Byte* pData = (Byte*)pOut->internal_buffer;
    for (int i = length - 1; i > 0; --i)
    {
        pData[i] = (Byte)(table2[pData[i]] - pData[i - 1] - i);
    }

    for (int i = length - 1; i >= 0; --i)
    {
        int j = i - (int)table1[i % 256];
        if (j < 0)
        {
            j = 0;
        }
        Byte tmp = pData[i];
        pData[i] = pData[j];
        pData[j] = tmp;
    }

    pOut->internal_current_position = 0;
    return pOut;
}

void SetKey(int key)
{
    int a = 6 + (key % 250);
    int b = key / 250;
    if (a < 0)
    {
        a += 256;
    }
    if (b < 0)
    {
        b += 256;
    }

    for (int i = 0; i < 256; ++i)
    {
        Support_Stream::map1[i] = (Byte)i;
        Support_Stream::map2[i] = (Byte)i;
    }

    int t = a + b;
    for (int i = 0; i < 10000; ++i)
    {
        int  p   = (t % 254) + 1;
        Byte tmp = Support_Stream::map1[p];
        Support_Stream::map1[p]     = Support_Stream::map1[p + 1];
        Support_Stream::map1[p + 1] = tmp;
        t += a;
    }

    for (int i = 1; i < 256; ++i)
    {
        Support_Stream::map2[Support_Stream::map1[i]] = (Byte)i;
    }
}

void CStream::Encrypt(int key, int pos, int count)
{
    (void)key;
    (void)pos;
    (void)count;
}

void CStream::Decrypt(int key, int pos, int count)
{
    SetKey(key);
    if (count <= 0)
    {
        count = (int)internal_buffer_size - pos;
    }
    Byte* pData = (Byte*)internal_buffer;
    for (int i = pos; i < pos + count; ++i)
    {
        pData[i] = Support_Stream::map2[pData[i]];
    }
}

void CStream::Encrypt2(int key, int pos, int count)
{
    (void)key;
    (void)pos;
    (void)count;
}

void CStream::Decrypt2(int key, int pos, int count)
{
    SetKey(key);
    if (count <= 0)
    {
        count = (int)internal_buffer_size - pos;
    }
    Byte* pData = (Byte*)internal_buffer;
    for (int i = pos; i < pos + count; ++i)
    {
        pData[i] = (Byte)(Support_Stream::map2[pData[i]] - i);
    }
}

int CStream::CheckSum()
{
    return 0;
}

// ============================================================================
// Hex string serialization (0x0066d6d0 .. 0x0066d941)
// ============================================================================

char IntToHex(int _i)
{
    return g_StreamHexChars[_i & 0xF];
}

void CStream::ConvertToString(String& Result)
{
    Result = NULL;
    if (internal_current_position <= 0)
    {
        return;
    }

    char* pOut = (char*)MemoryManager::Alloc((size_t)(2 * (int)internal_current_position + 1), __FILE__, __LINE__, true);
    int   n    = (int)internal_current_position;
    const unsigned char* pSrc = (const unsigned char*)internal_buffer;
    for (int i = 0; i < n; ++i)
    {
        unsigned char b = pSrc[i];
        pOut[2 * i]     = IntToHex(b >> 4);
        pOut[2 * i + 1] = IntToHex(b & 0xF);
    }
    pOut[2 * n] = '\0';
    Result = pOut;
}

int Hex2Int(char _c)
{
    return (_c & 0xF) + ((_c & 0x40) ? 9 : 0);
}

bool isHexdigit(char _c)
{
    return ((unsigned char)(_c - '0') < 10u) ||
           ((unsigned char)(_c - 'A') < 6u)  ||
           ((unsigned char)(_c - 'a') < 6u);
}

void CStream::ConvertFromString(String str)
{
    size_t slen = strlen(str);
    if (slen == 0)
    {
        return;
    }

    int validChars = 0;
    for (size_t i = 0; i < slen; i += 2)
    {
        if (isHexdigit(str[i]) && isHexdigit(str[i + 1]))
        {
            validChars += 2;
        }
    }

    internal_buffer_size      = (int64)(unsigned int)(validChars / 2);
    internal_buffer           = MemoryManager::ReAlloc(internal_buffer, (size_t)(validChars / 2));
    internal_current_position = 0;

    unsigned char* pDst = (unsigned char*)internal_buffer;
    for (int i = 0; i < validChars; i += 2)
    {
        pDst[i / 2] = (unsigned char)((Hex2Int(str[i]) << 4) + Hex2Int(str[i + 1]));
    }
}
