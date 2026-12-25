#ifndef __GRAPHICS_H__
#define __GRAPHICS_H__

// ============================================================================
// Files/Graphics_API/Graphics.h
// Core graphics abstraction layer: render/sampler state enumerations,
// ImageInfo, VertexBuffer, Graphics static interface, RenderStateCollection,
// and RenderStateManager.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Files/Graphics_API/Texture.h"

class Buffer_Standard;
struct cAdapter;

#ifndef __defined_TColor__
#define __defined_TColor__
typedef unsigned int TColor;
#endif

// ============================================================================
// Render State, Matrix, Clear, Blend, Primitive, and Sampler Enumerations
// ============================================================================

enum eRenderState
{
    eRenderState_None                     = 0,
    eRenderState_ZEnable                  = 1,
    eRenderState_FillMode                 = 2,
    eRenderState_ShadeMode                = 3,
    eRenderState_ZWriteEnable             = 4,
    eRenderState_AlphaTestEnable          = 5,
    eRenderState_SrcBlend                 = 6,
    eRenderState_DestBlend                = 7,
    eRenderState_CullMode                 = 8,
    eRenderState_ZFunc                    = 9,
    eRenderState_AlphaRef                 = 10,
    eRenderState_AlphaFunc                = 11,
    eRenderState_AlphaBlendEnable         = 12,
    eRenderState_FogEnable                = 13,
    eRenderState_SpecularEnable           = 14,
    eRenderState_FogColour                = 15,
    eRenderState_FogTableMode             = 16,
    eRenderState_FogStart                 = 17,
    eRenderState_FogEnd                   = 18,
    eRenderState_FogDensity               = 19,
    eRenderState_RangeFogEnable           = 20,
    eRenderState_Lighting                 = 21,
    eRenderState_Ambient                  = 22,
    eRenderState_FogVertexMode            = 23,
    eRenderState_ColourWriteEnable        = 24,
    eRenderState_StencilEnable            = 25,
    eRenderState_StencilFail              = 26,
    eRenderState_StencilZFail             = 27,
    eRenderState_StencilPass              = 28,
    eRenderState_StencilFunc              = 29,
    eRenderState_StencilRef               = 30,
    eRenderState_StencilMask              = 31,
    eRenderState_StencilWriteMask         = 32,
    eRenderState_SeparateAlphaBlendEnable = 33,
    eRenderState_SrcBlendAlpha            = 34,
    eRenderState_DestBlendAlpha           = 35,
    eRenderState_MAX                      = 36,
};
YY_LAYOUT_ASSERT(sizeof(eRenderState) == 4, "eRenderState size mismatch");

enum eMatrix
{
    eM_View       = 0,
    eM_Projection = 1,
    eM_World      = 2,
};
YY_LAYOUT_ASSERT(sizeof(eMatrix) == 4, "eMatrix size mismatch");

enum eClearFlags
{
    eClearFlags_ClearNone    = 0,
    eClearFlags_ClearColour  = 1,
    eClearFlags_ClearZBuffer = 2,
    eClearFlags_ClearStencil = 4,
};
YY_LAYOUT_ASSERT(sizeof(eClearFlags) == 4, "eClearFlags size mismatch");

enum eCmpFunc
{
    eCmpFunc_CmpNever        = 1,
    eCmpFunc_CmpLess         = 2,
    eCmpFunc_CmpEqual        = 3,
    eCmpFunc_CmpLessEqual    = 4,
    eCmpFunc_CmpGreater      = 5,
    eCmpFunc_CmpNotEqual     = 6,
    eCmpFunc_CmpGreaterEqual = 7,
    eCmpFunc_CmpAlways       = 8,
};
YY_LAYOUT_ASSERT(sizeof(eCmpFunc) == 4, "eCmpFunc size mismatch");

enum eCull
{
    eCull_NoCulling        = 0,
    eCull_Clockwise        = 1,
    eCull_CounterClockwise = 2,
};
YY_LAYOUT_ASSERT(sizeof(eCull) == 4, "eCull size mismatch");

