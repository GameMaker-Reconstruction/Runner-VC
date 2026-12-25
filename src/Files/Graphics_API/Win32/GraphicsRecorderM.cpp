// ============================================================================
// Files/Graphics_API/Win32/GraphicsRecorderM.cpp
// Win32 Direct3D 9 static vertex buffer caching and playback for
// GraphicsRecorder 3D models (triangles, lines, and points).
// ============================================================================

#include <string.h>

#include "Files/Graphics_API/D3D.h"
#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics_API/GraphicsRecorder.h"

// ============================================================================
// Hardware Vertex Buffer Management & Draw Playback
// ============================================================================

static const DWORD kRecorderVertexFVF =
    D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1;

void GraphicsRecorder::DeleteHWBuffers()
{
    if (m_pTriangleHWBuffer != NULL)
    {
        ((IDirect3DVertexBuffer9*)m_pTriangleHWBuffer)->Release();
    }
    if (m_pLineHWBuffer != NULL)
    {
        ((IDirect3DVertexBuffer9*)m_pLineHWBuffer)->Release();
    }
    if (m_pPointHWBuffer != NULL)
    {
        ((IDirect3DVertexBuffer9*)m_pPointHWBuffer)->Release();
    }

    m_pTriangleHWBuffer = NULL;
    m_pLineHWBuffer     = NULL;
    m_pPointHWBuffer    = NULL;
}

IDirect3DVertexBuffer9* CreateVBuffer(void* pSrc, int count)
{
    IDirect3DVertexBuffer9* pVBuffer = NULL;
    UINT byteSize = (UINT)(sizeof(SVertexNormal) * count);

    GR_D3D_Device->CreateVertexBuffer(
        byteSize,
        D3DUSAGE_WRITEONLY,
        kRecorderVertexFVF,
        g_DefaultPool,
        &pVBuffer,
        NULL);

    void* pData = NULL;
    pVBuffer->Lock(0, byteSize, &pData, 0);
    memcpy(pData, pSrc, byteSize);
    pVBuffer->Unlock();

    return pVBuffer;
}

void GraphicsRecorder::Draw(float _x, float _y, float _z)
{
    Graphics::Flush();

    yyMatrix m1;
    yyMatrix m2;
    yyMatrix m3;

    Graphics::GetMatrix(eM_World, &m1);
    m2.SetTranslation(_x, _y, _z);
    yyMatrix::Multiply(&m3, &m2, &m1);
    Graphics::SetMatrix(eM_World, &m3);
    DirtyRoomExtents();

    bool oldrep = GR_D3D_Get_Texture_Repeat();
    GR_D3D_Set_Texture_Repeat(true);

    Graphics::SetTexture(g_DefaultTextureStage, m_pTexture);

    if (m_pTriangleVB != NULL)
    {
        if (m_pTriangleHWBuffer == NULL)
        {
            m_pTriangleVB       = ReAllocVerts(m_pTriangleVB, m_ActTriSpace, m_NumTriVerts, -1);
            m_pTriangleHWBuffer = CreateVBuffer(m_pTriangleVB, m_NumTriVerts);
        }

        GR_D3D_Device->SetStreamSource(
            0,
            (IDirect3DVertexBuffer9*)m_pTriangleHWBuffer,
            0,
            sizeof(SVertexNormal));
        GR_D3D_Device->SetFVF(kRecorderVertexFVF);
        GR_D3D_Device->DrawPrimitive(D3DPT_TRIANGLELIST, 0, (UINT)(m_NumTriVerts / 3));
    }

    if (m_pLineVB != NULL)
    {
        if (m_pLineHWBuffer == NULL)
        {
            m_pLineVB       = ReAllocVerts(m_pLineVB, m_ActLineSpace, m_NumLineVerts, -1);
            m_pLineHWBuffer = CreateVBuffer(m_pLineVB, m_NumLineVerts);
        }

        GR_D3D_Device->SetStreamSource(
            0,
            (IDirect3DVertexBuffer9*)m_pLineHWBuffer,
            0,
            sizeof(SVertexNormal));
        GR_D3D_Device->SetFVF(kRecorderVertexFVF);
        GR_D3D_Device->DrawPrimitive(D3DPT_LINELIST, 0, (UINT)(m_NumLineVerts / 2));
    }

    if (m_pPointVB != NULL)
    {
        if (m_pPointHWBuffer == NULL)
        {
            m_pPointVB       = ReAllocVerts(m_pPointVB, m_ActPointSpace, m_NumPointVerts, -1);
            m_pPointHWBuffer = CreateVBuffer(m_pPointVB, m_NumPointVerts);
        }

        GR_D3D_Device->SetStreamSource(
            0,
            (IDirect3DVertexBuffer9*)m_pPointHWBuffer,
            0,
            sizeof(SVertexNormal));
        GR_D3D_Device->SetFVF(kRecorderVertexFVF);
        GR_D3D_Device->DrawPrimitive(D3DPT_POINTLIST, 0, (UINT)m_NumPointVerts);
    }

    Graphics::m_FVF            = 0;
    g_LastPrimType             = (ePrimType)-1;
    g_LastPrimTypeNeedsFlushed = true;

    GR_D3D_Set_Texture_Repeat(oldrep);
    Graphics::SetMatrix(eM_World, &m1);
    DirtyRoomExtents();
}
