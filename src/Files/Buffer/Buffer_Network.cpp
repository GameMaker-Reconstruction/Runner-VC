// ============================================================================
// Files/Buffer/Buffer_Network.cpp
// Big-endian network byte-order buffer implementation.
// ============================================================================

#include <string.h>
#include "Files/Buffer/Buffer_Network.h"
#include "Platform/MemoryManager.h"

static inline uint16 yySwap16(uint16 _v)
{
    return (uint16)((_v << 8) | (_v >> 8));
}

static inline uint32 yySwap32(uint32 _v)
{
    return ((_v & 0x000000ffu) << 24) |
           ((_v & 0x0000ff00u) << 8)  |
           ((_v & 0x00ff0000u) >> 8)  |
           ((_v & 0xff000000u) >> 24);
}

int Buffer_Network::Write(eBuffer_Type _type, RValue* _pIn)
{
    m_BufferIndex = ((m_BufferIndex + m_AlignmentOffset + m_Alignment - 1) & -m_Alignment) - m_AlignmentOffset;

    unsigned char        localBuf[16];
    const unsigned char* pSrc = localBuf;
    int                  len  = 0;

    switch (_type)
    {
    case eBuffer_U8:
    case eBuffer_S8:
    {
        localBuf[0] = (unsigned char)(int)_pIn->val;
        len = 1;
        break;
    }

    case eBuffer_U16:
    case eBuffer_S16:
    {
        uint16 v = yySwap16((uint16)(int)_pIn->val);
        memcpy(localBuf, &v, 2);
        len = 2;
        break;
    }

    case eBuffer_U32:
    {
        uint32 v = yySwap32((uint32)_pIn->val);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_S32:
    {
        uint32 v = yySwap32((uint32)(int32)_pIn->val);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_F32:
    {
        float  f = (float)_pIn->val;
        uint32 bits = 0;
        memcpy(&bits, &f, 4);
        uint32 v = yySwap32(bits);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_D64:
    {
        // Preserves original GMS 1.4.9999 Runner behavior: narrows val through
        // float to double and swaps each 32-bit word independently.
        double d = (double)(float)_pIn->val;
        uint32 words[2];
        memcpy(words, &d, 8);
        words[0] = yySwap32(words[0]);
        words[1] = yySwap32(words[1]);
        memcpy(localBuf, words, 8);
        len = 8;
        break;
    }

    case eBuffer_Bool:
    {
        localBuf[0] = (_pIn->val > 0.5) ? 1 : 0;
        len = 1;
        break;
    }

    case eBuffer_String:
    {
        const char* pStr = NULL;
        if (((_pIn->kind & MASK_KIND_RVALUE) == VALUE_STRING) && (_pIn->pRefString != NULL))
        {
            pStr = _pIn->pRefString->get();
        }
        pSrc = (const unsigned char*)pStr;
        len  = (int)strlen(pStr) + 1;
        break;
    }

    case eBuffer_U64:
    {
        uint64 u64 = (uint64)_pIn->val;
        uint32 words[2];
        memcpy(words, &u64, 8);
        words[0] = yySwap32(words[0]);
        words[1] = yySwap32(words[1]);
        memcpy(localBuf, words, 8);
        len = 8;
        break;
    }

    case eBuffer_Text:
    {
        const char* pStr = NULL;
        if (((_pIn->kind & MASK_KIND_RVALUE) == VALUE_STRING) && (_pIn->pRefString != NULL))
        {
            pStr = _pIn->pRefString->get();
        }
        pSrc = (const unsigned char*)pStr;
        len  = (int)strlen(pStr);
        break;
    }

    default:
        return eBuffer_GeneralError;
    }

    if ((m_BufferIndex + len) >= m_Size)
    {
        int oldSize = m_Size;
        m_Size = m_BufferIndex;
        Resize(oldSize * 2);
    }

    if (len > 0)
    {
        unsigned char* pDst = &m_pMemory[m_BufferIndex];
        for (int i = 0; i < len; ++i)
        {
            pDst[i] = pSrc[i];
        }
    }

    m_BufferIndex += len;
    UpdateUsedSize(m_BufferIndex);
    return 0;
}

int Buffer_Network::Read(eBuffer_Type _type, RValue* _pOut)
{
    _pOut->kind = VALUE_REAL;
    _pOut->val  = 0.0;

    if (m_BufferIndex >= m_Size)
    {
        return eBuffer_OutOfSpace;
    }

    m_BufferIndex = ((m_BufferIndex + m_AlignmentOffset + m_Alignment - 1) & -m_Alignment) - m_AlignmentOffset;

    int len = 0;
    switch (_type)
    {
    case eBuffer_U8:
    case eBuffer_Bool:
        _pOut->val = (double)m_pMemory[m_BufferIndex];
        len = 1;
        break;

    case eBuffer_S8:
        _pOut->val = (double)(int8)m_pMemory[m_BufferIndex];
        len = 1;
        break;

    case eBuffer_U16:
    {
        uint16 raw = 0;
        memcpy(&raw, &m_pMemory[m_BufferIndex], 2);
        _pOut->val = (double)yySwap16(raw);
        len = 2;
        break;
    }

    case eBuffer_S16:
    {
        uint16 raw = 0;
        memcpy(&raw, &m_pMemory[m_BufferIndex], 2);
        _pOut->val = (double)(int16)yySwap16(raw);
        len = 2;
        break;
    }

    case eBuffer_U32:
    {
        uint32 raw = 0;
        memcpy(&raw, &m_pMemory[m_BufferIndex], 4);
        _pOut->val = (double)yySwap32(raw);
        len = 4;
        break;
    }

    case eBuffer_S32:
    {
        uint32 raw = 0;
        memcpy(&raw, &m_pMemory[m_BufferIndex], 4);
        _pOut->val = (double)(int32)yySwap32(raw);
        len = 4;
        break;
    }

    case eBuffer_F32:
    {
        uint32 raw = 0;
        memcpy(&raw, &m_pMemory[m_BufferIndex], 4);
        uint32 swapped = yySwap32(raw);
        float  f = 0.0f;
        memcpy(&f, &swapped, 4);
        _pOut->val = (double)f;
        len = 4;
        break;
    }

    case eBuffer_D64:
    {
        uint32 words[2];
        memcpy(words, &m_pMemory[m_BufferIndex], 8);
        words[0] = yySwap32(words[0]);
        words[1] = yySwap32(words[1]);
        memcpy(&_pOut->val, words, 8);
        len = 8;
        break;
    }

    case eBuffer_String:
    case eBuffer_Text:
    {
        size_t n = strlen((const char*)&m_pMemory[m_BufferIndex]) + 1;
        char*  pTemp = (char*)MemoryManager::Alloc(n, __FILE__, __LINE__, true);
        memcpy(pTemp, &m_pMemory[m_BufferIndex], n);
        YYCreateString(_pOut, pTemp);
        MemoryManager::Free(pTemp);
        m_BufferIndex += (int)n;
        return 0;
    }

    case eBuffer_U64:
    {
        uint32 words[2];
        memcpy(words, &m_pMemory[m_BufferIndex], 8);
        words[0] = yySwap32(words[0]);
        words[1] = yySwap32(words[1]);
        uint64 u64 = 0;
        memcpy(&u64, words, 8);
        _pOut->val = (double)u64;
        len = 8;
        break;
    }

    default:
        return eBuffer_GeneralError;
    }

    m_BufferIndex += len;
    if (m_BufferIndex > m_Size)
    {
        _pOut->val = (double)eBuffer_OutOfBounds;
    }
    return 0;
}

void Buffer_Network::Peek(int _offset, eBuffer_Type _type, RValue* _pOut)
{
    _pOut->kind = VALUE_REAL;
    _pOut->val  = 0.0;

    if ((_offset < 0) || (_offset >= m_Size))
    {
        return;
    }

    int sz = SizeOf(_type);
    if ((m_Type != eBuffer_Format_Wrap) && ((m_Size - sz) < _offset))
    {
        return;
    }

    switch (_type)
    {
    case eBuffer_U8:
    case eBuffer_Bool:
        _pOut->val = (double)m_pMemory[_offset];
        break;

    case eBuffer_S8:
        _pOut->val = (double)(int8)m_pMemory[_offset];
        break;

    case eBuffer_U16:
    case eBuffer_S32:
    {
        // Preserves original GMS 1.4.9999 Runner quirk: eBuffer_S32 reads a
        // byte-swapped uint16 (same path as eBuffer_U16).
        uint16 raw = 0;
        memcpy(&raw, &m_pMemory[_offset], 2);
        _pOut->val = (double)yySwap16(raw);
        break;
    }

    case eBuffer_S16:
    {
        uint16 raw = 0;
        memcpy(&raw, &m_pMemory[_offset], 2);
        _pOut->val = (double)(int16)yySwap16(raw);
        break;
    }

    case eBuffer_U32:
    {
        uint32 raw = 0;
        memcpy(&raw, &m_pMemory[_offset], 4);
        _pOut->val = (double)yySwap32(raw);
        break;
    }

    case eBuffer_F32:
    {
        // Preserves original GMS 1.4.9999 Runner quirk: reads a byte-swapped
        // uint16 zero-extended to 32 bits and reinterpreted as float.
        uint16 raw = 0;
        memcpy(&raw, &m_pMemory[_offset], 2);
        uint32 bits = (uint32)yySwap16(raw);
        float  f    = 0.0f;
        memcpy(&f, &bits, 4);
        _pOut->val = (double)f;
        break;
    }

    case eBuffer_D64:
    {
        uint32 words[2];
        memcpy(words, &m_pMemory[_offset], 8);
        words[0] = yySwap32(words[0]);
        words[1] = yySwap32(words[1]);
        memcpy(&_pOut->val, words, 8);
        break;
    }

    case eBuffer_U64:
    {
        uint32 words[2];
        memcpy(words, &m_pMemory[_offset], 8);
        words[0] = yySwap32(words[0]);
        words[1] = yySwap32(words[1]);
        uint64 u64 = 0;
        memcpy(&u64, words, 8);
        _pOut->val = (double)u64;
        break;
    }

    default:
        break;
    }
}

void Buffer_Network::Poke(int _offset, eBuffer_Type _type, RValue* _pIn)
{
    if ((_offset < 0) || (_offset >= m_Size))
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
        while (off >= m_Size)
        {
            off -= m_Size;
        }
        m_pMemory[off] = (unsigned char)(int)_pIn->val;
        UpdateUsedSize(off + 1);
        return;
    }

    case eBuffer_U16:
    case eBuffer_S16:
    {
        uint16 v = yySwap16((uint16)(int)_pIn->val);
        memcpy(localBuf, &v, 2);
        len = 2;
        break;
    }

    case eBuffer_U32:
    {
        uint32 v = yySwap32((uint32)_pIn->val);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_S32:
    {
        uint32 v = yySwap32((uint32)(int32)_pIn->val);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_F32:
    {
        float  f    = (float)_pIn->val;
        uint32 bits = 0;
        memcpy(&bits, &f, 4);
        uint32 v = yySwap32(bits);
        memcpy(localBuf, &v, 4);
        len = 4;
        break;
    }

    case eBuffer_D64:
    {
        double d = (double)(float)_pIn->val;
        uint32 words[2];
        memcpy(words, &d, 8);
        words[0] = yySwap32(words[0]);
        words[1] = yySwap32(words[1]);
        memcpy(localBuf, words, 8);
        len = 8;
        break;
    }

    case eBuffer_Bool:
    {
        localBuf[0] = (_pIn->val > 0.5) ? 1 : 0;
        len = 1;
        break;
    }

    case eBuffer_String:
    {
        const char* pStr = NULL;
        if (((_pIn->kind & MASK_KIND_RVALUE) == VALUE_STRING) && (_pIn->pRefString != NULL))
        {
            pStr = _pIn->pRefString->get();
        }
        pSrc = (const unsigned char*)pStr;
        len  = (int)strlen(pStr) + 1;
        break;
    }

    case eBuffer_U64:
    {
        uint64 u64 = (uint64)_pIn->val;
        uint32 words[2];
        memcpy(words, &u64, 8);
        words[0] = yySwap32(words[0]);
        words[1] = yySwap32(words[1]);
        memcpy(localBuf, words, 8);
        len = 8;
        break;
    }

    case eBuffer_Text:
    {
        const char* pStr = NULL;
        if (((_pIn->kind & MASK_KIND_RVALUE) == VALUE_STRING) && (_pIn->pRefString != NULL))
        {
            pStr = _pIn->pRefString->get();
        }
        pSrc = (const unsigned char*)pStr;
        len  = (int)strlen(pStr);
        break;
    }

    default:
        return;
    }

    int off = _offset;
    while (off >= m_Size)
    {
        off -= m_Size;
    }

    UpdateUsedSize(off + len);
    if (len > 0)
    {
        unsigned char* pDst = &m_pMemory[off];
        for (int i = 0; i < len; ++i)
        {
            pDst[i] = pSrc[i];
        }
    }
}