enum eFillMode
{
    eFillMode_Point     = 1,
    eFillMode_Wireframe = 2,
    eFillMode_Solid     = 3,
};
YY_LAYOUT_ASSERT(sizeof(eFillMode) == 4, "eFillMode size mismatch");

enum eShadeMode
{
    eShadeMode_Flat    = 1,
    eShadeMode_Gouraud = 2,
};
YY_LAYOUT_ASSERT(sizeof(eShadeMode) == 4, "eShadeMode size mismatch");

enum eFogType
{
    eFogType_TableFog  = 1,
    eFogType_VertexFog = 2,
};
YY_LAYOUT_ASSERT(sizeof(eFogType) == 4, "eFogType size mismatch");

enum eFog
{
    eFog_NoFog     = 0,
    eFog_ExpFog    = 1,
    eFog_Exp2Fog   = 2,
    eFog_LinearFog = 3,
};
YY_LAYOUT_ASSERT(sizeof(eFog) == 4, "eFog size mismatch");

enum eBlend
{
    eBlend_Zero           = 1,
    eBlend_One            = 2,
    eBlend_SrcColour      = 3,
    eBlend_InvSrcColour   = 4,
    eBlend_SrcAlpha       = 5,
    eBlend_InvSrcAlpha    = 6,
    eBlend_DestAlpha      = 7,
    eBlend_InvDestAlpha   = 8,
    eBlend_DestColour     = 9,
    eBlend_InvDestColour  = 10,
    eBlend_SrcAlphaSat    = 11,
    eBlend_BothSrcAlpha   = 12,
    eBlend_BothInvSrcAlpha = 13,
    eBlend_BlendFactor    = 14,
    eBlend_InvBlendFactor = 15,
    eBlend_SrcColour2     = 16,
    eBlend_InvSrcColour2  = 17,
};
YY_LAYOUT_ASSERT(sizeof(eBlend) == 4, "eBlend size mismatch");

enum eStencilOp
{
    eStencilOp_Keep    = 1,
    eStencilOp_Zero    = 2,
    eStencilOp_Replace = 3,
    eStencilOp_Incrsat = 4,
    eStencilOp_Decrsat = 5,
    eStencilOp_Invert  = 6,
    eStencilOp_Incr    = 7,
    eStencilOp_Decr    = 8,
};
YY_LAYOUT_ASSERT(sizeof(eStencilOp) == 4, "eStencilOp size mismatch");

enum ePrimType
{
    ePrimType_POINTLIST = 1,
    ePrimType_LINELIST  = 2,
    ePrimType_LINESTRIP = 3,
    ePrimType_TRILIST   = 4,
    ePrimType_TRISTRIP  = 5,
    ePrimType_TRIFAN    = 6,
    ePrimType_SPRITE    = 7,
};
YY_LAYOUT_ASSERT(sizeof(ePrimType) == 4, "ePrimType size mismatch");

enum eSamplerState
{
    eSamplerState_MagFilter = 0,
    eSamplerState_MinFilter = 1,
    eSamplerState_AddressU  = 2,
    eSamplerState_AddressV  = 3,
    eSamplerState_MipFilter = 4,
    eSamplerState_MinMip    = 5,
    eSamplerState_MaxMip    = 6,
    eSamplerState_MipBias   = 7,
    eSamplerState_MaxAniso  = 8,
    eSamplerState_MipEnable = 9,
    eSamplerState_MAX       = 10,
};
YY_LAYOUT_ASSERT(sizeof(eSamplerState) == 4, "eSamplerState size mismatch");

enum eFilter
{
    eFilter_PointFiltering       = 0,
    eFilter_LinearFiltering      = 1,
    eFilter_AnisotropicFiltering = 2,
    eFilter_MAX                  = 3,
};
YY_LAYOUT_ASSERT(sizeof(eFilter) == 4, "eFilter size mismatch");

