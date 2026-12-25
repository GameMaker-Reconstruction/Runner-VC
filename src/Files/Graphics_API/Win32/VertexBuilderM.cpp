// ============================================================================
// Files/Graphics_API/Win32/VertexBuilderM.cpp
// Direct3D 9 dynamic vertex buffer batching engine, hardware VertexBuffer
// management, FVF size/mapping helpers, and primitive draw submission.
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
#include "Files/Code/Code_Error.h"
#include "Files/Debug/Profiler.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Vertex/Vertex_Class.h"

// ============================================================================
// External Direct3D 9 & Runtime Configuration Globals
// ============================================================================

extern LPDIRECT3DDEVICE9 GR_D3D_Device;
extern D3DPOOL           g_DefaultPool;
extern int               g_DefaultTextureStage;
extern bool              g_UseDrawPrimitiveUP;
extern bool              g_UseSingleDynamicVB;
extern bool              g_IntelHWMode;

// ============================================================================
// Class Static & File-Scope Globals
// ============================================================================

uint64        VertexBuffer::ms_FrameLock = 10;

int           g_MaxVBSize                = 16384;
int           g_DynamicVBSize            = 294912;
int           g_DUP_VBSize               = 294912;
ePrimType     g_LastPrimType             = (ePrimType)-1;
void*         pVertexBase                = NULL;
int           g_TrianglesDrawn           = 0;
int           g_VertexBufferCount        = 0;
void*         g_pLastTexture             = NULL;
bool          g_DoRender                 = false;
bool          g_LastPrimTypeNeedsFlushed = false;
VertexBuffer* g_pCurrentVertexBuffer     = NULL;
static int    g_TotalVBMem               = 0;
VertexBuffer* g_pDynamicVB               = NULL;
void*         g_DUP_VertexBuff           = NULL;
int           g_DUP_VertexCount          = 0;
int           g_LastVertexSize           = 0;
int           g_LastVertexFormat         = 0;
int           g_MaxVertCount             = 0;

// ============================================================================
// Hardware VertexBuffer Methods
// ============================================================================

VertexBuffer::~VertexBuffer()
{
    IDirect3DVertexBuffer9* pVB = (IDirect3DVertexBuffer9*)m_pVertexBuffer;
    if (pVB != NULL)
    {
        pVB->Release();
        m_pVertexBuffer = NULL;
    }
}

void VertexBuffer::Lock(int _size)
{
    if ((m_Flags & 1u) != 0)
    {
        return;
    }

    int lockOffset = 0;
    int lockSize   = 0;

    if ((m_Flags & 8u) != 0)
    {
        lockOffset = m_Current;
        lockSize   = _size;
        if ((m_Total - m_Current) < _size)
        {
            if (m_Total < _size)
            {
                return;
            }
            m_Current  = 0;
            lockOffset = 0;
        }
    }
    else
    {
        int remBytes = (m_Total - m_Current) * m_FVFSize;
        int reqBytes = _size * m_FVFSize;
        lockOffset   = m_Current * m_FVFSize;
        lockSize     = (remBytes < reqBytes) ? remBytes : reqBytes;
    }

    m_LockCurrent = m_Current;
    IDirect3DVertexBuffer9* pVB = (IDirect3DVertexBuffer9*)m_pVertexBuffer;

    if (((m_Flags & 8u) != 0) || ((m_Flags & 4u) != 0))
    {
        if ((m_Flags & 2u) != 0)
        {
            if (lockOffset != 0)
            {
                pVB->Lock((UINT)lockOffset, (UINT)lockSize, &m_pAddress, D3DLOCK_NOOVERWRITE);
            }
            else
            {
                pVB->Lock(0, (UINT)lockSize, &m_pAddress, D3DLOCK_DISCARD);
            }
        }
        else
        {
            pVB->Lock((UINT)lockOffset, (UINT)lockSize, &m_pAddress, 0);
        }
    }
    else
    {
        m_Flags |= 4u;
        if ((m_Flags & 2u) != 0)
        {
            pVB->Lock((UINT)lockOffset, (UINT)lockSize, &m_pAddress, D3DLOCK_DISCARD);
        }
        else
        {
            pVB->Lock((UINT)lockOffset, (UINT)lockSize, &m_pAddress, 0);
        }
    }

    m_Flags |= 1u;
}

