// ============================================================================
// Files/Sprite/Sprite_Class.cpp
// Implements CSprite: bitmap, SWF vector, and Spine skeleton sprite loading,
// texture page management, bounding box / collision mask computation,
// pixel-accurate and SWF vector collision checks, and full 2D / SWF / Spine
// rendering with stencil masking and edge anti-aliasing.
// ============================================================================

#include <math.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <strings.h>

#endif
#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/IO/LoadSave.h"
#include "Files/Platform/IBitmap.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Runner/YYFile.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Sprite/Sprite_Class.h"


#include "Files/Graphics/Graphics_Bitmap32.h"


#include "Files/Graphics/Graphics_Texture.h"


#include "Files/Graphics/Graphics_Support.h"


#include "Files/Graphics_API/Texture.h"


#include "Files/Graphics_API/Graphics.h"


#include "Files/Graphics_API/VertexFormats.h"


#include "Files/Support/Support_Stream.h"


#include "Files/Animation/SkeletonAnimation_Class.h"


#include "Files/Debug/Profiler.h"


#include "Files/Shader/Shader_Class.h"


#include "Files/Graphics_API/PNG_main.h"


// External cross-module functions and globals
extern void Error_Show_Action(String msg, bool fatal);
extern bool Point_In_Triangle(float px, float py, float x1, float y1, float x2, float y2, float x3, float y3);
extern void UpdateTransRoomExtents();

extern int  g_ViewPortW;
extern int  g_ViewPortH;
extern bool g_isZeus;

// ============================================================================
// SWF DrawShape stencil mask stack entry (Files/Sprite/Sprite_Class.cpp:6320)
// ============================================================================

struct MaskObject
{
    /* +0x0000 */ int          char_id;
    /* +0x0004 */ int          depth;
    /* +0x0008 */ int          clipDepth;
    /* +0x000c */ yyMatrix     combinedMat;
    /* +0x004c */ yyMatrix     gradTransMat;
    /* +0x008c */ TColor       mulcolor;
    /* +0x0090 */ unsigned int colvals[4];
    /* +0x00a0 */ TColor       transmulcolor;
    /* +0x00a4 */ unsigned int transcolvals[4];
    /* +0x00b4 */ int          colmuls[4];
    /* +0x00c4 */ int          coladds[4];
    /* +0x00d4 */ bool         useTextureWithSolidFill;
    /* +0x00d8 */ Texture*     pTexture;
    /* +0x00dc */ float        blankTexU;
    /* +0x00e0 */ float        blankTexV;
};
YY_LAYOUT_ASSERT(sizeof(MaskObject) == 228, "MaskObject size mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, combinedMat) == 0x0c, "MaskObject::combinedMat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, gradTransMat) == 0x4c, "MaskObject::gradTransMat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, mulcolor) == 0x8c, "MaskObject::mulcolor offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, colvals) == 0x90, "MaskObject::colvals offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, transmulcolor) == 0xa0, "MaskObject::transmulcolor offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, transcolvals) == 0xa4, "MaskObject::transcolvals offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, colmuls) == 0xb4, "MaskObject::colmuls offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, coladds) == 0xc4, "MaskObject::coladds offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, useTextureWithSolidFill) == 0xd4, "MaskObject::useTextureWithSolidFill offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, pTexture) == 0xd8, "MaskObject::pTexture offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, blankTexU) == 0xdc, "MaskObject::blankTexU offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MaskObject, blankTexV) == 0xe0, "MaskObject::blankTexV offset mismatch");

// ============================================================================
// File-scope globals and static members (exact ELF .data / .bss symbols)
// ============================================================================

int        g_ColMasksDBG          = 0;
bool       CSprite::ms_ignoreCull = false;
bool       g_SWF_AA               = false;

float      g_inv_SWF_twipscale    = 20.0f;
float      g_SWF_twipscale        = 0.05f;
float      g_AA_extrascale        = 1.0f;

float      g_SWFvertbuff[131072];
float      g_SWFlinevertbuff[131072];
float      g_SWFaavertbuff[131072];
float      g_SWFlineaavertbuff[131072];

MaskObject gp_ActiveMaskObjects[256];
int        g_numActiveMaskObjects = 0;

uint32     g_oldStencilRef        = 0;
uint32     g_oldStencilEnable     = 0;
uint32     g_oldStencilFunc       = 0;
uint32     g_oldStencilPass       = 0;
uint32     g_oldColourWriteEnable = 0;
uint32     g_oldZWriteEnable      = 0;

// ============================================================================
// Constructor, Destructor, Free, Clear, Assign
// ============================================================================

CSprite::CSprite()
{
    i_numb                   = 0;
    i_maskcreated            = false;
    i_colmask.arr            = NULL;
    i_colmask.length         = 0;
    i_bitmaps.arr            = NULL;
    i_bitmaps.length         = 0;
    i_tex.arr                = NULL;
    i_tex.length             = 0;
    i_sepmasks               = true;
    i_localTPE               = false;
    m_type                   = SPRITETYPE_BITMAP;
    m_LoadedFromChunk        = false;
    m_SWF_DictionaryItems    = NULL;
    m_SWF_Timeline           = NULL;
    m_SWF_NumDictionaryItems = 0;
    m_pSkeleton              = NULL;
    i_WADmaskcount           = 0;
    m_pWADMaskBase           = NULL;
    m_playbackSpeed          = 30.0f;
    m_playbackSpeedType      = ePlaybackSpeedType_FramesPerSecond;

    Clear();
}

CSprite::~CSprite()
{
    Clear();
}

void CSprite::Free()
{
    CSprite* volatile pSelf = this;
    if (pSelf != NULL)
    {
        delete pSelf;
    }
}

void CSprite::Clear()
{
    if (m_type == SPRITETYPE_SWF)
    {
        ClearSWFData();
    }

    if (m_pSkeleton != NULL)
    {
        delete m_pSkeleton;
        m_pSkeleton = NULL;
    }

    if ((i_ppTPE != NULL) && i_localTPE)
    {
        for (int i = 0; i < i_bitmaps.length; ++i)
        {
            MemoryManager::Free(i_ppTPE[i]);
        }
        MemoryManager::Free(i_ppTPE);
        i_localTPE = false;
    }

    for (int i = 0; i < i_bitmaps.length; ++i)
    {
        if (i_bitmaps.arr[i] != NULL)
        {
            delete i_bitmaps.arr[i];
            i_bitmaps.arr[i] = NULL;
        }
    }

    FreeTexture();

    MemoryManager::Free(i_bitmaps.arr);
    i_bitmaps.arr    = NULL;
    i_bitmaps.length = 0;
    i_numb           = 0;

    MemoryManager::Free(i_tex.arr);
    i_tex.arr        = NULL;
    i_tex.length     = 0;

    i_bbox.left      = 0;
    i_bbox.top       = 0;
    i_bbox.right     = 0;
    i_bbox.bottom    = 0;

    i_w              = 1;
    i_h              = 1;
    i_transp         = true;
    i_smooth         = false;
    i_preload        = true;
    i_bboxmode       = 0;
    i_colcheck       = true;
    i_xorig          = 0;
    i_yorig          = 0;
    i_ppTPE          = NULL;

    FreeMask();

    m_name           = NULL;
    m_index          = 0;
    m_type           = SPRITETYPE_BITMAP;
}

void CSprite::Assign(CSprite* spr)
{
    if (spr->m_type != SPRITETYPE_BITMAP)
    {
        return;
    }

    Clear();

    i_w          = spr->i_w;
    i_h          = spr->i_h;
    i_bbox       = spr->i_bbox;
    i_transp     = spr->i_transp;
    i_smooth     = spr->i_smooth;
    i_preload    = spr->i_preload;
    i_bboxmode   = spr->i_bboxmode;
    i_colcheck   = spr->i_colcheck;
    i_xorig      = spr->i_xorig;
    i_yorig      = spr->i_yorig;
    i_numb       = spr->i_numb;
    i_cullRadius = spr->i_cullRadius;

    if (!spr->i_localTPE)
    {
        i_ppTPE    = spr->i_ppTPE;
        i_localTPE = false;
    }

    i_bitmaps.length = spr->i_bitmaps.length;
    MemoryManager::SetLength((void**)&i_bitmaps.arr, (int)(sizeof(CBitmap32*) * i_bitmaps.length));

    for (int i = 0; i < i_bitmaps.length; ++i)
    {
        if (i_bitmaps.arr[i] != NULL)
        {
            delete i_bitmaps.arr[i];
        }
        i_bitmaps.arr[i] = new CBitmap32(spr->i_bitmaps.arr[i]);
    }

    InitTexture();
    if ((spr->i_ppTPE == NULL) || spr->i_localTPE)
    {
        InitLocalTPE();
    }
    CreateMask();
}

// ============================================================================
// Bounding Box & Collision Mask Management
// ============================================================================

void CSprite::SetBoundingBox(YYRECT* _bbox)
{
    if (i_bboxmode == 2)
    {
        i_bbox = *_bbox;
    }
}

void CSprite::SetBoundingBoxMode(int _mode)
{
    if ((_mode >= 0) && (_mode <= 2) && (i_bboxmode != _mode))
    {
        i_bboxmode = _mode;
        ComputeBoundingBox();
    }
}

void CSprite::ComputeBoundingBox()
{
    float y2  = (float)(i_yorig * i_yorig);
    float x2  = (float)(i_xorig * i_xorig);
    float wx2 = (float)((i_w - i_xorig) * (i_w - i_xorig));
    float hy2 = (float)((i_h - i_yorig) * (i_h - i_yorig));

    int r1 = (int)ceilf(sqrtf(y2 + x2));
    int r2 = (int)ceilf(sqrtf(y2 + wx2));
    int r3 = (int)ceilf(sqrtf(x2 + hy2));
    int r4 = (int)ceilf(sqrtf(wx2 + hy2));

    int maxR = r4;
    if (r3 >= maxR) maxR = r3;
    if (r2 >= maxR) maxR = r2;
    if (r1 >= maxR) maxR = r1;
    i_cullRadius = maxR;

    if (i_bboxmode == 2)
    {
        return;
    }

    if (!i_transp || (i_bboxmode == 1))
    {
        i_bbox.left   = 0;
        i_bbox.top    = 0;
        i_bbox.right  = i_w - 1;
        i_bbox.bottom = i_h - 1;
    }

    if (i_numb == 0)
    {
        i_bbox.left   = 0;
        i_bbox.top    = 0;
        i_bbox.right  = 0;
        i_bbox.bottom = 0;
    }

    if (m_type == SPRITETYPE_SWF)
    {
        if (m_SWF_Timeline != NULL)
        {
            i_bbox.left   = (int32)m_SWF_Timeline->minX;
            i_bbox.top    = (int32)m_SWF_Timeline->minY;
            i_bbox.right  = (int32)m_SWF_Timeline->maxX;
            i_bbox.bottom = (int32)m_SWF_Timeline->maxY;
        }
    }
    else
    {
        i_bbox.left   = i_w - 1;
        i_bbox.top    = i_h - 1;
        i_bbox.right  = 0;
        i_bbox.bottom = 0;

        for (int i = 0; i < i_numb; ++i)
        {
            PYYRECT bb = i_bitmaps.arr[i]->BoundingBox();
            if (bb->left < i_bbox.left)     i_bbox.left   = bb->left;
            if (bb->right > i_bbox.right)   i_bbox.right  = bb->right;
            if (bb->top < i_bbox.top)       i_bbox.top    = bb->top;
            if (bb->bottom > i_bbox.bottom) i_bbox.bottom = bb->bottom;
            MemoryManager::Free(bb);
        }
    }
}

void CSprite::SetCollisionChecking(bool _colcheck)
{
    if (_colcheck != i_colcheck)
    {
        i_colcheck = _colcheck;
        if (m_type == SPRITETYPE_BITMAP)
        {
            CreateMask();
        }
    }
}

void CSprite::FreeMask()
{
    if (i_maskcreated)
    {
        for (int i = 0; i < i_colmask.length; ++i)
        {
            MemoryManager::Free(i_colmask.arr[i].arr);
            i_colmask.arr[i].arr    = NULL;
            i_colmask.arr[i].length = 0;
        }
        MemoryManager::Free(i_colmask.arr);
        i_colmask.arr    = NULL;
        i_colmask.length = 0;
        i_maskcreated    = false;
    }
}

void CSprite::CreateMask()
{
    FreeMask();

    if (!i_colcheck || !i_transp || (i_numb == 0) || (m_type != SPRITETYPE_BITMAP))
    {
        return;
    }

    if ((i_ppTPE != NULL) && !i_localTPE)
    {
        return;
    }

    MemoryManager::SetLength((void**)&i_colmask.arr, (int)(sizeof(CMask) * i_numb));
    i_colmask.length = i_numb;

    for (int i = 0; i < i_numb; ++i)
    {
        MemoryManager::SetLength((void**)&i_colmask.arr[i].arr, i_w * i_h);
        i_colmask.arr[i].length = i_w * i_h;
    }

    for (int i = 0; i < i_numb; ++i)
    {
        PDWordArray pData = i_bitmaps.arr[i]->GetData();
        uint32* pPixels   = pData->arr;
        bool*   pMask     = i_colmask.arr[i].arr;

        for (int y = 0; y < i_h; ++y)
        {
            int rowOff = y * i_w;
            for (int x = 0; x < i_w; ++x)
            {
                pMask[rowOff + x] = (pPixels[rowOff + x] > 0x00FFFFFFU);
            }
        }
    }

    i_maskcreated = true;
}

void CSprite::TMaskCreate(CMask* _pMergeMask, CMask* _pMask, CBitmap32* _pBitmap, int _bbmode, int _kind, int _tolerance)
{
    (void)_bbmode;

    if (_kind == 0)
    {
        PDWordArray pData = _pBitmap->GetData();
        uint32* pPixels   = pData->arr;
        bool*   pMask     = _pMask->arr;
        uint32  tol       = (uint32)_tolerance;

        for (int y = 0; y < i_h; ++y)
        {
            int rowOff = y * i_w;
            for (int x = 0; x < i_w; ++x)
            {
                pMask[rowOff + x] = ((pPixels[rowOff + x] & 0xFF000000U) > tol);
            }
        }
    }
    else
    {
        if ((i_w * i_h) > 0)
        {
            memset(_pMask->arr, 0, (size_t)(i_w * i_h));
        }

        switch (_kind)
        {
            case 1: // Rectangle
            {
                for (int y = i_bbox.top; y <= i_bbox.bottom; ++y)
                {
                    if (i_bbox.left <= i_bbox.right)
                    {
                        memset(&_pMask->arr[y * i_w + i_bbox.left], 1, (size_t)(i_bbox.right - i_bbox.left + 1));
                    }
                }
                break;
            }
            case 2: // Ellipse
            {
                float cx = (float)((i_bbox.right + i_bbox.left) / 2);
                float rx = (cx - (float)i_bbox.left) + 0.5f;
                float cy = (float)((i_bbox.bottom + i_bbox.top) / 2);
                float ry = (cy - (float)i_bbox.top) + 0.5f;

                for (int y = i_bbox.top; y <= i_bbox.bottom; ++y)
                {
                    if ((rx > 0.0f) && (ry > 0.0f))
                    {
                        for (int x = i_bbox.left; x <= i_bbox.right; ++x)
                        {
                            float dx = ((float)x - cx) / rx;
                            float dy = ((float)y - cy) / ry;
                            _pMask->arr[y * i_w + x] = ((dx * dx) + (dy * dy)) < 1.0f;
                        }
                    }
                }
                break;
            }
            case 3: // Diamond
            {
                float cx = (float)((i_bbox.right + i_bbox.left) / 2);
                float rx = (cx - (float)i_bbox.left) + 0.5f;
                float cy = (float)((i_bbox.bottom + i_bbox.top) / 2);
                float ry = (cy - (float)i_bbox.top) + 0.5f;

                for (int y = i_bbox.top; y <= i_bbox.bottom; ++y)
                {
                    for (int x = i_bbox.left; x <= i_bbox.right; ++x)
                    {
                        if ((rx > 0.0f) && (ry > 0.0f))
                        {
                            double dx = fabs((double)(((float)x - cx) / rx));
                            double dy = fabs((double)(((float)y - cy) / ry));
                            _pMask->arr[y * i_w + x] = (dx + dy) < 1.0;
                        }
                    }
                }
                break;
            }
            default:
                break;
        }
    }

    if (_pMergeMask != NULL)
    {
        for (int i = 0; i < _pMask->length; ++i)
        {
            if (_pMergeMask->arr[i])
            {
                _pMask->arr[i] = true;
            }
        }
    }
}

void CSprite::ComputeMask(bool sepmasks, int mode, const YYRECT& rect, int kind, int tolerance)
{
    if (m_type != SPRITETYPE_BITMAP)
    {
        return;
    }

    FreeMask();

    if ((i_ppTPE != NULL) && !i_localTPE)
    {
        return;
    }

    MemoryManager::SetLength((void**)&i_colmask.arr, (int)(sizeof(CMask) * i_numb));
    i_colmask.length = i_numb;

    for (int i = 0; i < i_numb; ++i)
    {
        MemoryManager::SetLength((void**)&i_colmask.arr[i].arr, i_w * i_h);
        i_colmask.arr[i].length = i_w * i_h;
    }

    uint32 uTol = (uint32)tolerance;

    switch (mode)
    {
        case 0: // Automatic
        {
            i_bbox.left   = 0x7FFFFFFF;
            i_bbox.right  = (int32)0x80000000;
            i_bbox.top    = 0x7FFFFFFF;
            i_bbox.bottom = (int32)0x80000000;

            for (int f = 0; f < i_numb; ++f)
            {
                PDWordArray pData = i_bitmaps.arr[f]->GetData();
                uint32* pPixels   = pData->arr;

                int minX = 0x7FFFFFFF;
                int maxX = (int)0x80000000;
                int minY = 0x7FFFFFFF;
                int maxY = (int)0x80000000;

                if (i_h <= 0)
                {
                    maxX = 0;
                    minY = -1;
                    maxY = 0;
                }
                else
                {
                    for (int y = 0; y < i_h; ++y)
                    {
                        uint32* pRow = &pPixels[y * i_w];
                        for (int x = 0; x < i_w; ++x)
                        {
                            uint32 a = pRow[x] & 0xFF000000U;
                            if (a > uTol)
                            {
                                if (x < i_bbox.left)   i_bbox.left   = x;
                                if (x > i_bbox.right)  i_bbox.right  = x;
                                if (y < i_bbox.top)    i_bbox.top    = y;
                                if (y > i_bbox.bottom) i_bbox.bottom = y;
                            }
                            if (i_localTPE && (a != 0))
                            {
                                if (x < minX) minX = x;
                                if (x > maxX) maxX = x;
                                if (y < minY) minY = y;
                                if (y > maxY) maxY = y;
                            }
                        }
                    }
                }

                if (i_localTPE)
                {
                    YYTPageEntry* pTPE = i_ppTPE[f];
                    if (minX == 0x7FFFFFFF)
                    {
                        pTPE->XOffset    = 0;
                        pTPE->YOffset    = 0;
                        pTPE->CropWidth  = 1;
                        pTPE->CropHeight = 1;
                    }
                    else
                    {
                        int16 cw = (int16)(maxX + 1 - minX);
                        int16 ch = (int16)(maxY + 1 - minY);
                        pTPE->XOffset    = (int16)minX;
                        pTPE->YOffset    = (int16)minY;
                        pTPE->CropWidth  = cw;
                        pTPE->CropHeight = ch;
                        pTPE->x          = (int16)(pTPE->x + minX);
                        pTPE->y          = (int16)(pTPE->y + minY);
                        pTPE->w          = cw;
                        pTPE->h          = ch;
                    }
                }
            }

            if (i_bbox.left == 0x7FFFFFFF)
            {
                i_bbox.left   = 0;
                i_bbox.top    = 0;
                i_bbox.right  = 0;
                i_bbox.bottom = 0;
            }
            break;
        }
        case 1: // Full image
        {
            i_bbox.left   = 0;
            i_bbox.right  = i_w - 1;
            i_bbox.top    = 0;
            i_bbox.bottom = i_h - 1;
            break;
        }
        case 2: // Manual
        {
            int l = rect.left;
            if (l < 0) l = 0;
            else if (l > i_w - 1) l = i_w - 1;
            i_bbox.left = l;

            int r = rect.right;
            if (r < 0) r = 0;
            else if (r > i_w - 1) r = i_w - 1;
            i_bbox.right = r;

            int t = rect.top;
            if (t < 0) t = 0;
            else if (t > i_h - 1) t = i_h - 1;
            i_bbox.top = t;

            int b = rect.bottom;
            if (b < 0) b = 0;
            else if (b > i_h - 1) b = i_h - 1;
            i_bbox.bottom = b;
            break;
        }
        default:
            break;
    }

    if (sepmasks)
    {
        for (int i = 0; i < i_numb; ++i)
        {
            TMaskCreate(NULL, &i_colmask.arr[i], i_bitmaps.arr[i], mode, kind, tolerance);
        }
    }
    else
    {
        TMaskCreate(NULL, &i_colmask.arr[0], i_bitmaps.arr[0], mode, kind, tolerance);
        for (int i = 1; i < i_numb; ++i)
        {
            TMaskCreate(&i_colmask.arr[0], &i_colmask.arr[i], i_bitmaps.arr[i], mode, kind, tolerance);
        }
    }

    i_maskcreated = true;
}

