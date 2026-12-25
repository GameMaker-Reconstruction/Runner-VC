// ============================================================================
// Files/Buffer/Buffer_Vertex.cpp
// Dynamic and frozen vertex buffer builder, debug/release GML vertex_*
// routines, YYC YYGML_vertex_* helpers, and buffer<->vertex conversion.
// ============================================================================

#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Vertex.h"


#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics/Graphics_Texture.h"


#include "Files/Runner/YYFile.h"


bool IsBigEndian();

// ============================================================================
// File-scope vertex buffer pool
// ============================================================================

static Buffer_Vertex** g_VertexBuffers     = NULL;
static int             g_VertexBufferCount = 0;

// ============================================================================
// Buffer_Vertex element lookup methods (debug validation path)
// ============================================================================

void* Buffer_Vertex::FindNextUsage(yyVertexUsage _usage, yyVertexType _type)
{
    VertexFormat* pVF = GetVertexFormat(m_CurrentFormat);
    if (pVF == NULL)
    {
        Error_Show_Action("VERTEX BUILDER: vertex format invalid\n\n", true);
        return NULL;
    }

    bool found = false;
    for (int i = 0; i < pVF->m_Count; ++i)
    {
        VertexElement* pElem = &pVF->m_Format[i];
        if ((pElem->m_Usage == _usage) && (pElem->m_Type == _type))
        {
            found = true;
            if ((m_CurrentMask & pElem->m_Bit) == 0)
            {
                m_CurrentMask |= pElem->m_Bit;
                void* pDst = (void*)(m_pBuffer8 + m_StreamCurrent + pElem->m_Offset);
                if (m_CurrentMask == pVF->m_BitMask)
                {
                    m_CurrentMask    = 0;
                    m_StreamCurrent += pVF->m_Size;
                    m_VertexCount++;
                }
                return pDst;
            }
        }
    }

    if (!found)
    {
        Error_Show_Action("VERTEX BUILDER: Vertex format does not contain selected type.\n\n", true);
    }
    else
    {
        Error_Show_Action("VERTEX BUILDER: element already written, must write the whole vertex first\n\n", true);
    }
    return NULL;
}

void* Buffer_Vertex::FindNextType(yyVertexType _type)
{
    VertexFormat* pVF = GetVertexFormat(m_CurrentFormat);
    if (pVF == NULL)
    {
        Error_Show_Action("VERTEX BUILDER: vertex format invalid\n\n", true);
        return NULL;
    }

    bool found = false;
    for (int i = 0; i < pVF->m_Count; ++i)
    {
        VertexElement* pElem = &pVF->m_Format[i];
        if (pElem->m_Type == _type)
        {
            found = true;
            if ((m_CurrentMask & pElem->m_Bit) == 0)
            {
                m_CurrentMask |= pElem->m_Bit;
                void* pDst = (void*)(m_pBuffer8 + m_StreamCurrent + pElem->m_Offset);
                if (m_CurrentMask == pVF->m_BitMask)
                {
                    m_CurrentMask    = 0;
                    m_StreamCurrent += pVF->m_Size;
                    m_VertexCount++;
                }
                return pDst;
            }
        }
    }

    if (!found)
    {
        Error_Show_Action("VERTEX BUILDER: Vertex format does not contain selected type.\n\n", true);
    }
    else
    {
        Error_Show_Action("VERTEX BUILDER: element already written, must write the whole vertex first\n\n", true);
    }
    return NULL;
}

// ============================================================================
// Vertex buffer pool management
// ============================================================================

Buffer_Vertex* GetBufferVertex(int _bufferIndex)
{
    if ((_bufferIndex >= 0) && (_bufferIndex < g_VertexBufferCount))
    {
        return g_VertexBuffers[_bufferIndex];
    }
    return NULL;
}

int AllocBufferVertex(int _size)
{
    for (int i = 0; i < g_VertexBufferCount; ++i)
    {
        if (g_VertexBuffers[i] == NULL)
        {
            g_VertexBuffers[i] = new Buffer_Vertex((unsigned int)_size);
            return i;
        }
    }

    int index    = g_VertexBufferCount;
    int newCount = (g_VertexBufferCount == 0) ? 32 : (g_VertexBufferCount * 2);
    g_VertexBufferCount = newCount;
    g_VertexBuffers = (Buffer_Vertex**)MemoryManager::ReAlloc(
        g_VertexBuffers, (size_t)newCount * sizeof(Buffer_Vertex*), __FILE__, __LINE__, false);
    g_VertexBuffers[index] = new Buffer_Vertex((unsigned int)_size);
    return index;
}

bool FreeBufferVertex(int _bufferIndex)
{
    if ((_bufferIndex >= 0) && (_bufferIndex < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_bufferIndex];
        if (pVB != NULL)
        {
            delete pVB;
            g_VertexBuffers[_bufferIndex] = NULL;
            return true;
        }
    }
    return false;
}

