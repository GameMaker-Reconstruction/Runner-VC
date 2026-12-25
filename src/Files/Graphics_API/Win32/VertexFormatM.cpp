// ============================================================================
// Files/Graphics_API/Win32/VertexFormatM.cpp
// Direct3D 9 custom vertex declaration creation and teardown for VertexFormat.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <string.h>
#include <d3d9.h>
#include <d3dx9.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Vertex/Vertex_Class.h"

// ============================================================================
// External Direct3D 9 Device Global
// ============================================================================

extern LPDIRECT3DDEVICE9 GR_D3D_Device;

// ============================================================================
// Native Vertex Format Lifecycle
// ============================================================================

void FreeVertexFormat(VertexFormat* _pFormat)
{
    IDirect3DVertexDeclaration9* pDecl = (IDirect3DVertexDeclaration9*)_pFormat->m_pNative;
    if (pDecl != NULL)
    {
        pDecl->Release();
        _pFormat->m_pNative = NULL;
    }
}

void CreateNativeVertexFormat(VertexFormat* _pFormat)
{
    int Indices[yyVUMaxVertexUsage + 1];
    memset(Indices, 0, sizeof(Indices));

    D3DVERTEXELEMENT9* pElements = (D3DVERTEXELEMENT9*)MemoryManager::Alloc(
        sizeof(D3DVERTEXELEMENT9) * (size_t)(_pFormat->m_Count + 1),
        __FILE__,
        __LINE__,
        true);

    for (int i = 0; i < _pFormat->m_Count; ++i)
    {
        VertexElement* pElem = &_pFormat->m_Format[i];

        BYTE declType = D3DDECLTYPE_FLOAT1;
        switch (pElem->m_Type)
        {
            case yyVTFLOAT1: declType = D3DDECLTYPE_FLOAT1;   break;
            case yyVTFLOAT2: declType = D3DDECLTYPE_FLOAT2;   break;
            case yyVTFLOAT3: declType = D3DDECLTYPE_FLOAT3;   break;
            case yyVTFLOAT4: declType = D3DDECLTYPE_FLOAT4;   break;
            case yyVTCOLOR:  declType = D3DDECLTYPE_D3DCOLOR; break;
            case yyVTUBYTE4: declType = D3DDECLTYPE_UBYTE4;   break;
            default:         declType = D3DDECLTYPE_FLOAT1;   break;
        }

        BYTE declUsage = D3DDECLUSAGE_POSITION;
        switch (pElem->m_Usage)
        {
            case yyVUPOSITION:     declUsage = D3DDECLUSAGE_POSITION;     break;
            case yyVUCOLOR:        declUsage = D3DDECLUSAGE_COLOR;        break;
            case yyVUNORMAL:       declUsage = D3DDECLUSAGE_NORMAL;       break;
            case yyVUTEXCOORD:     declUsage = D3DDECLUSAGE_TEXCOORD;     break;
            case yyVUBLENDWEIGHT:  declUsage = D3DDECLUSAGE_BLENDWEIGHT;  break;
            case yyVUBLENDINDICES: declUsage = D3DDECLUSAGE_BLENDINDICES; break;
            case yyVUPSIZE:        declUsage = D3DDECLUSAGE_PSIZE;        break;
            case yyVUTANGENT:      declUsage = D3DDECLUSAGE_TANGENT;      break;
            case yyVUBINORMAL:     declUsage = D3DDECLUSAGE_BINORMAL;     break;
            case yyVUTESSFACTOR:   declUsage = D3DDECLUSAGE_TESSFACTOR;   break;
            case yyVUPOSITIONT:    declUsage = D3DDECLUSAGE_POSITIONT;    break;
            case yyVUFOG:          declUsage = D3DDECLUSAGE_FOG;          break;
            case yyVUDEPTH:        declUsage = D3DDECLUSAGE_DEPTH;        break;
            case yyVUSAMPLE:       declUsage = D3DDECLUSAGE_SAMPLE;       break;
            default:               declUsage = D3DDECLUSAGE_POSITION;     break;
        }

        pElements[i].Stream     = 0;
        pElements[i].Offset     = (WORD)pElem->m_Offset;
        pElements[i].Type       = declType;
        pElements[i].Method     = D3DDECLMETHOD_DEFAULT;
        pElements[i].Usage      = declUsage;
        pElements[i].UsageIndex = (BYTE)Indices[pElem->m_Usage];
        ++Indices[pElem->m_Usage];
    }

    D3DVERTEXELEMENT9& endElem = pElements[_pFormat->m_Count];
    endElem.Stream     = 0xFF;
    endElem.Offset     = 0;
    endElem.Type       = D3DDECLTYPE_UNUSED;
    endElem.Method     = 0;
    endElem.Usage      = 0;
    endElem.UsageIndex = 0;

    IDirect3DVertexDeclaration9* pVertexDecl = NULL;
    if (GR_D3D_Device->CreateVertexDeclaration(pElements, &pVertexDecl) != D3D_OK)
    {
        dbg_csol.Output("Could not create native vertex format\n");
    }

    MemoryManager::Free(pElements);
    _pFormat->m_pNative = pVertexDecl;
}