void VertexBuffer::Lock()
{
    if ((m_Flags & 1u) != 0)
    {
        return;
    }

    int lockOffset = 0;
    int lockSize   = m_Total - m_Current;
    if ((m_Flags & 8u) != 0)
    {
        lockOffset = m_Current;
    }
    else
    {
        lockOffset = m_Current * m_FVFSize;
        lockSize  *= m_FVFSize;
    }

    m_LockCurrent = m_Current;
    IDirect3DVertexBuffer9* pVB = (IDirect3DVertexBuffer9*)m_pVertexBuffer;

    if (((m_Flags & 8u) != 0) || ((m_Flags & 4u) != 0))
    {
        if ((m_Flags & 2u) != 0)
        {
            if (lockOffset != 0)
            {
                pVB->Lock((UINT)lockOffset, (UINT)lockSize, &m_pAddress, D3DLOCK_NOOVERWRITE);
            }
            else
            {
                pVB->Lock(0, (UINT)lockSize, &m_pAddress, D3DLOCK_DISCARD);
            }
        }
        else
        {
            pVB->Lock((UINT)lockOffset, (UINT)lockSize, &m_pAddress, 0);
        }
    }
    else
    {
        m_Flags |= 4u;
        if ((m_Flags & 2u) != 0)
        {
            pVB->Lock((UINT)lockOffset, (UINT)lockSize, &m_pAddress, D3DLOCK_DISCARD);
        }
        else
        {
            pVB->Lock((UINT)lockOffset, (UINT)lockSize, &m_pAddress, 0);
        }
    }

    m_Flags |= 1u;
}

void VertexBuffer::Unlock()
{
    if ((m_Flags & 1u) != 0)
    {
        ((IDirect3DVertexBuffer9*)m_pVertexBuffer)->Unlock();
        m_Flags   &= ~1u;
        m_pAddress = NULL;
    }
}

void VertexBuffer::UpdateFromBuffer(void* _pBuffer, int _size)
{
    if (((m_Flags & 1u) == 0) && (_pBuffer != NULL))
    {
        int maxSize  = ((m_Flags & 8u) != 0) ? m_Total : (m_Total * m_FVFSize);
        int copySize = (_size < maxSize) ? _size : maxSize;
        DWORD lockFlags = ((m_Flags & 2u) != 0) ? D3DLOCK_DISCARD : 0;

        void* pWriteAddress = NULL;
        IDirect3DVertexBuffer9* pVB = (IDirect3DVertexBuffer9*)m_pVertexBuffer;
        if (pVB->Lock(0, (UINT)copySize, &pWriteAddress, lockFlags) != D3D_OK)
        {
            Error_Show_Action("Error: Could not update vertex buffer", false);
        }
        else
        {
            memcpy(pWriteAddress, _pBuffer, (size_t)copySize);
            if (pVB->Unlock() != D3D_OK)
            {
                Error_Show_Action("Error: Could not unlock vertex buffer", false);
            }
        }
    }
}

bool VertexBuffer::IsValid()
{
    return true;
}