void CSprite::UnpackWADMask(int ind)
{
    (void)ind;

    if (i_maskcreated || (i_WADmaskcount == 0) || (m_pWADMaskBase == NULL))
    {
        return;
    }

    ++g_ColMasksDBG;
    i_sepmasks = (i_WADmaskcount == i_numb);

    MemoryManager::SetLength((void**)&i_colmask.arr, (int)(sizeof(CMask) * i_WADmaskcount));
    i_colmask.length = i_WADmaskcount;

    uint8* pSrc = m_pWADMaskBase;
    int rowStride = (i_w + 7) / 8;

    for (int f = 0; f < i_WADmaskcount; ++f)
    {
        MemoryManager::SetLength((void**)&i_colmask.arr[f].arr, i_w * i_h);
        i_colmask.arr[f].length = i_w * i_h;

        int byteOff = 0;
        for (int y = 0; y < i_h; ++y)
        {
            bool* pRow = &i_colmask.arr[f].arr[y * i_w];
            uint8 bit  = 0x80;
            int   pos  = byteOff;

            for (int x = 0; x < i_w; ++x)
            {
                if (bit == 0)
                {
                    bit = 0x80;
                    ++pos;
                }
                pRow[x] = ((pSrc[pos] & bit) != 0);
                bit >>= 1;
            }
            byteOff += rowStride;
        }
        pSrc += byteOff;
    }

    i_maskcreated = true;
}

void CSprite::ComputeCollisionMask()
{
    CreateMask();
}

// ============================================================================
// Pixel-Accurate Collision Routines
// ============================================================================