enum eTextureWrap
{
    eTextureWrap_Wrap  = 0,
    eTextureWrap_Clamp = 1,
};
YY_LAYOUT_ASSERT(sizeof(eTextureWrap) == 4, "eTextureWrap size mismatch");

enum eColourWriteEnableFlags
{
    eColourWriteEnableFlags_None  = 0,
    eColourWriteEnableFlags_Red   = 1,
    eColourWriteEnableFlags_Green = 2,
    eColourWriteEnableFlags_Blue  = 4,
    eColourWriteEnableFlags_Alpha = 8,
    eColourWriteEnableFlags_All   = 15,
};
YY_LAYOUT_ASSERT(sizeof(eColourWriteEnableFlags) == 4, "eColourWriteEnableFlags size mismatch");

enum eMipEnable
{
    eMipEnable_DontCare   = -1,
    eMipEnable_Off        = 0,
    eMipEnable_On         = 1,
    eMipEnable_OnlyMarked = 2,
};
YY_LAYOUT_ASSERT(sizeof(eMipEnable) == 4, "eMipEnable size mismatch");

// ============================================================================
// Image Metadata Descriptor (sizeof == 28)
// ============================================================================

struct ImageInfo
{
    /* +0x0000 */ uint32         width;
    /* +0x0004 */ uint32         height;
    /* +0x0008 */ uint32         depth;
    /* +0x000c */ uint32         mipLevels;
    /* +0x0010 */ eTextureFormat format;
    /* +0x0014 */ uint32         resourceType;
    /* +0x0018 */ uint32         fileFormat;
};

YY_LAYOUT_ASSERT(sizeof(ImageInfo) == 28, "ImageInfo size mismatch");
YY_LAYOUT_ASSERT(offsetof(ImageInfo, width)        == 0x00, "ImageInfo::width offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ImageInfo, height)       == 0x04, "ImageInfo::height offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ImageInfo, depth)        == 0x08, "ImageInfo::depth offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ImageInfo, mipLevels)    == 0x0c, "ImageInfo::mipLevels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ImageInfo, format)       == 0x10, "ImageInfo::format offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ImageInfo, resourceType) == 0x14, "ImageInfo::resourceType offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ImageInfo, fileFormat)   == 0x18, "ImageInfo::fileFormat offset mismatch");

// ============================================================================
// Hardware/Software Vertex Buffer Wrapper (sizeof == 64)
// ============================================================================

class VertexBuffer
{
public:
    /* +0x0000 */ VertexBuffer* m_pPrev;
    /* +0x0004 */ VertexBuffer* m_pNext;
    /* +0x0008 */ unsigned int  m_Flags;
    /* +0x000c */ void*         m_pVertexBuffer;
    /* +0x0010 */ void*         m_pHW0;
    /* +0x0014 */ void*         m_pHW1;
    /* +0x0018 */ void*         m_pHW2;
    /* +0x001c */ void*         m_pHW3;
    /* +0x0020 */ int           m_FVF;
    /* +0x0024 */ int           m_FVFSize;
    /* +0x0028 */ int           m_LockCurrent;
    /* +0x002c */ int           m_Current;
    /* +0x0030 */ int           m_Total;
    /* +0x0034 */ void*         m_pAddress;
    /* +0x0038 */ uint64        m_FrameLock;

    static uint64 ms_FrameLock;

    VertexBuffer()
    {
        m_pPrev         = NULL;
        m_pNext         = NULL;
        m_Flags         = 0;
        m_pVertexBuffer = NULL;
        m_pHW0          = NULL;
        m_pHW1          = NULL;
        m_pHW2          = NULL;
        m_pHW3          = NULL;
        m_FVF           = 0;
        m_FVFSize       = 0;
        m_LockCurrent   = 0;
        m_Current       = 0;
        m_Total         = 0;
        m_pAddress      = NULL;
        m_FrameLock     = 0;
    }