bool VertexBuffer::Init(int _FVF, int _numVerts, int _flags)
{
    m_FVF       = _FVF;
    m_FVFSize   = Graphics::FVFSize(_FVF);
    m_Total     = _numVerts;
    m_FrameLock = 0;

    if ((_flags & 8) != 0)
    {
        m_Flags |= 8u;
    }

    DWORD fvf = ((_FVF & 0x1000000) != 0) ? 0 : (DWORD)_FVF;
    DWORD usage = 0;
    D3DPOOL memPool = g_DefaultPool;

    if ((_flags & 2) != 0)
    {
        usage   = D3DUSAGE_DYNAMIC;
        memPool = D3DPOOL_SYSTEMMEM;
    }
    else
    {
        usage   = D3DUSAGE_WRITEONLY;
        memPool = g_DefaultPool;
    }

    UINT byteSize = ((m_Flags & 8u) != 0) ? (UINT)_numVerts : (UINT)(_numVerts * m_FVFSize);
    if (GR_D3D_Device->CreateVertexBuffer(
            byteSize,
            usage,
            fvf,
            memPool,
            (IDirect3DVertexBuffer9**)&m_pVertexBuffer,
            NULL) != D3D_OK)
    {
        if (GR_D3D_Device->CreateVertexBuffer(
                byteSize,
                D3DUSAGE_WRITEONLY,
                fvf,
                D3DPOOL_DEFAULT,
                (IDirect3DVertexBuffer9**)&m_pVertexBuffer,
                NULL) != D3D_OK)
        {
            YYError(
                "Fatal Error: Can not create vertex buffer of size %d bytes\n"
                "%d vertex buffers allocated with total size of %d KB\n",
                m_Total * m_FVFSize,
                g_VertexBufferCount,
                g_TotalVBMem / 1024);
        }
    }
    else if ((_flags & 2) != 0)
    {
        m_Flags |= 2u;
    }

    g_TotalVBMem += (int)byteSize;
    ++g_VertexBufferCount;
    return true;
}

// ============================================================================
// Vertex Buffer List & FVF Helpers
// ============================================================================

void Graphics::VBLinkLast(VertexBuffer* _pVB)
{
    if (Graphics::m_pFirstVBuffer != NULL)
    {
        _pVB->m_pPrev                   = Graphics::m_pLastVBuffer;
        Graphics::m_pLastVBuffer->m_pNext = _pVB;
    }
    else
    {
        _pVB->m_pPrev             = NULL;
        Graphics::m_pFirstVBuffer = _pVB;
    }
    Graphics::m_pLastVBuffer = _pVB;
    _pVB->m_pNext            = NULL;
}

void Graphics::VBUnLast(VertexBuffer* _pVB)
{
    if (_pVB->m_pPrev != NULL)
    {
        _pVB->m_pPrev->m_pNext = _pVB->m_pNext;
    }
    else
    {
        Graphics::m_pFirstVBuffer = _pVB->m_pNext;
    }

    if (_pVB->m_pNext != NULL)
    {
        _pVB->m_pNext->m_pPrev = _pVB->m_pPrev;
    }
    else
    {
        Graphics::m_pLastVBuffer = _pVB->m_pPrev;
    }
}

int Graphics::FVFSize(int _FVF)
{
    if ((_FVF & 0x1000000) != 0)
    {
        return (int)GetVertexFormat(_FVF)->m_Size;
    }

    int size = 0;
    if ((_FVF & D3DFVF_XYZ) != 0)
    {
        size += 12;
    }
    if ((_FVF & D3DFVF_XYZRHW) != 0)
    {
        size += 16;
    }
    if ((_FVF & D3DFVF_XYZW) == D3DFVF_XYZW)
    {
        size += 16;
    }
    if ((_FVF & D3DFVF_NORMAL) != 0)
    {
        size += 12;
    }
    if ((_FVF & D3DFVF_DIFFUSE) != 0)
    {
        size += 4;
    }
    if ((_FVF & D3DFVF_TEX1) != 0)
    {
        size += 8;
    }
    return size;
}

int Graphics::GetFVF(int _SizeOfVertex)
{
    switch (_SizeOfVertex)
    {
        case 16:
            return D3DFVF_XYZ | D3DFVF_DIFFUSE;

        case 24:
            return D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;

        case 36:
            Graphics::m_FVF = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1;
            return Graphics::m_FVF;

        default:
            return _SizeOfVertex;
    }
}