void InvalidateFrozenVBs()
{
    for (int i = 0; i < g_VertexBufferCount; ++i)
    {
        if (g_VertexBuffers[i] != NULL)
        {
            g_VertexBuffers[i]->InvalidateFrozenVB();
        }
    }
}

// ============================================================================
// Create / Delete / Begin / End
// ============================================================================

void F_Vertex_Create_Buffer_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("vertex_create_buffer: Illegal argument count", true);
        return;
    }

    Result.val = (double)AllocBufferVertex(0x8000);
}

void F_Vertex_Create_Buffer_Ext_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;

    unsigned int size = YYGetUint32(arg, 0);
    if (size < 256u)
    {
        size = 256u;
    }
    Result.val = (double)AllocBufferVertex((int)size);
}

void F_Vertex_Delete_Buffer_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show_Action("vertex_delete_buffer: Illegal argument count", true);
        return;
    }

    int idx = (int)YYGetUint32(arg, 0);
    if (!FreeBufferVertex(idx))
    {
        Error_Show_Action("vertex_delete_buffer: Invalid vertex buffer specified", true);
    }
}

void F_Vertex_Begin_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int bufIdx = YYGetInt32(arg, 0);
    int fmtIdx = YYGetInt32(arg, 1);

    if ((bufIdx >= 0) && (bufIdx < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[bufIdx];
        if ((pVB != NULL) && !pVB->m_Frozen)
        {
            VertexFormat* pVF = GetVertexFormat(fmtIdx);
            if (pVF != NULL)
            {
                pVB->m_CurrentMask             = 0;
                pVB->m_CurrentFormat           = pVF->m_ID;
                pVB->m_StreamStart             = 0;
                pVB->m_StreamCurrent           = 0;
                pVB->m_VertexCount             = 0;
                pVB->m_ElementIndex            = 0;
                pVB->m_ElementCount            = (unsigned int)pVF->m_Count;
                pVB->m_pCurrentFormatVFRelease = pVF;
            }
            else
            {
                YYError("Illegal vertex format specified");
            }
            return;
        }
    }

    YYError("Illegal vertex buffer specified");
}

void YYGML_vertex_begin(int _buffer, int _format)
{
    if ((_buffer >= 0) && (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        if ((pVB != NULL) && !pVB->m_Frozen)
        {
            VertexFormat* pVF = GetVertexFormat(_format);
            if (pVF != NULL)
            {
                pVB->m_CurrentMask             = 0;
                pVB->m_CurrentFormat           = pVF->m_ID;
                pVB->m_StreamStart             = 0;
                pVB->m_StreamCurrent           = 0;
                pVB->m_VertexCount             = 0;
                pVB->m_ElementIndex            = 0;
                pVB->m_ElementCount            = (unsigned int)pVF->m_Count;
                pVB->m_pCurrentFormatVFRelease = pVF;
            }
            else
            {
                YYError("Illegal vertex format specified");
            }
            return;
        }
    }

    YYError("Illegal vertex buffer specified");
}

void F_Vertex_End_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int bufIdx = YYGetInt32(arg, 0);
    if ((bufIdx >= 0) && (bufIdx < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[bufIdx];
        if ((pVB != NULL) && !pVB->m_Frozen)
        {
            if (pVB->m_CurrentMask != 0)
            {
                YYError("Must finish writing vertex before end.");
            }
            else
            {
                pVB->m_CurrentMask             = 0;
                pVB->m_StoredFormat            = pVB->m_CurrentFormat;
                pVB->m_CurrentFormat           = -1;
                pVB->m_pCurrentFormatVFRelease = NULL;
            }
            return;
        }
    }

    YYError("Illegal vertex buffer specified.");
}

void YYGML_vertex_end(int _buffer)
{
    if ((_buffer >= 0) && (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        if ((pVB != NULL) && !pVB->m_Frozen)
        {
            if (pVB->m_CurrentMask != 0)
            {
                YYError("Must finish writing vertex before end.");
            }
            else
            {
                pVB->m_CurrentMask             = 0;
                pVB->m_StoredFormat            = pVB->m_CurrentFormat;
                pVB->m_CurrentFormat           = -1;
                pVB->m_pCurrentFormatVFRelease = NULL;
            }
            return;
        }
    }

    YYError("Illegal vertex buffer specified.");
}

Buffer_Vertex* Init_Vertex_Write(RValue& Result, int argc, RValue* arg, int _expectedargs)
{
    Result.kind = VALUE_REAL;
    Result.v64  = 0;

    if (argc != _expectedargs)
    {
        Error_Show_Action("VERTEX BUILDER: Illegal argument count", true);
        return NULL;
    }

    int bufIdx = YYGetInt32(arg, 0);
    if ((bufIdx < 0) || (bufIdx >= g_VertexBufferCount))
    {
        Error_Show_Action("VERTEX BUILDER: Illegal vertex buffer specified.", true);
        return NULL;
    }

    Buffer_Vertex* pVB = g_VertexBuffers[bufIdx];
    if ((pVB == NULL) || pVB->m_Frozen)
    {
        Error_Show_Action("VERTEX BUILDER: Illegal vertex buffer specified.", true);
        return NULL;
    }

    if (pVB->m_CurrentFormat == -1)
    {
        Error_Show_Action("VERTEX BUILDER: Must use vertex_begin() before writing to buffer", true);
        return NULL;
    }

    if (pVB->m_CurrentMask == 0)
    {
        VertexFormat* pVF = GetVertexFormat(pVB->m_CurrentFormat);
        if (pVF != NULL)
        {
            if (pVB->m_BufferSize < (pVF->m_Size + pVB->m_StreamCurrent))
            {
                pVB->m_BufferSize = pVB->m_BufferSize + (pVB->m_BufferSize >> 1) + pVF->m_Size;
                pVB->m_pBuffer32  = (unsigned int*)MemoryManager::ReAlloc(
                    pVB->m_pBuffer32, pVB->m_BufferSize, __FILE__, __LINE__, false);
            }
        }
    }

    return pVB;
}

// ============================================================================
// Vertex Position (2D)
// ============================================================================

void F_Vertex_Position_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
    pDst[0] = YYGetFloat(arg, 1);
    pDst[1] = YYGetFloat(arg, 2);
    pVB->NextElement(8);
}

void F_Vertex_Position_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 3);
    if (pVB != NULL)
    {
        float* pDst = (float*)pVB->FindNextUsage(yyVUPOSITION, yyVTFLOAT2);
        if (pDst != NULL)
        {
            pDst[0] = YYGetFloat(arg, 1);
            pDst[1] = YYGetFloat(arg, 2);
        }
    }
}