    ~VertexBuffer();
    void Lock();
    void Lock(int _size);
    void Unlock();
    bool Init(int _fvf, int _size, int _flags);
    void UpdateFromBuffer(void* _pData, int _size);
    bool IsValid();
};

YY_LAYOUT_ASSERT(sizeof(VertexBuffer) == 64, "VertexBuffer size mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_pPrev)         == 0x00, "VertexBuffer::m_pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_pNext)         == 0x04, "VertexBuffer::m_pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_Flags)         == 0x08, "VertexBuffer::m_Flags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_pVertexBuffer) == 0x0c, "VertexBuffer::m_pVertexBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_pHW0)          == 0x10, "VertexBuffer::m_pHW0 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_FVF)           == 0x20, "VertexBuffer::m_FVF offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_FVFSize)       == 0x24, "VertexBuffer::m_FVFSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_Total)         == 0x30, "VertexBuffer::m_Total offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_pAddress)      == 0x34, "VertexBuffer::m_pAddress offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexBuffer, m_FrameLock)     == 0x38, "VertexBuffer::m_FrameLock offset mismatch");

// ============================================================================
// Core Static Graphics Interface (sizeof == 1)
// ============================================================================

class Graphics
{
public:
    static VertexBuffer* m_pFirstVBuffer;
    static VertexBuffer* m_pLastVBuffer;
    static int           m_FVF;
    static void*         m_pFont;
    static bool          m_DrawAll;
    static int           m_AdapterCount;
    static cAdapter*     m_pAdapters;
    static int           m_MultisampleAvail;

    static void Init();
    static void Quit();
    static void EndInit();

    static bool IsValid() { return true; }

    static void          SetTexture(int _stage, void* _pTexture);
    static VertexBuffer* FindVBSpace(int _fvf, int _numVerts);
    static void          Flush();
    static void          TextureFlush(bool _bReset);
    static void*         AllocVerts(ePrimType _prim, void* _pTex, int _fvfSize, int _numVerts);
    static void          FreeVerts(int _numVerts);
    static int           GetMaxDynamicVertexCount();
    static int           GetMaxDynamicVertexSpace();
    static bool          IsSupportedNativePrimtype(ePrimType _prim);

    static VertexBuffer* AddVertexBuffer(int _fvf, int _numVerts, bool _bDynamic);
    static void          VBLinkLast(VertexBuffer* _pVB);
    static void          VBUnLast(VertexBuffer* _pVB);
    static int           FVFSize(int _fvf);

    static void ResetVBuffers();
    static void SceneBegin();
    static void SceneEnd();

    static void   DrawNumber(float _x, float _y, float _z, int _val);
    static void   DrawChar(float _x, float _y, float _z, int _ch);
    static void   DrawQuad(Texture* _pTex, float _x, float _y, float _w, float _h, float _u1, float _v1, float _u2, float _v2, unsigned int _col);
    static uint64 GetTimerFreq();
    static uint64 GetTimer();
    static void   GetTiming();
    static int    GetFVF(int _fvf);

    static int  FogType();
    static void SetRenderStateEx(int _state, uint32 _value);
    static void SetSamplerStateEx(int _stage, int _state, uint32 _value);
    static void SetRenderState(eRenderState _state, uint32 _value);
    static void PushRenderStates();
    static void PopRenderStates();
    static void ResetBlends();
    static void SetSamplerState(int _stage, eSamplerState _state, uint32 _value);

    static void Clear(TColor _colour, float _Z, int _stencil, eClearFlags _flags);
    static void Clear()
    {
        Clear(0xFF000000u, 1.0f, 0, (eClearFlags)(eClearFlags_ClearColour | eClearFlags_ClearZBuffer | eClearFlags_ClearStencil));
    }
    static void Clear(TColor _colour)
    {
        Clear(_colour, 1.0f, 0, eClearFlags_ClearColour);
    }
    static void ClearZ(float _Z)
    {
        Clear(0, _Z, 0, eClearFlags_ClearZBuffer);
    }