// ============================================================================
// Primitive Draw Submission & Batching
// ============================================================================

void Graphics::DrawArrayEx(ePrimType _PrimType, int _VertCount, void* _Array, int _SizeOfVertex)
{
    (void)_Array;

    int primCount = _VertCount;
    D3DPRIMITIVETYPE d3dPrim = D3DPT_POINTLIST;

    switch (_PrimType)
    {
        case ePrimType_LINELIST:
            primCount = _VertCount / 2;
            d3dPrim   = D3DPT_LINELIST;
            break;

        case ePrimType_LINESTRIP:
            primCount = _VertCount - 1;
            d3dPrim   = D3DPT_LINESTRIP;
            break;

        case ePrimType_TRILIST:
            primCount = _VertCount / 3;
            d3dPrim   = D3DPT_TRIANGLELIST;
            g_TrianglesDrawn += primCount;
            break;

        case ePrimType_TRISTRIP:
            primCount = _VertCount - 2;
            d3dPrim   = D3DPT_TRIANGLESTRIP;
            g_TrianglesDrawn += primCount;
            break;

        case ePrimType_TRIFAN:
            primCount = _VertCount - 2;
            d3dPrim   = D3DPT_TRIANGLEFAN;
            g_TrianglesDrawn += primCount;
            break;

        case ePrimType_POINTLIST:
        default:
            d3dPrim = D3DPT_POINTLIST;
            break;
    }

    if ((primCount < 1) || !Graphics::m_DrawAll)
    {
        return;
    }

    if (g_UseDrawPrimitiveUP)
    {
        int fvf        = Graphics::GetFVF(_SizeOfVertex);
        int vertexSize = Graphics::FVFSize(fvf);

        if ((fvf & 0x1000000) != 0)
        {
            GR_D3D_Device->SetFVF(0);
            VertexFormat* pVF = GetVertexFormat(fvf);
            GR_D3D_Device->SetVertexDeclaration((IDirect3DVertexDeclaration9*)pVF->m_pNative);
        }
        else
        {
            GR_D3D_Device->SetFVF((DWORD)fvf);
        }

        if (Graphics::m_DrawAll)
        {
            GR_D3D_Device->DrawPrimitiveUP(d3dPrim, (UINT)primCount, g_DUP_VertexBuff, (UINT)vertexSize);
            ++g_numVertexBatches;
            return;
        }
    }
    else
    {
        g_pCurrentVertexBuffer->Unlock();

        if (g_UseSingleDynamicVB)
        {
            int fvf        = Graphics::GetFVF(_SizeOfVertex);
            int vertexSize = Graphics::FVFSize(fvf);

            if ((fvf & 0x1000000) != 0)
            {
                GR_D3D_Device->SetFVF(0);
                VertexFormat* pVF = GetVertexFormat(fvf);
                GR_D3D_Device->SetVertexDeclaration((IDirect3DVertexDeclaration9*)pVF->m_pNative);
            }
            else
            {
                GR_D3D_Device->SetFVF((DWORD)fvf);
            }

            GR_D3D_Device->SetStreamSource(
                0,
                (IDirect3DVertexBuffer9*)g_pCurrentVertexBuffer->m_pVertexBuffer,
                (UINT)g_pCurrentVertexBuffer->m_LockCurrent,
                (UINT)vertexSize);
        }
        else
        {
            int fvf = g_pCurrentVertexBuffer->m_FVF;
            if ((fvf & 0x1000000) != 0)
            {
                GR_D3D_Device->SetFVF(0);
                VertexFormat* pVF = GetVertexFormat(fvf);
                GR_D3D_Device->SetVertexDeclaration((IDirect3DVertexDeclaration9*)pVF->m_pNative);
            }
            else
            {
                GR_D3D_Device->SetFVF((DWORD)fvf);
            }

            GR_D3D_Device->SetStreamSource(
                0,
                (IDirect3DVertexBuffer9*)g_pCurrentVertexBuffer->m_pVertexBuffer,
                (UINT)(g_pCurrentVertexBuffer->m_LockCurrent * g_pCurrentVertexBuffer->m_FVFSize),
                (UINT)g_pCurrentVertexBuffer->m_FVFSize);
        }

        if (Graphics::m_DrawAll)
        {
            GR_D3D_Device->DrawPrimitive(d3dPrim, 0, (UINT)primCount);
        }
    }

    ++g_numVertexBatches;
}