void YYGML_vertex_position(int _buffer, float _x, float _y)
{
    // Preserves original GMS 1.4.9999 Runner bounds-check quirk (`||` instead of `&&`)
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
        pDst[0] = _x;
        pDst[1] = _y;
        pVB->NextElement(8);
    }
}

// ============================================================================
// Vertex Position 3D
// ============================================================================

void F_Vertex_Position_3d_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
    pDst[0] = YYGetFloat(arg, 1);
    pDst[1] = YYGetFloat(arg, 2);
    pDst[2] = YYGetFloat(arg, 3);
    pVB->NextElement(12);
}

void F_Vertex_Position_3d_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 4);
    if (pVB != NULL)
    {
        float* pDst = (float*)pVB->FindNextUsage(yyVUPOSITION, yyVTFLOAT3);
        if (pDst != NULL)
        {
            pDst[0] = YYGetFloat(arg, 1);
            pDst[1] = YYGetFloat(arg, 2);
            pDst[2] = YYGetFloat(arg, 3);
        }
    }
}

void YYGML_vertex_position_3d(int _buffer, float _x, float _y, float _z)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
        pDst[0] = _x;
        pDst[1] = _y;
        pDst[2] = _z;
        pVB->NextElement(12);
    }
}

// ============================================================================
// Vertex Colour
// ============================================================================

static inline uint32 PackVertexColor(uint32 _col, uint32 _aBits)
{
#if defined(_WIN32)
    return _aBits | ((_col & 0x000000ffu) << 16) | (_col & 0x0000ff00u) | ((_col >> 16) & 0x000000ffu);
#else
    return (_col & 0x00ffffffu) | _aBits;
#endif
}

static inline uint32 PackVertexARGB(uint32 _col)
{
#if defined(_WIN32)
    return _col;
#else
    return ((_col & 0x000000ffu) << 16) | ((_col >> 16) & 0x000000ffu) | (_col & 0xff00ff00u);
#endif
}

void F_Vertex_Colour_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    uint32 col   = YYGetUint32(arg, 1);
    float  alpha = YYGetFloat(arg, 2);
    int    a     = (int)(alpha * 255.0f);
    uint32 aBits = (a > 255) ? 0xff000000u : ((a < 0) ? 0u : ((uint32)a << 24));

    *(uint32*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent) = PackVertexColor(col, aBits);
    pVB->NextElement(4);
}

void F_Vertex_Colour_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 3);
    if (pVB != NULL)
    {
        uint32* pDst = (uint32*)pVB->FindNextUsage(yyVUCOLOR, yyVTCOLOR);
        if (pDst != NULL)
        {
            uint32 col   = YYGetUint32(arg, 1);
            float  alpha = YYGetFloat(arg, 2);
            int    a     = (int)(alpha * 255.0f);
            uint32 aBits = (a > 255) ? 0xff000000u : ((a < 0) ? 0u : ((uint32)a << 24));
            *pDst = PackVertexColor(col, aBits);
        }
    }
}

void YYGML_vertex_colour(int _buffer, int _col, float _alpha)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        int    a     = (int)(_alpha * 255.0f);
        uint32 aBits = (a > 255) ? 0xff000000u : ((a < 0) ? 0u : ((uint32)a << 24));
        *(uint32*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent) = PackVertexColor((uint32)_col, aBits);
        pVB->NextElement(4);
    }
}