    static void GetMatrix(eMatrix _type, float* _Matrix);
    static void GetMatrix(eMatrix _type, yyMatrix* _Matrix)
    {
        GetMatrix(_type, _Matrix->m);
    }
    static void SetMatrix(eMatrix _type, float* _Matrix);
    static void SetMatrix(eMatrix _type, yyMatrix* _Matrix)
    {
        SetMatrix(_type, _Matrix->m);
    }
    static void SetMatrices(float* _pWorldMatrix, float* _pViewMatrix, float* _pProjMatrix)
    {
        if (_pWorldMatrix != NULL)
        {
            SetMatrix(eM_World, _pWorldMatrix);
        }
        if (_pViewMatrix != NULL)
        {
            SetMatrix(eM_View, _pViewMatrix);
        }
        if (_pProjMatrix != NULL)
        {
            SetMatrix(eM_Projection, _pProjMatrix);
        }
    }

    static void*  CreateTexture(int _width, int _height, int _numMips, eTextureFlags _flags, eTextureFormat _format);
    static void*  CreateTextureFromFile(uint8* _pFile, uint32 _size, ImageInfo* _pInfo, eTextureFormat _format, bool _allowScaling);
    static void*  CreateTextureFromData(uint8* _pFile, int _w, int _h, ImageInfo* _pInfo, eTextureFormat _format);
    static bool   CopySurface(void* _pTexture, int _level, int _width, int _height, void* _pData);
    static bool   UpdateRegion(void* _pTexture, int _x, int _y, int _width, int _height);
    static void   FreeTexture(void* _pTexture);
    static void   FlushTexture(void* _pTexture);
    static void   PreLoadTexture(void* _pTexture);
    static void   SetTexturePriority(void* _pTexture, int _priority);
    static bool   SaveRenderTarget();
    static bool   RestoreRenderTarget();
    static bool   SetRenderTarget(int _index, void* _pTexture);
    static void   SetTextureBlending(bool _enable);
    static void   UpdateTexture(Texture* _pTexture);
    static uint32 GetMaxTextureSize();
    static void   PrefetchTexture(void* _pTexture);

    static unsigned char* GrabScreenRect(int _x, int _y, int _w, int _h, int* _pOutW, int* _pOutH);
    static unsigned char* Surface_GrabRect(void* _pTex, int _x, int _y, int _w, int _h);
    static void           Surface_SetRect(void* _pTex, void* _pData, int _x, int _y, int _w, int _h);
    static void           SurfaceCopy(void* _pDest, int _dx, int _dy, void* _pSrc, int _sx, int _sy, int _w, int _h);
    static unsigned char* Texture_GrabRect(void* _pTex, int _x, int _y, int _w, int _h);

    static void  SetViewPort(int _x, int _y, int _w, int _h);
    static void  EnumerateAdapters();
    static int   FindCard(char* _pName);
    static bool  OpenWindow(void* _pWindow, int _w, int _h, int _bpp);
    static void  Bail();
    static void  ReleaseTargetStacks();
    static bool  GraphicsReset();
    static void  UpdateWindowSize();
    static bool  CheckDoFrameFirst();
    static bool  Flip();
    static void* PickResolution(int _w, int _h);
    static void  SetMultiSample(int _level);
    static void  SetVSync(bool _enable);

    static unsigned int GetColour(TColor _col, float _alpha)
    {
        int a = (int)(_alpha * 255.0f);
        if (a > 255)
            a = 255;
        if (a < 0)
            a = 0;
        return ((unsigned int)a << 24) | (_col & 0x00FFFFFFu);
    }

    static unsigned int GetColour(TColor _col, int _alpha)
    {
        if (_alpha > 255)
            _alpha = 255;
        if (_alpha < 0)
            _alpha = 0;
        return ((unsigned int)_alpha << 24) | (_col & 0x00FFFFFFu);
    }

    static unsigned int GetColour(TColor _col)
    {
        return _col;
    }

