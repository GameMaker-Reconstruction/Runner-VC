// ============================================================================
// Files/Graphics_API/Win32/GraphicsM.cpp
// Win32 Direct3D 9 core graphics routines: transform matrix stack management
// (View, Projection with D3D9 half-pixel offset, World, WorldView,
// WorldViewProjection), fog capability query, QPC frame timing, DrawQuad,
// Graphics::Init/Quit, and hardware + multi-RT manual quad Clear.
// ============================================================================

#include <string.h>
#include <malloc.h>

#include "Files/Graphics_API/D3D.h"
#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Shader/Shader_Class.h"
#include "GameMaker.h"

// ============================================================================
// External Cross-Module Dependencies
// ============================================================================

extern void GR_3D_Light_Process();
extern void Shader_Set(Shader* _pShader);
extern void FlushShader();
extern bool Shader_Set_Uniform_Matrix_N(int _handle, int _num, float* _pMatrix);

// ============================================================================
// Class Static & Global Definitions
// ============================================================================

int           Graphics::m_FVF           = 0;
VertexBuffer* Graphics::m_pFirstVBuffer = NULL;
VertexBuffer* Graphics::m_pLastVBuffer  = NULL;
void*         Graphics::m_pFont         = NULL;

float         m_CurrentMatrix[80];
bool          g_bDoProjMatOffset        = true;
bool          g_GraphicsInitialised     = false;

static float        g_CoordFixScalePropRange = 0.01f;
static float        ms_fFrameRate            = 0.0f;
static float        ms_fDeltaTime            = 0.0f;
static float        ms_fDeltaScale           = 0.0f;
static float        ms_fLastFrameMS          = 0.0f;
static unsigned int ms_uFPS                  = 0;
static unsigned int ms_uFPSCurrent           = 0;
static uint64       ms_uCurrentTime          = 0;
static uint64       ms_uLastFrame            = 0;
static uint64       ms_uFPSTick              = 0;
static uint64       ms_uTimerFreq            = 0;

// ============================================================================
// Matrix Stack Management
// ============================================================================

void Graphics::GetMatrix(eMatrix _type, float* _Matrix)
{
    memcpy(_Matrix, &m_CurrentMatrix[16 * _type], sizeof(D3DMATRIX));
}

void Graphics::SetMatrix(eMatrix _type, float* _Matrix)
{
    if (GR_D3D_Device == NULL)
    {
        return;
    }

    Graphics::Flush();

    float* pDest = &m_CurrentMatrix[16 * _type];
    memcpy(pDest, _Matrix, sizeof(D3DMATRIX));

    if ((_type == eM_Projection) && g_bDoProjMatOffset)
    {
        g_CoordFixScaleX = 1.0f;
        g_CoordFixScaleY = 1.0f;
        pDest[12] = (float)((double)pDest[12] - (1.0 / (double)(float)g_ViewPortW));
        pDest[13] = (float)((double)pDest[13] + (1.0 / (double)(float)g_ViewPortH));
    }

    D3DTRANSFORMSTATETYPE d3dType;
    switch (_type)
    {
        case eM_View:
            d3dType = D3DTS_VIEW;
            break;
        case eM_Projection:
            d3dType = D3DTS_PROJECTION;
            break;
        default:
            d3dType = D3DTS_WORLD;
            break;
    }

    // Recompute composite matrices:
    //   m_CurrentMatrix[0..15]  = View
    //   m_CurrentMatrix[16..31] = Projection
    //   m_CurrentMatrix[32..47] = World
    //   m_CurrentMatrix[48..63] = World * View
    //   m_CurrentMatrix[64..79] = (World * View) * Projection
    yyMatrix::Multiply(
        (yyMatrix*)&m_CurrentMatrix[48],
        (yyMatrix*)&m_CurrentMatrix[32],
        (yyMatrix*)&m_CurrentMatrix[0]);
    yyMatrix::Multiply(
        (yyMatrix*)&m_CurrentMatrix[64],
        (yyMatrix*)&m_CurrentMatrix[48],
        (yyMatrix*)&m_CurrentMatrix[16]);

    GR_D3D_Device->SetTransform(d3dType, (const D3DMATRIX*)pDest);

    if (_type == eM_View)
    {
        GR_3D_Light_Process();
    }
    else if (_type == eM_Projection)
    {
        _SetFogDistances();
    }

    if (g_ActiveUserShader != NULL)
    {
        Shader_Set_Uniform_Matrix_N(g_ActiveUserShader->m_Matrices, 5, m_CurrentMatrix);
    }
}