// ============================================================================
// Vertex ARGB
// ============================================================================

void F_Vertex_ARGB_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    uint32 col = YYGetUint32(arg, 1);
    *(uint32*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent) = PackVertexARGB(col);
    pVB->NextElement(4);
}

void F_Vertex_ARGB_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 2);
    if (pVB != NULL)
    {
        uint32* pDst = (uint32*)pVB->FindNextUsage(yyVUCOLOR, yyVTCOLOR);
        if (pDst != NULL)
        {
            uint32 col = YYGetUint32(arg, 1);
            *pDst = PackVertexARGB(col);
        }
    }
}

void YYGML_vertex_argb(int _buffer, unsigned int _col)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        *(uint32*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent) = PackVertexARGB(_col);
        pVB->NextElement(4);
    }
}

// ============================================================================
// Vertex TexCoord
// ============================================================================

void F_Vertex_TexCoord_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
    pDst[0] = YYGetFloat(arg, 1);
    pDst[1] = YYGetFloat(arg, 2);
    pVB->NextElement(8);
}

void F_Vertex_TexCoord_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 3);
    if (pVB != NULL)
    {
        float* pDst = (float*)pVB->FindNextUsage(yyVUTEXCOORD, yyVTFLOAT2);
        if (pDst != NULL)
        {
            pDst[0] = YYGetFloat(arg, 1);
            pDst[1] = YYGetFloat(arg, 2);
        }
    }
}

void YYGML_vertex_texcoord(int _buffer, float _u, float _v)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
        pDst[0] = _u;
        pDst[1] = _v;
        pVB->NextElement(8);
    }
}

// ============================================================================
// Vertex Normal
// ============================================================================

void F_Vertex_Normal_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    if (pVB != NULL)
    {
        pVB->Alloc();

        float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
        pDst[0] = YYGetFloat(arg, 1);
        pDst[1] = YYGetFloat(arg, 2);
        pDst[2] = YYGetFloat(arg, 3);
        pVB->NextElement(12);
    }
}

void F_Vertex_Normal_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 4);
    if (pVB != NULL)
    {
        float* pDst = (float*)pVB->FindNextUsage(yyVUNORMAL, yyVTFLOAT3);
        if (pDst != NULL)
        {
            pDst[0] = YYGetFloat(arg, 1);
            pDst[1] = YYGetFloat(arg, 2);
            pDst[2] = YYGetFloat(arg, 3);
        }
    }
}

void YYGML_vertex_normal(int _buffer, float _x, float _y, float _z)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
        pDst[0] = _x;
        pDst[1] = _y;
        pDst[2] = _z;
        pVB->NextElement(12);
    }
}

// ============================================================================
// Vertex Float1 / Float2 / Float3 / Float4 / UByte4
// ============================================================================

void F_Vertex_Float1_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
    pDst[0] = YYGetFloat(arg, 1);
    pVB->NextElement(4);
}

void F_Vertex_Float1_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 2);
    if (pVB != NULL)
    {
        float* pDst = (float*)pVB->FindNextType(yyVTFLOAT1);
        if (pDst != NULL)
        {
            pDst[0] = YYGetFloat(arg, 1);
        }
    }
}

void YYGML_vertex_float1(int _buffer, float _x)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
        pDst[0] = _x;
        pVB->NextElement(4);
    }
}

void F_Vertex_Float2_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
    pDst[0] = YYGetFloat(arg, 1);
    pDst[1] = YYGetFloat(arg, 2);
    pVB->NextElement(8);
}

void F_Vertex_Float2_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 3);
    if (pVB != NULL)
    {
        float* pDst = (float*)pVB->FindNextType(yyVTFLOAT2);
        if (pDst != NULL)
        {
            pDst[0] = YYGetFloat(arg, 1);
            pDst[1] = YYGetFloat(arg, 2);
        }
    }
}

void YYGML_vertex_float2(int _buffer, float _x, float _y)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
        pDst[0] = _x;
        pDst[1] = _y;
        pVB->NextElement(8);
    }
}

void F_Vertex_Float3_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
    pDst[0] = YYGetFloat(arg, 1);
    pDst[1] = YYGetFloat(arg, 2);
    pDst[2] = YYGetFloat(arg, 3);
    pVB->NextElement(12);
}

void F_Vertex_Float3_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 4);
    if (pVB != NULL)
    {
        float* pDst = (float*)pVB->FindNextType(yyVTFLOAT3);
        if (pDst != NULL)
        {
            pDst[0] = YYGetFloat(arg, 1);
            pDst[1] = YYGetFloat(arg, 2);
            pDst[2] = YYGetFloat(arg, 3);
        }
    }
}

void YYGML_vertex_float3(int _buffer, float _x, float _y, float _z)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
        pDst[0] = _x;
        pDst[1] = _y;
        pDst[2] = _z;
        pVB->NextElement(12);
    }
}

