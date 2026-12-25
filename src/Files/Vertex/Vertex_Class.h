#ifndef __VERTEX_CLASS_H__
#define __VERTEX_CLASS_H__

// ============================================================================
// Files/Vertex/Vertex_Class.h
// Defines custom vertex attribute types, semantic usages, element descriptors,
// and the VertexFormat container class.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Vertex attribute element data types (Files/Vertex/Vertex_Class.h:22)
// ============================================================================

typedef enum yyVertexType
{
    yyVTFLOAT1  = 1,
    yyVTFLOAT2  = 2,
    yyVTFLOAT3  = 3,
    yyVTFLOAT4  = 4,
    yyVTCOLOR   = 5,
    yyVTUBYTE4  = 6,
    yyVTMaxType = 6,
} yyVertexType;

YY_LAYOUT_ASSERT(sizeof(yyVertexType) == 4, "yyVertexType size mismatch");

// ============================================================================
// Vertex attribute semantic usages (Files/Vertex/Vertex_Class.h:45)
// ============================================================================

typedef enum yyVertexUsage
{
    yyVUPOSITION       = 1,
    yyVUCOLOR          = 2,
    yyVUNORMAL         = 3,
    yyVUTEXCOORD       = 4,
    yyVUBLENDWEIGHT    = 5,
    yyVUBLENDINDICES   = 6,
    yyVUPSIZE          = 7,
    yyVUTANGENT        = 8,
    yyVUBINORMAL       = 9,
    yyVUTESSFACTOR     = 10,
    yyVUPOSITIONT      = 11,
    yyVUFOG            = 12,
    yyVUDEPTH          = 13,
    yyVUSAMPLE         = 14,
    yyVUMaxVertexUsage = 14,
} yyVertexUsage;

YY_LAYOUT_ASSERT(sizeof(yyVertexUsage) == 4, "yyVertexUsage size mismatch");

// ============================================================================
// Single vertex attribute element descriptor (Files/Vertex/Vertex_Class.h:64)
// ============================================================================

struct VertexElement
{
    /* +0x0000 */ int           m_Offset;
    /* +0x0004 */ yyVertexType  m_Type;
    /* +0x0008 */ yyVertexUsage m_Usage;
    /* +0x000c */ unsigned int  m_Bit;
};

YY_LAYOUT_ASSERT(sizeof(VertexElement) == 16, "VertexElement size mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexElement, m_Offset) == 0x00, "VertexElement::m_Offset offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexElement, m_Type)   == 0x04, "VertexElement::m_Type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexElement, m_Usage)  == 0x08, "VertexElement::m_Usage offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexElement, m_Bit)    == 0x0c, "VertexElement::m_Bit offset mismatch");

// ============================================================================
// Custom vertex format declaration (Files/Vertex/Vertex_Class.h:81)
// ============================================================================

class VertexFormat
{
public:
    /* +0x0000 */ int            m_ID;
    /* +0x0004 */ int            m_Count;
    /* +0x0008 */ VertexElement* m_Format;
    /* +0x000c */ void*          m_pNative;
    /* +0x0010 */ unsigned int   m_BitMask;
    /* +0x0014 */ unsigned int   m_Size;
    /* +0x0018 */ unsigned int   m_yyFVF;

    VertexFormat()
    {
        m_ID      = 0;
        m_Count   = 0;
        m_Format  = NULL;
        m_pNative = NULL;
        m_BitMask = 0;
        m_Size    = 0;
        m_yyFVF   = 0;
    }

    void Add(yyVertexType _type, yyVertexUsage _usage, unsigned int _bitmask);
    void EndianSwapBuffer(unsigned char* _pBuffer, int _numverts, int _offset, int _buffsize, bool _wrap);

    static int GetTypeSize(yyVertexType _type);
    static int GetNumElementsInType(yyVertexType _type);
    static int GetElementSizeInType(yyVertexType _type);
};

YY_LAYOUT_ASSERT(sizeof(VertexFormat) == 28, "VertexFormat size mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexFormat, m_ID)      == 0x00, "VertexFormat::m_ID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexFormat, m_Count)   == 0x04, "VertexFormat::m_Count offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexFormat, m_Format)  == 0x08, "VertexFormat::m_Format offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexFormat, m_pNative) == 0x0c, "VertexFormat::m_pNative offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexFormat, m_BitMask) == 0x10, "VertexFormat::m_BitMask offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexFormat, m_Size)    == 0x14, "VertexFormat::m_Size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexFormat, m_yyFVF)   == 0x18, "VertexFormat::m_yyFVF offset mismatch");

// Lookup helper declared here as well for callers that only include Vertex_Class.h
VertexFormat* GetVertexFormat(int _index);

#endif // __VERTEX_CLASS_H__
