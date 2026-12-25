#ifndef __IBUFFER_H__
#define __IBUFFER_H__

#include <stddef.h>
#include <stdint.h>
#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"

#include "Files/Code/Code_Main.h"

// ============================================================================
// Buffer error, format, element type, and seek enumerations
// ============================================================================

enum eBuffer_Error
{
    eBuffer_GeneralError = -1,
    eBuffer_OutOfSpace   = -2,
    eBuffer_OutOfBounds  = -3,
    eBuffer_InvalidType  = -4,
};

enum eBuffer_Format
{
    eBuffer_Format_Fixed   = 0,
    eBuffer_Format_Grow    = 1,
    eBuffer_Format_Wrap    = 2,
    eBuffer_Format_Fast    = 3,
    eBuffer_Format_VBuffer = 4,
    eBuffer_Format_Network = 5,
};

enum eBuffer_Type
{
    eBuffer_None   = 0,
    eBuffer_U8     = 1,
    eBuffer_S8     = 2,
    eBuffer_U16    = 3,
    eBuffer_S16    = 4,
    eBuffer_U32    = 5,
    eBuffer_S32    = 6,
    eBuffer_F16    = 7,
    eBuffer_F32    = 8,
    eBuffer_D64    = 9,
    eBuffer_Bool   = 10,
    eBuffer_String = 11,
    eBuffer_U64    = 12,
    eBuffer_Text   = 13,
};

enum eBuffer_Seek
{
    eBuffer_Start    = 0,
    eBuffer_Relative = 1,
    eBuffer_End      = 2,
};

// ============================================================================
// Serialized buffer file header ('BUFF', version 1)
// Files/Buffer/IBuffer.h:70 (sizeof == 20)
// ============================================================================

struct BufferFileHeader
{
    unsigned int m_nFileType;
    unsigned int m_nVersion;
    unsigned int m_nAlignment;
    unsigned int m_nType;
    unsigned int m_nBufferSize;
};

// ============================================================================
// Base binary buffer class (Files/Buffer/IBuffer.h:87, sizeof == 64)
// ============================================================================

class IBuffer
{
public:
    void*          m_pRawMemory;
    unsigned int   m_RealSize;
    unsigned char* m_pMemory;
    int            m_Size;
    int            m_Alignment;
    eBuffer_Format m_Type;
    int            m_BufferIndex;
    int            m_UsedSize;
    int            m_AlignmentOffset;
    int            m_RefCount;
    RValue         m_Val;
    bool           m_FreeMemory;

    IBuffer();
    IBuffer(int _size, eBuffer_Format _type, int _alignment);
    IBuffer(void* _pBuffer, int _size, eBuffer_Format _type, int _alignment, bool _free = true);
    virtual ~IBuffer();

    // Virtual interface (exact vtable slot order verified against _ZTV7IBuffer)
    virtual int            Write(eBuffer_Type _type, RValue* _pIn);
    virtual int            Read(eBuffer_Type _type, RValue* _pOut);
    virtual int            Seek(eBuffer_Seek _type, int _val);
    virtual void           Peek(int _offset, eBuffer_Type _type, RValue* _pOut);
    virtual void           Poke(int _offset, eBuffer_Type _type, RValue* _pIn);
    virtual int            Save(const char* _pURI, int _offset = 0, int _size = -1);
    virtual int            Load(const char* _pURI, int _src_offset = 0, int _src_size = -1, int _dest_offset = 0);
    virtual void           Base64encode(RValue* _pOut, int _offset = 0, int _size = -1);
    virtual int            Base64decode(const char* _pBASE64, int _offset = 0, int _size = -1);
    virtual void           MD5(RValue* _pOut, int _offset = 0, int _size = -1);
    virtual void           SHA1(RValue* _pOut, int _offset = 0, int _size = -1);
    virtual void           Resize(int _size);
    virtual void           Copy(int _src_offset, int _src_size, IBuffer* _pDest, int _dest_off);
    virtual void           Fill(int _offset, int _size, eBuffer_Type _type, RValue* _pIn, int _stride = -1, bool _fillgaps = true);
    virtual void           GetSurface(int _surface, int _mode, int _offset, int _modulo);
    virtual void           SetSurface(int _surface, int _offset, int _modulo);
    virtual unsigned char* Compress(int _offset, int _size, uint32& _resultSize);
    virtual unsigned char* Decompress(uint32& _resultSize);