void F_Vertex_Float4_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
    pDst[0] = YYGetFloat(arg, 1);
    pDst[1] = YYGetFloat(arg, 2);
    pDst[2] = YYGetFloat(arg, 3);
    pDst[3] = YYGetFloat(arg, 4);
    pVB->NextElement(16);
}

void F_Vertex_Float4_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 5);
    if (pVB != NULL)
    {
        float* pDst = (float*)pVB->FindNextType(yyVTFLOAT4);
        if (pDst != NULL)
        {
            pDst[0] = YYGetFloat(arg, 1);
            pDst[1] = YYGetFloat(arg, 2);
            pDst[2] = YYGetFloat(arg, 3);
            pDst[3] = YYGetFloat(arg, 4);
        }
    }
}

void YYGML_vertex_float4(int _buffer, float _x, float _y, float _z, float _w)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        float* pDst = (float*)(pVB->m_pBuffer8 + pVB->m_StreamCurrent);
        pDst[0] = _x;
        pDst[1] = _y;
        pDst[2] = _z;
        pDst[3] = _w;
        pVB->NextElement(16);
    }
}

void F_Vertex_ubyte4_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Buffer_Vertex* pVB = g_VertexBuffers[YYGetInt32(arg, 0)];
    pVB->Alloc();

    unsigned char* pDst = pVB->m_pBuffer8 + pVB->m_StreamCurrent;
    pDst[0] = (unsigned char)YYGetUint32(arg, 1);
    pDst[1] = (unsigned char)YYGetUint32(arg, 2);
    pDst[2] = (unsigned char)YYGetUint32(arg, 3);
    pDst[3] = (unsigned char)YYGetUint32(arg, 4);
    pVB->NextElement(4);
}

void F_Vertex_ubyte4_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Buffer_Vertex* pVB = Init_Vertex_Write(Result, argc, arg, 5);
    if (pVB != NULL)
    {
        unsigned char* pDst = (unsigned char*)pVB->FindNextType(yyVTUBYTE4);
        if (pDst != NULL)
        {
            pDst[0] = (unsigned char)YYGetUint32(arg, 1);
            pDst[1] = (unsigned char)YYGetUint32(arg, 2);
            pDst[2] = (unsigned char)YYGetUint32(arg, 3);
            pDst[3] = (unsigned char)YYGetUint32(arg, 4);
        }
    }
}

void YYGML_vertex_ubyte4(int _buffer, int _x, int _y, int _z, int _w)
{
    if ((_buffer >= 0) || (_buffer < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[_buffer];
        pVB->Alloc();

        unsigned char* pDst = pVB->m_pBuffer8 + pVB->m_StreamCurrent;
        pDst[0] = (unsigned char)_x;
        pDst[1] = (unsigned char)_y;
        pDst[2] = (unsigned char)_z;
        pDst[3] = (unsigned char)_w;
        pVB->NextElement(4);
    }
}

// ============================================================================
// Freeze / Submit / Query / Conversion from IBuffer
// ============================================================================

void _FreezeBuffer(Buffer_Vertex* _pVBuffer)
{
    _pVBuffer->m_pFrozenVB = new VertexBuffer();
    if (_pVBuffer->m_pFrozenVB->Init(_pVBuffer->m_StoredFormat, _pVBuffer->m_VertexCount, 0))
    {
        _pVBuffer->m_pFrozenVB->UpdateFromBuffer(_pVBuffer->m_pBuffer32, (int)_pVBuffer->m_StreamCurrent);
        _pVBuffer->m_Frozen = true;
        MemoryManager::Free(_pVBuffer->m_pBuffer32);
        _pVBuffer->m_pBuffer32 = NULL;
    }
    else
    {
        if (_pVBuffer->m_pFrozenVB != NULL)
        {
            delete _pVBuffer->m_pFrozenVB;
        }
        _pVBuffer->m_pFrozenVB = NULL;
        _pVBuffer->m_Frozen    = false;
    }
}

void F_Vertex_Submit_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    Buffer_Vertex* pVB      = g_VertexBuffers[YYGetInt32(arg, 0)];
    ePrimType      primType = (ePrimType)YYGetInt32(arg, 1);
    intptr_t       texArg   = YYGetPtrOrInt(arg, 2);

    void* pTex = NULL;
    if (GR_Texture_Exists((int)texArg))
    {
        pTex = tex_textures.arr[texArg]->tex;
    }
    else if (texArg != -1)
    {
        YYTPageEntry* pTPE = (YYTPageEntry*)texArg;
        pTex = tex_textures.arr[pTPE->tp]->tex;
    }

    if (pVB->m_Frozen && Graphics::IsSupportedNativePrimtype(primType))
    {
        if ((pVB->m_pFrozenVB == NULL) || !pVB->m_pFrozenVB->IsValid())
        {
            if (pVB->m_pFrozenVB != NULL)
            {
                delete pVB->m_pFrozenVB;
            }
            _FreezeBuffer(pVB);
        }
        Graphics::DrawArrayFromVB(primType, pVB->m_VertexCount, 0, pVB->m_StoredFormat, pTex, pVB->m_pFrozenVB);
        return;
    }

    int           maxVertCount = Graphics::GetMaxDynamicVertexCount();
    int           maxVertSpace = Graphics::GetMaxDynamicVertexSpace();
    VertexFormat* pVF          = GetVertexFormat(pVB->m_StoredFormat);
    if (pVF == NULL)
    {
        Error_Show_Action("vertex_submit: vertex format invalid", true);
        return;
    }

    if (((int)(pVB->m_VertexCount * pVF->m_Size) < maxVertSpace) && (pVB->m_VertexCount < maxVertCount))
    {
        void* pDst = Graphics::AllocVerts(primType, pTex, pVB->m_StoredFormat, pVB->m_VertexCount);
        memcpy(pDst, pVB->m_pBuffer32, pVB->m_StreamCurrent);
        return;
    }

    int primStep = 0;
    if (primType == ePrimType_POINTLIST)
    {
        primStep = 1;
    }
    else if (primType == ePrimType_LINELIST)
    {
        primStep = 2;
    }
    else if (primType == ePrimType_TRILIST)
    {
        primStep = 3;
    }
    else
    {
        return;
    }

    pVF = GetVertexFormat(pVB->m_StoredFormat);
    if (pVF == NULL)
    {
        Error_Show_Action("vertex_submit: vertex format invalid", true);
        return;
    }

    int maxBySpace = (int)((unsigned int)maxVertSpace / pVF->m_Size);
    int batchMax   = (maxBySpace <= maxVertCount) ? maxBySpace : maxVertCount;
    batchMax      -= (batchMax % primStep);

    int            remaining = pVB->m_VertexCount;
    unsigned char* pSrc      = pVB->m_pBuffer8;
    while (remaining > 0)
    {
        int   batch = (remaining <= batchMax) ? remaining : batchMax;
        void* pDst  = Graphics::AllocVerts(primType, pTex, pVB->m_StoredFormat, batch);
        memcpy(pDst, pSrc, (size_t)batch * pVF->m_Size);
        remaining -= batch;
        pSrc      += (size_t)batch * pVF->m_Size;
    }
}

