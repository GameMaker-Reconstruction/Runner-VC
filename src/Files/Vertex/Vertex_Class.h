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

// ============================================================================
// Single vertex attribute element descriptor (Files/Vertex/Vertex_Class.h:64)
// ============================================================================

struct VertexElement
{
    int           m_Offset;
    yyVertexType  m_Type;
    yyVertexUsage m_Usage;
    unsigned int  m_Bit;
};

// ============================================================================
// Custom vertex format declaration (Files/Vertex/Vertex_Class.h:81)
// ============================================================================

class VertexFormat
{
public:
    int            m_ID;
    int            m_Count;
    VertexElement* m_Format;
    void*          m_pNative;
    unsigned int   m_BitMask;
    unsigned int   m_Size;
    unsigned int   m_yyFVF;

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

// Lookup helper declared here as well for callers that only include Vertex_Class.h
VertexFormat* GetVertexFormat(int _index);

#endif // __VERTEX_CLASS_H__