void Graphics::ResetVBuffers()
{
    g_TrianglesDrawn = 0;

    VertexBuffer* pVB = Graphics::m_pFirstVBuffer;
    while (pVB != NULL)
    {
        if ((pVB->m_pAddress != NULL) && ((pVB->m_Flags & 1u) != 0))
        {
            pVB->Unlock();
        }
        if ((pVB->m_Flags & 4u) != 0)
        {
            if ((pVB->m_Flags & 8u) == 0)
            {
                pVB->m_Current = 0;
            }
            pVB->m_FrameLock = VertexBuffer::ms_FrameLock;
            pVB->m_Flags    &= ~4u;
        }
        pVB = pVB->m_pNext;
    }

    ++VertexBuffer::ms_FrameLock;
    g_pCurrentVertexBuffer     = NULL;
    g_LastPrimType             = (ePrimType)-1;
    g_LastPrimTypeNeedsFlushed = true;
    if (g_IntelHWMode)
    {
        g_MaxVBSize = 4096;
    }
}

void Graphics::Flush()
{
    if (GR_D3D_Device == NULL)
    {
        return;
    }

    CProfiler::ScopeBlock _PRF_ScopeObj(ePRF_GraphicsFlush);

    if ((int)g_LastPrimType >= 0)
    {
        if (!g_UseDrawPrimitiveUP
            && ((g_pCurrentVertexBuffer->m_Flags & 8u) == 0)
            && (g_MaxVertCount < g_pCurrentVertexBuffer->m_Current))
        {
            g_MaxVertCount = g_pCurrentVertexBuffer->m_Current;
        }

        Graphics::SetTexture(g_DefaultTextureStage, g_pLastTexture);

        if (g_UseDrawPrimitiveUP)
        {
            Graphics::DrawArrayEx(g_LastPrimType, g_DUP_VertexCount, pVertexBase, g_LastVertexFormat);
            g_DUP_VertexCount = 0;
        }
        else if ((g_pCurrentVertexBuffer->m_Flags & 8u) != 0)
        {
            int vertCount = (g_pCurrentVertexBuffer->m_Current - g_pCurrentVertexBuffer->m_LockCurrent) / g_LastVertexSize;
            Graphics::DrawArrayEx(g_LastPrimType, vertCount, pVertexBase, g_LastVertexFormat);
        }
        else
        {
            int vertCount = g_pCurrentVertexBuffer->m_Current - g_pCurrentVertexBuffer->m_LockCurrent;
            Graphics::DrawArrayEx(g_LastPrimType, vertCount, pVertexBase, g_LastVertexFormat);
            if (g_IntelHWMode)
            {
                g_pCurrentVertexBuffer->m_Current = g_pCurrentVertexBuffer->m_Total;
            }
        }

        g_LastPrimType             = (ePrimType)-1;
        g_LastPrimTypeNeedsFlushed = true;
        g_pLastTexture             = (void*)4;
        g_LastVertexFormat         = 0;
    }

    g_States.Flush();
}

void Graphics::FreeVerts(int _FreeCount)
{
    if (g_UseDrawPrimitiveUP)
    {
        g_DUP_VertexCount -= _FreeCount;
    }
    else if ((g_pCurrentVertexBuffer->m_Flags & 8u) != 0)
    {
        g_pCurrentVertexBuffer->m_Current -= _FreeCount * g_LastVertexSize;
    }
    else
    {
        g_pCurrentVertexBuffer->m_Current -= _FreeCount;
    }
}

