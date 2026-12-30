// ============================================================================
// Files/Graphics_API/CommonOpenGL/GraphicsM.cpp
// Implements OpenGL matrix stack management (View, Projection, World,
// WorldView, WorldViewProjection), framebuffer clear (hardware and manual
// quad clear), DrawQuad, and Graphics::Init.
// ============================================================================

#include <string.h>

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#else
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES 1
#endif
#include <GL/gl.h>
#include <GL/glext.h>
#endif

#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics_API/Graphics_Perf.h"

#include "Files/Shader/Shader_Class.h"

// ============================================================================
// External Graphics & Shader Dependencies
// ============================================================================

extern bool   g_bManualClear;
extern eCull  g_CullMode;
extern int    old_view_port_x;
extern int    old_view_port_y;
extern int    old_view_port_w;
extern int    old_view_port_h;
extern int    g_CurrFBOWidth;
extern int    g_CurrFBOHeight;

extern void   GR_3D_Light_Process();
extern void   Shader_Set(Shader* _pShader);
extern void   FlushShader();
extern bool   Shader_Set_Uniform_Matrix_N(int _handle, int _num, float* _pMatrix);

// ============================================================================
// File-Scope Globals
// ============================================================================

int      g_UsingGL2            = 1;
TColor   g_LastColour          = 0;
bool     g_GraphicsInitialised = false;
bool     g_RotateDisplay       = false;
yyMatrix m_CurrentMatrix[5];
int      g_col                 = 0;

// ============================================================================
// Graphics Core Implementation
// ============================================================================

void Graphics::Init()
{
    GraphicsPerf::Init();
}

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

void Graphics::DrawQuad(Texture* _pTexture, float _x, float _y, float _x2, float _y2, float u1, float v1, float u2, float v2, unsigned int _col)
{
    SVertex* pVerts = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, _pTexture, sizeof(SVertex), 6);

    pVerts[0].u     = u1;
    pVerts[0].v     = v1;
    pVerts[0].color = _col;
    pVerts[0].x     = _x;
    pVerts[0].y     = _y;
    pVerts[0].z     = 0.0f;

    pVerts[1].u     = u2;
    pVerts[1].v     = v1;
    pVerts[1].color = _col;
    pVerts[1].x     = _x2;
    pVerts[1].y     = _y;
    pVerts[1].z     = 0.0f;

    pVerts[2].u     = u2;
    pVerts[2].v     = v2;
    pVerts[2].color = _col;
    pVerts[2].x     = _x2;
    pVerts[2].y     = _y2;
    pVerts[2].z     = 0.0f;

    pVerts[3].u     = u2;
    pVerts[3].v     = v2;
    pVerts[3].color = _col;
    pVerts[3].x     = _x2;
    pVerts[3].y     = _y2;
    pVerts[3].z     = 0.0f;

    pVerts[4].u     = u1;
    pVerts[4].v     = v2;
    pVerts[4].color = _col;
    pVerts[4].x     = _x;
    pVerts[4].y     = _y2;
    pVerts[4].z     = 0.0f;

    pVerts[5].u     = u1;
    pVerts[5].v     = v1;
    pVerts[5].color = _col;
    pVerts[5].x     = _x;
    pVerts[5].y     = _y;
    pVerts[5].z     = 0.0f;
}

uint64 Graphics::GetTimerFreq()
{
    return 0;
}

uint64 Graphics::GetTimer()
{
    return 0;
}

void Graphics::GetTiming()
{
}

int Graphics::FogType()
{
    return eFogType_TableFog;
}

void Graphics::GetMatrix(eMatrix _type, float* _Matrix)
{
    memcpy(_Matrix, m_CurrentMatrix[_type].m, sizeof(yyMatrix));
}

void Graphics::SetMatrix(eMatrix _type, float* _Matrix)
{
    if (!g_GraphicsInitialised)
    {
        return;
    }

    Graphics::Flush();
    memcpy(m_CurrentMatrix[_type].m, _Matrix, sizeof(yyMatrix));

    if (_type == eM_Projection)
    {
        yyMatrix::Multiply(&m_CurrentMatrix[4], &m_CurrentMatrix[3], &m_CurrentMatrix[1]);
        Graphics::SetRenderState(eRenderState_CullMode, (uint32)g_CullMode);
    }
    else
    {
        yyMatrix::Multiply(&m_CurrentMatrix[3], &m_CurrentMatrix[2], &m_CurrentMatrix[0]);
        yyMatrix::Multiply(&m_CurrentMatrix[4], &m_CurrentMatrix[3], &m_CurrentMatrix[1]);
        if ((_type == eM_View) || (_type == eM_World))
        {
            GR_3D_Light_Process();
        }
    }

    if ((g_UsingGL2 == 1) && (g_ActiveUserShader != NULL))
    {
        Shader_Set_Uniform_Matrix_N(g_ActiveUserShader->m_Matrices, 5, m_CurrentMatrix[0].m);
    }
}