void F_Vertex_Submit_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show_Action("vertex_submit: Illegal argument count", true);
        return;
    }

    int bufIdx = YYGetInt32(arg, 0);
    if ((bufIdx < 0) || (bufIdx >= g_VertexBufferCount) || (g_VertexBuffers[bufIdx] == NULL))
    {
        Error_Show_Action("vertex_submit: Illegal vertex buffer specified.", true);
        return;
    }

    Buffer_Vertex* pVB = g_VertexBuffers[bufIdx];
    if (pVB->m_StoredFormat == -1)
    {
        Error_Show_Action("vertex_submit: Must finish with vertex_end() before submitting.", true);
        return;
    }

    int primType = YYGetInt32(arg, 1);
    int maxPrim  = pVB->m_Frozen ? 6 : 7;
    if ((primType <= 0) || (primType >= maxPrim))
    {
        Error_Show_Action("vertex_submit: Primitive type error.", true);
        return;
    }

    F_Vertex_Submit_release(Result, selfinst, otherinst, argc, arg);
}

void F_Vertex_Freeze_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int            bufIdx = YYGetInt32(arg, 0);
    Buffer_Vertex* pVB    = GetBufferVertex(bufIdx);
    _FreezeBuffer(pVB);
}

void F_Vertex_Freeze_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show_Action("vertex_freeze: Illegal argument count", true);
        return;
    }

    int bufIdx = YYGetInt32(arg, 0);
    if ((bufIdx >= 0) && (bufIdx < g_VertexBufferCount))
    {
        Buffer_Vertex* pVB = g_VertexBuffers[bufIdx];
        if ((pVB != NULL) && !pVB->m_Frozen)
        {
            if (pVB->m_CurrentFormat == -1)
            {
                _FreezeBuffer(pVB);
            }
            else
            {
                Error_Show_Action("vertex_freeze: must end the vertex builder first", true);
            }
            return;
        }
    }

    Error_Show_Action("vertex_freeze: Illegal vertex buffer specified.", true);
}

void F_Vertex_Get_Number_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.v64  = 0;

    if (argc != 1)
    {
        Error_Show_Action("vertex_get_number: Illegal argument count", true);
        return;
    }

    int bufIdx = YYGetInt32(arg, 0);
    if ((bufIdx >= 0) && (bufIdx < g_VertexBufferCount) && (g_VertexBuffers[bufIdx] != NULL))
    {
        Result.val = (double)g_VertexBuffers[bufIdx]->m_VertexCount;
    }
    else
    {
        Error_Show_Action("vertex_get_number: specified vertex buffer doesn't exists", true);
    }
}