    static void DrawArrayEx(ePrimType _prim, int _vertexCount, void* _pVerts, int _vertSize);
    static void DrawArrayFromVB(ePrimType _prim, int _startVertex, int _vertexCount, int _vertSize, void* _pTex, VertexBuffer* _pVB);
    static bool ShadersSupported();
    static bool FixedFunctionSupportsFVF(unsigned int _fvf)
    {
        (void)_fvf;
        return true;
    }
};

YY_LAYOUT_ASSERT(sizeof(Graphics) == 1, "Graphics size mismatch");

// ============================================================================
// Render State Snapshot & Dirty-Tracked Manager
// ============================================================================

struct RenderStateCollection
{
    /* +0x0000 */ uint32 m_RenderStates[36];
    /* +0x0090 */ uint32 m_SamplerStates[80];
};

YY_LAYOUT_ASSERT(sizeof(RenderStateCollection) == 464, "RenderStateCollection size mismatch");
YY_LAYOUT_ASSERT(offsetof(RenderStateCollection, m_RenderStates)  == 0x000, "RenderStateCollection::m_RenderStates offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RenderStateCollection, m_SamplerStates) == 0x090, "RenderStateCollection::m_SamplerStates offset mismatch");

class RenderStateManager
{
public:
    /* +0x0000 */ uint64                m_ChangeFlags;
    /* +0x0008 */ uint64                m_ChangeSamplerFlags;
    /* +0x0010 */ RenderStateCollection m_Current;
    /* +0x01e0 */ RenderStateCollection m_Next;
    /* +0x03b0 */ uint64                m_AnyChangeFlags;
    /* +0x03b8 */ RenderStateCollection m_Stack[32];
    /* +0x3db8 */ int                   m_StackTop;

    RenderStateManager();

    uint64 GetChangeFlags() const           { return m_ChangeFlags; }
    void   SetChangeFlags(uint64 _flags)    { m_ChangeFlags = _flags; }
    uint64 GetSamplerFlags() const          { return m_ChangeSamplerFlags; }
    void   SetSamplerFlags(uint64 _flags)   { m_ChangeSamplerFlags = _flags; }
    bool   AnyChange() const                { return (m_ChangeFlags != 0) || (m_ChangeSamplerFlags != 0); }

    void   Flush();
    void   Force();
    void   Reset();

    void   SetRenderState(eRenderState _state, uint32 _value);
    void   SetSamplerState(int _stage, eSamplerState _state, uint32 _value);
    uint32 GetRenderState(eRenderState _state);
    uint32 GetSamplerState(int _stage, eSamplerState _state);

    void   SaveStates();
    void   RestoreStates();
    int    WriteStatesToBuffer(Buffer_Standard* _pBuff);
};

YY_LAYOUT_ASSERT(sizeof(RenderStateManager) == 15804, "RenderStateManager size mismatch");
YY_LAYOUT_ASSERT(offsetof(RenderStateManager, m_ChangeFlags)        == 0x0000, "RenderStateManager::m_ChangeFlags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RenderStateManager, m_ChangeSamplerFlags) == 0x0008, "RenderStateManager::m_ChangeSamplerFlags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RenderStateManager, m_Current)            == 0x0010, "RenderStateManager::m_Current offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RenderStateManager, m_Next)               == 0x01e0, "RenderStateManager::m_Next offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RenderStateManager, m_AnyChangeFlags)     == 0x03b0, "RenderStateManager::m_AnyChangeFlags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RenderStateManager, m_Stack)              == 0x03b8, "RenderStateManager::m_Stack offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RenderStateManager, m_StackTop)           == 0x3db8, "RenderStateManager::m_StackTop offset mismatch");

// ============================================================================
// Core Graphics Globals Shared Across Subsystems
// ============================================================================

extern RenderStateManager g_States;
extern bool               GR_3DMode;
extern float              GR_Depth;
extern TColor             Draw_Color;
extern unsigned int       Draw_Alpha;

#endif // __GRAPHICS_H__
