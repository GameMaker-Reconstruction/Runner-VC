#ifndef __SUPPORT_STREAM_H__
#define __SUPPORT_STREAM_H__

// ============================================================================
// Files/Support/Support_Stream.h
// In-memory binary stream (CStream, 24 bytes) with zlib compression, legacy
// GM8 stream encryption/decryption, hex conversion, and typed serialization.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

struct IBitmap;

const int soFromBeginning = 0;
const int soFromCurrent   = 1;
const int soFromEnd       = 2;

namespace Support_Stream
{
    extern Byte map1[256];
    extern Byte map2[256];
}

// ============================================================================
// CStream (Files/Support/Support_Stream.h:43, sizeof == 24)
// ============================================================================

class CStream
{
public:
    /* +0x0000 */ bool  m_ReadOnly;
    /* +0x0004 */ int64 internal_buffer_size;
    /* +0x000c */ int64 internal_current_position;
    /* +0x0014 */ void* internal_buffer;

    CStream(int _size = 0);
    ~CStream();

    void     Free();

    void     SetPosition(const int Value);
    void*    GetMemory();
    int      GetPosition();
    int      GetSize();

    int64    CopyFrom(CStream* _pSource, int64 Count, bool _readonly);
    int64    CopyFrom(CStream* _pSource, int64 Count);
    void     LoadFromMemory(void* _pMemory, int64 _size);
    void     LoadFromFile(const String FileName, int _fileoffset = 0);
    void     SaveToFile(const String FileName);
    int      ReadBuffer(void* Buffer, int Count);
    int      Seek(int Offset, short Origin);
    int      WriteBuffer(void* Buffer, int Count);
    void     Clear();
    int      Write(void* Buffer, int Count);
    int      Read(void* Buffer, int Count);
    void     SkipCompressedStream();

    int      ReadInteger();
    int64    ReadInteger64();
    double   ReadReal();
    void     ReadString(String& Result);
    char*    ReadString();
    bool     ReadBoolean();
    CStream* ReadStream();

    void     WriteInteger(int val);
    void     WriteInteger64(int64 val);
    void     WriteReal(double val);
    void     WriteString(String val);
    void     WriteBoolean(bool val);
    void     WriteStream(CStream* str);
    void     WriteCompressedStream(CStream* str);
    CStream* ReadCompressedStream();
    CStream* ReadEncryptedStream();
    void     WriteBitmap(IBitmap* bbb);
    IBitmap* ReadBitmap();

    void     Encrypt(int key, int pos, int count);
    void     Decrypt(int key, int pos, int count);
    void     Encrypt2(int key, int pos, int count);
    void     Decrypt2(int key, int pos, int count);
    int      CheckSum();
    void     ConvertToString(String& Result);
    void     ConvertFromString(String str);

    int      _AllocExtraSpace(int count);
};

YY_LAYOUT_ASSERT(sizeof(CStream) == 24,                                   "CStream size mismatch");
YY_LAYOUT_ASSERT(offsetof(CStream, m_ReadOnly) == 0x00,                   "CStream::m_ReadOnly offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CStream, internal_buffer_size) == 0x04,         "CStream::internal_buffer_size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CStream, internal_current_position) == 0x0c,    "CStream::internal_current_position offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CStream, internal_buffer) == 0x14,              "CStream::internal_buffer offset mismatch");

// ============================================================================
// Stream compression, encryption key schedule, and hex conversion helpers
// ============================================================================

void* MyZAlloc(void* pOpaque, unsigned int items, unsigned int size);
void  MyZFree(void* pOpaque, void* p);
int   ZDecompressStream(CStream& source, CStream& dest);
int   ZCompressStream(CStream& source, CStream& dest, int level);
void  SetKey(int key);
char  IntToHex(int _i);
int   Hex2Int(char _c);
bool  isHexdigit(char _c);

#endif // __SUPPORT_STREAM_H__