    // Typed write helpers
    int Write(uint8 _In)
    {
        m_Val.kind = VALUE_REAL;
        m_Val.val  = (double)_In;
        return Write(eBuffer_U8, &m_Val);
    }

    int Write(uint16 _In)
    {
        m_Val.kind = VALUE_REAL;
        m_Val.val  = (double)_In;
        return Write(eBuffer_U16, &m_Val);
    }

    int Write(uint32 _In)
    {
        m_Val.kind = VALUE_REAL;
        m_Val.val  = (double)_In;
        return Write(eBuffer_U32, &m_Val);
    }

    int Write(int16 _In)
    {
        m_Val.kind = VALUE_REAL;
        m_Val.val  = (double)_In;
        return Write(eBuffer_S16, &m_Val);
    }

    int Write(int32 _In)
    {
        m_Val.kind = VALUE_REAL;
        m_Val.val  = (double)_In;
        return Write(eBuffer_S32, &m_Val);
    }

    int Write(bool _In)
    {
        m_Val.kind = VALUE_REAL;
        m_Val.val  = (double)_In;
        return Write(eBuffer_S32, &m_Val);
    }

    int Write(float _In)
    {
        m_Val.kind = VALUE_REAL;
        m_Val.val  = (double)_In;
        return Write(eBuffer_F32, &m_Val);
    }

    int Write(double _In)
    {
        m_Val.kind = VALUE_REAL;
        m_Val.val  = _In;
        return Write(eBuffer_D64, &m_Val);
    }

    int Write(const char* _pIn);

    int Write(uint64 _In)
    {
        m_Val.kind = VALUE_INT64;
        m_Val.v64  = (int64)_In;
        return Write(eBuffer_U64, &m_Val);
    }

    int WritePtr(uint64 _In)
    {
        return Write(_In);
    }

    // Typed read helpers
    double ReadD64()
    {
        Read(eBuffer_D64, &m_Val);
        return m_Val.val;
    }

    uint64 ReadU64()
    {
        Read(eBuffer_U64, &m_Val);
        return (uint64)m_Val.v64;
    }

    uint64 ReadPtr()
    {
        return ReadU64();
    }

    uint32 ReadU32()
    {
        Read(eBuffer_U32, &m_Val);
        return YYGetUint32(&m_Val, 0);
    }

    int32 ReadS32()
    {
        Read(eBuffer_S32, &m_Val);
        return YYGetInt32(&m_Val, 0);
    }

    uint16 ReadU16()
    {
        Read(eBuffer_U16, &m_Val);
        return (uint16)YYGetUint32(&m_Val, 0);
    }

    int16 ReadS16()
    {
        Read(eBuffer_S16, &m_Val);
        return (int16)YYGetInt32(&m_Val, 0);
    }

    uint8 ReadU8()
    {
        Read(eBuffer_U8, &m_Val);
        return (uint8)YYGetInt32(&m_Val, 0);
    }

    bool ReadBool()
    {
        Read(eBuffer_S32, &m_Val);
        return YYGetBool(&m_Val, 0);
    }

    float ReadFloat()
    {
        Read(eBuffer_F32, &m_Val);
        return YYGetFloat(&m_Val, 0);
    }

    const char* ReadString();

    // Typed peek helpers
    double PeekD64(int _offset)
    {
        Peek(_offset, eBuffer_D64, &m_Val);
        return m_Val.val;
    }

    uint64 PeekU64(int _offset)
    {
        Peek(_offset, eBuffer_U64, &m_Val);
        return (uint64)m_Val.v64;
    }

    uint64 PeekPtr(int _offset)
    {
        return PeekU64(_offset);
    }

    uint32 PeekU32(int _offset)
    {
        Peek(_offset, eBuffer_U32, &m_Val);
        return YYGetUint32(&m_Val, 0);
    }