int Graphics::GetMaxDynamicVertexCount()
{
    return 65536;
}

int Graphics::GetMaxDynamicVertexSpace()
{
    return 2359296;
}

bool Graphics::IsSupportedNativePrimtype(ePrimType _prim)
{
    (void)_prim;
    return true;
}

void Graphics::DrawArrayFromVB(ePrimType _PrimType, int _VertCount, int _offset, int _SizeOfVertex, void* _pTexture, VertexBuffer* _pVB)
{
    (void)_offset;
    (void)_SizeOfVertex;

    if ((_pVB == NULL) || (_VertCount <= 0))
    {
        return;
    }

    Graphics::Flush();
    Graphics::SetTexture(g_DefaultTextureStage, _pTexture);

    int primCount = _VertCount;
    D3DPRIMITIVETYPE d3dPrim = D3DPT_POINTLIST;

    switch (_PrimType)
    {
        case ePrimType_LINELIST:
            primCount = _VertCount / 2;
            d3dPrim   = D3DPT_LINELIST;
            break;

        case ePrimType_LINESTRIP:
            primCount = _VertCount - 1;
            d3dPrim   = D3DPT_LINESTRIP;
            break;

        case ePrimType_TRILIST:
            primCount = _VertCount / 3;
            d3dPrim   = D3DPT_TRIANGLELIST;
            g_TrianglesDrawn += primCount;
            break;

        case ePrimType_TRISTRIP:
            primCount = _VertCount - 2;
            d3dPrim   = D3DPT_TRIANGLESTRIP;
            g_TrianglesDrawn += primCount;
            break;

        case ePrimType_TRIFAN:
            primCount = _VertCount - 2;
            d3dPrim   = D3DPT_TRIANGLEFAN;
            g_TrianglesDrawn += primCount;
            break;

        case ePrimType_POINTLIST:
        default:
            d3dPrim = D3DPT_POINTLIST;
            break;
    }

    if ((primCount < 1) || !Graphics::m_DrawAll)
    {
        return;
    }

    _pVB->Unlock();

    if ((_pVB->m_FVF & 0x1000000) != 0)
    {
        GR_D3D_Device->SetFVF(0);
        VertexFormat* pVF = GetVertexFormat(_pVB->m_FVF);
        GR_D3D_Device->SetVertexDeclaration((IDirect3DVertexDeclaration9*)pVF->m_pNative);
    }
    else
    {
        GR_D3D_Device->SetFVF((DWORD)_pVB->m_FVF);
    }

    GR_D3D_Device->SetStreamSource(
        0,
        (IDirect3DVertexBuffer9*)_pVB->m_pVertexBuffer,
        (UINT)(_pVB->m_LockCurrent * _pVB->m_FVFSize),
        (UINT)_pVB->m_FVFSize);

    if (Graphics::m_DrawAll)
    {
        GR_D3D_Device->DrawPrimitive(d3dPrim, 0, (UINT)primCount);
    }
    ++g_numVertexBatches;
}

void FreeAllVertexData()
{
    VertexBuffer* pVB = Graphics::m_pFirstVBuffer;
    while (pVB != NULL)
    {
        VertexBuffer* pNext = pVB->m_pNext;
        delete pVB;
        pVB = pNext;
    }

    Graphics::m_pFirstVBuffer = NULL;
    Graphics::m_pLastVBuffer  = NULL;
    g_pDynamicVB              = NULL;

    if (g_DUP_VertexBuff != NULL)
    {
        MemoryManager::Free(g_DUP_VertexBuff);
        g_DUP_VertexBuff = NULL;
    }
}