// ============================================================================
// Fog Capability & High-Resolution Timing
// ============================================================================

int Graphics::FogType()
{
    if ((GR_D3D_Caps.RasterCaps & D3DPRASTERCAPS_FOGTABLE) != 0)
    {
        return eFogType_TableFog;
    }
    if ((GR_D3D_Caps.RasterCaps & D3DPRASTERCAPS_FOGVERTEX) != 0)
    {
        return eFogType_VertexFog;
    }
    return 0;
}

uint64 Graphics::GetTimerFreq()
{
    LARGE_INTEGER a;
    if (QueryPerformanceFrequency(&a))
    {
        ms_uTimerFreq = (uint64)a.QuadPart;
        return ms_uTimerFreq;
    }

    ms_uTimerFreq = 1000;
    return 1000;
}

uint64 Graphics::GetTimer()
{
    if (ms_uTimerFreq == 1000)
    {
        return (uint64)GetTickCount();
    }

    LARGE_INTEGER a;
    QueryPerformanceCounter(&a);
    return (uint64)a.QuadPart;
}

void Graphics::GetTiming()
{
    uint64 nLastTime = ms_uCurrentTime;
    uint64 curTime   = GetTimer();

    ms_uLastFrame   = curTime - nLastTime;
    ms_uCurrentTime = curTime;
    ms_fDeltaTime   = (float)((double)ms_uLastFrame / (double)ms_uTimerFreq);
    ms_fDeltaScale  = ms_fFrameRate * ms_fDeltaTime;

    ms_uFPSTick += (curTime - nLastTime);
    ++ms_uFPSCurrent;

    ms_fLastFrameMS = (float)((1000.0 / (double)ms_uTimerFreq) * (double)ms_uLastFrame);

    if (ms_uFPSTick > ms_uTimerFreq)
    {
        ms_uFPS        = ms_uFPSCurrent;
        ms_uFPSTick   -= ms_uTimerFreq;
        ms_uFPSCurrent = 0;
        GetTimerFreq();
    }
}

// ============================================================================
// Debug Primitives, Init, Quit, and Framebuffer Clear
// ============================================================================

void Graphics::DrawNumber(float _x, float _y, float _scale, int _number)
{
    (void)_x;
    (void)_y;
    (void)_scale;
    (void)_number;
}

void Graphics::DrawChar(float _x, float _y, float _scale, int _value)
{
    (void)_x;
    (void)_y;
    (void)_scale;
    (void)_value;
}

void Graphics::DrawQuad(
    Texture* _pTexture,
    float _x, float _y,
    float _x2, float _y2,
    float u1, float v1,
    float u2, float v2,
    unsigned int _col)
{
    struct SD3DQuadVertex
    {
        float        x;
        float        y;
        float        z;
        unsigned int color;
        float        u;
        float        v;
    };

    const DWORD kQuadFVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;

    SD3DQuadVertex v[4];
    v[0].x     = _x;
    v[0].y     = _y;
    v[0].z     = 0.0f;
    v[0].color = _col;
    v[0].u     = u1;
    v[0].v     = v1;

    v[1].x     = _x2;
    v[1].y     = _y;
    v[1].z     = 0.0f;
    v[1].color = _col;
    v[1].u     = u2;
    v[1].v     = v1;

    v[2].x     = _x2;
    v[2].y     = _y2;
    v[2].z     = 0.0f;
    v[2].color = _col;
    v[2].u     = u2;
    v[2].v     = v2;

    v[3].x     = _x;
    v[3].y     = _y2;
    v[3].z     = 0.0f;
    v[3].color = _col;
    v[3].u     = u1;
    v[3].v     = v2;

    GR_D3D_Device->SetFVF(kQuadFVF);
    Graphics::SetTexture(0, _pTexture);
    GR_D3D_Device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, v, sizeof(SD3DQuadVertex));
    Graphics::m_FVF = (int)kQuadFVF;
}