    int32 PeekS32(int _offset)
    {
        Peek(_offset, eBuffer_S32, &m_Val);
        return YYGetInt32(&m_Val, 0);
    }

    uint16 PeekU16(int _offset)
    {
        Peek(_offset, eBuffer_U16, &m_Val);
        return (uint16)YYGetUint32(&m_Val, 0);
    }

    int16 PeekS16(int _offset)
    {
        Peek(_offset, eBuffer_S16, &m_Val);
        return (int16)YYGetInt32(&m_Val, 0);
    }

    uint8 PeekU8(int _offset)
    {
        Peek(_offset, eBuffer_U8, &m_Val);
        return (uint8)YYGetInt32(&m_Val, 0);
    }

    bool PeekBool(int _offset)
    {
        Peek(_offset, eBuffer_S32, &m_Val);
        return YYGetBool(&m_Val, 0);
    }

    float PeekFloat(int _offset)
    {
        Peek(_offset, eBuffer_F32, &m_Val);
        return YYGetFloat(&m_Val, 0);
    }

    // Raw block I/O
    size_t Write(const void* _ptr, size_t _size, size_t _count);
    size_t Read(const void* _ptr, size_t _size, size_t _count);

    // State accessors
    unsigned char* GetBuffer() { return m_pMemory; }
    int            Tell()      { return m_BufferIndex; }
    int            GetSize()   { return m_Size; }
    int            GetUsedSize() { return m_UsedSize; }

    void UpdateUsedSize(int _size = -1, bool _reset = false)
    {
        if (_size == -1)
        {
            _size = m_BufferIndex;
        }
        if (_reset)
        {
            m_UsedSize = _size;
        }
        else if (_size > m_UsedSize)
        {
            m_UsedSize = _size;
        }
        if (m_UsedSize > m_Size)
        {
            m_UsedSize = m_Size;
        }
    }

    // Static utility routines
    static int SizeOf(eBuffer_Type _type);
    static int GetPOW2Alignment(int _size);
    static int CopyMemoryToBuffer(IBuffer* _pDest, unsigned char* _pSrcMem, int _src_mem_size, int _src_offset, int _src_size, int _dest_offset, bool _grow, bool _wrap, bool _src_wrap);
    static int CopyMemoryToMemory(unsigned char* _pDestMem, int _dest_mem_size, unsigned char* _pSrcMem, int _src_mem_size, int _src_offset, int _src_size, int _dest_offset, bool _wrap, bool _src_wrap);
    static int GetBufferFileHeader(const char* _pURI, BufferFileHeader& _header);
    static int GetBufferFileHeaderFromBase64(const char* _pBASE64, BufferFileHeader& _header);

    // Reference counting
    void AddRefCount() { ++m_RefCount; }
    void DecRefCount() { --m_RefCount; }

private:
    int  SaveToFileInMemory(char** _pOutBuffer, int* _pOutFileSize, int _offset, int _size, int _wrap);
    int  LoadFromFileInMemory(char* _pBuffer, int _filesize, int _src_offset, int _src_size, int _dest_offset);

    void CalcPrevAlignmentOffset()
    {
        m_AlignmentOffset = (m_AlignmentOffset + (m_Alignment - (m_Size % m_Alignment))) % m_Alignment;
    }

    void CalcNextAlignmentOffset()
    {
        m_AlignmentOffset = (m_AlignmentOffset + m_Size) % m_Alignment;
    }
};

// ============================================================================
// Global buffer table helpers implemented in Files/Buffer/Buffer_Manager.cpp
// ============================================================================

IBuffer* GetIBuffer(int _bufferIndex);
IBuffer* GetIBuffer(void* bufferaddr);
int      AllocBuffer();
int      AllocateIBuffer(void* _pData, int _size, bool _free = true);
void     FreeIBuffer(int _index);
int      CreateBuffer(int _size, eBuffer_Format _bf, int _alignment);
void     InitBufferFunctions();
void     FreeAllBuffers();
void     TestBuffers();

#endif // __IBUFFER_H__