bool CSprite::PreciseCollision(
    int img1, YYRECT* bb1, int x1, int y1, float scale1x, float scale1y, float angle1,
    CSprite* spr, int img2, YYRECT* bb2, int x2, int y2, float scale2x, float scale2y, float angle2)
{
    CProfilerScopeBlock prof(6, ePRF_PreciseCollision);

    if ((spr == NULL) || (i_numb <= 0) || (spr->i_numb <= 0))
    {
        return false;
    }

    UnpackWADMask(img1);
    spr->UnpackWADMask(img2);

    int f1 = img1;
    if (i_colmask.length > 0)
    {
        f1 = img1 % i_colmask.length;
        if (f1 < 0) f1 += i_colmask.length;
    }

    int f2 = img2;
    if (spr->i_colmask.length > 0)
    {
        f2 = img2 % spr->i_colmask.length;
        if (f2 < 0) f2 += spr->i_colmask.length;
    }

    int left   = (bb1->left   >= bb2->left)   ? bb1->left   : bb2->left;
    int right  = (bb1->right  <= bb2->right)  ? bb1->right  : bb2->right;
    int top    = (bb1->top    >= bb2->top)    ? bb1->top    : bb2->top;
    int bottom = (bb1->bottom <= bb2->bottom) ? bb1->bottom : bb2->bottom;

    float inv1x = 1.0f / scale1x;
    float inv1y = 1.0f / scale1y;
    float inv2x = 1.0f / scale2x;
    float inv2y = 1.0f / scale2y;

    if ((inv1x == 1.0f) && (inv2x == 1.0f) && (inv1y == 1.0f) && (inv2y == 1.0f) && (angle1 == 0.0f) && (angle2 == 0.0f))
    {
        for (int x = left; x <= right; ++x)
        {
            int sx1 = x - x1 + i_xorig;
            int sx2 = x - x2 + spr->i_xorig;
            for (int y = top; y <= bottom; ++y)
            {
                if ((sx1 >= 0) && (sx1 < i_w))
                {
                    int sy1 = y - y1 + i_yorig;
                    if ((sy1 >= 0) && (sy1 < i_h))
                    {
                        if (!i_maskcreated || i_colmask.arr[f1].arr[sy1 * i_w + sx1])
                        {
                            if ((sx2 >= 0) && (sx2 < spr->i_w))
                            {
                                int sy2 = y - y2 + spr->i_yorig;
                                if ((sy2 >= 0) && (sy2 < spr->i_h))
                                {
                                    if (!spr->i_maskcreated || spr->i_colmask.arr[f2].arr[sy2 * spr->i_w + sx2])
                                    {
                                        return true;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        return false;
    }

    int flip1x = (inv1x < 0.0f) ? 1 : 0;
    int flip1y = (inv1y < 0.0f) ? 1 : 0;
    int flip2x = (inv2x < 0.0f) ? 1 : 0;
    int flip2y = (inv2y < 0.0f) ? 1 : 0;

    if ((angle1 == 0.0f) && (angle2 == 0.0f))
    {
        for (int x = left; x <= right; ++x)
        {
            int sx1 = (int)((float)(x - x1 + flip1x) * inv1x + (float)i_xorig);
            for (int y = top; y <= bottom; ++y)
            {
                if ((sx1 >= 0) && (sx1 < i_w))
                {
                    int sy1 = (int)((float)(y - y1 + flip1y) * inv1y + (float)i_yorig);
                    if ((sy1 >= 0) && (sy1 < i_h))
                    {
                        if (!i_maskcreated || i_colmask.arr[f1].arr[sy1 * i_w + sx1])
                        {
                            int sx2 = (int)((float)(x - x2 + flip2x) * inv2x + (float)spr->i_xorig);
                            if ((sx2 >= 0) && (sx2 < spr->i_w))
                            {
                                int sy2 = (int)((float)(y - y2 + flip2y) * inv2y + (float)spr->i_yorig);
                                if ((sy2 >= 0) && (sy2 < spr->i_h))
                                {
                                    if (!spr->i_maskcreated || spr->i_colmask.arr[f2].arr[sy2 * spr->i_w + sx2])
                                    {
                                        return true;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        return false;
    }

    float s1 = sinf((angle1 * -3.1415927f) / 180.0f);
    float c1 = cosf((angle1 * -3.1415927f) / 180.0f);
    float s2 = sinf((angle2 * -3.1415927f) / 180.0f);
    float c2 = cosf((angle2 * -3.1415927f) / 180.0f);

    for (int x = left; x <= right; ++x)
    {
        float dx1   = (float)(x - x1 + flip1x);
        float dx1c1 = dx1 * c1;
        float dx1s1 = dx1 * s1;

        float dx2   = (float)(x - x2 + flip2x);
        float dx2c2 = dx2 * c2;
        float dx2s2 = dx2 * s2;

        for (int y = top; y <= bottom; ++y)
        {
            float dy1  = (float)(y - y1 + flip1y);
            float fsx1 = ((dy1 * s1 + dx1c1) * inv1x) + (float)i_xorig;
            if ((fsx1 >= 0.0f) && (fsx1 < (float)i_w))
            {
                float fsy1 = ((dy1 * c1 - dx1s1) * inv1y) + (float)i_yorig;
                if ((fsy1 >= 0.0f) && (fsy1 < (float)i_h))
                {
                    if (!i_maskcreated || i_colmask.arr[f1].arr[((int)fsy1) * i_w + (int)fsx1])
                    {
                        float dy2  = (float)(y - y2 + flip2y);
                        float fsx2 = ((dy2 * s2 + dx2c2) * inv2x) + (float)spr->i_xorig;
                        if ((fsx2 >= 0.0f) && (fsx2 < (float)spr->i_w))
                        {
                            float fsy2 = ((dy2 * c2 - dx2s2) * inv2y) + (float)spr->i_yorig;
                            if ((fsy2 >= 0.0f) && (fsy2 < (float)spr->i_h))
                            {
                                if (!spr->i_maskcreated || spr->i_colmask.arr[f2].arr[((int)fsy2) * spr->i_w + (int)fsx2])
                                {
                                    return true;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    return false;
}

bool CSprite::PreciseCollisionPoint(
    int img1, YYRECT* bb1, int x1, int y1, float scalex, float scaley, float angle,
    int xp, int yp)
{
    (void)bb1;

    UnpackWADMask(img1);

    if (!i_maskcreated)
    {
        return true;
    }

    if (i_numb <= 0)
    {
        return false;
    }

    int f = img1 % i_colmask.length;
    if (f < 0) f += i_colmask.length;

    float ox = (float)((double)x1 - 0.5);
    float oy = (float)((double)y1 - 0.5);

    int sx, sy;
    if (fabs((double)angle) < 0.0001f)
    {
        sx = (int)floorf(((float)xp - ox) / scalex + (float)i_xorig);
        sy = (int)floorf(((float)yp - oy) / scaley + (float)i_yorig);
    }
    else
    {
        float ss = sinf((angle * -3.1415927f) / 180.0f);
        float cc = cosf((angle * -3.1415927f) / 180.0f);
        float dx = (float)xp - ox;
        float dy = (float)yp - oy;
        sx = (int)floorf((dy * ss + dx * cc) / scalex + (float)i_xorig);
        sy = (int)floorf((dy * cc - dx * ss) / scaley + (float)i_yorig);
    }

    if ((sx < 0) || (sx >= i_w) || (sy < 0) || (sy >= i_h))
    {
        return false;
    }

    return i_colmask.arr[f].arr[sy * i_w + sx];
}

bool CSprite::PreciseCollisionRectangle(
    int img1, YYRECT* bb1, int x1, int y1, float scalex, float scaley, float angle,
    YYRECT* rr)
{
    UnpackWADMask(img1);

    if (!i_maskcreated)
    {
        return true;
    }

    if (i_numb <= 0)
    {
        return false;
    }

    int f = img1 % i_colmask.length;
    if (f < 0) f += i_colmask.length;

    int left   = (bb1->left   >= rr->left)   ? bb1->left   : rr->left;
    int right  = (bb1->right  <= rr->right)  ? bb1->right  : rr->right;
    int top    = (bb1->top    >= rr->top)    ? bb1->top    : rr->top;
    int bottom = (bb1->bottom <= rr->bottom) ? bb1->bottom : rr->bottom;

    float ox = (float)((double)x1 - 0.5);
    float oy = (float)((double)y1 - 0.5);

    if ((scalex == 1.0f) && (scaley == 1.0f) && (fabs((double)angle) < 0.0001f))
    {
        for (int x = left; x <= right; ++x)
        {
            int sx = (int)(((float)x - ox) + (float)i_xorig);
            if ((sx >= 0) && (sx < i_w))
            {
                for (int y = top; y <= bottom; ++y)
                {
                    int sy = (int)(((float)y - oy) + (float)i_yorig);
                    if ((sy >= 0) && (sy < i_h) && i_colmask.arr[f].arr[sy * i_w + sx])
                    {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    float ss = sinf((angle * -3.1415927f) / 180.0f);
    float cc = cosf((angle * -3.1415927f) / 180.0f);

    for (int x = left; x <= right; ++x)
    {
        float dx = (float)x - ox;
        for (int y = top; y <= bottom; ++y)
        {
            float dy = (float)y - oy;
            int sx = (int)floorf((dy * ss + dx * cc) / scalex + (float)i_xorig);
            int sy = (int)floorf((dy * cc - dx * ss) / scaley + (float)i_yorig);
            if ((sx >= 0) && (sx < i_w) && (sy >= 0) && (sy < i_h) && i_colmask.arr[f].arr[sy * i_w + sx])
            {
                return true;
            }
        }
    }

    return false;
}

bool CSprite::PreciseCollisionEllipse(
    int img1, YYRECT* bb1, int x1, int y1, float scalex, float scaley, float angle,
    YYRECT* _rr)
{
    UnpackWADMask(img1);

    if (!i_maskcreated)
    {
        return true;
    }

    if (i_numb <= 0)
    {
        return false;
    }

    int f = img1 % i_colmask.length;
    if (f < 0) f += i_colmask.length;

    int left   = (bb1->left   >= _rr->left)   ? bb1->left   : _rr->left;
    int right  = (bb1->right  <= _rr->right)  ? bb1->right  : _rr->right;
    int top    = (bb1->top    >= _rr->top)    ? bb1->top    : _rr->top;
    int bottom = (bb1->bottom <= _rr->bottom) ? bb1->bottom : _rr->bottom;

    float mx = (float)((_rr->right + _rr->left) / 2);
    float my = (float)((_rr->bottom + _rr->top) / 2);
    float rx = (float)((_rr->right - _rr->left) / 2);
    float ry = (float)((_rr->bottom - _rr->top) / 2);

    if ((scalex == 1.0f) && (scaley == 1.0f) && (fabs((double)angle) < 0.0001f))
    {
        for (int x = left; x <= right; ++x)
        {
            float ex = ((float)x - mx) / rx;
            for (int y = top; y <= bottom; ++y)
            {
                float ey = ((float)y - my) / ry;
                if (lrint((double)(ex * ex + ey * ey)) <= 1)
                {
                    int sx = x - x1 + i_xorig;
                    int sy = y - y1 + i_yorig;
                    if ((sx >= 0) && (sx < i_w) && (sy >= 0) && (sy < i_h) && i_colmask.arr[f].arr[sy * i_w + sx])
                    {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    float ss = sinf((angle * -3.1415927f) / 180.0f);
    float cc = cosf((angle * -3.1415927f) / 180.0f);
    float ox = (float)((double)x1 - 0.5);
    float oy = (float)((double)y1 - 0.5);

    for (int x = left; x <= right; ++x)
    {
        float ex  = ((float)x - mx) / rx;
        float ex2 = ex * ex;
        float dx  = (float)x - ox;

        for (int y = top; y <= bottom; ++y)
        {
            float ey = ((float)y - my) / ry;
            if ((ex2 + ey * ey) <= 1.0f)
            {
                float dy = (float)y - oy;
                int sx = (int)floorf((dy * ss + dx * cc) / scalex + (float)i_xorig);
                int sy = (int)floorf((dy * cc - dx * ss) / scaley + (float)i_yorig);
                if ((sx >= 0) && (sx < i_w) && (sy >= 0) && (sy < i_h) && i_colmask.arr[f].arr[sy * i_w + sx])
                {
                    return true;
                }
            }
        }
    }

    return false;
}

bool CSprite::PreciseCollisionLine(
    int img1, YYRECT* bb1, int x1, int y1, float scalex, float scaley, float angle,
    int xl, int yl, int xr, int yr)
{
    UnpackWADMask(img1);

    if (!i_maskcreated)
    {
        return true;
    }

    if (i_numb <= 0)
    {
        return false;
    }

    int f = img1 % i_colmask.length;
    if (f < 0) f += i_colmask.length;

    if ((xr == xl) || (yr == yl))
    {
        YYRECT rr;
        rr.left   = xl;
        rr.top    = (yr < yl) ? yr : yl;
        rr.right  = xr;
        rr.bottom = (yr > yl) ? yr : yl;
        return PreciseCollisionRectangle(f, bb1, x1, y1, scalex, scaley, angle, &rr);
    }

    float ss = sinf((angle * -3.1415927f) / 180.0f);
    float cc = cosf((angle * -3.1415927f) / 180.0f);
    float ox = (float)((double)x1 - 0.5);
    float oy = (float)((double)y1 - 0.5);

    int adx = abs(xl - xr);
    int ady = abs(yl - yr);

    if (adx < ady)
    {
        int startY, endY, startX, endX;
        if (yr < yl)
        {
            startY = yr; endY = yl;
            startX = xr; endX = xl;
        }
        else
        {
            startY = yl; endY = yr;
            startX = xl; endX = xr;
        }

        int minY = (bb1->top    >= startY) ? bb1->top    : startY;
        int maxY = (bb1->bottom <= endY)   ? bb1->bottom : endY;
        if (minY > maxY)
        {
            return false;
        }

        float slope = (float)(endX - startX) / (float)(endY - startY);
        for (int y = minY; y <= maxY; ++y)
        {
            float dx = ((float)(y - startY) * slope + (float)startX) - ox;
            float dy = (float)y - oy;
            int sx = (int)floorf((dy * ss + dx * cc) / scalex + (float)i_xorig);
            int sy = (int)floorf((dy * cc - dx * ss) / scaley + (float)i_yorig);
            if ((sx >= 0) && (sx < i_w) && (sy >= 0) && (sy < i_h) && i_colmask.arr[f].arr[sy * i_w + sx])
            {
                return true;
            }
        }
        return false;
    }

    int startX, endX, startY, endY;
    if (xr < xl)
    {
        startX = xr; endX = xl;
        startY = yr; endY = yl;
    }
    else
    {
        startX = xl; endX = xr;
        startY = yl; endY = yr;
    }

    int minX = (bb1->left  >= startX) ? bb1->left  : startX;
    int maxX = (bb1->right <= endX)   ? bb1->right : endX;
    if (minX > maxX)
    {
        return false;
    }

    float slope = (float)(endY - startY) / (float)(endX - startX);
    for (int x = minX; x <= maxX; ++x)
    {
        float dx = (float)x - ox;
        float dy = ((float)(x - startX) * slope + (float)startY) - oy;
        int sx = (int)floorf((dy * ss + dx * cc) / scalex + (float)i_xorig);
        int sy = (int)floorf((dy * cc - dx * ss) / scaley + (float)i_yorig);
        if ((sx >= 0) && (sx < i_w) && (sy >= 0) && (sy < i_h) && i_colmask.arr[f].arr[sy * i_w + sx])
        {
            return true;
        }
    }

    return false;
}

// ============================================================================
// Loading, Creation, Bitmap Manipulation, and Texture Management
// ============================================================================

void CSprite::LoadStrip(IBitmapLoader* pLoader, bool transp, bool smooth, int _imgnumb, bool _useAlpha)
{
    IBitmap* pBmp = pLoader->Create(0);
    Clear();

    i_transp = transp;
    i_smooth = smooth;
    i_numb   = _imgnumb;

    if (pBmp == NULL)
    {
        dbg_csol.Output("CSprite::LoadStrip :: Unable to load sprite data\n");
        return;
    }

    if (i_numb <= 0)
    {
        i_numb = 1;
    }

    i_w = pBmp->GetWidth() / i_numb;
    i_h = pBmp->GetHeight();

    CBitmap32* bb32;
    if (_useAlpha)
    {
        bb32 = new CBitmap32(pBmp, false, false, true);
    }
    else
    {
        bb32 = new CBitmap32(pBmp, i_transp, i_smooth, false);
    }
    delete pBmp;

    MemoryManager::SetLength((void**)&i_bitmaps.arr, (int)(sizeof(CBitmap32*) * i_numb));
    i_bitmaps.length = i_numb;

    for (int i = 0; i < i_numb; ++i)
    {
        if (i_bitmaps.arr[i] != NULL)
        {
            delete i_bitmaps.arr[i];
        }
        i_bitmaps.arr[i] = new CBitmap32(bb32, i * i_w, 0, i_w, i_h);
    }

    delete bb32;
}

void CSprite::LoadFromAnimation(IBitmapLoader* pLoader, bool transp, bool smooth)
{
    Clear();

    i_transp = transp;
    i_smooth = smooth;
    i_numb   = pLoader->GetFrameCount();

    MemoryManager::SetLength((void**)&i_bitmaps.arr, (int)(sizeof(CBitmap32*) * i_numb));
    i_bitmaps.length = i_numb;

    for (int i = 0; i < i_numb; ++i)
    {
        if (i_bitmaps.arr[i] != NULL)
        {
            delete i_bitmaps.arr[i];
            i_bitmaps.arr[i] = NULL;
        }

        IBitmap* pFrame = pLoader->Create(i);
        if (i == 0)
        {
            i_w = pFrame->GetWidth();
            i_h = pFrame->GetHeight();
        }

        i_bitmaps.arr[i] = new CBitmap32(pFrame, i_transp, i_smooth);
        if (pFrame != NULL)
        {
            delete pFrame;
        }
    }
}

bool CSprite::LoadFromFile(
    String fname, int imgnumb, bool precise, bool transp, bool smooth, bool preload,
    int xorig, int yorig, bool usealpha)
{
    (void)preload;

    int len = (int)strlen(fname);
    if ((len >= 5) && (strcasecmp(".json", &fname[len - 5]) == 0))
    {
        m_pSkeleton = new CSkeletonSprite((char*)fname);
        if (m_pSkeleton->HasData())
        {
            i_numb = 0x7FFFFFFF;
            m_type = SPRITETYPE_SPINE;
            return true;
        }

        if (m_pSkeleton != NULL)
        {
            delete m_pSkeleton;
        }
        m_pSkeleton = NULL;
    }

    int fileSize = 0;
    char* pBuf = NULL;
    if (LoadSave::SaveFileExists(fname))
    {
        pBuf = LoadSave::ReadSaveFile(fname, &fileSize);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        pBuf = LoadSave::ReadBundleFile(fname, &fileSize);
    }
    else
    {
        MemoryManager::Free(NULL);
        return false;
    }

    bool res = false;
    if (pBuf != NULL)
    {
        uint8* u = (uint8*)pBuf;
        int w = 0;
        int h = 0;
        unsigned char* pPixels = NULL;

        if ((u[0] == 0xFF) && (u[1] == 0xD8) && (u[2] == 0xFF))
        {
            pPixels = ReadJPEGFile(pBuf, fileSize, &w, &h, false);
            if (pPixels != NULL)
            {
                LoadFromData(pPixels, w, h, imgnumb, precise, transp, smooth, xorig, yorig, usealpha);
                MemoryManager::Free(pPixels);
                res = true;
            }
        }

        if (!res && (u[0] == 'G') && (u[1] == 'I') && (u[2] == 'F') && (u[3] == '8'))
        {
            pPixels = ReadGIFFile(pBuf, fileSize, &w, &h, false);
            if (pPixels != NULL)
            {
                LoadFromData(pPixels, w, h, imgnumb, precise, transp, smooth, xorig, yorig, usealpha);
                MemoryManager::Free(pPixels);
                res = true;
            }
        }

        if (!res)
        {
            pPixels = ReadPNGFile(pBuf, fileSize, &w, &h, false);
            if (pPixels != NULL)
            {
                LoadFromData(pPixels, w, h, imgnumb, precise, transp, smooth, xorig, yorig, usealpha);
                FreePNGFile();
                res = true;
            }
        }
    }

    MemoryManager::Free(pBuf);
    return res;
}

bool CSprite::LoadFromData(
    void* pData, int w, int h, int imgnumb, bool transp, bool smooth, bool preload,
    int xorig, int yorig, bool usealpha)
{
    // Note: matching original parameter slot semantics:
    // param 5 (transp) = precise, param 6 (smooth) = transp, param 7 (preload) = smooth
    bool bPrecise = transp;
    bool bTransp  = smooth;
    bool bSmooth  = preload;

    IBitmapLoader* pLoader = IBitmapLoader::Create(pData, w, h);
    if (pLoader->Animated())
    {
        LoadFromAnimation(pLoader, bTransp, bSmooth);
    }
    else
    {
        LoadStrip(pLoader, bTransp, bSmooth, imgnumb, usealpha);
    }

    if (pLoader != NULL)
    {
        delete pLoader;
    }

    i_bboxmode = 0;
    i_preload  = true;
    i_colcheck = bPrecise;
    i_xorig    = xorig;
    i_yorig    = yorig;

    InitTexture();
    InitLocalTPE();
    ComputeBoundingBox();
    CreateMask();

    return true;
}

bool CSprite::LoadFromPNGData(
    void* pData, int size, int imgnumb, bool transp, bool smooth, bool preload,
    int xorig, int yorig, bool usealpha)
{
    int w = 0;
    int h = 0;
    unsigned char* pPixels = ReadPNGFile(pData, size, &w, &h, false);
    if (pPixels != NULL)
    {
        LoadFromData(pPixels, w, h, imgnumb, transp, smooth, preload, xorig, yorig, usealpha);
        FreePNGFile();
        return true;
    }
    return false;
}

bool CSprite::LoadFromJPEGData(
    void* pData, int size, int imgnumb, bool transp, bool smooth, bool preload,
    int xorig, int yorig, bool usealpha)
{
    int w = 0;
    int h = 0;
    unsigned char* pPixels = ReadJPEGFile(pData, size, &w, &h, false);
    if (pPixels != NULL)
    {
        LoadFromData(pPixels, w, h, imgnumb, transp, smooth, preload, xorig, yorig, usealpha);
        MemoryManager::Free(pPixels);
        return true;
    }
    return false;
}

bool CSprite::LoadFromGIFData(
    void* pData, int size, int imgnumb, bool transp, bool smooth, bool preload,
    int xorig, int yorig, bool usealpha)
{
    int w = 0;
    int h = 0;
    unsigned char* pPixels = ReadGIFFile(pData, size, &w, &h, false);
    if (pPixels != NULL)
    {
        LoadFromData(pPixels, w, h, imgnumb, transp, smooth, preload, xorig, yorig, usealpha);
        MemoryManager::Free(pPixels);
        return true;
    }
    return false;
}

void CSprite::CreateFromBitmap(
    IBitmap* bbb, bool precise, bool transp, bool smooth, bool preload,
    int xo, int yo, bool usealpha)
{
    String savedName = m_name;
    Clear();
    m_name = savedName;

    i_numb     = 1;
    i_w        = bbb->GetWidth();
    i_h        = bbb->GetHeight();
    i_bboxmode = 0;
    i_transp   = transp;
    i_smooth   = smooth;
    i_preload  = preload;
    i_colcheck = precise;
    i_xorig    = xo;
    i_yorig    = yo;

    MemoryManager::SetLength((void**)&i_bitmaps.arr, (int)sizeof(CBitmap32*));
    i_bitmaps.length = 1;

    if (i_bitmaps.arr[0] != NULL)
    {
        delete i_bitmaps.arr[0];
    }

    if (usealpha)
    {
        i_bitmaps.arr[0] = new CBitmap32(bbb, i_transp, i_smooth, 0);
    }
    else
    {
        i_bitmaps.arr[0] = new CBitmap32(bbb, i_transp, i_smooth);
    }

    InitTexture();
    InitLocalTPE();
    ComputeBoundingBox();
    CreateMask();
}

void CSprite::AddFromBitmap(IBitmap* bbb, bool transp, bool smooth, bool usealpha)
{
    if (i_numb == 0)
    {
        i_w = bbb->GetWidth();
        i_h = bbb->GetHeight();
    }

    ++i_numb;
    MemoryManager::SetLength((void**)&i_bitmaps.arr, (int)(sizeof(CBitmap32*) * i_numb));

    if (i_bitmaps.arr[i_numb - 1] != NULL)
    {
        delete i_bitmaps.arr[i_numb - 1];
    }

    if (usealpha)
    {
        i_bitmaps.arr[i_numb - 1] = new CBitmap32(bbb, transp, smooth, 0);
    }
    else
    {
        i_bitmaps.arr[i_numb - 1] = new CBitmap32(bbb, transp, smooth);
    }

    for (int i = 0; i < i_bitmaps.length; ++i)
    {
        MemoryManager::Free(i_ppTPE[i]);
    }
    MemoryManager::Free(i_ppTPE);
    i_ppTPE = NULL;

    i_bitmaps.length = i_numb;
    i_bitmaps.arr[i_numb - 1]->Stretch(i_w, i_h);

    InitTexture();
    InitLocalTPE();
    ComputeBoundingBox();
    CreateMask();
}

void CSprite::AddFromSprite(CSprite* spr)
{
    if (i_numb == 0)
    {
        i_w = spr->i_w;
        i_h = spr->i_h;
    }

    if (i_bitmaps.arr == NULL)
    {
        Error_Show_Action("sprite_merge() requires the destination sprite to have been duplicated", false);
    }

    if (spr->i_bitmaps.arr == NULL)
    {
        Error_Show_Action("sprite_merge() requires the source sprite to have been duplicated", false);
    }

    MemoryManager::SetLength((void**)&i_bitmaps.arr, (int)(sizeof(CBitmap32*) * (i_numb + spr->i_numb)));
    i_bitmaps.length = i_numb + spr->i_numb;

    for (int i = 0; i < spr->i_numb; ++i)
    {
        if (i_bitmaps.arr[i_numb + i] != NULL)
        {
            delete i_bitmaps.arr[i_numb + i];
            i_bitmaps.arr[i_numb + i] = NULL;
        }
        i_bitmaps.arr[i_numb + i] = new CBitmap32(spr->i_bitmaps.arr[i]);
        i_bitmaps.arr[i_numb + i]->Stretch(i_w, i_h);
    }

    i_numb += spr->i_numb;

    InitTexture();
    InitLocalTPE();
    ComputeBoundingBox();
    CreateMask();
}

void CSprite::SetAlphaFromSprite(CSprite* spr)
{
    if (spr->i_numb <= 0)
    {
        return;
    }

    if ((i_ppTPE != NULL) && !i_localTPE)
    {
        Error_Show_Action("sprite_set_alpha_from_sprite() requires the destination sprite to have been duplicated", false);
        return;
    }

    if ((spr->i_ppTPE != NULL) && !spr->i_localTPE)
    {
        Error_Show_Action("sprite_set_alpha_from_sprite() requires the source sprite to have been duplicated", false);
        return;
    }

    for (int i = 0; i < i_numb; ++i)
    {
        i_bitmaps.arr[i]->SetAlphaFromBitmap(spr->i_bitmaps.arr[i % spr->i_numb]);
    }

    InitTexture();
    InitLocalTPE();
}

void CSprite::InitTexture()
{
    FreeTexture();

    if ((i_ppTPE == NULL) || i_localTPE)
    {
        MemoryManager::SetLength((void**)&i_tex.arr, (int)(sizeof(int) * i_numb));
        i_tex.length = i_numb;

        for (int i = 0; i < i_numb; ++i)
        {
            i_tex.arr[i] = GR_Texture_Create_Direct(i_bitmaps.arr[i]);
            if (i_preload)
            {
                GR_Texture_Preload(i_tex.arr[i]);
            }
        }
    }
}

void CSprite::FreeTexture()
{
    for (int i = 0; i < i_tex.length; ++i)
    {
        if (i_tex.arr[i] >= 0)
        {
            GR_Texture_Free(i_tex.arr[i]);
            i_tex.arr[i] = -1;
        }
    }
}

intptr_t CSprite::GetTexture(int ind)
{
    if (m_type == SPRITETYPE_SWF)
    {
        return -1;
    }

    if (i_numb <= 0)
    {
        return -1;
    }

    int f = ind % i_numb;
    if (f < 0) f += i_numb;

    if ((i_ppTPE != NULL) && !i_localTPE)
    {
        return (intptr_t)i_ppTPE[f];
    }
    return (intptr_t)i_tex.arr[f];
}

void CSprite::InitLocalTPE()
{
    if (i_ppTPE != NULL)
    {
        if (!i_localTPE)
        {
            return;
        }

        for (int i = 0; i < i_numLocalTPE; ++i)
        {
            MemoryManager::Free(i_ppTPE[i]);
        }
        MemoryManager::Free(i_ppTPE);
        i_ppTPE = NULL;
    }

    i_ppTPE = (YYTPageEntry**)MemoryManager::Alloc((int)(sizeof(YYTPageEntry*) * i_bitmaps.length), __FILE__, __LINE__, true);

    for (int i = 0; i < i_bitmaps.length; ++i)
    {
        YYTPageEntry* pTPE = (YYTPageEntry*)MemoryManager::Alloc((int)sizeof(YYTPageEntry), __FILE__, __LINE__, true);
        i_ppTPE[i] = pTPE;

        pTPE->x          = 0;
        pTPE->y          = 0;
        pTPE->w          = (int16)i_bitmaps.arr[i]->GetWidth();
        pTPE->h          = (int16)i_bitmaps.arr[i]->GetHeight();
        pTPE->XOffset    = 0;
        pTPE->YOffset    = 0;
        pTPE->CropWidth  = pTPE->w;
        pTPE->CropHeight = pTPE->h;
        pTPE->ow         = pTPE->w;
        pTPE->oh         = pTPE->h;
        pTPE->tp         = (int16)i_tex.arr[i];
    }

    i_localTPE    = true;
    i_numLocalTPE = i_bitmaps.length;
}

// ============================================================================
// Bitmap Extraction, Serialization, and WAD Chunk Loading
// ============================================================================

IBitmap* CSprite::GetBitmap24(int ind)
{
    if ((ind >= 0) && (ind < i_numb) && (i_bitmaps.arr != NULL) && (m_type == SPRITETYPE_BITMAP))
    {
        return i_bitmaps.arr[ind]->CreateBitmap24();
    }
    return NULL;
}

IBitmap* CSprite::GetBitmap32(int ind)
{
    if ((ind >= 0) && (ind < i_numb) && (i_bitmaps.arr != NULL) && (m_type == SPRITETYPE_BITMAP))
    {
        return i_bitmaps.arr[ind]->CreateBitmap32();
    }
    return NULL;
}

YYRECT* CSprite::GetBoundingBoxImg(int ind)
{
    YYRECT* pRect = new YYRECT();
    pRect->left   = 0;
    pRect->top    = 0;
    pRect->right  = 0;
    pRect->bottom = 0;

    if ((ind >= 0) && (ind < i_numb))
    {
        if (m_type == SPRITETYPE_SWF)
        {
            SWF_TimelineFrame& frame = m_SWF_Timeline->Frames[ind];
            pRect->left   = (int32)frame.minX;
            pRect->top    = (int32)frame.minY;
            pRect->right  = (int32)frame.maxX;
            pRect->bottom = (int32)frame.maxY;
        }
        else if (i_ppTPE != NULL)
        {
            YYTPageEntry* pTPE = i_ppTPE[ind];
            pRect->left   = pTPE->XOffset;
            pRect->top    = pTPE->YOffset;
            pRect->right  = pTPE->XOffset + pTPE->w;
            pRect->bottom = pTPE->YOffset + pTPE->h;
        }
        else
        {
            delete pRect;
            return i_bitmaps.arr[ind]->BoundingBox();
        }
    }

    return pRect;
}

bool CSprite::LoadFromStream(CStream* str)
{
    Clear();

    int ver = str->ReadInteger();
    if (ver == 542)
    {
        i_w           = str->ReadInteger();
        i_h           = str->ReadInteger();
        i_bbox.left   = str->ReadInteger();
        i_bbox.right  = str->ReadInteger();
        i_bbox.bottom = str->ReadInteger();
        i_bbox.top    = str->ReadInteger();
        i_transp      = str->ReadBoolean();
        i_smooth      = str->ReadBoolean();
        i_preload     = str->ReadBoolean();
        i_bboxmode    = str->ReadInteger();
        i_colcheck    = str->ReadBoolean();
        i_xorig       = str->ReadInteger();
        i_yorig       = str->ReadInteger();
        i_numb        = str->ReadInteger();

        MemoryManager::SetLength((void**)&i_bitmaps.arr, (int)(sizeof(CBitmap32*) * i_numb));
        for (int i = 0; i < i_numb; ++i)
        {
            if (i_bitmaps.arr[i] != NULL)
            {
                delete i_bitmaps.arr[i];
            }
            i_bitmaps.arr[i] = new CBitmap32(str);
        }

        CreateMask();
        return true;
    }

    if (ver == 800)
    {
        i_xorig = str->ReadInteger();
        i_yorig = str->ReadInteger();
        i_numb  = str->ReadInteger();

        MemoryManager::SetLength((void**)&i_bitmaps.arr, (int)(sizeof(CBitmap32*) * i_numb));
        for (int i = 0; i < i_numb; ++i)
        {
            if (i_bitmaps.arr[i] != NULL)
            {
                delete i_bitmaps.arr[i];
            }
            i_bitmaps.arr[i] = new CBitmap32(str);
            i_w = i_bitmaps.arr[i]->GetWidth();
            i_h = i_bitmaps.arr[i]->GetHeight();
        }

        i_sepmasks = str->ReadBoolean();
        if (i_numb > 0)
        {
            if (i_sepmasks)
            {
                MemoryManager::SetLength((void**)&i_colmask.arr, (int)(sizeof(CMask) * i_numb));
                i_colmask.length = i_numb;
                for (int i = 0; i < i_numb; ++i)
                {
                    LoadMaskFromStream(i, str);
                }
            }
            else
            {
                MemoryManager::SetLength((void**)&i_colmask.arr, (int)sizeof(CMask));
                i_colmask.length = 1;
                LoadMaskFromStream(0, str);
            }
        }

        ComputeBoundingBox();
        return true;
    }

    return false;
}

bool CSprite::LoadMaskFromStream(int ind, CStream* str)
{
    if (str->ReadInteger() == 800)
    {
        int w = str->ReadInteger();
        int h = str->ReadInteger();
        str->ReadInteger(); // left
        str->ReadInteger(); // right
        str->ReadInteger(); // bottom
        str->ReadInteger(); // top

        MemoryManager::SetLength((void**)&i_colmask.arr[ind].arr, w * h);
        i_colmask.arr[ind].length = w * h;

        for (int y = 0; y < h; ++y)
        {
            int rowOff = y * w;
            for (int x = 0; x < w; ++x)
            {
                i_colmask.arr[ind].arr[rowOff + x] = str->ReadBoolean();
            }
        }

        i_maskcreated = true;
    }
    return true;
}

bool CSprite::LoadFromChunk(YYSprite* _pSpr, uint8* _pBase)
{
    (void)_pBase;

    Clear();

    i_w             = _pSpr->width;
    i_h             = _pSpr->height;
    i_bbox.left     = _pSpr->bboxLeft;
    i_bbox.right    = _pSpr->bboxRight;
    i_bbox.bottom   = _pSpr->bboxBottom;
    i_bbox.top      = _pSpr->bboxTop;
    i_transp        = (_pSpr->transparent != 0);
    i_smooth        = (_pSpr->smooth != 0);
    i_preload       = (_pSpr->preload != 0);
    i_bboxmode      = _pSpr->bboxMode;
    i_colcheck      = (_pSpr->colCheck == 1);
    i_rotatedBounds = (_pSpr->colCheck == 2);
    i_xorig         = _pSpr->xOrigin;
    i_yorig         = _pSpr->yOrigin;
    i_numb          = _pSpr->count;

    uint32* pCur = (uint32*)(_pSpr + 1);

    if (i_numb == -1)
    {
        YYSpriteExt* pExt = (YYSpriteExt*)pCur;
        m_type = pExt->spritetype;
        pCur   = (uint32*)(pExt + 1);

        if (g_isZeus)
        {
            YYSpriteExt2* pExt2 = (YYSpriteExt2*)pCur;
            m_playbackSpeed     = pExt2->playbackspeed;
            m_playbackSpeedType = pExt2->playbackspeedtype;
            pCur                = (uint32*)(pExt2 + 1);
        }

        i_numb = 0;

        if (m_type == SPRITETYPE_SWF)
        {
            i_ppTPE = NULL;
            int swfVer = (int)pCur[0];
            char* pBuf = (char*)&pCur[1];
            if (swfVer >= 8)
            {
                int tpeCount = (int)pCur[1];
                i_ppTPE = new YYTPageEntry*[tpeCount];
                for (int j = 0; j < tpeCount; ++j)
                {
                    uint32 off = pCur[2 + j];
                    i_ppTPE[j] = (off != 0) ? (YYTPageEntry*)(g_pWADBaseAddress + off) : NULL;
                }
                pBuf = (char*)&pCur[2 + tpeCount];
            }
            m_LoadedFromChunk = true;
            BuildSWFData(pBuf, i_xorig, i_yorig);
            return true;
        }

        if (m_type == SPRITETYPE_SPINE)
        {
            i_ppTPE = NULL;
            uint32 jsonSize    = pCur[1];
            uint32 atlasSize   = pCur[2];
            uint32 textureSize = pCur[3];
            uint32 atlasWidth  = pCur[4];
            uint32 atlasHeight = pCur[5];

            m_pSkeleton = new CSkeletonSprite((char*)&pCur[6], jsonSize, atlasSize, textureSize, atlasWidth, atlasHeight);
            i_numb      = 0x7FFFFFFF;
            return true;
        }

        if (m_type != SPRITETYPE_BITMAP)
        {
            return true;
        }
    }
    else
    {
        m_type = SPRITETYPE_BITMAP;
    }

    if (g_isZeus && (i_numb == 0))
    {
        i_numb = (int)(*pCur++);
    }

    i_ppTPE = new YYTPageEntry*[i_numb];
    for (int i = 0; i < i_numb; ++i)
    {
        uint32 off = pCur[i];
        i_ppTPE[i] = (off != 0) ? (YYTPageEntry*)(g_pWADBaseAddress + off) : NULL;
    }

    i_WADmaskcount = (int)pCur[i_numb];
    if (i_WADmaskcount <= 0)
    {
        m_pWADMaskBase = NULL;
    }
    else
    {
        m_pWADMaskBase = (uint8*)&pCur[i_numb + 1];
        i_sepmasks     = (i_WADmaskcount == i_numb);
    }

    float y2  = (float)(i_yorig * i_yorig);
    float x2  = (float)(i_xorig * i_xorig);
    float wx2 = (float)((i_w - i_xorig) * (i_w - i_xorig));
    float hy2 = (float)((i_h - i_yorig) * (i_h - i_yorig));

    int r1 = (int)ceilf(sqrtf(y2 + x2));
    int r2 = (int)ceilf(sqrtf(y2 + wx2));
    int r3 = (int)ceilf(sqrtf(x2 + hy2));
    int r4 = (int)ceilf(sqrtf(wx2 + hy2));

    int maxR = r4;
    if (r3 >= maxR) maxR = r3;
    if (r2 >= maxR) maxR = r2;
    if (r1 >= maxR) maxR = r1;
    i_cullRadius = maxR;

    return true;
}

bool CSprite::GenerateBitmapData()
{
    if (m_type != SPRITETYPE_BITMAP)
    {
        return false;
    }

    MemoryManager::SetLength((void**)&i_bitmaps.arr, (int)(sizeof(CBitmap32*) * i_numb));
    if ((i_bitmaps.arr != NULL) && (i_bitmaps.arr[0] != NULL))
    {
        delete i_bitmaps.arr[0];
        i_bitmaps.arr[0] = NULL;
    }

    for (int i = 0; i < i_numb; ++i)
    {
        YYTPageEntry* pTPE = i_ppTPE[i];
        unsigned char* pPixels = Graphics::Texture_GrabRect(
            tex_textures.arr[pTPE->tp]->tex, pTPE->x, pTPE->y, pTPE->w, pTPE->h);
        if (pPixels == NULL)
        {
            return false;
        }

        int scale = (int)((float)pTPE->CropWidth / (float)pTPE->w);

        IBitmap* pBmp = IBitmap::Create();
        pBmp->SetPixelFormat(pf32bit);
        pBmp->SetWidth(pTPE->ow / scale);
        pBmp->SetHeight(pTPE->oh / scale);

        int stride = 0;
        void* pScan = NULL;
        void* pTok = pBmp->LockBits(0, &pScan, &stride);
        memset(pScan, 0, (size_t)(stride * pBmp->GetHeight()));

        char* pDst = (char*)pScan + stride * (pTPE->YOffset / scale) + 4 * (pTPE->XOffset / scale);
        unsigned char* pSrc = pPixels;

        for (int row = 0; row < pTPE->h; ++row)
        {
            memcpy(pDst, pSrc, (size_t)(4 * pTPE->w));
            pDst += stride;
            pSrc += 4 * pTPE->w;
        }

        pBmp->UnlockBits(pTok);
        MemoryManager::Free(pPixels);

        i_bitmaps.arr[i] = new CBitmap32(pBmp, false, false, 0);
        i_bitmaps.length = i + 1;

        if (pBmp != NULL)
        {
            delete pBmp;
        }
    }

    return true;
}

// ============================================================================
// Standard 2D, Spine, and Tiled Sprite Drawing
// ============================================================================

void CSprite::DrawSimple(int ind, float x, float y)
{
    CProfilerScopeBlock prof(6, ePRF_SpriteDrawSimple);

    if (i_numb <= 0)
    {
        return;
    }

    int f = ind % i_numb;
    if (f < 0) f += i_numb;

    if (g_transRoomExtentsDirty)
    {
        UpdateTransRoomExtents();
    }

    bool visible = ms_ignoreCull || (m_type == SPRITETYPE_SPINE);
    if (!visible)
    {
        float r = (float)i_cullRadius;
        if ((r >= ((float)g_transRoomExtents.top - y)) &&
            (r >= (y - (float)g_transRoomExtents.bottom)) &&
            (r >= ((float)g_transRoomExtents.left - x)) &&
            (r >= (x - (float)g_transRoomExtents.right)))
        {
            visible = true;
        }
        else if (g_isZeus && (g_CM.GetActiveCamera() != NULL) && !g_CM.GetActiveCamera()->Is2D())
        {
            visible = true;
        }
    }

    if (!visible)
    {
        return;
    }

    if (m_type == SPRITETYPE_SPINE)
    {
        m_pSkeleton->Draw(f, x, y, 1.0f, 1.0f, 0.0f, 0xFFFFFFFFU, 1.0f);
        return;
    }

    if (m_type == SPRITETYPE_SWF)
    {
        DrawSWF(f, (float)i_xorig, (float)i_yorig, x, y, 1.0f, 1.0f, 0.0f, 0xFFFFFFFFU, 1.0f);
        return;
    }

    bool ok;
    if (i_ppTPE != NULL)
    {
        ok = GR_Texture_Draw_Simple(i_ppTPE[f], x - (float)i_xorig, y - (float)i_yorig);
    }
    else
    {
        ok = GR_Texture_Draw_Simple(i_tex.arr[f], x - (float)i_xorig, y - (float)i_yorig);
    }

    if (!ok)
    {
        dbg_csol.Output("Error attempting to draw sprite %s\n", m_name);
    }
}

void CSprite::Draw(int ind, float x, float y, float xscale, float yscale, float angle, TColor col, float alpha)
{
    if (i_numb <= 0)
    {
        return;
    }

    CProfilerScopeBlock prof(6, ePRF_SpriteDraw);

    int f = ind % i_numb;
    if (f < 0) f += i_numb;

    if (g_transRoomExtentsDirty)
    {
        UpdateTransRoomExtents();
    }

    if (!GR_3DMode && !ms_ignoreCull && (m_type != SPRITETYPE_SPINE))
    {
        float r = fmaxf((float)fabs((double)((float)i_cullRadius * xscale)),
                        (float)fabs((double)((float)i_cullRadius * yscale)));

        if ((r < ((float)g_transRoomExtents.top - y)) ||
            (r < (y - (float)g_transRoomExtents.bottom)) ||
            (r < ((float)g_transRoomExtents.left - x)) ||
            (r < (x - (float)g_transRoomExtents.right)))
        {
            if (!g_isZeus || (g_CM.GetActiveCamera() == NULL) || g_CM.GetActiveCamera()->Is2D())
            {
                return;
            }
        }
    }

    if (m_type == SPRITETYPE_SPINE)
    {
        m_pSkeleton->Draw(f, x, y, xscale, yscale, angle, col, alpha);
        return;
    }

    if (m_type == SPRITETYPE_SWF)
    {
        DrawSWF(f, (float)i_xorig, (float)i_yorig, x, y, xscale, yscale, angle, col, alpha);
        return;
    }

    float rad = (angle * 3.1415927f) / 180.0f;
    bool ok;
    if (i_ppTPE != NULL)
    {
        ok = GR_Texture_Draw(i_ppTPE[f], (float)i_xorig, (float)i_yorig, x, y, xscale, yscale, rad, col, alpha);
    }
    else
    {
        ok = GR_Texture_Draw(i_tex.arr[f], (float)i_xorig, (float)i_yorig, x, y, xscale, yscale, rad, col, alpha);
    }

    if (!ok)
    {
        dbg_csol.Output("Error attempting to draw sprite %s\n", m_name);
    }
}

void CSprite::DrawStretched(int ind, float x, float y, float w, float h, TColor col, float alpha)
{
    if ((i_numb <= 0) || (w <= 0.0f) || (h <= 0.0f) || (i_w <= 0) || (i_h <= 0))
    {
        return;
    }

    int f = ind % i_numb;
    float xs = w / (float)i_w;
    float ys = h / (float)i_h;

    if (m_type == SPRITETYPE_SWF)
    {
        DrawSWF(f, 0.0f, 0.0f, x, y, xs, ys, 0.0f, col, alpha);
        return;
    }

    bool ok;
    if (i_ppTPE != NULL)
    {
        ok = GR_Texture_Draw(i_ppTPE[f], 0.0f, 0.0f, x, y, xs, ys, 0.0f, col, alpha);
    }
    else
    {
        ok = GR_Texture_Draw(i_tex.arr[f], 0.0f, 0.0f, x, y, xs, ys, 0.0f, col, alpha);
    }

    if (!ok)
    {
        dbg_csol.Output("Error attempting to draw sprite %s\n", m_name);
    }
}

void CSprite::DrawPart(
    int ind, float left, float top, float w, float h,
    float x, float y, float xscale, float yscale, TColor col, float alpha)
{
    if ((i_numb <= 0) || (m_type != SPRITETYPE_BITMAP))
    {
        return;
    }

    int f = ind % i_numb;
    if (f < 0) f += i_numb;

    bool ok;
    if (i_ppTPE != NULL)
    {
        ok = GR_Texture_Draw_Part(i_ppTPE[f], left, top, w, h, x, y, xscale, yscale, 0.0f, col, alpha);
    }
    else
    {
        ok = GR_Texture_Draw_Part(i_tex.arr[f], left, top, w, h, x, y, xscale, yscale, 0.0f, col, alpha);
    }

    if (!ok)
    {
        dbg_csol.Output("Error attempting to draw sprite %s\n", m_name);
    }
}

void CSprite::DrawGeneral(
    int ind, float left, float top, float w, float h,
    float x, float y, float xscale, float yscale, float angle,
    TColor c1, TColor c2, TColor c3, TColor c4, float alpha)
{
    if ((i_numb <= 0) || (m_type != SPRITETYPE_BITMAP))
    {
        return;
    }

    if (g_transRoomExtentsDirty)
    {
        UpdateTransRoomExtents();
    }

    float rad  = (float)YYGML_degtorad((double)angle);
    float c    = cosf(rad);
    float s    = sinf(rad);
    float diag = sqrtf((w * w) + (h * h));

    bool visible = ms_ignoreCull;
    if (!visible)
    {
        float maxScale = fmaxf(xscale, yscale);
        float cy = y - (((s * w * 0.5f) - (c * h * 0.5f)) * maxScale);
        float r  = (diag * maxScale) * 0.5f;
        if ((r >= ((float)g_transRoomExtents.top - cy)) &&
            (r >= (cy - (float)g_transRoomExtents.bottom)))
        {
            float cx = x + (maxScale * ((s * h * 0.5f) + (c * w * 0.5f)));
            if ((r >= ((float)g_transRoomExtents.left - cx)) &&
                (r >= (cx - (float)g_transRoomExtents.right)))
            {
                visible = true;
            }
        }

        if (!visible && g_isZeus && (g_CM.GetActiveCamera() != NULL) && !g_CM.GetActiveCamera()->Is2D())
        {
            visible = true;
        }
    }

    if (!visible)
    {
        return;
    }

    int f = ind % i_numb;
    if (f < 0) f += i_numb;

    float drawRad = (angle * 3.1415927f) / 180.0f;
    bool ok;
    if (i_ppTPE != NULL)
    {
        ok = GR_Texture_Draw_Part_Color(i_ppTPE[f], left, top, w, h, x, y, xscale, yscale, drawRad, c1, c2, c3, c4, alpha);
    }
    else
    {
        ok = GR_Texture_Draw_Part_Color(i_tex.arr[f], left, top, w, h, x, y, xscale, yscale, drawRad, c1, c2, c3, c4, alpha);
    }

    if (!ok)
    {
        dbg_csol.Output("Error attempting to draw sprite %s\n", m_name);
    }
}

float fwrap(float _val, float _div)
{
    if (_div > 0.0f)
    {
        float d = _val / _div;
        return (d - floorf(d)) * _div;
    }
    return _val;
}

void CSprite::DrawTiled(
    int ind, float x, float y, float xscale, float yscale,
    bool htiled, bool vtiled, float left, float top, float right, float bottom,
    TColor col, float alpha)
{
    if (i_numb <= 0)
    {
        return;
    }

    int f = ind % i_numb;
    if (f < 0) f += i_numb;

    if (m_type == SPRITETYPE_SWF)
    {
        DrawSWFTiled(f, x, y, xscale, yscale, htiled, vtiled, left, top, right, bottom, col, alpha);
        return;
    }

    bool ok;
    if (i_ppTPE != NULL)
    {
        ok = GR_Texture_Draw_Tiled(
            i_ppTPE[f], (float)i_xorig, (float)i_yorig, x, y, xscale, yscale,
            htiled, vtiled, left, top, right, bottom, col, alpha);
    }
    else
    {
        ok = GR_Texture_Draw_Tiled(
            i_tex.arr[f], (float)i_xorig, (float)i_yorig, x, y, xscale, yscale,
            htiled, vtiled, left, top, right, bottom, col, alpha);
    }

    if (!ok)
    {
        dbg_csol.Output("Error attempting to draw sprite %s\n", m_name);
    }
}

void CSprite::DrawPos(
    int ind, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4,
    unsigned int col, float alpha)
{
    if ((i_numb <= 0) || (i_ppTPE == NULL))
    {
        return;
    }

    int f = ind % i_numb;
    if (f < 0) f += i_numb;

    if (!GR_Texture_Draw_Pos(i_ppTPE[f], x1, y1, x2, y2, x3, y3, x4, y4, col, alpha))
    {
        dbg_csol.Output("Error attempting to draw sprite %s\n", m_name);
    }
}

// ============================================================================
// SWF Vector Sprite Lifecycle, Texture Setup, Loading, Collision & Rendering
// ============================================================================

void CSprite::ClearSWFData()
{
    if (m_SWF_DictionaryItems != NULL)
    {
        for (int i = 0; i < m_SWF_NumDictionaryItems; ++i)
        {
            SWF_DictionaryItem* pItem = m_SWF_DictionaryItems[i];
            if (pItem != NULL)
            {
                if (pItem->type == eDIType_Bitmap)
                {
                    SWF_Bitmap* pBmp = (SWF_Bitmap*)pItem;
                    GR_Texture_Free(pBmp->texture);
                }
                else if (pItem->type == eDIType_Shape)
                {
                    SWF_Shape* pShape = (SWF_Shape*)pItem;
                    if (pShape->StyleGroups != NULL)
                    {
                        for (unsigned int g = 0; g < pShape->numStyleGroups; ++g)
                        {
                            SWF_StyleGroup& grp = pShape->StyleGroups[g];
                            if (grp.SubShapes != NULL)
                            {
                                for (unsigned int s = 0; s < grp.numSubShapes; ++s)
                                {
                                    SWF_SubShape& sub = grp.SubShapes[s];
                                    if (sub.Points != NULL)        MemoryManager::Free(sub.Points);
                                    if (sub.Lines != NULL)         MemoryManager::Free(sub.Lines);
                                    if (sub.Triangles != NULL)     MemoryManager::Free(sub.Triangles);
                                    if (sub.LinePoints != NULL)    MemoryManager::Free(sub.LinePoints);
                                    if (sub.LineTriangles != NULL) MemoryManager::Free(sub.LineTriangles);
                                    if (sub.AAlines != NULL)       MemoryManager::Free(sub.AAlines);
                                    if (sub.AAvectors != NULL)     MemoryManager::Free(sub.AAvectors);
                                }
                                MemoryManager::Free(grp.SubShapes);
                            }

                            if (grp.FillStyles != NULL)
                            {
                                for (unsigned int f = 0; f < grp.numFillStyles; ++f)
                                {
                                    SWF_FillStyleData* pFill = grp.FillStyles[f];
                                    if (pFill->type == eSWFFillType_Gradient)
                                    {
                                        SWF_GradientFillStyleData* pGrad = (SWF_GradientFillStyleData*)pFill;
                                        if (pGrad->pRecords != NULL)
                                        {
                                            MemoryManager::Free(pGrad->pRecords);
                                        }
                                        GR_Texture_Free(pGrad->texture);
                                    }
                                    MemoryManager::Free(pFill);
                                }
                                MemoryManager::Free(grp.FillStyles);
                            }

                            if (grp.LineStyles != NULL)
                            {
                                MemoryManager::Free(grp.LineStyles);
                            }
                        }
                        MemoryManager::Free(pShape->StyleGroups);
                    }
                }
                MemoryManager::Free(pItem);
            }
        }
        MemoryManager::Free(m_SWF_DictionaryItems);
        m_SWF_DictionaryItems    = NULL;
        m_SWF_NumDictionaryItems = 0;
    }

    if (m_SWF_Timeline != NULL)
    {
        if (m_SWF_Timeline->Frames != NULL)
        {
            for (int f = 0; f < m_SWF_Timeline->numFrames; ++f)
            {
                if (m_SWF_Timeline->Frames[f].Objects != NULL)
                {
                    MemoryManager::Free(m_SWF_Timeline->Frames[f].Objects);
                }
            }
            MemoryManager::Free(m_SWF_Timeline->Frames);
        }
        MemoryManager::Free(m_SWF_Timeline);
        m_SWF_Timeline = NULL;
    }
}

unsigned int CSprite::SampleGradient(SWF_GradientFillStyleData* pGrad, int ratio)
{
    if ((pGrad == NULL) || (pGrad->numRecords <= 0))
    {
        return 0;
    }

    if (ratio < 0)
    {
        ratio = 0;
    }
    else if (ratio > 255)
    {
        ratio = 255;
    }

    SWF_GradientRecord* pRecs = pGrad->pRecords;
    if (ratio < pRecs[0].ratio)
    {
        return pRecs[0].col;
    }

    int n = pGrad->numRecords;
    for (int i = 1; i < n; ++i)
    {
        if (pRecs[i].ratio >= ratio)
        {
            int r0   = pRecs[i - 1].ratio;
            int diff = pRecs[i].ratio - r0;
            int t    = (diff != 0) ? (((ratio - r0) << 8) / diff) : 0;
            int invT = 256 - t;

            unsigned int c0 = pRecs[i - 1].col;
            unsigned int c1 = pRecs[i].col;

            unsigned int r = ((t * (c1 & 0xFFU)) >> 8) + ((invT * (c0 & 0xFFU)) >> 8);
            unsigned int g = ((t * ((c1 >> 8) & 0xFFU)) >> 8) + ((invT * ((c0 >> 8) & 0xFFU)) >> 8);
            unsigned int b = ((t * ((c1 >> 16) & 0xFFU)) >> 8) + ((invT * ((c0 >> 16) & 0xFFU)) >> 8);
            unsigned int a = ((t * ((c1 >> 24) & 0xFFU)) >> 8) + ((invT * ((c0 >> 24) & 0xFFU)) >> 8);

            return (a << 24) | (b << 16) | (g << 8) | r;
        }
    }

    return pRecs[n - 1].col;
}

void CSprite::SetupGradientTexture(SWF_GradientFillStyleData* pGrad)
{
    if (pGrad == NULL)
    {
        return;
    }

    unsigned char* pTexData = NULL;
    int w = 0;
    int h = 0;

    if (pGrad->gradType == eSWFGradType_Linear)
    {
        w = 256;
        h = 1;
        pTexData = (unsigned char*)MemoryManager::Alloc(256 * 4, __FILE__, __LINE__, true);
        uint32* pPixels = (uint32*)pTexData;
        for (int i = 0; i < 256; ++i)
        {
            pPixels[i] = SampleGradient(pGrad, i);
        }
    }
    else if (pGrad->gradType == eSWFGradType_Radial)
    {
        w = 64;
        h = 64;
        pTexData = (unsigned char*)MemoryManager::Alloc(64 * 64 * 4, __FILE__, __LINE__, true);
        uint32* pPixels = (uint32*)pTexData;
        for (int y = 0; y < 64; ++y)
        {
            float dy = (float)(y - 31);
            for (int x = 0; x < 64; ++x)
            {
                float dx = (float)(x - 31);
                float dist = sqrtf(dx * dx + dy * dy);
                pPixels[y * 64 + x] = SampleGradient(pGrad, (int)((dist / 31.0f) * 255.0f));
            }
        }
    }
    else
    {
        return;
    }

    pGrad->texture = GR_Texture_Create_And_Fill(w, h, pTexData, (unsigned int)(w * h * 4));
    if (GR_Texture_Exists(pGrad->texture))
    {
        RTexture* pRT = tex_textures.arr[pGrad->texture];
        if (pRT != NULL)
        {
            pGrad->pTexture = pRT->tex;
        }
    }

    MemoryManager::Free(pTexData);
}

void CSprite::SetupBitmapTexture(
    SWF_Bitmap* pBitmap, int width, int height,
    int imgDataType, int imgDataLength, int imgDataOffset,
    int alphaDataLength,
    unsigned char* pImgData, unsigned char* pColourTable, unsigned char* pAlphaData, unsigned char* pRawImgData,
    unsigned int colTableSize)
{
    // Original parameter mapping verified from DWARF & disassembly:
    // (pBitmap, _bitmaptype, _width, _height, _imagedatalength, _alphadatalength,
    //  _colourtablelength, _pImageData, _pAlphaData, _pColourTableData, _pJPEGtables, _JPEGtablesSize)
    int            _bitmaptype        = width;
    int            _width             = height;
    int            _height            = imgDataType;
    int            _imagedatalength   = imgDataLength;
    int            _alphadatalength   = imgDataOffset;
    (void)alphaDataLength;
    unsigned char* _pImageData        = pImgData;
    unsigned char* _pAlphaData        = pColourTable;
    unsigned char* _pColourTableData  = pAlphaData;
    unsigned char* _pJPEGtables       = pRawImgData;
    unsigned int   _JPEGtablesSize    = colTableSize;

    if (pBitmap == NULL)
    {
        return;
    }

    int outW = 0;
    int outH = 0;
    unsigned char* pPixels = NULL;

    switch (_bitmaptype)
    {
        case 0: // JPEG with optional tables
        {
            if (_pJPEGtables != NULL)
            {
                unsigned char* pCombined = (unsigned char*)MemoryManager::Alloc(
                    (int)(_JPEGtablesSize + (unsigned int)_imagedatalength), __FILE__, __LINE__, true);
                memcpy(pCombined, _pJPEGtables, _JPEGtablesSize);
                memcpy(pCombined + _JPEGtablesSize, _pImageData, (size_t)_imagedatalength);
                pPixels = ReadJPEGFile(pCombined, (int)(_JPEGtablesSize + (unsigned int)_imagedatalength), &outW, &outH, false);
                // Note: original Runner did not free pCombined here
            }
            else
            {
                pPixels = ReadJPEGFile(_pImageData, _imagedatalength, &outW, &outH, false);
            }
            break;
        }
        case 1: // JPEG
        {
            pPixels = ReadJPEGFile(_pImageData, _imagedatalength, &outW, &outH, false);
            break;
        }
        case 2: // JPEG + zlib-compressed alpha plane
        {
            pPixels = ReadJPEGFile(_pImageData, _imagedatalength, &outW, &outH, false);

            CStream alphaStream(_alphadatalength);
            alphaStream.WriteInteger(_alphadatalength);
            alphaStream.Write(_pAlphaData, _alphadatalength);
            alphaStream.Seek(0, 0);

            CStream* pDecomp = alphaStream.ReadCompressedStream();
            int alphaSize = pDecomp->GetSize();
            unsigned char* pAlpha = (unsigned char*)MemoryManager::Alloc(alphaSize, __FILE__, __LINE__, true);
            pDecomp->ReadBuffer(pAlpha, pDecomp->GetSize());
            if (pDecomp != NULL)
            {
                delete pDecomp;
            }

            int numPixels = outW * outH;
            for (int i = 0; i < numPixels; ++i)
            {
                pPixels[4 * i + 3] = pAlpha[i];
            }

            MemoryManager::Free(pAlpha);
            break;
        }
        case 3: // PNG
        {
            pPixels = ReadPNGFile(_pImageData, _imagedatalength, &outW, &outH, false);
            break;
        }
        case 4: // GIF
        {
            pPixels = ReadGIFFile(_pImageData, _imagedatalength, &outW, &outH, false);
            break;
        }
        case 5: // Color-mapped lossless (RGB/RGBA palette)
        case 8:
        {
            pPixels = (unsigned char*)MemoryManager::Alloc(_width * _height * 4, __FILE__, __LINE__, true);
            int srcStride = (_width + 3) & ~3;
            for (int y = 0; y < _height; ++y)
            {
                unsigned char* pSrcRow = _pImageData + y * srcStride;
                uint32*        pDstRow = (uint32*)(pPixels + y * _width * 4);
                for (int x = 0; x < _width; ++x)
                {
                    int idx = pSrcRow[x];
                    pDstRow[x] = ((uint32)_pColourTableData[4 * idx + 3] << 24) |
                                 ((uint32)_pColourTableData[4 * idx + 2] << 16) |
                                 ((uint32)_pColourTableData[4 * idx + 1] << 8)  |
                                 ((uint32)_pColourTableData[4 * idx + 0]);
                }
            }
            outW = _width;
            outH = _height;
            break;
        }
        case 6: // Direct lossless RGBA
        case 7:
        case 9:
        {
            pPixels = (unsigned char*)MemoryManager::Alloc(_imagedatalength, __FILE__, __LINE__, true);
            uint32* pDst = (uint32*)pPixels;
            int count = _imagedatalength / 4;
            for (int i = 0; i < count; ++i)
            {
                pDst[i] = ((uint32)_pImageData[4 * i + 3] << 24) |
                          ((uint32)_pImageData[4 * i + 2] << 16) |
                          ((uint32)_pImageData[4 * i + 1] << 8)  |
                          ((uint32)_pImageData[4 * i + 0]);
            }
            outW = _width;
            outH = _height;
            break;
        }
        default:
            return;
    }

    if (pPixels != NULL)
    {
        pBitmap->texture = GR_Texture_Create_And_Fill(outW, outH, pPixels, (unsigned int)(outW * outH * 4));
        if (GR_Texture_Exists(pBitmap->texture))
        {
            RTexture* pRT = tex_textures.arr[pBitmap->texture];
            if (pRT != NULL)
            {
                pBitmap->pTexture = pRT->tex;
            }
        }
        pBitmap->width  = outW;
        pBitmap->height = outH;
        MemoryManager::Free(pPixels);
    }
}

void CSprite::SetupSWFCollisionMasks(unsigned char** ppMasks, int* pMaskSizes, int numMasks)
{
    if ((ppMasks == NULL) || (pMaskSizes == NULL))
    {
        return;
    }

    FreeMask();

    if (!i_colcheck || (numMasks == 0))
    {
        return;
    }

    MemoryManager::SetLength((void**)&i_colmask.arr, (int)(sizeof(CMask) * numMasks));
    i_colmask.length = numMasks;

    for (int i = 0; i < numMasks; ++i)
    {
        MemoryManager::SetLength((void**)&i_colmask.arr[i].arr, i_w * i_h);
        i_colmask.arr[i].length = i_w * i_h;
    }

    for (int i = 0; i < numMasks; ++i)
    {
        int sz = pMaskSizes[i];
        if (sz > 0)
        {
            unsigned char* pRle = ppMasks[i];
            bool* pDst = i_colmask.arr[i].arr;
            for (int j = 0; j < sz; ++j)
            {
                int runLen = (pRle[j] & 0x7F) + 1;
                int val    = (pRle[j] >> 7);
                memset(pDst, val, (size_t)runLen);
                pDst += runLen;
            }
        }
    }

    i_maskcreated = true;
}

bool CSprite::BuildSWFData(char* pData, int xorig, int yorig)
{
    if (pData == NULL)
    {
        return false;
    }

    unsigned int jpegTablesSize = *(unsigned int*)pData;
    unsigned int version;
    char* pCur;

    if ((int)jpegTablesSize < 0)
    {
        jpegTablesSize &= 0x7FFFFFFFU;
        version = *(unsigned int*)(pData + 4);
        pCur    = pData + 8;
    }
    else
    {
        version = 4;
        pCur    = pData + 4;
    }

    unsigned char* pJpegTables = NULL;
    if (jpegTablesSize != 0)
    {
        pJpegTables = (unsigned char*)pCur;
        pCur += (jpegTablesSize + 3U) & ~3U;
    }

    m_SWF_NumDictionaryItems = *(int*)pCur;
    pCur += 4;

    m_SWF_DictionaryItems = (SWF_DictionaryItem**)MemoryManager::Alloc(
        (int)(sizeof(SWF_DictionaryItem*) * m_SWF_NumDictionaryItems), __FILE__, __LINE__, true);
    memset(m_SWF_DictionaryItems, 0, sizeof(SWF_DictionaryItem*) * m_SWF_NumDictionaryItems);

    for (int i = 0; i < m_SWF_NumDictionaryItems; ++i)
    {
        unsigned int itemType = *(unsigned int*)pCur;
        int itemID = *(int*)(pCur + 4);

        if (itemType == eDIType_Bitmap)
        {
            SWF_Bitmap* pBmp = (SWF_Bitmap*)MemoryManager::Alloc((int)sizeof(SWF_Bitmap), __FILE__, __LINE__, true);
            m_SWF_DictionaryItems[i] = pBmp;

            pBmp->type = eDIType_Bitmap;
            pBmp->ID   = itemID;

            int bmpType = *(int*)(pCur + 8);
            int bmpW    = *(int*)(pCur + 12);
            int bmpH    = *(int*)(pCur + 16);

            if (version < 8)
            {
                pBmp->tpeindex = -1;
                pCur += 20;
            }
            else
            {
                pBmp->tpeindex = *(int*)(pCur + 20);
                pCur += 24;
            }

            pBmp->texture  = -1;
            pBmp->pTexture = NULL;

            if (version <= 7)
            {
                int imgLen = *(int*)pCur;
                int alpLen = *(int*)(pCur + 4);
                int colLen = *(int*)(pCur + 8);

                unsigned char* pPtr    = (unsigned char*)(pCur + 12);
                unsigned char* pImgDat = NULL;
                unsigned char* pAlpDat = NULL;
                unsigned char* pColTab = NULL;

                if (imgLen > 0)
                {
                    pImgDat = pPtr;
                    pPtr += imgLen;
                }
                if (alpLen > 0)
                {
                    pAlpDat = pPtr;
                    pPtr += alpLen;
                }
                if (colLen > 0)
                {
                    pColTab = pPtr;
                }

                pCur += (imgLen + alpLen + colLen + 15) & ~3;

                SetupBitmapTexture(
                    pBmp, bmpType, bmpW, bmpH, imgLen, alpLen, colLen,
                    pImgDat, pAlpDat, pColTab, pJpegTables, jpegTablesSize);
            }
        }
        else if (itemType == eDIType_Shape)
        {
            SWF_Shape* pShape = (SWF_Shape*)MemoryManager::Alloc((int)sizeof(SWF_Shape), __FILE__, __LINE__, true);
            m_SWF_DictionaryItems[i] = pShape;

            pShape->type           = eDIType_Shape;
            pShape->ID             = itemID;
            pShape->minX           = *(float*)(pCur + 8);
            pShape->maxX           = *(float*)(pCur + 12);
            pShape->minY           = *(float*)(pCur + 16);
            pShape->maxY           = *(float*)(pCur + 20);
            pShape->numStyleGroups = *(unsigned int*)(pCur + 24);
            pCur += 28;

            pShape->StyleGroups = (SWF_StyleGroup*)MemoryManager::Alloc(
                (int)(sizeof(SWF_StyleGroup) * pShape->numStyleGroups), __FILE__, __LINE__, true);

            for (unsigned int g = 0; g < pShape->numStyleGroups; ++g)
            {
                SWF_StyleGroup& grp = pShape->StyleGroups[g];
                grp.numFillStyles = *(unsigned int*)pCur;
                grp.numLineStyles = *(unsigned int*)(pCur + 4);
                grp.numSubShapes  = *(unsigned int*)(pCur + 8);
                pCur += 12;

                grp.FillStyles = (grp.numFillStyles != 0)
                    ? (SWF_FillStyleData**)MemoryManager::Alloc((int)(sizeof(SWF_FillStyleData*) * grp.numFillStyles), __FILE__, __LINE__, true)
                    : NULL;

                grp.LineStyles = (grp.numLineStyles != 0)
                    ? (SWF_LineStyleData*)MemoryManager::Alloc((int)(sizeof(SWF_LineStyleData) * grp.numLineStyles), __FILE__, __LINE__, true)
                    : NULL;

                grp.SubShapes = (grp.numSubShapes != 0)
                    ? (SWF_SubShape*)MemoryManager::Alloc((int)(sizeof(SWF_SubShape) * grp.numSubShapes), __FILE__, __LINE__, true)
                    : NULL;

                // Read fill styles
                for (unsigned int f = 0; f < grp.numFillStyles; ++f)
                {
                    unsigned int fillType = *(unsigned int*)pCur;
                    SWF_FillStyleData* pFill = NULL;

                    if (fillType == eSWFFillType_Solid)
                    {
                        SWF_SolidFillStyleData* pSolid = (SWF_SolidFillStyleData*)MemoryManager::Alloc(
                            (int)sizeof(SWF_SolidFillStyleData), __FILE__, __LINE__, true);
                        uint8* c = (uint8*)(pCur + 4);
                        pSolid->col = ((uint32)c[0]) | ((uint32)c[1] << 8) | ((uint32)c[2] << 16) | ((uint32)c[3] << 24);
                        pCur += 8;
                        pFill = pSolid;
                    }
                    else if (fillType == eSWFFillType_Gradient)
                    {
                        SWF_GradientFillStyleData* pGrad = (SWF_GradientFillStyleData*)MemoryManager::Alloc(
                            (int)sizeof(SWF_GradientFillStyleData), __FILE__, __LINE__, true);
                        pGrad->gradType = *(int*)(pCur + 4);
                        if (version < 8)
                        {
                            pGrad->tpeindex = -1;
                            pCur += 8;
                        }
                        else
                        {
                            pGrad->tpeindex = *(int*)(pCur + 8);
                            pCur += 12;
                        }

                        float* m = (float*)pCur;
                        pGrad->transMat.Unit();
                        pGrad->transMat._11 = m[0];
                        pGrad->transMat._21 = m[1];
                        pGrad->transMat._41 = m[2];
                        pGrad->transMat._12 = m[3];
                        pGrad->transMat._22 = m[4];
                        pGrad->transMat._42 = m[5];

                        pGrad->numRecords = *(int*)(pCur + 36);
                        pCur += 40;

                        pGrad->pRecords = (SWF_GradientRecord*)MemoryManager::Alloc(
                            (int)(sizeof(SWF_GradientRecord) * pGrad->numRecords), __FILE__, __LINE__, true);
                        for (int r = 0; r < pGrad->numRecords; ++r)
                        {
                            pGrad->pRecords[r].ratio = *(int*)pCur;
                            uint8* c = (uint8*)(pCur + 4);
                            pGrad->pRecords[r].col = ((uint32)c[0]) | ((uint32)c[1] << 8) | ((uint32)c[2] << 16) | ((uint32)c[3] << 24);
                            pCur += 8;
                        }

                        pGrad->texture  = -1;
                        pGrad->pTexture = NULL;
                        SetupGradientTexture(pGrad);
                        pFill = pGrad;
                    }
                    else if (fillType == eSWFFillType_Bitmap)
                    {
                        SWF_BitmapFillStyleData* pBmpFill = (SWF_BitmapFillStyleData*)MemoryManager::Alloc(
                            (int)sizeof(SWF_BitmapFillStyleData), __FILE__, __LINE__, true);
                        pBmpFill->bitmapFillType = *(int*)(pCur + 4);
                        pBmpFill->charID         = *(int*)(pCur + 8);
                        pBmpFill->charIndex      = -1;

                        for (int idx = 0; idx < i; ++idx)
                        {
                            if (m_SWF_DictionaryItems[idx]->ID == pBmpFill->charID)
                            {
                                pBmpFill->charIndex = idx;
                                break;
                            }
                        }

                        float* m = (float*)(pCur + 12);
                        pBmpFill->transMat.Unit();
                        pBmpFill->transMat._11 = m[0];
                        pBmpFill->transMat._21 = m[1];
                        pBmpFill->transMat._41 = m[2];
                        pBmpFill->transMat._12 = m[3];
                        pBmpFill->transMat._22 = m[4];
                        pBmpFill->transMat._42 = m[5];
                        pCur += 48;
                        pFill = pBmpFill;
                    }
                    else
                    {
                        pCur += 4;
                    }

                    if (pFill != NULL)
                    {
                        pFill->type = fillType;
                    }
                    grp.FillStyles[f] = pFill;
                }

                // Read line styles
                for (unsigned int l = 0; l < grp.numLineStyles; ++l)
                {
                    uint8* c = (uint8*)pCur;
                    grp.LineStyles[l].col = ((uint32)c[0]) | ((uint32)c[1] << 8) | ((uint32)c[2] << 16) | ((uint32)c[3] << 24);
                    pCur += 4;
                }

                // Read subshapes
                for (unsigned int s = 0; s < grp.numSubShapes; ++s)
                {
                    SWF_SubShape& sub = grp.SubShapes[s];
                    sub.FillStyle0       = *(int*)(pCur + 0);
                    sub.FillStyle1       = *(int*)(pCur + 4);
                    sub.LineStyle        = *(int*)(pCur + 8);
                    sub.numPoints        = *(unsigned int*)(pCur + 12);
                    sub.numLines         = *(unsigned int*)(pCur + 16);
                    sub.numTriangles     = *(unsigned int*)(pCur + 20);
                    sub.numLinePoints    = *(unsigned int*)(pCur + 24);
                    sub.numLineTriangles = *(unsigned int*)(pCur + 28);

                    if (version <= 4)
                    {
                        sub.numAAlines       = 0;
                        sub.numAAvectors     = 0;
                        sub.numLineAAlines   = 0;
                        sub.numLineAAvectors = 0;
                        pCur += 32;
                    }
                    else if (version < 6)
                    {
                        sub.numAAlines       = *(unsigned int*)(pCur + 32);
                        sub.numAAvectors     = *(unsigned int*)(pCur + 36);
                        sub.numLineAAlines   = 0;
                        sub.numLineAAvectors = 0;
                        pCur += 40;
                    }
                    else
                    {
                        sub.numAAlines       = *(unsigned int*)(pCur + 32);
                        sub.numAAvectors     = *(unsigned int*)(pCur + 36);
                        sub.numLineAAlines   = *(unsigned int*)(pCur + 40);
                        sub.numLineAAvectors = *(unsigned int*)(pCur + 44);
                        pCur += 48;
                    }

                    sub.Points        = (sub.numPoints != 0)        ? (float*)MemoryManager::Alloc((int)(sub.numPoints * 8), __FILE__, __LINE__, true)                : NULL;
                    sub.Lines         = (sub.numLines != 0)         ? (unsigned short*)MemoryManager::Alloc((int)(sub.numLines * 4), __FILE__, __LINE__, true)        : NULL;
                    sub.Triangles     = (sub.numTriangles != 0)     ? (unsigned short*)MemoryManager::Alloc((int)(sub.numTriangles * 6), __FILE__, __LINE__, true)    : NULL;
                    sub.LinePoints    = (sub.numLinePoints != 0)    ? (float*)MemoryManager::Alloc((int)(sub.numLinePoints * 8), __FILE__, __LINE__, true)            : NULL;
                    sub.LineTriangles = (sub.numLineTriangles != 0) ? (unsigned short*)MemoryManager::Alloc((int)(sub.numLineTriangles * 6), __FILE__, __LINE__, true): NULL;
                    sub.AAlines       = (sub.numAAlines != 0)       ? (unsigned short*)MemoryManager::Alloc((int)(sub.numAAlines * 4), __FILE__, __LINE__, true)      : NULL;
                    sub.AAvectors     = (sub.numAAvectors != 0)     ? (float*)MemoryManager::Alloc((int)(sub.numAAvectors * 8), __FILE__, __LINE__, true)             : NULL;
                    sub.LineAAlines   = (sub.numLineAAlines != 0)   ? (unsigned short*)MemoryManager::Alloc((int)(sub.numLineAAlines * 4), __FILE__, __LINE__, true)  : NULL;
                    sub.LineAAvectors = (sub.numLineAAvectors != 0) ? (float*)MemoryManager::Alloc((int)(sub.numLineAAvectors * 8), __FILE__, __LINE__, true)         : NULL;

                    if (sub.numPoints != 0)
                    {
                        float* src = (float*)pCur;
                        for (unsigned int k = 0; k < sub.numPoints * 2; ++k)
                        {
                            sub.Points[k] = src[k];
                        }
                        pCur += sub.numPoints * 8;
                    }
                    if (sub.numLines != 0)
                    {
                        uint32* src = (uint32*)pCur;
                        for (unsigned int k = 0; k < sub.numLines * 2; ++k)
                        {
                            sub.Lines[k] = (unsigned short)src[k];
                        }
                        pCur += sub.numLines * 8;
                    }
                    if (sub.numTriangles != 0)
                    {
                        uint32* src = (uint32*)pCur;
                        for (unsigned int k = 0; k < sub.numTriangles * 3; ++k)
                        {
                            sub.Triangles[k] = (unsigned short)src[k];
                        }
                        pCur += sub.numTriangles * 12;
                    }
                    if (sub.numLinePoints != 0)
                    {
                        float* src = (float*)pCur;
                        for (unsigned int k = 0; k < sub.numLinePoints * 2; ++k)
                        {
                            sub.LinePoints[k] = src[k];
                        }
                        pCur += sub.numLinePoints * 8;
                    }
                    if (sub.numLineTriangles != 0)
                    {
                        uint32* src = (uint32*)pCur;
                        for (unsigned int k = 0; k < sub.numLineTriangles * 3; ++k)
                        {
                            sub.LineTriangles[k] = (unsigned short)src[k];
                        }
                        pCur += sub.numLineTriangles * 12;
                    }
                    if (sub.numAAlines != 0)
                    {
                        uint32* src = (uint32*)pCur;
                        for (unsigned int k = 0; k < sub.numAAlines * 2; ++k)
                        {
                            sub.AAlines[k] = (unsigned short)src[k];
                        }
                        pCur += sub.numAAlines * 8;
                    }
                    if (sub.numAAvectors != 0)
                    {
                        float* src = (float*)pCur;
                        for (unsigned int k = 0; k < sub.numAAvectors * 2; ++k)
                        {
                            sub.AAvectors[k] = src[k];
                        }
                        pCur += sub.numAAvectors * 8;
                    }
                    if (sub.numLineAAlines != 0)
                    {
                        uint32* src = (uint32*)pCur;
                        for (unsigned int k = 0; k < sub.numLineAAlines * 2; ++k)
                        {
                            sub.LineAAlines[k] = (unsigned short)src[k];
                        }
                        pCur += sub.numLineAAlines * 8;
                    }
                    if (sub.numLineAAvectors != 0)
                    {
                        float* src = (float*)pCur;
                        for (unsigned int k = 0; k < sub.numLineAAvectors * 2; ++k)
                        {
                            sub.LineAAvectors[k] = src[k];
                        }
                        pCur += sub.numLineAAvectors * 8;
                    }
                }
            }
        }
        else
        {
            pCur += 8;
            m_SWF_DictionaryItems[i] = (SWF_DictionaryItem*)MemoryManager::Alloc(
                (int)sizeof(SWF_DictionaryItem), __FILE__, __LINE__, true);
        }
    }

    // Parse SWF Timeline
    m_SWF_Timeline = (SWF_Timeline*)MemoryManager::Alloc((int)sizeof(SWF_Timeline), __FILE__, __LINE__, true);
    m_SWF_Timeline->FrameRate = *(int*)(pCur + 0);
    m_SWF_Timeline->numFrames = *(int*)(pCur + 4);
    m_SWF_Timeline->minX      = *(float*)(pCur + 8)  * g_SWF_twipscale;
    m_SWF_Timeline->maxX      = *(float*)(pCur + 12) * g_SWF_twipscale;
    m_SWF_Timeline->minY      = *(float*)(pCur + 16) * g_SWF_twipscale;
    m_SWF_Timeline->maxY      = *(float*)(pCur + 20) * g_SWF_twipscale;

    int numCollisionMasks = *(int*)(pCur + 24);
    int maskW             = *(int*)(pCur + 28);
    int maskH             = *(int*)(pCur + 32);
    pCur += 36;

    if (m_SWF_Timeline->numFrames > 0)
    {
        m_SWF_Timeline->Frames = (SWF_TimelineFrame*)MemoryManager::Alloc(
            (int)(sizeof(SWF_TimelineFrame) * m_SWF_Timeline->numFrames), __FILE__, __LINE__, true);

        for (int f = 0; f < m_SWF_Timeline->numFrames; ++f)
        {
            SWF_TimelineFrame& frame = m_SWF_Timeline->Frames[f];
            frame.numObjects = *(int*)(pCur + 0);
            frame.minX       = *(float*)(pCur + 4)  * g_SWF_twipscale;
            frame.maxX       = *(float*)(pCur + 8)  * g_SWF_twipscale;
            frame.minY       = *(float*)(pCur + 12) * g_SWF_twipscale;
            frame.maxY       = *(float*)(pCur + 16) * g_SWF_twipscale;
            pCur += 20;

            if (frame.numObjects > 0)
            {
                frame.Objects = (SWF_TimelineObject*)MemoryManager::Alloc(
                    (int)(sizeof(SWF_TimelineObject) * frame.numObjects), __FILE__, __LINE__, true);

                for (int o = 0; o < frame.numObjects; ++o)
                {
                    SWF_TimelineObject& obj = frame.Objects[o];
                    int*   pI = (int*)pCur;
                    float* pF = (float*)pCur;

                    obj.ID        = pI[0];
                    obj.index     = pI[1];
                    obj.depth     = pI[2];
                    obj.clipDepth = pI[3];

                    for (int k = 0; k < 4; ++k)
                    {
                        obj.colTransMul[k]          = pI[4 + k];
                        obj.colTransAdd[k]          = pI[8 + k];
                        obj.colTransAddZeroAlpha[k] = pI[8 + k];
                    }
                    // Preserves exact original Runner behavior: zeroes index [0]
                    obj.colTransAddZeroAlpha[0] = 0;

                    obj.minX = pF[12] * g_SWF_twipscale;
                    obj.maxX = pF[13] * g_SWF_twipscale;
                    obj.minY = pF[14] * g_SWF_twipscale;
                    obj.maxY = pF[15] * g_SWF_twipscale;

                    obj.transMat.Unit();
                    obj.transMat._11 = pF[16];
                    obj.transMat._21 = pF[17];
                    obj.transMat._41 = pF[18];
                    obj.transMat._12 = pF[19];
                    obj.transMat._22 = pF[20];
                    obj.transMat._42 = pF[21];

                    pCur += 100; // 25 dwords (16 header/color/bounds + 9 matrix floats)
                }
            }
            else
            {
                frame.Objects = NULL;
            }
        }
    }
    else
    {
        m_SWF_Timeline->Frames = NULL;
    }

    if (numCollisionMasks != 0)
    {
        int* pMaskSizes = (int*)MemoryManager::Alloc((int)(sizeof(int) * numCollisionMasks), __FILE__, __LINE__, true);
        unsigned char** ppMasks = (unsigned char**)MemoryManager::Alloc(
            (int)(sizeof(unsigned char*) * numCollisionMasks), __FILE__, __LINE__, true);

        for (int m = 0; m < numCollisionMasks; ++m)
        {
            int sz = *(int*)pCur;
            pMaskSizes[m] = sz;
            ppMasks[m]    = (unsigned char*)(pCur + 4);
            pCur += (sz + 7) & ~3;
        }

        i_w = maskW;
        i_h = maskH;
        if (!m_LoadedFromChunk)
        {
            i_colcheck = true;
        }

        SetupSWFCollisionMasks(ppMasks, pMaskSizes, numCollisionMasks);
        MemoryManager::Free(ppMasks);
        MemoryManager::Free(pMaskSizes);

        if (!m_LoadedFromChunk)
        {
            i_bboxmode = 0;
            i_preload  = true;
        }
    }
    else
    {
        i_w = (int)m_SWF_Timeline->maxX;
        i_h = (int)m_SWF_Timeline->maxY;
        if (!m_LoadedFromChunk)
        {
            i_colcheck = false;
            i_bboxmode = 0;
            i_preload  = true;
        }
    }

    if (!m_LoadedFromChunk || i_colcheck)
    {
        i_bbox.left   = (int32)m_SWF_Timeline->minX;
        i_bbox.top    = (int32)m_SWF_Timeline->minY;
        i_bbox.right  = (int32)m_SWF_Timeline->maxX;
        i_bbox.bottom = (int32)m_SWF_Timeline->maxY;
        i_xorig       = xorig;
        i_yorig       = yorig;
    }

    i_numb   = m_SWF_Timeline->numFrames;
    i_transp = true;

    float d1 = sqrtf((float)((i_yorig - i_bbox.top) * (i_yorig - i_bbox.top)) +
                     (float)((i_xorig - i_bbox.left) * (i_xorig - i_bbox.left)));
    float d2 = sqrtf((float)((i_yorig - i_bbox.top) * (i_yorig - i_bbox.top)) +
                     (float)((i_bbox.right - i_xorig) * (i_bbox.right - i_xorig)));
    float d3 = sqrtf((float)((i_bbox.bottom - i_yorig) * (i_bbox.bottom - i_yorig)) +
                     (float)((i_xorig - i_bbox.left) * (i_xorig - i_bbox.left)));
    float d4 = sqrtf((float)((i_bbox.bottom - i_yorig) * (i_bbox.bottom - i_yorig)) +
                     (float)((i_bbox.right - i_xorig) * (i_bbox.right - i_xorig)));

    i_cullRadius = (int)fmaxf(d1, fmaxf(d2, fmaxf(d3, d4)));
    return true;
}

bool CSprite::LoadFromYYSFile(String fname, int xorig, int yorig)
{
    int fileSize = 0;
    char* pBuf = NULL;

    if (LoadSave::SaveFileExists(fname))
    {
        pBuf = LoadSave::ReadSaveFile(fname, &fileSize);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        pBuf = LoadSave::ReadBundleFile(fname, &fileSize);
    }
    else
    {
        MemoryManager::Free(NULL);
        return false;
    }

    bool ok = false;
    if (pBuf != NULL)
    {
        ok = BuildSWFData(pBuf, xorig, yorig);
        if (ok)
        {
            m_type = SPRITETYPE_SWF;
        }
    }

    MemoryManager::Free(pBuf);
    return ok;
}

bool CSprite::Collision(int ind, float x, float y, float xscale, float yscale, float angle, float xp, float yp)
{
    // Original DWARF parameter order: (char_id, x, y, angle, xscale, yscale, tx, ty)
    int   char_id = ind;
    float rotAng  = xscale;
    float sx      = yscale;
    float sy      = angle;
    float tx      = xp;
    float ty      = yp;

    yyMatrix posMat;
    posMat.SetTranslation(x, y, 0.0f);

    yyMatrix rotMat;
    yyMatrix::SetZRotation(&rotMat, rotAng);

    yyMatrix origMat;
    origMat.SetTranslation(-0.0f / g_SWF_twipscale, -0.0f / g_SWF_twipscale, 0.0f);

    yyMatrix scaleMat;
    scaleMat.SetScale(sx * g_SWF_twipscale, sy * g_SWF_twipscale, 1.0f);

    yyMatrix temp1, temp2, combinedMat;
    yyMatrix::Multiply(&temp1, &origMat, &scaleMat);
    yyMatrix::Multiply(&temp2, &temp1, &rotMat);
    yyMatrix::Multiply(&combinedMat, &temp2, &posMat);

    SWF_DictionaryItem** ppItem = m_SWF_DictionaryItems;
    SWF_DictionaryItem* pItem;
    do
    {
        pItem = *ppItem++;
    }
    while (pItem->ID != char_id);

    if (pItem->type != eDIType_Shape)
    {
        return false;
    }

    SWF_Shape* pShape = (SWF_Shape*)pItem;
    for (unsigned int g = 0; g < pShape->numStyleGroups; ++g)
    {
        SWF_StyleGroup& grp = pShape->StyleGroups[g];
        for (unsigned int s = 0; s < grp.numSubShapes; ++s)
        {
            SWF_SubShape& sub = grp.SubShapes[s];
            if ((sub.FillStyle1 < 0) || (sub.numTriangles == 0))
            {
                continue;
            }

            unsigned int numPts = sub.numPoints;
            if (numPts > 65536)
            {
                numPts = 65536;
            }

            for (unsigned int p = 0; p < numPts; ++p)
            {
                float px = sub.Points[2 * p];
                float py = sub.Points[2 * p + 1];
                g_SWFvertbuff[2 * p]     = (px * combinedMat.m[0]) + (py * combinedMat.m[4]) + combinedMat.m[12];
                g_SWFvertbuff[2 * p + 1] = (px * combinedMat.m[1]) + (py * combinedMat.m[5]) + combinedMat.m[13];
            }

            unsigned short* pTri = sub.Triangles;
            for (unsigned int t = 0; t < sub.numTriangles; ++t)
            {
                unsigned short i0 = pTri[0];
                unsigned short i1 = pTri[1];
                unsigned short i2 = pTri[2];
                if (Point_In_Triangle(
                        tx, ty,
                        g_SWFvertbuff[2 * i0], g_SWFvertbuff[2 * i0 + 1],
                        g_SWFvertbuff[2 * i1], g_SWFvertbuff[2 * i1 + 1],
                        g_SWFvertbuff[2 * i2], g_SWFvertbuff[2 * i2 + 1]))
                {
                    return true;
                }
                pTri += 3;
            }
        }
    }

    return false;
}

void CSprite::DrawSWFTiled(
    int ind, float x, float y, float xscale, float yscale,
    bool htiled, bool vtiled, float left, float top, float right, float bottom,
    TColor col, float alpha)
{
    // Original DWARF parameter names: (ind, x, y, xscale, yscale, htiled, vtiled, xr, yr, wr, hr, color, alpha)
    float xr = left;
    float yr = top;
    float wr = right;
    float hr = bottom;

    if ((xscale == 0.0f) || (yscale == 0.0f))
    {
        return;
    }

    float tileW = (float)fabs((double)xscale) * (float)i_w;
    float tileH = (float)fabs((double)yscale) * (float)i_h;

    float xo = (float)i_xorig * xscale;
    float yo = (float)i_yorig * yscale;
    if (xo < 0.0f) xo += tileW;
    if (yo < 0.0f) yo += tileH;

    float baseX = htiled ? xr : 0.0f;
    float baseY = vtiled ? yr : 0.0f;

    float offX = fwrap((x - baseX) - xo, tileW);
    float offY = fwrap((y - baseY) - yo, tileH);

    if (offX > 0.0f) offX -= tileW;
    if (offY > 0.0f) offY -= tileH;

    int countX = htiled ? ((int)ceilf(wr / tileW) + 1) : 1;
    int countY = vtiled ? ((int)ceilf(hr / tileH) + 1) : 1;

    float startX = baseX + xo + offX;
    float startY = baseY + yo + offY;

    for (int iy = 0; iy < countY; ++iy)
    {
        for (int ix = 0; ix < countX; ++ix)
        {
            DrawSWF(
                ind, (float)i_xorig, (float)i_yorig,
                startX + ((float)ix * tileW),
                startY + ((float)iy * tileH),
                xscale, yscale, 0.0f, col, alpha);
        }
    }
}

void CSprite::DrawSWF(
    int ind, float x, float y, float xscale, float yscale,
    float angle, float xoff, float yoff, TColor col, float alpha)
{
    // Original DWARF parameter order: (ind, xorig, yorig, x, y, xscale, yscale, angle, color, alpha)
    float xorig = x;
    float yorig = y;
    float posX  = xscale;
    float posY  = yscale;
    float sx    = angle;
    float sy    = xoff;
    float ang   = yoff;

    if ((m_SWF_DictionaryItems == NULL) || (m_SWF_Timeline == NULL))
    {
        return;
    }

    uint32 oldWrapU             = g_States.GetSamplerState(0, eSamplerState_AddressU);
    uint32 oldWrapV             = g_States.GetSamplerState(0, eSamplerState_AddressV);
    uint32 oldStencilRef        = g_States.GetRenderState(eRenderState_StencilRef);
    uint32 oldStencilEnable     = g_States.GetRenderState(eRenderState_StencilEnable);
    uint32 oldStencilFunc       = g_States.GetRenderState(eRenderState_StencilFunc);
    uint32 oldStencilPass       = g_States.GetRenderState(eRenderState_StencilPass);
    uint32 oldColourWriteEnable = g_States.GetRenderState(eRenderState_ColourWriteEnable);
    uint32 oldZWriteEnable      = g_States.GetRenderState(eRenderState_ZWriteEnable);

    int f = ind % m_SWF_Timeline->numFrames;
    if (f < 0) f += m_SWF_Timeline->numFrames;

    int aInt = (int)(alpha * 255.0f);
    unsigned int aByte;
    if (aInt > 255)      aByte = 0xFF000000U;
    else if (aInt < 0)   aByte = 0U;
    else                 aByte = (unsigned int)aInt << 24;

    TColor mulCol      = (col & 0x00FFFFFFU) | aByte;
    TColor transMulCol = (col & 0x00FFFFFFU);

    unsigned int colvals[4];
    colvals[0] = (mulCol) & 0xFFU;
    colvals[1] = (mulCol >> 8) & 0xFFU;
    colvals[2] = (mulCol >> 16) & 0xFFU;
    colvals[3] = (mulCol >> 24) & 0xFFU;

    unsigned int transcolvals[4];
    transcolvals[0] = (transMulCol) & 0xFFU;
    transcolvals[1] = (transMulCol >> 8) & 0xFFU;
    transcolvals[2] = (transMulCol >> 16) & 0xFFU;
    transcolvals[3] = 0;

    yyMatrix posMat;
    posMat.SetTranslation(posX, posY, 0.0f);

    yyMatrix rotMat;
    yyMatrix::SetZRotation(&rotMat, ang);

    yyMatrix origMat;
    origMat.SetTranslation(-xorig / g_SWF_twipscale, -yorig / g_SWF_twipscale, 0.0f);

    yyMatrix scaleMat;
    scaleMat.SetScale(sx * g_SWF_twipscale, sy * g_SWF_twipscale, 1.0f);

    yyMatrix tempMat1, tempMat2, postMat;
    yyMatrix::Multiply(&tempMat1, &origMat, &scaleMat);
    yyMatrix::Multiply(&tempMat2, &tempMat1, &rotMat);
    yyMatrix::Multiply(&postMat, &tempMat2, &posMat);

    yyMatrix gradTransMat;
    gradTransMat.Unit();
    gradTransMat._11 = 1.0f / 32768.0f;
    gradTransMat._22 = 1.0f / 32768.0f;
    gradTransMat._41 = 0.5f;
    gradTransMat._42 = 0.5f;

    SWF_TimelineFrame& frame = m_SWF_Timeline->Frames[f];
    int numObjects = frame.numObjects;

    if (numObjects > 0)
    {
        SWF_TimelineObject** activeMasks = (SWF_TimelineObject**)alloca(sizeof(SWF_TimelineObject*) * (size_t)numObjects);
        int numActiveMasks = 0;

        for (int o = 0; o < numObjects; ++o)
        {
            SWF_TimelineObject* pObj = &frame.Objects[o];

            // Pop any active clipping masks whose clipDepth has been passed
            for (int m = 0; m < numActiveMasks; )
            {
                if (activeMasks[m]->clipDepth < pObj->depth)
                {
                    g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpAlways);
                    g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Decr);
                    g_States.SetRenderState(eRenderState_ColourWriteEnable, eColourWriteEnableFlags_None);
                    g_States.SetRenderState(eRenderState_ZWriteEnable, 0);

                    DrawSWFObject(activeMasks[m], &postMat, &gradTransMat, &mulCol, colvals, &transMulCol, transcolvals, false);

                    --numActiveMasks;
                    g_States.SetRenderState(eRenderState_StencilRef, (uint32)numActiveMasks);
                    g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpEqual);
                    g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Keep);
                    g_States.SetRenderState(eRenderState_ColourWriteEnable, oldColourWriteEnable);
                    g_States.SetRenderState(eRenderState_ZWriteEnable, oldZWriteEnable);

                    for (int k = m; k < numActiveMasks; ++k)
                    {
                        activeMasks[k] = activeMasks[k + 1];
                    }
                }
                else
                {
                    ++m;
                }
            }

            bool doAA = true;
            if (pObj->clipDepth > 0)
            {
                activeMasks[numActiveMasks++] = pObj;

                g_States.SetRenderState(eRenderState_StencilEnable, 1);
                g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpAlways);
                g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Incr);
                g_States.SetRenderState(eRenderState_ColourWriteEnable, eColourWriteEnableFlags_None);
                g_States.SetRenderState(eRenderState_ZWriteEnable, 0);
                doAA = false;
            }

            if (numActiveMasks == 0)
            {
                g_States.SetRenderState(eRenderState_StencilEnable, 0);
                doAA = true;
            }

            DrawSWFObject(pObj, &postMat, &gradTransMat, &mulCol, colvals, &transMulCol, transcolvals, doAA && g_SWF_AA);

            if (pObj->clipDepth > 0)
            {
                g_States.SetRenderState(eRenderState_StencilRef, (uint32)numActiveMasks);
                g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpEqual);
                g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Keep);
                g_States.SetRenderState(eRenderState_ColourWriteEnable, oldColourWriteEnable);
                g_States.SetRenderState(eRenderState_ZWriteEnable, oldZWriteEnable);
            }
        }

        // Clean up any remaining active stencil masks
        if (numActiveMasks > 0)
        {
            g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpAlways);
            g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Decr);
            g_States.SetRenderState(eRenderState_ColourWriteEnable, eColourWriteEnableFlags_None);
            g_States.SetRenderState(eRenderState_ZWriteEnable, 0);

            for (int m = 0; m < numActiveMasks; ++m)
            {
                DrawSWFObject(activeMasks[m], &postMat, &gradTransMat, &mulCol, colvals, &transMulCol, transcolvals, false);
            }
        }
    }

    g_States.SetSamplerState(0, eSamplerState_AddressU, oldWrapU);
    g_States.SetSamplerState(0, eSamplerState_AddressV, oldWrapV);
    g_States.SetRenderState(eRenderState_StencilRef, oldStencilRef);
    g_States.SetRenderState(eRenderState_StencilEnable, oldStencilEnable);
    g_States.SetRenderState(eRenderState_StencilFunc, oldStencilFunc);
    g_States.SetRenderState(eRenderState_StencilPass, oldStencilPass);
    g_States.SetRenderState(eRenderState_ColourWriteEnable, oldColourWriteEnable);
    g_States.SetRenderState(eRenderState_ZWriteEnable, oldZWriteEnable);
}

static float ComputeSWFAAScale(yyMatrix* _pCombinedMat)
{
    yyMatrix worldMat, viewMat, projMat, wvMat, wvpMat, m;
    Graphics::GetMatrix(eM_World, worldMat.m);
    Graphics::GetMatrix(eM_View, viewMat.m);
    Graphics::GetMatrix(eM_Projection, projMat.m);

    yyMatrix::Multiply(&wvMat, &worldMat, &viewMat);
    yyMatrix::Multiply(&wvpMat, &wvMat, &projMat);
    yyMatrix::Multiply(&m, _pCombinedMat, &wvpMat);

    float w0 = (m.m[11] * GR_Depth) + m.m[15];
    float x0 = (((m.m[8] * GR_Depth) + m.m[12]) / w0) * (float)g_ViewPortW;
    float y0 = (((m.m[9] * GR_Depth) + m.m[13]) / w0) * (float)g_ViewPortH;

    float wx = m.m[3] + (m.m[11] * GR_Depth) + m.m[15];
    float ux = (m.m[0] + (m.m[8] * GR_Depth) + m.m[12]) / wx;
    float uy = (m.m[1] + (m.m[9] * GR_Depth) + m.m[13]) / wx;

    float wy = m.m[7] + (m.m[11] * GR_Depth) + m.m[15];
    float vx = (((m.m[4] + (m.m[8] * GR_Depth) + m.m[12]) / wy) * (float)g_ViewPortW) - x0;
    float vy = (((m.m[5] + (m.m[9] * GR_Depth) + m.m[13]) / wy) * (float)g_ViewPortH) - y0;

    float dx1 = (ux * (float)g_ViewPortW) - x0;
    float dy1 = (uy * (float)g_ViewPortH) - y0;
    float len1Sq = (dx1 * dx1) + (dy1 * dy1);
    float len1 = (len1Sq > 0.0f) ? sqrtf(len1Sq) : len1Sq;
    float maxL = fmaxf(len1, 0.0f);

    float len2Sq = (vx * vx) + (vy * vy);
    float len2 = (len2Sq > 0.0f) ? sqrtf(len2Sq) : len2Sq;

    float halfMax = fmaxf(len2, maxL) * 0.5f;
    float invScale = (halfMax > 0.0f) ? (1.0f / halfMax) : 1.0f;
    return invScale * g_AA_extrascale;
}

int CSprite::DrawSWFObject(
    SWF_TimelineObject* pObject, yyMatrix* pSpriteMat, yyMatrix* pGradTransMat,
    TColor* pCol, unsigned int* pColVals, TColor* pTransCol, unsigned int* pTransColVals, bool _aa)
{
    (void)pCol;
    (void)pTransCol;

    yyMatrix objMat = pObject->transMat;
    yyMatrix combinedMat;
    yyMatrix::Multiply(&combinedMat, &objMat, pSpriteMat);

    float aascale = _aa ? ComputeSWFAAScale(&combinedMat) : 1.0f;

    int colmul[4];
    int coladd[4];
    int transcoladd[4];
    for (int i = 0; i < 4; ++i)
    {
        colmul[i]      = pObject->colTransMul[i];
        coladd[i]      = pObject->colTransAdd[i];
        transcoladd[i] = pObject->colTransAddZeroAlpha[i];
    }

    bool     useTextureWithSolidFill = false;
    Texture* pBlankTex               = NULL;
    float    blankTexU               = 0.0f;
    float    blankTexV               = 0.0f;

    if ((i_ppTPE != NULL) && (i_ppTPE[0] != NULL) && GR_Texture_Exists(i_ppTPE[0]->tp))
    {
        YYTPageEntry* pTPE = i_ppTPE[0];
        useTextureWithSolidFill = (g_ActiveUserShader != NULL);
        pBlankTex = (Texture*)tex_textures.arr[pTPE->tp]->tex;
        blankTexU = (float)pTPE->x / (float)pBlankTex->width;
        blankTexV = (float)pTPE->y / (float)pBlankTex->height;
    }

    if (pObject->ID != 0)
    {
        DrawDictionaryItem(
            m_SWF_DictionaryItems[pObject->index],
            combinedMat, aascale, _aa, useTextureWithSolidFill,
            pGradTransMat, pColVals, pTransColVals,
            colmul, coladd, transcoladd,
            pBlankTex, blankTexU, blankTexV);
    }

    return 0;
}

void CSprite::DrawShape(
    int char_id, int depth, int clipdepth,
    float x, float y, float xscale, float yscale, float angle,
    TColor colormul, TColor coloradd, float alpha)
{
    if ((m_SWF_DictionaryItems == NULL) || (m_SWF_Timeline == NULL))
    {
        return;
    }

    if (char_id == -2)
    {
        if (g_numActiveMaskObjects > 0)
        {
            g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpAlways);
            g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Decr);
            g_States.SetRenderState(eRenderState_ColourWriteEnable, eColourWriteEnableFlags_None);
            g_States.SetRenderState(eRenderState_ZWriteEnable, 0);

            for (int m = 0; m < g_numActiveMaskObjects; ++m)
            {
                MaskObject& mo = gp_ActiveMaskObjects[m];
                SWF_DictionaryItem* pItem = NULL;
                for (int i = 0; i < m_SWF_NumDictionaryItems; ++i)
                {
                    if (m_SWF_DictionaryItems[i]->ID == mo.char_id)
                    {
                        pItem = m_SWF_DictionaryItems[i];
                        break;
                    }
                }

                DrawDictionaryItem(
                    pItem, mo.combinedMat, 0.0f, false, mo.useTextureWithSolidFill,
                    &mo.gradTransMat, mo.colvals, mo.transcolvals,
                    mo.colmuls, mo.coladds, mo.coladds,
                    mo.pTexture, mo.blankTexU, mo.blankTexV);
            }
        }

        g_numActiveMaskObjects = 0;
        g_States.SetRenderState(eRenderState_StencilRef, g_oldStencilRef);
        g_States.SetRenderState(eRenderState_StencilEnable, g_oldStencilEnable);
        g_States.SetRenderState(eRenderState_StencilFunc, g_oldStencilFunc);
        g_States.SetRenderState(eRenderState_StencilPass, g_oldStencilPass);
        g_States.SetRenderState(eRenderState_ColourWriteEnable, g_oldColourWriteEnable);
        g_States.SetRenderState(eRenderState_ZWriteEnable, g_oldZWriteEnable);
        return;
    }

    if (char_id == -1)
    {
        g_oldStencilRef        = g_States.GetRenderState(eRenderState_StencilRef);
        g_oldStencilEnable     = g_States.GetRenderState(eRenderState_StencilEnable);
        g_oldStencilFunc       = g_States.GetRenderState(eRenderState_StencilFunc);
        g_oldStencilPass       = g_States.GetRenderState(eRenderState_StencilPass);
        g_oldColourWriteEnable = g_States.GetRenderState(eRenderState_ColourWriteEnable);
        g_oldZWriteEnable      = g_States.GetRenderState(eRenderState_ZWriteEnable);
        return;
    }

    uint32 oldWrapU = g_States.GetSamplerState(0, eSamplerState_AddressU);
    uint32 oldWrapV = g_States.GetSamplerState(0, eSamplerState_AddressV);

    int aInt = (int)(alpha * 255.0f);
    unsigned int aByte;
    if (aInt > 255)      aByte = 0xFF000000U;
    else if (aInt < 0)   aByte = 0U;
    else                 aByte = (unsigned int)aInt << 24;

    TColor mulCol      = (colormul & 0x00FFFFFFU) | aByte;
    TColor transMulCol = (colormul & 0x00FFFFFFU);

    unsigned int colvals[4];
    colvals[0] = (mulCol) & 0xFFU;
    colvals[1] = (mulCol >> 8) & 0xFFU;
    colvals[2] = (mulCol >> 16) & 0xFFU;
    colvals[3] = (mulCol >> 24) & 0xFFU;

    unsigned int transcolvals[4];
    transcolvals[0] = (transMulCol) & 0xFFU;
    transcolvals[1] = (transMulCol >> 8) & 0xFFU;
    transcolvals[2] = (transMulCol >> 16) & 0xFFU;
    transcolvals[3] = 0;

    TColor addCol = (coloradd & 0x00FFFFFFU) | aByte;
    int coladd[4];
    coladd[0] = (int)((addCol) & 0xFFU);
    coladd[1] = (int)((addCol >> 8) & 0xFFU);
    coladd[2] = (int)((addCol >> 16) & 0xFFU);
    coladd[3] = (int)((addCol >> 24) & 0xFFU);

    // Preserves exact original Runner behavior: transcoladd[2] receives alpha byte, [3] = 0
    int transcoladd[4];
    transcoladd[0] = coladd[0];
    transcoladd[1] = coladd[1];
    transcoladd[2] = (int)(aByte >> 24);
    transcoladd[3] = 0;

    yyMatrix posMat;
    posMat.SetTranslation(x, y, 0.0f);

    yyMatrix rotMat;
    yyMatrix::SetZRotation(&rotMat, angle);

    yyMatrix origMat;
    origMat.SetTranslation(-0.0f / g_SWF_twipscale, -0.0f / g_SWF_twipscale, 0.0f);

    yyMatrix scaleMat;
    scaleMat.SetScale(xscale * g_SWF_twipscale, yscale * g_SWF_twipscale, 1.0f);

    yyMatrix temp1, temp2, combinedMat;
    yyMatrix::Multiply(&temp1, &origMat, &scaleMat);
    yyMatrix::Multiply(&temp2, &temp1, &rotMat);
    yyMatrix::Multiply(&combinedMat, &temp2, &posMat);

    yyMatrix gradTransMat;
    gradTransMat.Unit();
    gradTransMat._11 = 1.0f / 32768.0f;
    gradTransMat._22 = 1.0f / 32768.0f;
    gradTransMat._41 = 0.5f;
    gradTransMat._42 = 0.5f;

    bool     useTextureWithSolidFill = false;
    Texture* pBlankTex               = NULL;
    float    blankTexU               = 0.0f;
    float    blankTexV               = 0.0f;

    if ((i_ppTPE != NULL) && (i_ppTPE[0] != NULL) && GR_Texture_Exists(i_ppTPE[0]->tp))
    {
        YYTPageEntry* pTPE = i_ppTPE[0];
        useTextureWithSolidFill = (g_ActiveUserShader != NULL);
        pBlankTex = (Texture*)tex_textures.arr[pTPE->tp]->tex;
        blankTexU = (float)pTPE->x / (float)pBlankTex->width;
        blankTexV = (float)pTPE->y / (float)pBlankTex->height;
    }

    int colmul[4] = { 255, 255, 255, 255 };

    // Pop expired stencil masks
    for (int m = 0; m < g_numActiveMaskObjects; )
    {
        if (gp_ActiveMaskObjects[m].clipDepth < depth)
        {
            g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpAlways);
            g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Decr);
            g_States.SetRenderState(eRenderState_ColourWriteEnable, eColourWriteEnableFlags_None);
            g_States.SetRenderState(eRenderState_ZWriteEnable, 0);

            MaskObject& mo = gp_ActiveMaskObjects[m];
            SWF_DictionaryItem* pMaskItem = NULL;
            for (int i = 0; i < m_SWF_NumDictionaryItems; ++i)
            {
                if (m_SWF_DictionaryItems[i]->ID == mo.char_id)
                {
                    pMaskItem = m_SWF_DictionaryItems[i];
                    break;
                }
            }

            DrawDictionaryItem(
                pMaskItem, mo.combinedMat, 0.0f, false, mo.useTextureWithSolidFill,
                &mo.gradTransMat, mo.colvals, mo.transcolvals,
                mo.colmuls, mo.coladds, mo.coladds,
                mo.pTexture, mo.blankTexU, mo.blankTexV);

            --g_numActiveMaskObjects;
            g_States.SetRenderState(eRenderState_StencilRef, (uint32)g_numActiveMaskObjects);
            g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpEqual);
            g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Keep);
            g_States.SetRenderState(eRenderState_ColourWriteEnable, g_oldColourWriteEnable);
            g_States.SetRenderState(eRenderState_ZWriteEnable, g_oldZWriteEnable);

            for (int k = m; k < g_numActiveMaskObjects; ++k)
            {
                memcpy(&gp_ActiveMaskObjects[k], &gp_ActiveMaskObjects[k + 1], sizeof(MaskObject));
            }
        }
        else
        {
            ++m;
        }
    }

    SWF_DictionaryItem* pItem = NULL;
    for (int i = 0; i < m_SWF_NumDictionaryItems; ++i)
    {
        if (m_SWF_DictionaryItems[i]->ID == char_id)
        {
            pItem = m_SWF_DictionaryItems[i];
            break;
        }
    }

    bool allowAA = true;
    if (clipdepth > 0)
    {
        MaskObject& mo = gp_ActiveMaskObjects[g_numActiveMaskObjects++];
        mo.char_id                 = char_id;
        mo.depth                   = depth;
        mo.clipDepth               = clipdepth;
        mo.combinedMat             = combinedMat;
        mo.gradTransMat            = gradTransMat;
        mo.mulcolor                = mulCol;
        mo.transmulcolor           = transMulCol;
        mo.useTextureWithSolidFill = useTextureWithSolidFill;
        mo.pTexture                = pBlankTex;
        mo.blankTexU               = blankTexU;
        mo.blankTexV               = blankTexV;
        for (int i = 0; i < 4; ++i)
        {
            mo.colvals[i]      = colvals[i];
            mo.transcolvals[i] = transcolvals[i];
            mo.colmuls[i]      = colmul[i];
            mo.coladds[i]      = coladd[i];
        }

        g_States.SetRenderState(eRenderState_StencilEnable, 1);
        g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpAlways);
        g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Incr);
        g_States.SetRenderState(eRenderState_ColourWriteEnable, eColourWriteEnableFlags_None);
        g_States.SetRenderState(eRenderState_ZWriteEnable, 0);
        allowAA = false;
    }

    if (g_numActiveMaskObjects == 0)
    {
        g_States.SetRenderState(eRenderState_StencilEnable, 0);
        allowAA = true;
    }

    bool  doAA    = false;
    float aascale = 1.0f;
    if (allowAA && g_SWF_AA)
    {
        aascale = ComputeSWFAAScale(&combinedMat);
        doAA    = true;
    }

    DrawDictionaryItem(
        pItem, combinedMat, aascale, doAA, useTextureWithSolidFill,
        &gradTransMat, colvals, transcolvals,
        colmul, coladd, transcoladd,
        pBlankTex, blankTexU, blankTexV);

    if (clipdepth > 0)
    {
        g_States.SetRenderState(eRenderState_StencilRef, (uint32)g_numActiveMaskObjects);
        g_States.SetRenderState(eRenderState_StencilFunc, eCmpFunc_CmpEqual);
        g_States.SetRenderState(eRenderState_StencilPass, eStencilOp_Keep);
        g_States.SetRenderState(eRenderState_ColourWriteEnable, g_oldColourWriteEnable);
        g_States.SetRenderState(eRenderState_ZWriteEnable, g_oldZWriteEnable);
    }

    g_States.SetSamplerState(0, eSamplerState_AddressU, oldWrapU);
    g_States.SetSamplerState(0, eSamplerState_AddressV, oldWrapV);
}

void CSprite::DrawShapeString(
    int char_id, const char* str,
    float x, float y, float xscale, float yscale, float angle,
    TColor colormul, TColor coloradd, float alpha)
{
    (void)char_id;
    (void)str;
    (void)x;
    (void)y;
    (void)xscale;
    (void)yscale;
    (void)angle;
    (void)colormul;
    (void)coloradd;
    (void)alpha;
}

static inline unsigned int ModulateSWFChannel(unsigned int base, unsigned int tint, int mul, int add)
{
    int v = (((int)((base * tint) >> 8) * mul) >> 8) + add;
    if (v < 0)   return 0U;
    if (v > 255) return 255U;
    return (unsigned int)v;
}

static inline unsigned int ModulateSWFColor(unsigned int baseCol, const unsigned int* tint, const int* mul, const int* add)
{
    unsigned int r = ModulateSWFChannel((baseCol)       & 0xFFU, tint[0], mul[0], add[0]);
    unsigned int g = ModulateSWFChannel((baseCol >> 8)  & 0xFFU, tint[1], mul[1], add[1]);
    unsigned int b = ModulateSWFChannel((baseCol >> 16) & 0xFFU, tint[2], mul[2], add[2]);
    unsigned int a = ModulateSWFChannel((baseCol >> 24) & 0xFFU, tint[3], mul[3], add[3]);
    return (a << 24) | (b << 16) | (g << 8) | r;
}

static inline unsigned int ModulateSWFTexColor(const unsigned int* tint, const int* mul, const int* add)
{
    int r = (((int)(tint[0] * (unsigned int)mul[0])) >> 8) + add[0];
    int g = (((int)(tint[1] * (unsigned int)mul[1])) >> 8) + add[1];
    int b = (((int)(tint[2] * (unsigned int)mul[2])) >> 8) + add[2];
    int a = (((int)(tint[3] * (unsigned int)mul[3])) >> 8) + add[3];

    if (r < 0) r = 0; else if (r > 255) r = 255;
    if (g < 0) g = 0; else if (g > 255) g = 255;
    if (b < 0) b = 0; else if (b > 255) b = 255;
    if (a < 0) a = 0; else if (a > 255) a = 255;

    return ((unsigned int)a << 24) | ((unsigned int)b << 16) | ((unsigned int)g << 8) | (unsigned int)r;
}

int CSprite::DrawDictionaryItem(
    SWF_DictionaryItem* pItem, yyMatrix combinedMat, float aascale,
    bool _aa, bool useTextureWithSolidFill,
    yyMatrix* _pGradTransMat, unsigned int* _colvals, unsigned int* _transcolvals,
    int* colmul, int* coladd, int* transcoladd,
    Texture* pBlankTexture, float blankTexU, float blankTexV)
{
    int maxVerts = Graphics::GetMaxDynamicVertexCount();
    int totalTris = 0;

    if (pItem->type != eDIType_Shape)
    {
        return 0;
    }

    SWF_Shape* pShape = (SWF_Shape*)pItem;
    if (pShape->numStyleGroups == 0)
    {
        return 0;
    }

    int maxAALinesPerBatch = maxVerts / 6;
    int maxTrisPerBatch    = maxVerts / 3;

    for (unsigned int g = 0; g < pShape->numStyleGroups; ++g)
    {
        SWF_StyleGroup& grp = pShape->StyleGroups[g];
        if (grp.numSubShapes == 0)
        {
            continue;
        }

        for (unsigned int s = 0; s < grp.numSubShapes; ++s)
        {
            SWF_SubShape& sub = grp.SubShapes[s];

            // ---- Fill geometry pass ----
            if ((sub.FillStyle1 >= 0) && (sub.numTriangles != 0))
            {
                if (sub.numPoints > 65536)
                {
                    dbg_csol.Output("SWF subshape has too many verts!!");
                    continue;
                }

                for (unsigned int p = 0; p < sub.numPoints; ++p)
                {
                    float px = sub.Points[2 * p];
                    float py = sub.Points[2 * p + 1];
                    g_SWFvertbuff[2 * p]     = (px * combinedMat.m[0]) + (py * combinedMat.m[4]) + combinedMat.m[12];
                    g_SWFvertbuff[2 * p + 1] = (px * combinedMat.m[1]) + (py * combinedMat.m[5]) + combinedMat.m[13];
                }

                bool aaTooBig = false;
                if (_aa && (sub.AAvectors != NULL))
                {
                    if (sub.numAAvectors > 65536)
                    {
                        dbg_csol.Output("SWF subshape has too many aa verts!!");
                        aaTooBig = true;
                    }
                    else
                    {
                        for (unsigned int p = 0; p < sub.numAAvectors; ++p)
                        {
                            float vx = sub.AAvectors[2 * p]     * aascale;
                            float vy = sub.AAvectors[2 * p + 1] * aascale;
                            g_SWFaavertbuff[2 * p]     = ((vx * combinedMat.m[0]) + (vy * combinedMat.m[4])) + g_SWFvertbuff[2 * p];
                            g_SWFaavertbuff[2 * p + 1] = ((vx * combinedMat.m[1]) + (vy * combinedMat.m[5])) + g_SWFvertbuff[2 * p + 1];
                        }
                    }
                }

                if (aaTooBig)
                {
                    continue;
                }

                SWF_FillStyleData* pFill = grp.FillStyles[sub.FillStyle1];
                if (pFill != NULL)
                {
                    if (pFill->type == eSWFFillType_Solid)
                    {
                        SWF_SolidFillStyleData* pSolid = (SWF_SolidFillStyleData*)pFill;
                        unsigned int solidCol = ModulateSWFColor(pSolid->col, _colvals, colmul, coladd);
                        unsigned int edgeCol  = ModulateSWFColor(pSolid->col, _transcolvals, colmul, transcoladd);

                        if (useTextureWithSolidFill)
                        {
                            if (_aa && (sub.numAAlines != 0))
                            {
                                int remaining = (int)sub.numAAlines;
                                unsigned short* pIdx = sub.AAlines;
                                while (remaining > 0)
                                {
                                    int batch = (remaining > maxAALinesPerBatch) ? maxAALinesPerBatch : remaining;
                                    SVertex_Float* pV = (SVertex_Float*)Graphics::AllocVerts(
                                        ePrimType_TRILIST, pBlankTexture, (int)sizeof(SVertex_Float), batch * 6);
                                    for (int k = 0; k < batch; ++k)
                                    {
                                        unsigned short i0 = pIdx[0];
                                        unsigned short i1 = pIdx[1];
                                        float x0 = g_SWFvertbuff[2 * i0],   y0 = g_SWFvertbuff[2 * i0 + 1];
                                        float a0 = g_SWFaavertbuff[2 * i0], b0 = g_SWFaavertbuff[2 * i0 + 1];
                                        float x1 = g_SWFvertbuff[2 * i1],   y1 = g_SWFvertbuff[2 * i1 + 1];
                                        float a1 = g_SWFaavertbuff[2 * i1], b1 = g_SWFaavertbuff[2 * i1 + 1];

                                        pV[0].u = blankTexU; pV[0].v = blankTexV; pV[0].color = solidCol; pV[0].x = x0; pV[0].y = y0; pV[0].z = GR_Depth;
                                        pV[1].u = blankTexU; pV[1].v = blankTexV; pV[1].color = solidCol; pV[1].x = x1; pV[1].y = y1; pV[1].z = GR_Depth;
                                        pV[2].u = blankTexU; pV[2].v = blankTexV; pV[2].color = edgeCol;  pV[2].x = a0; pV[2].y = b0; pV[2].z = GR_Depth;

                                        pV[3].u = blankTexU; pV[3].v = blankTexV; pV[3].color = edgeCol;  pV[3].x = a0; pV[3].y = b0; pV[3].z = GR_Depth;
                                        pV[4].u = blankTexU; pV[4].v = blankTexV; pV[4].color = solidCol; pV[4].x = x1; pV[4].y = y1; pV[4].z = GR_Depth;
                                        pV[5].u = blankTexU; pV[5].v = blankTexV; pV[5].color = edgeCol;  pV[5].x = a1; pV[5].y = b1; pV[5].z = GR_Depth;

                                        pV += 6;
                                        pIdx += 2;
                                    }
                                    remaining -= batch;
                                }
                                totalTris += (int)(sub.numAAlines * 2);
                            }

                            int remaining = (int)sub.numTriangles;
                            unsigned short* pIdx = sub.Triangles;
                            while (remaining > 0)
                            {
                                int batch = (remaining > maxTrisPerBatch) ? maxTrisPerBatch : remaining;
                                SVertex_Float* pV = (SVertex_Float*)Graphics::AllocVerts(
                                    ePrimType_TRILIST, pBlankTexture, (int)sizeof(SVertex_Float), batch * 3);
                                int nVerts = batch * 3;
                                for (int k = 0; k < nVerts; ++k)
                                {
                                    unsigned short vi = *pIdx++;
                                    pV->u     = blankTexU;
                                    pV->v     = blankTexV;
                                    pV->color = solidCol;
                                    pV->x     = g_SWFvertbuff[2 * vi];
                                    pV->y     = g_SWFvertbuff[2 * vi + 1];
                                    pV->z     = GR_Depth;
                                    ++pV;
                                }
                                remaining -= batch;
                            }
                            totalTris += (int)sub.numTriangles;
                        }
                        else
                        {
                            if (_aa && (sub.numAAlines != 0))
                            {
                                int remaining = (int)sub.numAAlines;
                                unsigned short* pIdx = sub.AAlines;
                                while (remaining > 0)
                                {
                                    int batch = (remaining > maxAALinesPerBatch) ? maxAALinesPerBatch : remaining;
                                    SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
                                        ePrimType_TRILIST, NULL, (int)sizeof(SVertexSimple_Float), batch * 6);
                                    for (int k = 0; k < batch; ++k)
                                    {
                                        unsigned short i0 = pIdx[0];
                                        unsigned short i1 = pIdx[1];
                                        float x0 = g_SWFvertbuff[2 * i0],   y0 = g_SWFvertbuff[2 * i0 + 1];
                                        float a0 = g_SWFaavertbuff[2 * i0], b0 = g_SWFaavertbuff[2 * i0 + 1];
                                        float x1 = g_SWFvertbuff[2 * i1],   y1 = g_SWFvertbuff[2 * i1 + 1];
                                        float a1 = g_SWFaavertbuff[2 * i1], b1 = g_SWFaavertbuff[2 * i1 + 1];

                                        pV[0].x = x0; pV[0].y = y0; pV[0].z = GR_Depth; pV[0].color = solidCol;
                                        pV[1].x = x1; pV[1].y = y1; pV[1].z = GR_Depth; pV[1].color = solidCol;
                                        pV[2].x = a0; pV[2].y = b0; pV[2].z = GR_Depth; pV[2].color = edgeCol;

                                        pV[3].x = a0; pV[3].y = b0; pV[3].z = GR_Depth; pV[3].color = edgeCol;
                                        pV[4].x = x1; pV[4].y = y1; pV[4].z = GR_Depth; pV[4].color = solidCol;
                                        pV[5].x = a1; pV[5].y = b1; pV[5].z = GR_Depth; pV[5].color = edgeCol;

                                        pV += 6;
                                        pIdx += 2;
                                    }
                                    remaining -= batch;
                                }
                                totalTris += (int)(sub.numAAlines * 2);
                            }

                            int remaining = (int)sub.numTriangles;
                            unsigned short* pIdx = sub.Triangles;
                            while (remaining > 0)
                            {
                                int batch = (remaining > maxTrisPerBatch) ? maxTrisPerBatch : remaining;
                                SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
                                    ePrimType_TRILIST, NULL, (int)sizeof(SVertexSimple_Float), batch * 3);
                                int nVerts = batch * 3;
                                for (int k = 0; k < nVerts; ++k)
                                {
                                    unsigned short vi = *pIdx++;
                                    pV->x     = g_SWFvertbuff[2 * vi];
                                    pV->y     = g_SWFvertbuff[2 * vi + 1];
                                    pV->z     = GR_Depth;
                                    pV->color = solidCol;
                                    ++pV;
                                }
                                remaining -= batch;
                            }
                            totalTris += (int)sub.numTriangles;
                        }
                    }
                    else if ((pFill->type == eSWFFillType_Gradient) || (pFill->type == eSWFFillType_Bitmap))
                    {
                        Texture* pTex = NULL;
                        yyMatrix uvMat;
                        bool skipStyleGroup = false;

                        if (pFill->type == eSWFFillType_Bitmap)
                        {
                            SWF_BitmapFillStyleData* pBmpFill = (SWF_BitmapFillStyleData*)pFill;
                            if (pBmpFill->charIndex != -1)
                            {
                                SWF_Bitmap* pBmp = (SWF_Bitmap*)m_SWF_DictionaryItems[pBmpFill->charIndex];
                                if (pBmp->tpeindex >= 0)
                                {
                                    YYTPageEntry* pTPE = i_ppTPE[pBmp->tpeindex];
                                    if (!GR_Texture_Exists(pTPE->tp))
                                    {
                                        skipStyleGroup = true;
                                    }
                                    else
                                    {
                                        pTex = (Texture*)tex_textures.arr[pTPE->tp]->tex;
                                        float sx = (float)pTPE->w / (float)pTPE->ow;
                                        float sy = (float)pTPE->h / (float)pTPE->oh;

                                        yyMatrix tpeOffMat;
                                        tpeOffMat.SetTranslation((float)pTPE->x / sx, (float)pTPE->y / sy, 0.0f);

                                        yyMatrix tpeScaleMat;
                                        tpeScaleMat.SetScale((1.0f / (float)pTex->width) * sx, (1.0f / (float)pTex->height) * sy, 1.0f);

                                        yyMatrix tpeMat;
                                        yyMatrix::Multiply(&tpeMat, &tpeOffMat, &tpeScaleMat);
                                        yyMatrix::Multiply(&uvMat, &pBmpFill->transMat, &tpeMat);

                                        if ((pBmpFill->bitmapFillType == eBitmapFillType_Repeat) ||
                                            (pBmpFill->bitmapFillType == eBitmapFillType_RepeatPoint))
                                        {
                                            g_States.SetSamplerState(0, eSamplerState_AddressU, eTextureWrap_Wrap);
                                            g_States.SetSamplerState(0, eSamplerState_AddressV, eTextureWrap_Wrap);
                                        }
                                        else
                                        {
                                            g_States.SetSamplerState(0, eSamplerState_AddressU, eTextureWrap_Clamp);
                                            g_States.SetSamplerState(0, eSamplerState_AddressV, eTextureWrap_Clamp);
                                        }
                                    }
                                }
                                else if (pBmp->pTexture != NULL)
                                {
                                    pTex = (Texture*)pBmp->pTexture;
                                    yyMatrix invSizeMat;
                                    invSizeMat.SetScale(1.0f / (float)pTex->width, 1.0f / (float)pTex->height, 1.0f);
                                    yyMatrix::Multiply(&uvMat, &pBmpFill->transMat, &invSizeMat);

                                    if ((pBmpFill->bitmapFillType == eBitmapFillType_Repeat) ||
                                        (pBmpFill->bitmapFillType == eBitmapFillType_RepeatPoint))
                                    {
                                        g_States.SetSamplerState(0, eSamplerState_AddressU, eTextureWrap_Wrap);
                                        g_States.SetSamplerState(0, eSamplerState_AddressV, eTextureWrap_Wrap);
                                    }
                                    else
                                    {
                                        g_States.SetSamplerState(0, eSamplerState_AddressU, eTextureWrap_Clamp);
                                        g_States.SetSamplerState(0, eSamplerState_AddressV, eTextureWrap_Clamp);
                                    }
                                }
                            }
                        }
                        else // eSWFFillType_Gradient
                        {
                            SWF_GradientFillStyleData* pGrad = (SWF_GradientFillStyleData*)pFill;
                            if (pGrad->tpeindex < 0)
                            {
                                pTex = (Texture*)pGrad->pTexture;
                                yyMatrix::Multiply(&uvMat, &pGrad->transMat, _pGradTransMat);
                                g_States.SetSamplerState(0, eSamplerState_AddressU, eTextureWrap_Clamp);
                                g_States.SetSamplerState(0, eSamplerState_AddressV, eTextureWrap_Clamp);
                            }
                            else
                            {
                                YYTPageEntry* pTPE = i_ppTPE[pGrad->tpeindex];
                                if (!GR_Texture_Exists(pTPE->tp))
                                {
                                    skipStyleGroup = true;
                                }
                                else
                                {
                                    pTex = (Texture*)tex_textures.arr[pTPE->tp]->tex;
                                    float tw = (float)pTex->width;
                                    float th = (float)pTex->height;

                                    yyMatrix tpeOffMat;
                                    tpeOffMat.SetTranslation((float)pTPE->x / tw, (float)pTPE->y / th, 0.0f);

                                    yyMatrix tpeScaleMat;
                                    tpeScaleMat.SetScale((float)(pTPE->w - 1) / tw, (float)(pTPE->h - 1) / th, 1.0f);

                                    yyMatrix m1, m2;
                                    yyMatrix::Multiply(&m1, &tpeScaleMat, &tpeOffMat);
                                    yyMatrix::Multiply(&m2, _pGradTransMat, &m1);
                                    yyMatrix::Multiply(&uvMat, &pGrad->transMat, &m2);

                                    g_States.SetSamplerState(0, eSamplerState_AddressU, eTextureWrap_Clamp);
                                    g_States.SetSamplerState(0, eSamplerState_AddressV, eTextureWrap_Clamp);
                                }
                            }
                        }

                        if (skipStyleGroup)
                        {
                            break;
                        }

                        if (pTex != NULL)
                        {
                            unsigned int mainCol = ModulateSWFTexColor(_colvals, colmul, coladd);

                            if (_aa && (sub.numAAlines != 0))
                            {
                                unsigned int edgeCol = ModulateSWFTexColor(_transcolvals, colmul, transcoladd);
                                int remaining = (int)sub.numAAlines;
                                unsigned short* pIdx = sub.AAlines;
                                while (remaining > 0)
                                {
                                    int batch = (remaining > maxAALinesPerBatch) ? maxAALinesPerBatch : remaining;
                                    SVertex_Float* pV = (SVertex_Float*)Graphics::AllocVerts(
                                        ePrimType_TRILIST, pTex, (int)sizeof(SVertex_Float), batch * 6);

                                    for (int k = 0; k < batch; ++k)
                                    {
                                        unsigned short i0 = pIdx[0];
                                        unsigned short i1 = pIdx[1];

                                        float x0  = g_SWFvertbuff[2 * i0],   y0  = g_SWFvertbuff[2 * i0 + 1];
                                        float ax0 = g_SWFaavertbuff[2 * i0], ay0 = g_SWFaavertbuff[2 * i0 + 1];
                                        float lx0 = sub.Points[2 * i0],      ly0 = sub.Points[2 * i0 + 1];
                                        float ex0 = lx0 + sub.AAvectors[2 * i0]     * aascale;
                                        float ey0 = ly0 + sub.AAvectors[2 * i0 + 1] * aascale;

                                        float x1  = g_SWFvertbuff[2 * i1],   y1  = g_SWFvertbuff[2 * i1 + 1];
                                        float ax1 = g_SWFaavertbuff[2 * i1], ay1 = g_SWFaavertbuff[2 * i1 + 1];
                                        float lx1 = sub.Points[2 * i1],      ly1 = sub.Points[2 * i1 + 1];
                                        float ex1 = lx1 + sub.AAvectors[2 * i1]     * aascale;
                                        float ey1 = ly1 + sub.AAvectors[2 * i1 + 1] * aascale;

                                        float u0  = (uvMat.m[0] * lx0) + (uvMat.m[4] * ly0) + uvMat.m[12];
                                        float v0  = (uvMat.m[1] * lx0) + (uvMat.m[5] * ly0) + uvMat.m[13];
                                        float u1  = (uvMat.m[0] * lx1) + (uvMat.m[4] * ly1) + uvMat.m[12];
                                        float v1  = (uvMat.m[1] * lx1) + (uvMat.m[5] * ly1) + uvMat.m[13];
                                        float eu0 = (uvMat.m[0] * ex0) + (uvMat.m[4] * ey0) + uvMat.m[12];
                                        float ev0 = (uvMat.m[1] * ex0) + (uvMat.m[5] * ey0) + uvMat.m[13];
                                        float eu1 = (uvMat.m[0] * ex1) + (uvMat.m[4] * ey1) + uvMat.m[12];
                                        float ev1 = (uvMat.m[1] * ex1) + (uvMat.m[5] * ey1) + uvMat.m[13];

                                        pV[0].u = u0;  pV[0].v = v0;  pV[0].color = mainCol; pV[0].x = x0;  pV[0].y = y0;  pV[0].z = GR_Depth;
                                        pV[1].u = u1;  pV[1].v = v1;  pV[1].color = mainCol; pV[1].x = x1;  pV[1].y = y1;  pV[1].z = GR_Depth;
                                        pV[2].u = eu0; pV[2].v = ev0; pV[2].color = edgeCol; pV[2].x = ax0; pV[2].y = ay0; pV[2].z = GR_Depth;

                                        pV[3].u = eu0; pV[3].v = ev0; pV[3].color = edgeCol; pV[3].x = ax0; pV[3].y = ay0; pV[3].z = GR_Depth;
                                        pV[4].u = u1;  pV[4].v = v1;  pV[4].color = mainCol; pV[4].x = x1;  pV[4].y = y1;  pV[4].z = GR_Depth;
                                        pV[5].u = eu1; pV[5].v = ev1; pV[5].color = edgeCol; pV[5].x = ax1; pV[5].y = ay1; pV[5].z = GR_Depth;

                                        pV += 6;
                                        pIdx += 2;
                                    }
                                    remaining -= batch;
                                }
                                totalTris += (int)(sub.numAAlines * 2);
                            }

                            int remaining = (int)sub.numTriangles;
                            unsigned short* pIdx = sub.Triangles;
                            while (remaining > 0)
                            {
                                int batch = (remaining > maxTrisPerBatch) ? maxTrisPerBatch : remaining;
                                SVertex_Float* pV = (SVertex_Float*)Graphics::AllocVerts(
                                    ePrimType_TRILIST, pTex, (int)sizeof(SVertex_Float), batch * 3);
                                int nVerts = batch * 3;
                                for (int k = 0; k < nVerts; ++k)
                                {
                                    unsigned short vi = *pIdx++;
                                    float lx = sub.Points[2 * vi];
                                    float ly = sub.Points[2 * vi + 1];
                                    pV->u     = (uvMat.m[0] * lx) + (uvMat.m[4] * ly) + uvMat.m[12];
                                    pV->v     = (uvMat.m[1] * lx) + (uvMat.m[5] * ly) + uvMat.m[13];
                                    pV->color = mainCol;
                                    pV->x     = g_SWFvertbuff[2 * vi];
                                    pV->y     = g_SWFvertbuff[2 * vi + 1];
                                    pV->z     = GR_Depth;
                                    ++pV;
                                }
                                remaining -= batch;
                            }
                            totalTris += (int)sub.numTriangles;
                        }
                    }
                }
            }

            // ---- Line stroke geometry pass ----
            if ((sub.LineStyle >= 0) && (sub.numLineTriangles != 0))
            {
                if ((sub.LinePoints != NULL) && (sub.numLinePoints != 0))
                {
                    unsigned int numPts = sub.numLinePoints;
                    if (numPts > 65536) numPts = 65536;
                    for (unsigned int p = 0; p < numPts; ++p)
                    {
                        float px = sub.LinePoints[2 * p];
                        float py = sub.LinePoints[2 * p + 1];
                        g_SWFlinevertbuff[2 * p]     = (px * combinedMat.m[0]) + (py * combinedMat.m[4]) + combinedMat.m[12];
                        g_SWFlinevertbuff[2 * p + 1] = (px * combinedMat.m[1]) + (py * combinedMat.m[5]) + combinedMat.m[13];
                    }
                }

                if (_aa && (sub.LineAAvectors != NULL) && (sub.numLineAAvectors != 0))
                {
                    unsigned int numPts = sub.numLineAAvectors;
                    if (numPts > 65536) numPts = 65536;
                    for (unsigned int p = 0; p < numPts; ++p)
                    {
                        float vx = sub.LineAAvectors[2 * p]     * aascale;
                        float vy = sub.LineAAvectors[2 * p + 1] * aascale;
                        g_SWFlineaavertbuff[2 * p]     = ((vx * combinedMat.m[0]) + (vy * combinedMat.m[4])) + g_SWFlinevertbuff[2 * p];
                        g_SWFlineaavertbuff[2 * p + 1] = ((vx * combinedMat.m[1]) + (vy * combinedMat.m[5])) + g_SWFlinevertbuff[2 * p + 1];
                    }
                }

                unsigned int rawLineCol = grp.LineStyles[sub.LineStyle].col;
                unsigned int lineCol    = ModulateSWFColor(rawLineCol, _colvals, colmul, coladd);
                unsigned int lineAAcol  = ModulateSWFColor(rawLineCol, _transcolvals, colmul, transcoladd);

                if (useTextureWithSolidFill)
                {
                    if (_aa && (sub.numLineAAlines != 0))
                    {
                        int remaining = (int)sub.numLineAAlines;
                        unsigned short* pIdx = sub.LineAAlines;
                        while (remaining > 0)
                        {
                            int batch = (remaining > maxAALinesPerBatch) ? maxAALinesPerBatch : remaining;
                            SVertex_Float* pV = (SVertex_Float*)Graphics::AllocVerts(
                                ePrimType_TRILIST, pBlankTexture, (int)sizeof(SVertex_Float), batch * 6);
                            for (int k = 0; k < batch; ++k)
                            {
                                unsigned short i0 = pIdx[0];
                                unsigned short i1 = pIdx[1];
                                float x0 = g_SWFlinevertbuff[2 * i0],   y0 = g_SWFlinevertbuff[2 * i0 + 1];
                                float a0 = g_SWFlineaavertbuff[2 * i0], b0 = g_SWFlineaavertbuff[2 * i0 + 1];
                                float x1 = g_SWFlinevertbuff[2 * i1],   y1 = g_SWFlinevertbuff[2 * i1 + 1];
                                float a1 = g_SWFlineaavertbuff[2 * i1], b1 = g_SWFlineaavertbuff[2 * i1 + 1];

                                pV[0].u = blankTexU; pV[0].v = blankTexV; pV[0].color = lineCol;   pV[0].x = x0; pV[0].y = y0; pV[0].z = GR_Depth;
                                pV[1].u = blankTexU; pV[1].v = blankTexV; pV[1].color = lineCol;   pV[1].x = x1; pV[1].y = y1; pV[1].z = GR_Depth;
                                pV[2].u = blankTexU; pV[2].v = blankTexV; pV[2].color = lineAAcol; pV[2].x = a0; pV[2].y = b0; pV[2].z = GR_Depth;

                                pV[3].u = blankTexU; pV[3].v = blankTexV; pV[3].color = lineAAcol; pV[3].x = a0; pV[3].y = b0; pV[3].z = GR_Depth;
                                pV[4].u = blankTexU; pV[4].v = blankTexV; pV[4].color = lineCol;   pV[4].x = x1; pV[4].y = y1; pV[4].z = GR_Depth;
                                pV[5].u = blankTexU; pV[5].v = blankTexV; pV[5].color = lineAAcol; pV[5].x = a1; pV[5].y = b1; pV[5].z = GR_Depth;

                                pV += 6;
                                pIdx += 2;
                            }
                            remaining -= batch;
                        }
                        totalTris += (int)(sub.numLineAAlines * 2);
                    }

                    int remaining = (int)sub.numLineTriangles;
                    unsigned short* pIdx = sub.LineTriangles;
                    while (remaining > 0)
                    {
                        int batch = (remaining > maxTrisPerBatch) ? maxTrisPerBatch : remaining;
                        SVertex_Float* pV = (SVertex_Float*)Graphics::AllocVerts(
                            ePrimType_TRILIST, pBlankTexture, (int)sizeof(SVertex_Float), batch * 3);
                        int nVerts = batch * 3;
                        for (int k = 0; k < nVerts; ++k)
                        {
                            unsigned short vi = *pIdx++;
                            pV->u     = blankTexU;
                            pV->v     = blankTexV;
                            pV->color = lineCol;
                            pV->x     = g_SWFlinevertbuff[2 * vi];
                            pV->y     = g_SWFlinevertbuff[2 * vi + 1];
                            pV->z     = GR_Depth;
                            ++pV;
                        }
                        remaining -= batch;
                    }
                    totalTris += (int)sub.numLineTriangles;
                }
                else
                {
                    if (_aa && (sub.numLineAAlines != 0))
                    {
                        int remaining = (int)sub.numLineAAlines;
                        unsigned short* pIdx = sub.LineAAlines;
                        while (remaining > 0)
                        {
                            int batch = (remaining > maxAALinesPerBatch) ? maxAALinesPerBatch : remaining;
                            SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
                                ePrimType_TRILIST, NULL, (int)sizeof(SVertexSimple_Float), batch * 6);
                            for (int k = 0; k < batch; ++k)
                            {
                                unsigned short i0 = pIdx[0];
                                unsigned short i1 = pIdx[1];
                                float x0 = g_SWFlinevertbuff[2 * i0],   y0 = g_SWFlinevertbuff[2 * i0 + 1];
                                float a0 = g_SWFlineaavertbuff[2 * i0], b0 = g_SWFlineaavertbuff[2 * i0 + 1];
                                float x1 = g_SWFlinevertbuff[2 * i1],   y1 = g_SWFlinevertbuff[2 * i1 + 1];
                                float a1 = g_SWFlineaavertbuff[2 * i1], b1 = g_SWFlineaavertbuff[2 * i1 + 1];

                                pV[0].x = x0; pV[0].y = y0; pV[0].z = GR_Depth; pV[0].color = lineCol;
                                pV[1].x = x1; pV[1].y = y1; pV[1].z = GR_Depth; pV[1].color = lineCol;
                                pV[2].x = a0; pV[2].y = b0; pV[2].z = GR_Depth; pV[2].color = lineAAcol;

                                pV[3].x = a0; pV[3].y = b0; pV[3].z = GR_Depth; pV[3].color = lineAAcol;
                                pV[4].x = x1; pV[4].y = y1; pV[4].z = GR_Depth; pV[4].color = lineCol;
                                pV[5].x = a1; pV[5].y = b1; pV[5].z = GR_Depth; pV[5].color = lineAAcol;

                                pV += 6;
                                pIdx += 2;
                            }
                            remaining -= batch;
                        }
                        totalTris += (int)(sub.numLineAAlines * 2);
                    }

                    int remaining = (int)sub.numLineTriangles;
                    unsigned short* pIdx = sub.LineTriangles;
                    while (remaining > 0)
                    {
                        int batch = (remaining > maxTrisPerBatch) ? maxTrisPerBatch : remaining;
                        SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
                            ePrimType_TRILIST, NULL, (int)sizeof(SVertexSimple_Float), batch * 3);
                        int nVerts = batch * 3;
                        for (int k = 0; k < nVerts; ++k)
                        {
                            unsigned short vi = *pIdx++;
                            pV->x     = g_SWFlinevertbuff[2 * vi];
                            pV->y     = g_SWFlinevertbuff[2 * vi + 1];
                            pV->z     = GR_Depth;
                            pV->color = lineCol;
                            ++pV;
                        }
                        remaining -= batch;
                    }
                    totalTris += (int)sub.numLineTriangles;
                }
            }
        }
    }

    return totalTris;
}

void FINALIZE_Sprite_Class()
{
}