void F_Vertex_Create_Buffer_From_Buffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show_Action("vertex_create_buffer_from_buffer: Illegal argument count", true);
        return;
    }

    IBuffer* pBuf = GetIBuffer(YYGetInt32(arg, 0));
    if (pBuf == NULL)
    {
        Error_Show_Action("vertex_create_buffer_from_buffer: specified buffer doesn't exists", true);
        return;
    }

    unsigned int  usedSize = (unsigned int)pBuf->m_UsedSize;
    VertexFormat* pVF      = GetVertexFormat(YYGetInt32(arg, 1));
    if (pVF == NULL)
    {
        Error_Show_Action("vertex_create_buffer_from_buffer: specified vertex format doesn't exist", true);
        return;
    }

    unsigned int allocSize = (usedSize < 256u) ? 256u : usedSize;
    int          vbIdx     = AllocBufferVertex((int)allocSize);
    if ((vbIdx >= 0) && (vbIdx < g_VertexBufferCount) && (g_VertexBuffers[vbIdx] != NULL) && !g_VertexBuffers[vbIdx]->m_Frozen)
    {
        Buffer_Vertex* pVB = g_VertexBuffers[vbIdx];
        memcpy(pVB->m_pBuffer32, pBuf->m_pMemory, (size_t)pBuf->m_UsedSize);

        unsigned int copyBytes = (unsigned int)pBuf->m_UsedSize;
        int          vertCount = (int)(copyBytes / pVF->m_Size);

        pVB->m_CurrentMask             = 0;
        pVB->m_CurrentFormat           = -1;
        pVB->m_StoredFormat            = pVF->m_ID;
        pVB->m_StreamStart             = 0;
        pVB->m_StreamCurrent           = copyBytes;
        pVB->m_VertexCount             = vertCount;
        pVB->m_ElementIndex            = 0;
        pVB->m_ElementCount            = (unsigned int)pVF->m_Count;
        pVB->m_pCurrentFormatVFRelease = NULL;
        Result.val = (double)vbIdx;

        if (IsBigEndian())
        {
            pVF->EndianSwapBuffer(pVB->m_pBuffer8, vertCount, 0, -1, false);
        }
    }
    else
    {
        Error_Show_Action("vertex_create_buffer_from_buffer: could not create vertex buffer", true);
    }
}

void F_Vertex_Create_Buffer_From_Buffer_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 4)
    {
        Error_Show_Action("vertex_create_buffer_from_buffer_ext: Illegal argument count", true);
        return;
    }

    IBuffer* pBuf = GetIBuffer(YYGetInt32(arg, 0));
    if (pBuf == NULL)
    {
        Error_Show_Action("vertex_create_buffer_from_buffer_ext: specified buffer doesn't exists", true);
        return;
    }

    VertexFormat* pVF = GetVertexFormat(YYGetInt32(arg, 1));
    if (pVF == NULL)
    {
        Error_Show_Action("vertex_create_buffer_from_buffer_ext: specified vertex format doesn't exist", true);
        return;
    }

    int srcOffset = YYGetInt32(arg, 2);
    int numVerts  = YYGetInt32(arg, 3);
    int byteSize  = numVerts * (int)pVF->m_Size;
    int vbIdx     = AllocBufferVertex(byteSize);

    if ((vbIdx >= 0) && (vbIdx < g_VertexBufferCount) && (g_VertexBuffers[vbIdx] != NULL) && !g_VertexBuffers[vbIdx]->m_Frozen)
    {
        Buffer_Vertex* pVB = g_VertexBuffers[vbIdx];
        IBuffer::CopyMemoryToMemory(
            pVB->m_pBuffer8,
            byteSize,
            pBuf->m_pMemory,
            pBuf->m_Size,
            srcOffset,
            byteSize,
            0,
            false,
            pBuf->m_Type == eBuffer_Format_Wrap);

        pVB->m_CurrentMask             = 0;
        pVB->m_CurrentFormat           = -1;
        pVB->m_StoredFormat            = pVF->m_ID;
        pVB->m_StreamStart             = 0;
        pVB->m_StreamCurrent           = (unsigned int)byteSize;
        pVB->m_VertexCount             = numVerts;
        pVB->m_ElementIndex            = 0;
        pVB->m_ElementCount            = (unsigned int)pVF->m_Count;
        pVB->m_pCurrentFormatVFRelease = NULL;
        Result.val = (double)vbIdx;

        if (IsBigEndian())
        {
            pVF->EndianSwapBuffer(pVB->m_pBuffer8, numVerts, 0, -1, false);
        }
    }
    else
    {
        Error_Show_Action("vertex_create_buffer_from_buffer_ext: could not create vertex buffer", true);
    }
}

void F_Vertex_Get_Buffer_Size(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int bufIdx = YYGetInt32(arg, 0);
    if ((bufIdx >= 0) && (bufIdx < g_VertexBufferCount) && (g_VertexBuffers[bufIdx] != NULL))
    {
        Result.val = (double)g_VertexBuffers[bufIdx]->m_BufferSize;
    }
    else
    {
        Result.val = -1.0;
        YYError("Vertex Buffer index is out of range");
    }
}