void Graphics::Init()
{
    g_SceneBegin = 0;
    GraphicsPerf::Init();
    GetTimerFreq();
    ms_uCurrentTime = GetTimer();
    D3DXCreateTextureFromFileW(GR_D3D_Device, L"font.png", (LPDIRECT3DTEXTURE9*)&Graphics::m_pFont);
}

void Graphics::Quit()
{
    Graphics::ReleaseTargetStacks();

    if (Graphics::m_pFont != NULL)
    {
        ((IDirect3DTexture9*)Graphics::m_pFont)->Release();
        Graphics::m_pFont = NULL;
    }

    if (GR_D3D_Device != NULL)
    {
        while ((int)GR_D3D_Device->Release() > 0)
        {
        }
        GR_D3D_Device = NULL;
    }

    if (GR_D3D_InterfaceEx != NULL)
    {
        GR_D3D_InterfaceEx->Release();
        GR_D3D_InterfaceEx = NULL;
        GR_D3D_Interface   = NULL;
    }
    else if (GR_D3D_Interface != NULL)
    {
        GR_D3D_Interface->Release();
        GR_D3D_Interface = NULL;
    }

    g_GraphicsInitialised = false;
    g_LastWindowWidth     = -1;
    g_LastWindowHeight    = -1;
}

void Graphics::Clear(TColor _colour, float _Z, int _stencil, eClearFlags _flags)
{
    (void)_stencil;

    if ((GR_D3D_Device == NULL) || (_flags == eClearFlags_ClearNone) || (g_SceneBegin != 1))
    {
        return;
    }

    Graphics::Flush();

    D3DCOLOR d3dCol = (_colour & 0xFF00FF00u)
                    | ((_colour & 0x000000FFu) << 16)
                    | ((_colour & 0x00FF0000u) >> 16);

    if (g_bManualClear)
    {
        IDirect3DSurface9** pRTSurfs = (g_MaxSupportedRTs > 0)
            ? (IDirect3DSurface9**)_alloca((size_t)g_MaxSupportedRTs * sizeof(IDirect3DSurface9*))
            : NULL;

        int numRTs = 0;
        for (int i = 0; i < g_MaxSupportedRTs; ++i)
        {
            IDirect3DSurface9* pSurf = NULL;
            if (GR_D3D_Device->GetRenderTarget((DWORD)i, &pSurf) == D3D_OK)
            {
                pRTSurfs[numRTs++] = pSurf;
            }
        }

        IDirect3DSurface9* pDepthSurf = NULL;
        GR_D3D_Device->GetDepthStencilSurface(&pDepthSurf);

        yyMatrix origWorld;
        yyMatrix origView;
        yyMatrix origProj;
        Graphics::GetMatrix(eM_World, origWorld.m);
        Graphics::GetMatrix(eM_View, origView.m);
        Graphics::GetMatrix(eM_Projection, origProj.m);

        g_States.SaveStates();

        Shader* BackupUserShader = g_ActiveUserShader;
        Shader_Set(NULL);
        FlushShader();

        g_States.SetRenderState(eRenderState_ZEnable, 1u);
        g_States.SetRenderState(eRenderState_ZFunc, eCmpFunc_CmpAlways);
        g_States.SetRenderState(eRenderState_AlphaBlendEnable, 0u);
        g_States.SetRenderState(eRenderState_AlphaTestEnable, 0u);
        g_States.SetRenderState(eRenderState_Lighting, 0u);
        g_States.SetRenderState(eRenderState_CullMode, eCull_NoCulling);
        g_States.SetRenderState(
            eRenderState_ColourWriteEnable,
            ((_flags & eClearFlags_ClearColour) != 0) ? eColourWriteEnableFlags_All : eColourWriteEnableFlags_None);
        g_States.SetRenderState(
            eRenderState_ZWriteEnable,
            ((_flags & eClearFlags_ClearZBuffer) != 0) ? 1u : 0u);

        yyMatrix unitMat;
        unitMat.Unit();
        g_bDoProjMatOffset = false;

        Graphics::SetMatrix(eM_World, unitMat.m);
        DirtyRoomExtents();
        Graphics::SetMatrix(eM_View, unitMat.m);
        DirtyRoomExtents();
        Graphics::SetMatrix(eM_Projection, unitMat.m);
        DirtyRoomExtents();

        if (numRTs > 1)
        {
            Graphics::SaveRenderTarget();
        }

        for (int i = 1; i < numRTs; ++i)
        {
            GR_D3D_Device->SetRenderTarget((DWORD)i, NULL);
        }

        for (int i = 0; i < numRTs; ++i)
        {
            if (numRTs > 1)
            {
                GR_D3D_Device->SetRenderTarget(0, pRTSurfs[i]);
                GR_D3D_Device->SetDepthStencilSurface((i == 0) ? pDepthSurf : NULL);
            }

            SVertexSimple* pVerts = (SVertexSimple*)Graphics::AllocVerts(
                ePrimType_TRISTRIP,
                NULL,
                sizeof(SVertexSimple),
                4);

            pVerts[0].x     = -1.0f;
            pVerts[0].y     = -1.0f;
            pVerts[0].z     = _Z;
            pVerts[0].color = d3dCol;

            pVerts[1].x     = -1.0f;
            pVerts[1].y     = 1.0f;
            pVerts[1].z     = _Z;
            pVerts[1].color = d3dCol;

            pVerts[2].x     = 1.0f;
            pVerts[2].y     = -1.0f;
            pVerts[2].z     = _Z;
            pVerts[2].color = d3dCol;

            pVerts[3].x     = 1.0f;
            pVerts[3].y     = 1.0f;
            pVerts[3].z     = _Z;
            pVerts[3].color = d3dCol;

            Graphics::Flush();
        }

        if (numRTs > 1)
        {
            Graphics::RestoreRenderTarget();
        }

        for (int i = 0; i < numRTs; ++i)
        {
            if (pRTSurfs[i] != NULL)
            {
                pRTSurfs[i]->Release();
            }
        }

        if (pDepthSurf != NULL)
        {
            pDepthSurf->Release();
        }

        g_States.RestoreStates();

        Graphics::SetMatrix(eM_World, origWorld.m);
        DirtyRoomExtents();
        Graphics::SetMatrix(eM_View, origView.m);
        DirtyRoomExtents();
        Graphics::SetMatrix(eM_Projection, origProj.m);
        DirtyRoomExtents();

        Shader_Set(BackupUserShader);
        FlushShader();
        g_bDoProjMatOffset = true;
    }
    else
    {
        DWORD clearFlags = 0;
        if ((_flags & eClearFlags_ClearColour) != 0)
        {
            clearFlags |= D3DCLEAR_TARGET;
        }
        if ((_flags & eClearFlags_ClearStencil) != 0)
        {
            clearFlags |= D3DCLEAR_STENCIL;
        }
        if ((_flags & eClearFlags_ClearZBuffer) != 0)
        {
            clearFlags |= D3DCLEAR_ZBUFFER;
        }

        GR_D3D_Device->Clear(0, NULL, clearFlags, d3dCol, 1.0f, 0);
    }
}