VertexBuffer* Graphics::AddVertexBuffer(int _FVF, int _minspace, bool _link)
{
    (void)_link;

    if (_minspace < g_MaxVBSize)
    {
        _minspace = g_MaxVBSize;
    }

    VertexBuffer* pVB = new VertexBuffer();
    pVB->m_FVF     = _FVF;
    pVB->m_FVFSize = Graphics::FVFSize(_FVF);
    pVB->m_Total   = _minspace;

    DWORD fvf = ((_FVF & 0x1000000) != 0) ? 0 : (DWORD)_FVF;
    UINT byteSize = (UINT)(_minspace * pVB->m_FVFSize);

    if (GR_D3D_Device->CreateVertexBuffer(
            byteSize,
            D3DUSAGE_DYNAMIC,
            fvf,
            D3DPOOL_SYSTEMMEM,
            (IDirect3DVertexBuffer9**)&pVB->m_pVertexBuffer,
            NULL) != D3D_OK)
    {
        if (GR_D3D_Device->CreateVertexBuffer(
                (UINT)(pVB->m_Total * pVB->m_FVFSize),
                D3DUSAGE_WRITEONLY,
                fvf,
                D3DPOOL_DEFAULT,
                (IDirect3DVertexBuffer9**)&pVB->m_pVertexBuffer,
                NULL) != D3D_OK)
        {
            YYError(
                "Fatal Error: Can not create vertex buffer of size %d bytes\n"
                "%d vertex buffers allocated with total size of %d KB\n",
                pVB->m_Total * pVB->m_FVFSize,
                g_VertexBufferCount,
                g_TotalVBMem / 1024);
        }
    }
    else
    {
        pVB->m_Flags |= 2u;
    }

    Graphics::VBLinkLast(pVB);
    pVB->m_FrameLock = VertexBuffer::ms_FrameLock - 7;
    ++g_VertexBufferCount;
    g_TotalVBMem += pVB->m_Total * pVB->m_FVFSize;
    return pVB;
}

VertexBuffer* Graphics::FindVBSpace(int _count, int _FVF)
{
    VertexBuffer* pVB = Graphics::m_pFirstVBuffer;
    while (pVB != NULL)
    {
        if ((pVB->m_FVF == _FVF)
            && ((pVB->m_Total - pVB->m_Current) >= _count)
            && ((pVB->m_FrameLock + 4ULL) < VertexBuffer::ms_FrameLock))
        {
            return pVB;
        }
        pVB = pVB->m_pNext;
    }

    return Graphics::AddVertexBuffer(_FVF, _count, true);
}