// ============================================================================
// Function Registration
// ============================================================================

void Setup_VertexBufferFunctions(bool _debug)
{
    if (_debug)
    {
        Function_Replace("vertex_position",    F_Vertex_Position_debug);
        Function_Replace("vertex_position_3d", F_Vertex_Position_3d_debug);
        Function_Replace("vertex_colour",      F_Vertex_Colour_debug);
        Function_Replace("vertex_color",       F_Vertex_Colour_debug);
        Function_Replace("vertex_argb",        F_Vertex_ARGB_debug);
        Function_Replace("vertex_texcoord",    F_Vertex_TexCoord_debug);
        Function_Replace("vertex_normal",      F_Vertex_Normal_debug);
        Function_Replace("vertex_float1",      F_Vertex_Float1_debug);
        Function_Replace("vertex_float2",      F_Vertex_Float2_debug);
        Function_Replace("vertex_float3",      F_Vertex_Float3_debug);
        Function_Replace("vertex_float4",      F_Vertex_Float4_debug);
        Function_Replace("vertex_ubyte4",      F_Vertex_ubyte4_debug);
        Function_Replace("vertex_submit",      F_Vertex_Submit_debug);
        Function_Replace("vertex_freeze",      F_Vertex_Freeze_debug);
    }
    else
    {
        Function_Replace("vertex_position",    F_Vertex_Position_release);
        Function_Replace("vertex_position_3d", F_Vertex_Position_3d_release);
        Function_Replace("vertex_colour",      F_Vertex_Colour_release);
        Function_Replace("vertex_color",       F_Vertex_Colour_release);
        Function_Replace("vertex_argb",        F_Vertex_ARGB_release);
        Function_Replace("vertex_texcoord",    F_Vertex_TexCoord_release);
        Function_Replace("vertex_normal",      F_Vertex_Normal_release);
        Function_Replace("vertex_float1",      F_Vertex_Float1_release);
        Function_Replace("vertex_float2",      F_Vertex_Float2_release);
        Function_Replace("vertex_float3",      F_Vertex_Float3_release);
        Function_Replace("vertex_float4",      F_Vertex_Float4_release);
        Function_Replace("vertex_ubyte4",      F_Vertex_ubyte4_release);
        Function_Replace("vertex_submit",      F_Vertex_Submit_release);
        Function_Replace("vertex_freeze",      F_Vertex_Freeze_release);
    }
}

void InitBufferVertexFunctions()
{
    Function_Add("vertex_create_buffer",                 F_Vertex_Create_Buffer_debug,             0, false);
    Function_Add("vertex_create_buffer_ext",             F_Vertex_Create_Buffer_Ext_debug,         1, false);
    Function_Add("vertex_delete_buffer",                 F_Vertex_Delete_Buffer_debug,             1, false);
    Function_Add("vertex_begin",                         F_Vertex_Begin_debug,                     2, false);
    Function_Add("vertex_end",                           F_Vertex_End_debug,                       1, false);
    Function_Add("vertex_position",                      F_Vertex_Position_debug,                  3, false);
    Function_Add("vertex_position_3d",                   F_Vertex_Position_3d_debug,               4, false);
    Function_Add("vertex_colour",                        F_Vertex_Colour_debug,                    3, false);
    Function_Add("vertex_color",                         F_Vertex_Colour_debug,                    3, false);
    Function_Add("vertex_argb",                          F_Vertex_ARGB_debug,                      2, false);
    Function_Add("vertex_texcoord",                      F_Vertex_TexCoord_debug,                  3, false);
    Function_Add("vertex_normal",                        F_Vertex_Normal_debug,                    4, false);
    Function_Add("vertex_float1",                        F_Vertex_Float1_debug,                    2, false);
    Function_Add("vertex_float2",                        F_Vertex_Float2_debug,                    3, false);
    Function_Add("vertex_float3",                        F_Vertex_Float3_debug,                    4, false);
    Function_Add("vertex_float4",                        F_Vertex_Float4_debug,                    5, false);
    Function_Add("vertex_ubyte4",                        F_Vertex_ubyte4_debug,                    5, false);
    Function_Add("vertex_submit",                        F_Vertex_Submit_debug,                    3, false);
    Function_Add("vertex_freeze",                        F_Vertex_Freeze_debug,                    1, false);
    Function_Add("vertex_get_number",                    F_Vertex_Get_Number_debug,                1, false);
    Function_Add("vertex_get_buffer_size",               F_Vertex_Get_Buffer_Size,                 1, false);
    Function_Add("vertex_create_buffer_from_buffer",     F_Vertex_Create_Buffer_From_Buffer,       2, false);
    Function_Add("vertex_create_buffer_from_buffer_ext", F_Vertex_Create_Buffer_From_Buffer_Ext,   4, false);
}