void Graphics::Clear(TColor _colour, float _Z, int _stencil, eClearFlags _flags)
{
    if ((_flags == eClearFlags_ClearNone) || !g_GraphicsInitialised)
    {
        return;
    }

    Graphics::Flush();

    if (g_bManualClear)
    {
        yyMatrix savedWorld = m_CurrentMatrix[eM_World];
        yyMatrix savedView  = m_CurrentMatrix[eM_View];
        yyMatrix savedProj  = m_CurrentMatrix[eM_Projection];

        g_States.SaveStates();
        Shader* pOldShader = g_ActiveUserShader;
        Shader_Set(NULL);
        FlushShader();

        g_States.SetRenderState(eRenderState_ZEnable, 0);
        g_States.SetRenderState(eRenderState_AlphaBlendEnable, 0);
        g_States.SetRenderState(eRenderState_AlphaTestEnable, 0);
        g_States.SetRenderState(eRenderState_Lighting, 0);
        g_States.SetRenderState(eRenderState_CullMode, eCull_NoCulling);
        g_States.SetRenderState(
            eRenderState_ColourWriteEnable,
            ((_flags & eClearFlags_ClearColour) != 0) ? eColourWriteEnableFlags_All : eColourWriteEnableFlags_None);
        g_States.SetRenderState(
            eRenderState_ZWriteEnable,
            ((_flags & eClearFlags_ClearZBuffer) != 0) ? 1u : 0u);

        yyMatrix identity;
        identity.Unit();
        Graphics::SetMatrices(identity.m, identity.m, identity.m);

        SVertexSimple* pVerts = (SVertexSimple*)Graphics::AllocVerts(ePrimType_TRISTRIP, NULL, sizeof(SVertexSimple), 4);
        pVerts[0].x     = -1.0f;
        pVerts[0].y     = -1.0f;
        pVerts[0].z     = _Z;
        pVerts[0].color = _colour;

        pVerts[1].x     = -1.0f;
        pVerts[1].y     = 1.0f;
        pVerts[1].z     = _Z;
        pVerts[1].color = _colour;

        pVerts[2].x     = 1.0f;
        pVerts[2].y     = -1.0f;
        pVerts[2].z     = _Z;
        pVerts[2].color = _colour;

        pVerts[3].x     = 1.0f;
        pVerts[3].y     = 1.0f;
        pVerts[3].z     = _Z;
        pVerts[3].color = _colour;

        Graphics::Flush();
        g_States.RestoreStates();
        Graphics::SetMatrices(savedWorld.m, savedView.m, savedProj.m);
        Shader_Set(pOldShader);
        FlushShader();
    }
    else
    {
        g_States.SaveStates();
        g_States.SetRenderState(eRenderState_ColourWriteEnable, eColourWriteEnableFlags_All);
        g_States.SetRenderState(eRenderState_AlphaBlendEnable, 0);
        g_States.SetRenderState(eRenderState_StencilWriteMask, 0xFFFFFFFFu);
        g_States.SetRenderState(eRenderState_ZWriteEnable, 1);
        g_States.SetRenderState(eRenderState_StencilEnable, 1);

        GLbitfield mask = 0;
        if ((_flags & eClearFlags_ClearColour) != 0)
        {
            g_LastColour = _colour;
            glClearColor(
                (float)(_colour & 0xFFu) / 255.0f,
                (float)((_colour >> 8) & 0xFFu) / 255.0f,
                (float)((_colour >> 16) & 0xFFu) / 255.0f,
                (float)((_colour >> 24) & 0xFFu) / 255.0f);
            mask = GL_COLOR_BUFFER_BIT;
        }
        if ((_flags & eClearFlags_ClearZBuffer) != 0)
        {
            glClearDepth(1.0);
            glClearStencil(_stencil);
            mask |= (GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        }

        g_States.Flush();
        GraphicsPerf::Push(0xFF808080u, "Clear");

        if ((old_view_port_x == 0) && (old_view_port_y == 0)
            && ((old_view_port_w == g_CurrFBOWidth) || (old_view_port_h == g_CurrFBOWidth))
            && ((old_view_port_h == g_CurrFBOHeight) || (old_view_port_w == g_CurrFBOHeight)))
        {
            glDisable(GL_SCISSOR_TEST);
            glClear(mask);
            glEnable(GL_SCISSOR_TEST);
        }
        else
        {
            glClear(mask);
        }

        GraphicsPerf::Pop();
        g_States.RestoreStates();
    }

    ++g_col;
}