void* Graphics::AllocVerts(ePrimType _prim, void* _pTexture, int _SizeOfVertex, int _space)
{
    if ((_pTexture == g_pLastTexture)
        && (_prim == g_LastPrimType)
        && (_SizeOfVertex == g_LastVertexFormat)
        && !g_States.AnyChange()
        && !g_LastPrimTypeNeedsFlushed)
    {
        if (g_UseDrawPrimitiveUP)
        {
            if (((g_DUP_VertexCount + _space) * g_LastVertexSize) <= g_DUP_VBSize)
            {
                char* pRet = (char*)pVertexBase + g_DUP_VertexCount * g_LastVertexSize;
                g_DUP_VertexCount += _space;
                return pRet;
            }
        }
        else if (g_pCurrentVertexBuffer != NULL)
        {
            bool fits = true;
            if ((g_pCurrentVertexBuffer->m_Flags & 8u) != 0)
            {
                fits = ((g_pCurrentVertexBuffer->m_Current + _space * g_LastVertexSize) <= g_pCurrentVertexBuffer->m_Total);
            }
            if (fits && ((g_pCurrentVertexBuffer->m_Current + _space) <= g_pCurrentVertexBuffer->m_Total))
            {
                int offset = g_pCurrentVertexBuffer->m_Current - g_pCurrentVertexBuffer->m_LockCurrent;
                if ((g_pCurrentVertexBuffer->m_Flags & 8u) != 0)
                {
                    g_pCurrentVertexBuffer->m_Current += _space * g_LastVertexSize;
                    return (char*)pVertexBase + offset;
                }
                else
                {
                    g_pCurrentVertexBuffer->m_Current += _space;
                    return (char*)pVertexBase + offset * g_LastVertexSize;
                }
            }
        }
    }

    Graphics::Flush();
    g_LastPrimType     = _prim;
    g_pLastTexture     = _pTexture;
    g_LastVertexFormat = _SizeOfVertex;

    int fvf          = Graphics::GetFVF(_SizeOfVertex);
    g_LastVertexSize = Graphics::FVFSize(fvf);

    char* pBase = NULL;
    if (g_UseDrawPrimitiveUP)
    {
        int reqBytes = _space * g_LastVertexSize;
        if (g_DUP_VBSize < reqBytes)
        {
            if (g_DUP_VertexBuff != NULL)
            {
                MemoryManager::Free(g_DUP_VertexBuff);
                g_DUP_VertexBuff = NULL;
            }
            while (g_DUP_VBSize < reqBytes)
            {
                g_DUP_VBSize *= 2;
            }
        }
        if (g_DUP_VertexBuff == NULL)
        {
            g_DUP_VertexBuff = MemoryManager::Alloc((size_t)g_DUP_VBSize, __FILE__, __LINE__, true);
        }
        pBase = (char*)g_DUP_VertexBuff;
    }
    else
    {
        if (g_UseSingleDynamicVB)
        {
            int reqBytes = _space * g_LastVertexSize;
            if (g_DynamicVBSize < reqBytes)
            {
                if (g_pDynamicVB != NULL)
                {
                    Graphics::VBUnLast(g_pDynamicVB);
                    delete g_pDynamicVB;
                    g_pDynamicVB = NULL;
                }
                while (g_DynamicVBSize < reqBytes)
                {
                    g_DynamicVBSize *= 2;
                }
            }
            if (g_pDynamicVB == NULL)
            {
                g_pDynamicVB = new VertexBuffer();
                g_pDynamicVB->Init(0, g_DynamicVBSize, 10);
                Graphics::VBLinkLast(g_pDynamicVB);
                g_pDynamicVB->m_FrameLock = VertexBuffer::ms_FrameLock - 7;
                ++g_VertexBufferCount;
                g_TotalVBMem += g_pDynamicVB->m_Total;
            }
            g_pCurrentVertexBuffer = g_pDynamicVB;
            if ((g_pCurrentVertexBuffer->m_Current + reqBytes) > g_pCurrentVertexBuffer->m_Total)
            {
                g_pCurrentVertexBuffer->m_Current = 0;
            }
        }
        else
        {
            g_pCurrentVertexBuffer = Graphics::FindVBSpace(_space, fvf);
        }

        g_pCurrentVertexBuffer->Lock();
        pBase = (char*)g_pCurrentVertexBuffer->m_pAddress;
    }

    pVertexBase = pBase;
    g_LastPrimTypeNeedsFlushed = (g_LastPrimType == ePrimType_TRISTRIP)
                              || (g_LastPrimType == ePrimType_TRIFAN)
                              || (g_LastPrimType == ePrimType_LINESTRIP);

    if (g_UseDrawPrimitiveUP)
    {
        char* pRet = pBase + g_DUP_VertexCount * g_LastVertexSize;
        g_DUP_VertexCount += _space;
        return pRet;
    }

    int offset = g_pCurrentVertexBuffer->m_Current - g_pCurrentVertexBuffer->m_LockCurrent;
    if ((g_pCurrentVertexBuffer->m_Flags & 8u) != 0)
    {
        g_pCurrentVertexBuffer->m_Current += _space * g_LastVertexSize;
        return pBase + offset;
    }

    g_pCurrentVertexBuffer->m_Current += _space;
    return pBase + offset * g_LastVertexSize;
}
