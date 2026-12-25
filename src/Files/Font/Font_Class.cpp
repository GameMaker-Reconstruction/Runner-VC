// ============================================================================
// Files/Font/Font_Class.cpp
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Platform/TFont.h"
#include "Files/Font/Font_Class.h"


#include "Files/Support/Support_Stream.h"


#include "Files/Graphics_API/Texture.h"


#include "Files/Graphics_API/Graphics.h"


#include "Files/Graphics/Graphics_Texture.h"


#include "Files/Sprite/Sprite_Class.h"


#include "Files/Sprite/Sprite_Main.h"


#include "Files/IO/LoadSave.h"


#include "Files/Graphics_API/Graphics_Perf.h"


extern "C"
{
    yywchar utf8_extract_char(const char** _ppStr);
    int     utf8_strlen(const char* _pStr);
}

extern uint8*     g_pWADBaseAddress;
extern FT_Library g_FreeTypeLibrary;
extern float      GR_Depth;
extern TColor     Color_Merge(TColor c1, TColor c2, float amount);

// ============================================================================
// Module globals (Files/Font/Font_Class.cpp:38-56, 1941)
// ============================================================================

int        g_nFontTextureSize = 1024;
bool       g_FontAntialias    = true;
bool       g_MarkVerts        = false;
YYGlyph2** g_ppGlyphs         = NULL;

// ============================================================================
// Utility helpers and glyph comparators
// ============================================================================

size_t yywcslen(const yywchar* _pStr)
{
    const yywchar* p = _pStr;
    while (*p != 0)
    {
        ++p;
    }
    return (size_t)(p - _pStr);
}

static int glyph_cmp(const void* a, const void* b)
{
    const YYGlyph2* pA = *(const YYGlyph2* const*)a;
    const YYGlyph2* pB = *(const YYGlyph2* const*)b;
    return (int)pA->c - (int)pB->c;
}

static int sortGlyphs(const void* _pE1, const void* _pE2)
{
    const YYGlyph2* pA = *(const YYGlyph2* const*)_pE1;
    const YYGlyph2* pB = *(const YYGlyph2* const*)_pE2;
    return (int)pA->c - (int)pB->c;
}

int FindFaceIndex(uint8* _pMem, int _size, FT_Long _style)
{
    FT_Face face = NULL;
    if (FT_New_Memory_Face(g_FreeTypeLibrary, _pMem, (FT_Long)_size, 0, &face) != 0)
    {
        FT_Long numFaces = face->num_faces;
        FT_Long idx      = 0;
        while ((face->style_flags & 3) != _style)
        {
            ++idx;
            FT_Done_Face(face);
            if (idx >= numFaces ||
                FT_New_Memory_Face(g_FreeTypeLibrary, _pMem, (FT_Long)_size, idx, &face) != 0)
            {
                idx = -1;
                break;
            }
        }
        if (face != NULL)
        {
            FT_Done_Face(face);
        }
        return (int)idx;
    }
    return -1;
}

// ============================================================================
// YYFTGlyphCache implementation (fallback when Font_FreeType.h is absent)
// ============================================================================


void YYFTGlyphCache::Init(int _w, int _h, int _glyphSize, FT_Face _face, int MaxGlyphs)
{
    (void)_glyphSize;

    m_face    = _face;
    m_borderW = 2;
    m_borderH = 2;

    FT_Size size = _face->size;
    m_glyphSizeW = (int)((size->metrics.max_advance + 63) >> 6);
    m_glyphSizeH = (int)((size->metrics.height + 63) >> 6);

    int count = ((_w - 4) / (m_glyphSizeW + 2)) * ((_h - 4) / (m_glyphSizeH + 2));
    if (count > MaxGlyphs)
    {
        count = MaxGlyphs;
    }
    if (count <= 0)
    {
        count = 1;
    }
    m_numGlyphs = count;
    m_w         = _w;
    m_h         = _h;

    m_tex     = GR_Texture_Create_Empty(_w, _h, false, false, 4);
    m_texture = tex_textures.arr[m_tex]->tex;

    Texture* pTex = (Texture*)m_texture;
    int texW  = pTex->GetWidth();
    int texH  = pTex->GetHeight();
    int pitch = texW * pTex->GetBPP();

    if (texH > 0 && texW > 0)
    {
        uint8* pRow = (uint8*)pTex->m_pAlignedBuffer;
        for (int y = 0; y < texH; ++y)
        {
            uint32* pPix = (uint32*)pRow;
            for (int x = 0; x < texW; ++x)
            {
                pPix[x] = 0x00FFFFFFu;
            }
            pRow += pitch;
        }
    }

    int curX = m_borderW;
    int curY = m_borderH;
    YYFTGlyph* pPrev = NULL;
    YYFTGlyph* pLast = NULL;

    for (int i = 0; i < m_numGlyphs; ++i)
    {
        YYFTGlyph* pNode = new YYFTGlyph();
        pNode->pNext    = NULL;
        pNode->pPrev    = pPrev;
        pNode->pYYGlyph = NULL;
        pNode->x        = curX;
        pNode->y        = curY;

        int nextX = curX + m_glyphSizeW + m_borderW;
        if (nextX <= texW - m_glyphSizeW)
        {
            curX = nextX;
        }
        else
        {
            curX = m_borderW;
            curY += m_glyphSizeH + m_borderH;
        }

        if (pPrev == NULL)
        {
            m_pHead = pNode;
        }
        else
        {
            pPrev->pNext = pNode;
        }
        pPrev = pNode;
        pLast = pNode;
    }

    m_pTail = (pLast != NULL) ? pLast : m_pHead;
}

YYFTGlyph* YYFTGlyphCache::GetLRUSlot(YYGlyph2* _pG, int _frameCount, bool _aa)
{
    YYFTGlyph* pHead = m_pHead;
    YYFTGlyph* pTail = m_pTail;

    if (pHead != pTail)
    {
        if (pTail != NULL)
        {
            m_pTail = pTail->pPrev;
            if (m_pTail != NULL)
            {
                m_pTail->pNext = NULL;
            }
        }
        pTail->pNext = pHead;
        pTail->pPrev = NULL;
        pHead->pPrev = pTail;
        m_pHead      = pTail;
    }

    if (pTail->pYYGlyph != NULL)
    {
        if (pTail->framecount == _frameCount)
        {
            Graphics::Flush();
        }
        pTail->pYYGlyph->x = -1;
        pTail->pYYGlyph->y = -1;
    }

    pTail->pYYGlyph = _pG;
    _pG->x          = (int16)pTail->x;
    _pG->y          = (int16)pTail->y;

    Texture* pTex = (Texture*)m_texture;
    int    pitch  = pTex->GetWidth() * pTex->GetBPP();
    uint8* pBase  = (uint8*)pTex->m_pAlignedBuffer;

    // Clear the cache cell to transparent white (RGB=0xFF, A=0x00)
    if (m_glyphSizeH > 0)
    {
        uint8* pRow = pBase + pitch * pTail->y + 4 * pTail->x;
        for (int y = 0; y < m_glyphSizeH; ++y)
        {
            uint32* pPix = (uint32*)pRow;
            for (int x = 0; x < m_glyphSizeW; ++x)
            {
                pPix[x] = 0x00FFFFFFu;
            }
            pRow += pitch;
        }
    }

    FT_UInt glyphIdx = FT_Get_Char_Index(m_face, (FT_ULong)_pG->c);
    if (FT_Load_Glyph(m_face, glyphIdx, FT_LOAD_DEFAULT) == 0 &&
        FT_Render_Glyph(m_face->glyph, _aa ? FT_RENDER_MODE_NORMAL : FT_RENDER_MODE_MONO) == 0)
    {
        FT_GlyphSlot glyph = m_face->glyph;
        if (glyph->bitmap.rows != 0)
        {
            int topOffset = (int)((m_face->size->metrics.ascender + 63 - glyph->metrics.horiBearingY) >> 6);
            if (topOffset < 0)
            {
                topOffset = 0;
            }

            int    srcPitch = glyph->bitmap.pitch;
            uint8* pDstRow  = pBase + pitch * (pTail->y + topOffset) + 4 * pTail->x;
            uint8* pSrcRow  = glyph->bitmap.buffer;

            for (unsigned int y = 0; y < glyph->bitmap.rows; ++y)
            {
                switch (glyph->bitmap.pixel_mode)
                {
                case FT_PIXEL_MODE_MONO:
                {
                    uint8  mask = 0x80;
                    uint8* pSrc = pSrcRow;
                    for (unsigned int x = 0; x < glyph->bitmap.width; ++x)
                    {
                        if (mask == 0)
                        {
                            mask = 0x80;
                            ++pSrc;
                        }
                        uint8 bit = (*pSrc) & mask;
                        pDstRow[4 * x + 0] = 0xFF;
                        pDstRow[4 * x + 1] = 0xFF;
                        pDstRow[4 * x + 2] = 0xFF;
                        pDstRow[4 * x + 3] = (bit != 0) ? 0xFF : 0x00;
                        mask >>= 1;
                    }
                    break;
                }
                case FT_PIXEL_MODE_GRAY:
                case FT_PIXEL_MODE_LCD:
                case FT_PIXEL_MODE_LCD_V:
                {
                    for (unsigned int x = 0; x < glyph->bitmap.width; ++x)
                    {
                        pDstRow[4 * x + 0] = 0xFF;
                        pDstRow[4 * x + 1] = 0xFF;
                        pDstRow[4 * x + 2] = 0xFF;
                        pDstRow[4 * x + 3] = pSrcRow[x];
                    }
                    break;
                }
                case FT_PIXEL_MODE_GRAY2:
                {
                    uint8  mask = 0xC0;
                    uint8* pSrc = pSrcRow;
                    uint8* pDst = pDstRow;
                    for (unsigned int x = 0; x < glyph->bitmap.width; ++x)
                    {
                        if (mask == 0)
                        {
                            mask = 0xC0;
                            ++pSrc;
                        }
                        uint8 val = (uint8)((*pSrc) & mask);
                        pDst[0] = 0xFF;
                        pDst[1] = 0xFF;
                        pDst[2] = 0xFF;
                        pDst[3] = (uint8)(63 * (val >> (~(2 * x) & 6)));
                        pDst += 4;
                        mask >>= 2;
                    }
                    break;
                }
                case FT_PIXEL_MODE_GRAY4:
                {
                    uint8  mask = 0xF0;
                    uint8* pSrc = pSrcRow;
                    uint8* pDst = pDstRow;
                    for (unsigned int x = 0; x < glyph->bitmap.width; ++x)
                    {
                        if (mask == 0)
                        {
                            mask = 0xF0;
                            ++pSrc;
                        }
                        uint8 val = (uint8)((*pSrc) & mask);
                        pDst[0] = 0xFF;
                        pDst[1] = 0xFF;
                        pDst[2] = 0xFF;
                        pDst[3] = (uint8)(7 * (val >> (~(4 * x) & 4)));
                        pDst += 4;
                        mask >>= 4;
                    }
                    break;
                }
                default:
                    break;
                }

                pDstRow += pitch;
                pSrcRow += srcPitch;
            }
        }
    }

    Graphics::UpdateRegion(m_texture, pTail->x, pTail->y, m_glyphSizeW, m_glyphSizeH);
    return pTail;
}


// ============================================================================
// Font quad vertex format (24 bytes: UV, Color, XYZ)
// ============================================================================

struct FontVertex
{
#if defined(_WIN32)
    float  x;
    float  y;
    float  z;
    uint32 col;
    float  u;
    float  v;
#else
    float  u;
    float  v;
    uint32 col;
    float  x;
    float  y;
    float  z;
#endif
};
static_assert(sizeof(FontVertex) == 24, "FontVertex size mismatch");

// ============================================================================
// CFontGM constructors, destructor, and lifecycle
// ============================================================================

CFontGM::CFontGM()
{
    s_numGlyphs         = 0;
    s_ppGlyphs          = NULL;
    s_size              = 0;
    s_name              = NULL;
    s_bold              = false;
    s_italic            = false;
    s_last              = 0;
    s_first             = 0;
    s_bw                = 0;
    s_spr               = 0;
    s_FontHeight        = 0;
    s_bh                = 0;
    s_growth            = 0.5f;
    s_pTPE              = NULL;
    s_tex               = -1;
    s_bytes.arr         = NULL;
    s_bytes.length      = 0;
    s_fileMem           = NULL;
    s_ppGlyphCacheEntry = NULL;

    Clear();
}

CFontGM::CFontGM(String name, int size, bool bold, bool italic, int first, int last)
{
    s_first             = 0;
    s_last              = 0;
    s_size              = 0;
    s_name              = NULL;
    s_bold              = false;
    s_italic            = false;
    s_spr               = -1;
    s_bw                = 0;
    s_bh                = 0;
    s_FontHeight        = 0;
    s_numGlyphs         = 0;
    s_ppGlyphs          = NULL;
    s_scaleX            = 1.0f;
    s_scaleY            = 1.0f;
    s_growth            = 0.5f;
    s_pTPE              = NULL;
    s_tex               = -1;
    s_bytes.arr         = NULL;
    s_bytes.length      = 0;
    s_fileMem           = NULL;
    s_ppGlyphCacheEntry = NULL;

    Clear();

    s_name      = YYStrDup(name);
    s_size      = size;
    s_bold      = bold;
    s_italic    = italic;
    s_first     = (first < 0) ? 0 : first;
    s_last      = (last > 255) ? 255 : last;
    s_charset   = 0;
    s_AntiAlias = g_FontAntialias ? 3 : 0;

    CreateIt();
    if (s_tex == -1)
    {
        InitTexture();
    }
}

CFontGM::CFontGM(uint8* _pFontPosAndSize, int first, int last, int nTexture)
{
    s_first             = 0;
    s_last              = 0;
    s_size              = 0;
    s_name              = NULL;
    s_bold              = false;
    s_italic            = false;
    s_spr               = -1;
    s_bw                = 0;
    s_bh                = 0;
    s_FontHeight        = 0;
    s_numGlyphs         = 0;
    s_ppGlyphs          = NULL;
    s_scaleX            = 1.0f;
    s_scaleY            = 1.0f;
    s_growth            = 0.5f;
    s_pTPE              = NULL;
    s_tex               = -1;
    s_bytes.arr         = NULL;
    s_bytes.length      = 0;

    s_name              = YYStrDup("debug");
    s_size              = 10;
    s_bold              = false;
    s_italic            = false;
    s_first             = first;
    s_last              = last;
    s_charset           = 0;
    s_AntiAlias         = 3;
    s_fileMem           = NULL;
    s_ppGlyphCacheEntry = NULL;

    s_numGlyphs = last - first + 1;
    s_ppGlyphs  = (YYGlyph2**)MemoryManager::Alloc((sizeof(YYGlyph2*) + sizeof(YYGlyph2)) * s_numGlyphs, __FILE__, __LINE__, true);

    YYGlyph2* pGlyphs = (YYGlyph2*)&s_ppGlyphs[s_numGlyphs];
    const uint8* pSrc = _pFontPosAndSize;
    for (int ch = s_first, idx = 0; ch <= s_last; ++ch, ++idx)
    {
        s_ppGlyphs[idx] = &pGlyphs[idx];
        pGlyphs[idx].c      = (uint16)ch;
        pGlyphs[idx].x      = pSrc[0];
        pGlyphs[idx].y      = pSrc[1];
        pGlyphs[idx].w      = pSrc[2];
        pGlyphs[idx].h      = pSrc[3];
        pGlyphs[idx].shift  = pSrc[2];
        pGlyphs[idx].offset = 0;
        pGlyphs[idx].count  = 0;
        if (pSrc[3] > s_FontHeight)
        {
            s_FontHeight = pSrc[3];
        }
        pSrc += 4;
    }

    s_pTPE = (YYTPageEntry*)malloc(sizeof(YYTPageEntry));
    s_pTPE->x          = 0;
    s_pTPE->y          = 0;
    s_pTPE->w          = 256;
    s_pTPE->h          = 128;
    s_pTPE->CropWidth  = 256;
    s_pTPE->CropHeight = 128;
    s_pTPE->XOffset    = 0;
    s_pTPE->YOffset    = 0;
    s_pTPE->ow         = 256;
    s_pTPE->oh         = 128;
    s_pTPE->tp         = (int16)nTexture;
}

CFontGM::CFontGM(int ind, const char* pCharacters, bool prop, int sep)
{
    s_first             = 0;
    s_last              = 0;
    s_size              = 0;
    s_name              = NULL;
    s_bold              = false;
    s_italic            = false;
    s_spr               = -1;
    s_bw                = 0;
    s_bh                = 0;
    s_numGlyphs         = 0;
    s_ppGlyphs          = NULL;
    s_scaleX            = 1.0f;
    s_scaleY            = 1.0f;
    s_growth            = 0.5f;
    s_pTPE              = NULL;
    s_tex               = -1;
    s_bytes.arr         = NULL;
    s_bytes.length      = 0;
    s_fileMem           = NULL;
    s_ppGlyphCacheEntry = NULL;

    Clear();

    if (!Sprite_Exists(ind))
    {
        return;
    }

    CSprite* pSpr = Sprite_Data(ind);
    s_spr = ind;

    int charLen = utf8_strlen(pCharacters);
    uint32* pCharCodes = (uint32*)alloca(sizeof(uint32) * (charLen + 2));
    const char* pC = pCharacters;
    bool hasSpace = false;

    for (int i = 0; i < charLen; ++i)
    {
        yywchar ch = utf8_extract_char(&pC);
        pCharCodes[i] = ch;
        if (ch == ' ')
        {
            hasSpace = true;
        }
    }

    int count = (charLen > pSpr->i_numb) ? pSpr->i_numb : charLen;
    if (count < 0)
    {
        count = 0;
    }
    if (!hasSpace)
    {
        pCharCodes[count++] = ' ';
    }

    s_numGlyphs = count;
    s_ppGlyphs  = (YYGlyph2**)MemoryManager::Alloc((sizeof(YYGlyph2*) + sizeof(YYGlyph2)) * count, __FILE__, __LINE__, true);

    YYGlyph2* pGlyphs     = (YYGlyph2*)&s_ppGlyphs[count];
    YYGlyph2* pSpaceGlyph = NULL;
    int       maxShift    = -999;

    for (int i = 0; i < count; ++i)
    {
        YYGlyph2* pG = &pGlyphs[i];
        s_ppGlyphs[i] = pG;

        uint32 ch = pCharCodes[i];
        if (ch == ' ')
        {
            pSpaceGlyph = pG;
        }

        int left  = 0;
        int right = pSpr->i_w;
        if (prop && i < pSpr->i_numb)
        {
            YYRECT* pBB = NULL;
            if (pSpr->i_ppTPE != NULL && pSpr->m_type != 1)
            {
                pBB = new YYRECT();
                YYTPageEntry* pTPE = pSpr->i_ppTPE[i];
                pBB->left   = pTPE->XOffset;
                pBB->right  = pTPE->XOffset + pTPE->CropWidth;
                pBB->top    = pTPE->YOffset;
                pBB->bottom = pTPE->YOffset + pTPE->CropHeight;
            }
            else
            {
                pBB = pSpr->GetBoundingBoxImg(i);
            }
            left  = pBB->left;
            right = pBB->right;
            delete pBB;
        }

        pG->c      = (uint16)ch;
        pG->w      = (int16)i;
        pG->h      = (int16)pSpr->i_h;
        if (pG->h > s_FontHeight)
        {
            s_FontHeight = pG->h;
        }
        pG->shift  = (int16)(sep + right - left);
        pG->offset = (int16)(-left);
        pG->count  = 0;

        if (ch != ' ' && pG->shift >= maxShift)
        {
            maxShift = pG->shift;
        }
    }

    if (!hasSpace && pSpaceGlyph != NULL)
    {
        pSpaceGlyph->shift = (int16)maxShift;
    }

    qsort(s_ppGlyphs, (size_t)s_numGlyphs, sizeof(YYGlyph2*), glyph_cmp);
    s_first = s_ppGlyphs[0]->c;
    s_last  = s_first + s_numGlyphs;
}

CFontGM::CFontGM(YYEmbeddedFont* _pEmbeddedFont)
{
    s_first             = 0;
    s_last              = 0;
    s_size              = 0;
    s_name              = NULL;
    s_bold              = false;
    s_italic            = false;
    s_spr               = -1;
    s_bw                = 0;
    s_bh                = 0;
    s_FontHeight        = 0;
    s_numGlyphs         = 0;
    s_ppGlyphs          = NULL;
    s_scaleX            = 1.0f;
    s_scaleY            = 1.0f;
    s_growth            = 0.5f;
    s_pTPE              = NULL;
    s_tex               = -1;
    s_bytes.arr         = NULL;
    s_bytes.length      = 0;
    s_fileMem           = NULL;
    s_ppGlyphCacheEntry = NULL;

    Clear();

    uint8* pPNGCopy = (uint8*)MemoryManager::Alloc((size_t)_pEmbeddedFont->pngSize, __FILE__, __LINE__, true);
    memcpy(pPNGCopy, _pEmbeddedFont->pPNGData, (size_t)_pEmbeddedFont->pngSize);
    int texIdx = GR_Texture_Create_From_File(pPNGCopy, (uint32)_pEmbeddedFont->pngSize);
    RTexture* pTex = tex_textures.arr[texIdx];

    s_pTPE = (YYTPageEntry*)malloc(sizeof(YYTPageEntry));
    s_pTPE->x          = 0;
    s_pTPE->y          = 0;
    s_pTPE->w          = pTex->w;
    s_pTPE->h          = pTex->h;
    s_pTPE->CropWidth  = pTex->w;
    s_pTPE->CropHeight = pTex->h;
    s_pTPE->XOffset    = 0;
    s_pTPE->YOffset    = 0;
    s_pTPE->ow         = pTex->w;
    s_pTPE->oh         = pTex->h;
    s_pTPE->tp         = (int16)texIdx;

    s_size   = _pEmbeddedFont->size;
    s_bold   = (_pEmbeddedFont->bold != 0);
    s_italic = (_pEmbeddedFont->italic != 0);

    uint32 firstRaw = (uint32)_pEmbeddedFont->first;
    s_first = (int)firstRaw;
    if (((firstRaw >> 16) & 0xFFu) != 0)
    {
        s_charset = (int)((firstRaw >> 16) & 0xFFu);
    }
    if (((firstRaw >> 24) & 0xFFu) != 0)
    {
        s_AntiAlias = (int)(((firstRaw >> 24) & 0xFFu) - 1);
    }
    s_first = (int)(firstRaw & 0xFFFFu);
    s_last  = _pEmbeddedFont->last;

    if (s_pTPE != NULL)
    {
        s_bw = s_pTPE->w;
        s_bh = s_pTPE->h;
    }
    else
    {
        s_bw = 0;
        s_bh = 0;
    }

    s_scaleX     = _pEmbeddedFont->scaleX;
    s_scaleY     = _pEmbeddedFont->scaleY;
    s_FontHeight = 0;
    s_numGlyphs  = _pEmbeddedFont->count;

    size_t allocBytes = (sizeof(YYGlyph2*) + sizeof(YYGlyph2)) * _pEmbeddedFont->count
                      + sizeof(YYKerning) * _pEmbeddedFont->numKernStructs;
    s_ppGlyphs = (YYGlyph2**)MemoryManager::Alloc(allocBytes, __FILE__, __LINE__, true);

    uint8* pWrite = (uint8*)&s_ppGlyphs[_pEmbeddedFont->count];
    for (int i = 0; i < _pEmbeddedFont->count; ++i)
    {
        YYGlyph2* pDst = (YYGlyph2*)pWrite;
        s_ppGlyphs[i] = pDst;

        const YYEmbeddedGlyph& src = _pEmbeddedFont->pGlyphs[i];
        pDst->c      = src.c;
        pDst->x      = src.x;
        pDst->y      = src.y;
        pDst->w      = src.w;
        pDst->h      = src.h;
        pDst->shift  = src.shift;
        pDst->offset = src.offset;
        pDst->count  = src.count;

        pWrite += sizeof(YYGlyph2);
        if (src.count > 0)
        {
            YYKerning* pDstKern = (YYKerning*)pWrite;
            for (int j = 0; j < src.count; ++j)
            {
                pDstKern[j].other  = src.pKerning[j].other;
                pDstKern[j].amount = src.pKerning[j].amount;
            }
            pWrite += sizeof(YYKerning) * src.count;
        }
    }

    s_name = YYStrDup(_pEmbeddedFont->pFontName);
    for (int i = 0; i < _pEmbeddedFont->count; ++i)
    {
        if (s_FontHeight < s_ppGlyphs[i]->h)
        {
            s_FontHeight = s_ppGlyphs[i]->h;
        }
    }
}

CFontGM::~CFontGM()
{
    Clear();
}

void CFontGM::Free()
{
    delete this;
}

// ============================================================================
// CFontGM glyph lookup and FreeType font instantiation
// ============================================================================

YYGlyph2* CFontGM::GetGlyph(int ch)
{
    YYGlyph2* pG  = NULL;
    int       idx = 0;

    if (s_numGlyphs > 0)
    {
        int lo = 0;
        int hi = s_numGlyphs - 1;
        while (lo <= hi)
        {
            idx = lo + (hi - lo) / 2;
            pG  = s_ppGlyphs[idx];
            if (pG->c == ch)
            {
                break;
            }
            if ((int)pG->c < ch)
            {
                lo = idx + 1;
                pG = NULL;
            }
            else
            {
                hi = idx - 1;
                pG = NULL;
            }
        }
    }

    if (pG == NULL && ch != 0x25AF)
    {
        return GetGlyph(0x25AF);
    }

    if (pG != NULL && s_ppGlyphCacheEntry != NULL)
    {
        if (pG->x == -1 && pG->y == -1)
        {
            s_ppGlyphCacheEntry[idx] = s_glyphCache.GetLRUSlot(pG, GraphicsPerf::ms_frameCount, s_AntiAlias != 0);
        }
        if (s_ppGlyphCacheEntry[idx] != NULL)
        {
            s_ppGlyphCacheEntry[idx]->framecount = GraphicsPerf::ms_frameCount;
        }
    }

    return pG;
}

void CFontGM::CreateIt()
{
    s_fileMem = NULL;
    if (LoadSave::SaveFileExists(s_name))
    {
        s_fileMem = (uint8*)LoadSave::ReadSaveFile(s_name, &s_fileSize);
    }
    else if (LoadSave::BundleFileExists(s_name))
    {
        s_fileMem = (uint8*)LoadSave::ReadBundleFile(s_name, &s_fileSize);
    }
    else
    {
        dbg_csol.Output("FreeType :: unable to find font file %s\n", s_name);
        return;
    }

    FT_Face  face = NULL;
    FT_Error err  = FT_New_Memory_Face(g_FreeTypeLibrary, s_fileMem, (FT_Long)s_fileSize, 0, &face);
    if (err != 0)
    {
        dbg_csol.Output("FreeType :: error = %08x(%d) :: Unable to open font file %s\n", err, err, s_name);
        return;
    }

    err = FT_Set_Char_Size(face, 0, (FT_Pos)(s_size << 6), 96, 96);
    if (err != 0)
    {
        dbg_csol.Output("FreeType :: error = %08x(%d) :: Unable to set font pixel size\n", err, err, s_size);
        return;
    }

    err = FT_Select_Charmap(face, FT_ENCODING_UNICODE);
    if (err != 0)
    {
        dbg_csol.Output("FreeType :: error = %08x(%d) :: Unable to select unicode font character map\n", err, err);
        return;
    }

    int maxBearingY = (int)face->size->metrics.ascender;

    FT_UInt  gindex   = 0;
    FT_ULong charcode = FT_Get_First_Char(face, &gindex);
    int      count    = 1;
    while (gindex != 0)
    {
        ++count;
        charcode = FT_Get_Next_Char(face, charcode, &gindex);
    }

    s_numGlyphs = count;
    s_ppGlyphs  = new YYGlyph2*[count];
    memset(s_ppGlyphs, 0, sizeof(YYGlyph2*) * count);

    FT_UInt spaceIdx = FT_Get_Char_Index(face, 32);
    FT_Load_Glyph(face, spaceIdx, FT_LOAD_DEFAULT);

    YYGlyph2* pSpace = new YYGlyph2();
    s_ppGlyphs[0]  = pSpace;
    pSpace->c      = 32;
    pSpace->x      = 0;
    pSpace->y      = 0;
    pSpace->w      = 0;
    pSpace->h      = 0;
    pSpace->offset = 0;
    pSpace->count  = 0;
    pSpace->shift  = (int16)((unsigned int)(face->glyph->metrics.horiAdvance + 63) >> 6);

    FT_ULong* pCharTable = (FT_ULong*)alloca(sizeof(FT_ULong) * count);
    charcode = FT_Get_First_Char(face, &gindex);
    for (int i = 0; gindex != 0; ++i)
    {
        pCharTable[i] = charcode;
        charcode = FT_Get_Next_Char(face, charcode, &gindex);
    }

    bool hasKerning = (face->face_flags & FT_FACE_FLAG_KERNING) != 0;
    charcode = FT_Get_First_Char(face, &gindex);

    int numEntries = 1;
    YYKerning kernV[128];

    while (gindex != 0)
    {
        FT_Load_Glyph(face, gindex, FT_LOAD_DEFAULT);
        FT_GlyphSlot glyph = face->glyph;

        int kernCount = 0;
        if (hasKerning)
        {
            for (int k = 0; k < numEntries; ++k)
            {
                if (pCharTable[k] != charcode)
                {
                    FT_Vector delta;
                    if (FT_Get_Kerning(face, (FT_UInt)pCharTable[k], (FT_UInt)charcode, FT_KERNING_DEFAULT, &delta) == 0 &&
                        delta.x != 0)
                    {
                        kernV[kernCount].other  = (int16)pCharTable[k];
                        kernV[kernCount].amount = (int16)((unsigned int)(delta.x + 63) >> 6);
                        ++kernCount;
                    }
                }
            }
        }

        size_t allocSz = sizeof(YYGlyph2) + sizeof(YYKerning) * kernCount;
        YYGlyph2* pG = (YYGlyph2*)MemoryManager::Alloc(allocSz, __FILE__, __LINE__, true);
        s_ppGlyphs[numEntries] = pG;

        pG->c      = (uint16)charcode;
        pG->w      = (int16)((unsigned int)(glyph->metrics.width + 63) >> 6);
        pG->h      = (int16)((unsigned int)(maxBearingY + 63 + glyph->metrics.height - glyph->metrics.horiBearingY) >> 6);
        pG->shift  = (int16)((unsigned int)(glyph->metrics.horiAdvance + 63) >> 6);
        pG->offset = (int16)((unsigned int)(glyph->metrics.horiBearingX + 63) >> 6);
        pG->x      = -1;
        pG->y      = -1;
        pG->count  = (int16)kernCount;
        if (kernCount > 0)
        {
            memcpy(&pG[1], kernV, sizeof(YYKerning) * kernCount);
        }

        ++numEntries;
        charcode = FT_Get_Next_Char(face, charcode, &gindex);
    }

    qsort(s_ppGlyphs, (size_t)s_numGlyphs, sizeof(YYGlyph2*), sortGlyphs);

    int glyphH = (int)((face->size->metrics.height + 63) >> 6);
    s_FontHeight = glyphH;

    int cellW        = (int)((face->size->metrics.max_advance + 63) >> 6) + 4;
    int cellH        = glyphH + 4;
    int cellArea     = cellW * cellH;
    int targetGlyphs = (g_nFontTextureSize / cellW) * (g_nFontTextureSize / cellH);

    int rangeCount = s_last - s_first;
    if (rangeCount <= 0)
    {
        rangeCount = numEntries;
    }
    rangeCount += 1;

    int texSize = g_nFontTextureSize;
    int chosenSize;
    do
    {
        chosenSize = texSize;
        texSize *= 2;
    }
    while ((chosenSize * chosenSize) / cellArea < targetGlyphs);

    int maxGlyphs = (numEntries > rangeCount) ? rangeCount : numEntries;
    int finalSize;
    do
    {
        finalSize = chosenSize;
        chosenSize >>= 1;
    }
    while ((finalSize * finalSize) / cellArea > 4 * maxGlyphs);

    s_glyphCache.Init(finalSize, finalSize, 16, face, maxGlyphs);

    s_ppGlyphCacheEntry = (YYFTGlyph**)MemoryManager::Alloc(sizeof(YYFTGlyph*) * s_numGlyphs, __FILE__, __LINE__, true);
    memset(s_ppGlyphCacheEntry, 0, sizeof(YYFTGlyph*) * s_numGlyphs);

    s_tex    = s_glyphCache.m_tex;
    s_growth = 0.0f;
}

// ============================================================================
// CFontGM accessors, state management, and loading
// ============================================================================

int CFontGM::GetShift(int ch)
{
    YYGlyph2* pG = GetGlyph(ch);
    return (pG != NULL) ? pG->shift : 0;
}

String CFontGM::GetName()   { return s_name; }
int    CFontGM::GetSize()   { return s_size; }
bool   CFontGM::GetBold()   { return s_bold; }
bool   CFontGM::GetItalic() { return s_italic; }
int    CFontGM::GetFirst()  { return s_first; }
int    CFontGM::GetLast()   { return s_last; }

IYYFont* CFontGM::GetFont()
{
    s_FontHeight = 0;
    TFont* pFont = new TFont();
    pFont->SetName(s_name);
    pFont->SetSize(s_size);
    pFont->SetStyle(0);
    if (s_bold)
    {
        pFont->SetStyle(pFont->GetStyle() | fsBold);
    }
    if (s_italic)
    {
        pFont->SetStyle(pFont->GetStyle() | fsItalic);
    }
    return pFont;
}

intptr_t CFontGM::GetTexture()
{
    if (s_pTPE != NULL)
    {
        return (intptr_t)s_pTPE;
    }
    return (intptr_t)s_tex;
}

void CFontGM::Clear()
{
    if (s_name != NULL)
    {
        MemoryManager::Free(s_name);
        s_name = NULL;
    }

    s_scaleX = 1.0f;
    s_scaleY = 1.0f;
    s_size   = 12;
    s_bold   = false;
    s_italic = false;
    s_first  = 32;
    s_last   = 128;
    s_growth = 0.0f;
    s_spr    = -1;

    if (s_fileMem != NULL)
    {
        MemoryManager::Free(s_fileMem);
        s_fileMem = NULL;
    }

    if (s_glyphCache.m_face != NULL)
    {
        FT_Done_Face(s_glyphCache.m_face);
        for (int i = 0; i < s_numGlyphs; ++i)
        {
            MemoryManager::Free(s_ppGlyphs[i]);
            s_ppGlyphs[i] = NULL;
        }
        s_glyphCache.m_face = NULL;
    }

    if (s_ppGlyphs != NULL)
    {
        MemoryManager::Free(s_ppGlyphs);
        s_ppGlyphs = NULL;
    }

    if (s_ppGlyphCacheEntry != NULL)
    {
        MemoryManager::Free(s_ppGlyphCacheEntry);
        s_ppGlyphCacheEntry = NULL;
    }

    FreeTexture();

    if (s_bytes.arr != NULL)
    {
        MemoryManager::Free(s_bytes.arr);
        s_bytes.arr = NULL;
    }
    s_bytes.arr    = NULL;
    s_bytes.length = 0;
    s_tex          = -1;
    s_FontHeight   = 0;
}

void CFontGM::Assign(CFontGM* obj)
{
    Clear();
    if (obj == NULL)
    {
        return;
    }

    s_name       = YYStrDup(obj->s_name);
    s_size       = obj->s_size;
    s_bold       = obj->s_bold;
    s_italic     = obj->s_italic;
    s_spr        = obj->s_spr;
    s_charset    = obj->s_charset;
    s_AntiAlias  = obj->s_AntiAlias;
    s_first      = obj->s_first;
    s_last       = obj->s_last;
    s_FontHeight = obj->s_FontHeight;
    s_numGlyphs  = obj->s_numGlyphs;
    s_ppGlyphs   = obj->s_ppGlyphs;

    if (s_spr < 0)
    {
        s_bw = obj->s_bw;
        s_bh = obj->s_bh;
        MemoryManager::SetLength((void**)&s_bytes.arr, (size_t)obj->s_bytes.length, __FILE__, __LINE__);
        for (int i = 0; i < s_bytes.length; ++i)
        {
            s_bytes.arr[i] = obj->s_bytes.arr[i];
        }
    }

    InitTexture();
}

bool CFontGM::LoadFromStream(CStream* str)
{
    Clear();

    int ver = str->ReadInteger();
    if (ver != 540 && ver != 800)
    {
        return false;
    }

    if (s_name != NULL)
    {
        MemoryManager::Free(s_name);
        s_name = NULL;
    }
    str->ReadString(s_name);

    s_size   = str->ReadInteger();
    s_bold   = str->ReadBoolean();
    s_italic = str->ReadBoolean();

    uint32 firstRaw = (uint32)str->ReadInteger();
    s_first = (int)firstRaw;
    if (((firstRaw >> 16) & 0xFFu) != 0)
    {
        s_charset = (int)((firstRaw >> 16) & 0xFFu);
    }
    if (((firstRaw >> 24) & 0xFFu) != 0)
    {
        s_AntiAlias = (int)(((firstRaw >> 24) & 0xFFu) - 1);
    }
    s_first      = (int)(firstRaw & 0xFFFFu);
    s_FontHeight = 0;
    s_last       = str->ReadInteger();

    s_numGlyphs = 256;
    s_ppGlyphs  = (YYGlyph2**)MemoryManager::Alloc((sizeof(YYGlyph2*) + sizeof(YYGlyph2)) * 256, __FILE__, __LINE__, true);

    YYGlyph2* pGlyphs = (YYGlyph2*)&s_ppGlyphs[s_numGlyphs];
    for (int i = 0; i < 256; ++i)
    {
        s_ppGlyphs[i]     = &pGlyphs[i];
        pGlyphs[i].c      = (uint16)i;
        pGlyphs[i].x      = (int16)str->ReadInteger();
        pGlyphs[i].y      = (int16)str->ReadInteger();
        pGlyphs[i].w      = (int16)str->ReadInteger();
        pGlyphs[i].h      = (int16)str->ReadInteger();
        pGlyphs[i].shift  = (int16)str->ReadInteger();
        pGlyphs[i].offset = (int16)str->ReadInteger();
        if (s_FontHeight < pGlyphs[i].h)
        {
            s_FontHeight = pGlyphs[i].h;
        }
    }

    s_bw = str->ReadInteger();
    s_bh = str->ReadInteger();
    MemoryManager::SetLength((void**)&s_bytes.arr, (size_t)(s_bw * s_bh), __FILE__, __LINE__);
    s_bytes.length = s_bw * s_bh;

    if (ver == 540)
    {
        CStream* pComp = str->ReadCompressedStream();
        pComp->ReadBuffer(s_bytes.arr, s_bw * s_bh);
        if (pComp != NULL)
        {
            delete pComp;
        }
    }
    else
    {
        CStream* pSub = str->ReadStream();
        pSub->ReadBuffer(s_bytes.arr, s_bw * s_bh);
    }

    return true;
}

bool CFontGM::LoadFromChunk(YYFont* _pFont, uint8* _pBase)
{
    (void)_pBase;

    Clear();

    s_pTPE = (_pFont->tpe != 0)
        ? (YYTPageEntry*)(g_pWADBaseAddress + _pFont->tpe)
        : NULL;

    s_size   = _pFont->size;
    s_bold   = (_pFont->bold != 0);
    s_italic = (_pFont->italic != 0);

    uint32 firstRaw = (uint32)_pFont->first;
    s_first = (int)firstRaw;
    if (((firstRaw >> 16) & 0xFFu) != 0)
    {
        s_charset = (int)((firstRaw >> 16) & 0xFFu);
    }
    if (((firstRaw >> 24) & 0xFFu) != 0)
    {
        s_AntiAlias = (int)(((firstRaw >> 24) & 0xFFu) - 1);
    }
    s_first = (int)(firstRaw & 0xFFFFu);
    s_last  = _pFont->last;

    if (s_pTPE != NULL)
    {
        s_bw = s_pTPE->w;
        s_bh = s_pTPE->h;
    }
    else
    {
        s_bw = 0;
        s_bh = 0;
    }

    s_scaleX     = _pFont->scaleX;
    s_scaleY     = _pFont->scaleY;
    s_FontHeight = 0;
    s_numGlyphs  = _pFont->count;
    s_ppGlyphs   = new YYGlyph2*[s_numGlyphs];

    const char* pFontName = (_pFont->pFontName != 0)
        ? (const char*)(g_pWADBaseAddress + _pFont->pFontName)
        : NULL;
    s_name = YYStrDup(pFontName);

    uint32* pGlyphOffsets = (uint32*)(_pFont + 1);
    for (int i = 0; i < _pFont->count; ++i)
    {
        YYGlyph2* pG = (pGlyphOffsets[i] != 0)
            ? (YYGlyph2*)(g_pWADBaseAddress + pGlyphOffsets[i])
            : NULL;
        s_ppGlyphs[i] = pG;
        if (s_FontHeight < pG->h)
        {
            s_FontHeight = pG->h;
        }
    }

    return true;
}

void CFontGM::InitTexture()
{
    FreeTexture();
    if (s_spr < 0 && s_name != NULL && s_name[0] != '\0')
    {
        s_tex = GR_Texture_Create_Bytes(s_bw, s_bh, &s_bytes);
    }
}

void CFontGM::FreeTexture()
{
    if (s_tex >= 0)
    {
        GR_Texture_Free(s_tex);
    }
    s_tex = -1;
}

// ============================================================================
// CFontGM string measurement & rendering
// ============================================================================

static inline uint32 MakeFontColour(TColor _col, float _alpha)
{
    int a = (int)(_alpha * 255.0f);
    uint32 alphaByte;
    if (a > 255)
    {
        alphaByte = 0xFF000000u;
    }
    else if (a < 0)
    {
        alphaByte = 0u;
    }
    else
    {
        alphaByte = ((uint32)a) << 24;
    }
#if defined(_WIN32)
    return alphaByte | ((_col & 0x0000FFu) << 16) | (_col & 0x00FF00u) | ((_col >> 16) & 0x0000FFu);
#else
    return _col | alphaByte;
#endif
}

void CFontGM::Draw_String(float _x, float _y, yywchar* _pStr, TColor _col, float _alpha)
{
    int len = (int)yywcslen(_pStr);

    if (s_spr >= 0)
    {
        if (Sprite_Exists(s_spr))
        {
            CSprite* pSpr = Sprite_Data(s_spr);
            for (int i = 0; i < len; ++i)
            {
                yywchar ch = _pStr[i];
                if (ch != 0)
                {
                    YYGlyph2* pG = GetGlyph(ch);
                    if (pG != NULL)
                    {
                        if (ch != ' ')
                        {
                            pSpr->Draw(pG->w, _x + (float)pG->offset * s_scaleX, _y, s_scaleX, s_scaleY, 0.0f, _col, _alpha);
                        }
                        _x += (float)pG->shift * s_scaleX;
                    }
                }
            }
        }
        return;
    }

    RTexture* pTex = NULL;
    if (s_pTPE != NULL)
    {
        pTex = tex_textures.arr[s_pTPE->tp];
    }
    else if (s_tex >= 0)
    {
        pTex = tex_textures.arr[s_tex];
    }

    uint32 baseCol = MakeFontColour(_col, _alpha);
    uint32 colTL, colTR, colBR, colBL;
    if (g_MarkVerts)
    {
        colTL = baseCol & 0xFFFEFFFEu;
        colTR = colTL + 1u;
        colBR = colTL + 0x10000u;
        colBL = baseCol | 0x10001u;
    }
    else
    {
        colTL = baseCol;
        colTR = baseCol;
        colBR = baseCol;
        colBL = baseCol;
    }

    for (int i = 0; i < len; ++i)
    {
        if (_pStr[i] == 0)
        {
            continue;
        }
        YYGlyph2* pG = GetGlyph(_pStr[i]);
        if (pG == NULL || pTex == NULL)
        {
            continue;
        }

        FontVertex* pV = (FontVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pTex->tex, sizeof(FontVertex), 6);
        if (pV == NULL)
        {
            return;
        }

        float x0 = _x + (float)pG->offset * s_scaleX;
        float w  = (float)pG->w;
        float h  = (float)pG->h;

        float left   = x0 - s_growth;
        float top    = _y - s_growth;
        float right  = x0 + s_growth + w * s_scaleX;
        float bottom = _y + s_growth + h * s_scaleY;
        float z      = GR_Depth;

        float u0, v0, u1, v1;
        if (s_pTPE != NULL)
        {
            float tx = (float)pG->x + (float)s_pTPE->x;
            float ty = (float)pG->y + (float)s_pTPE->y;
            u0 = (tx - s_growth) * pTex->wt;
            v0 = (ty - s_growth) * pTex->ht;
            u1 = (tx + w + s_growth) * pTex->wt;
            v1 = (ty + h + s_growth) * pTex->ht;
        }
        else
        {
            float tx = (float)pG->x;
            float ty = (float)pG->y;
            u0 = tx * pTex->wt;
            v0 = ty * pTex->ht;
            u1 = (tx + w) * pTex->wt;
            v1 = (ty + h) * pTex->ht;
        }

        pV[0].u = u0; pV[0].v = v0; pV[0].col = colTL; pV[0].x = left;  pV[0].y = top;    pV[0].z = z;
        pV[1].u = u1; pV[1].v = v0; pV[1].col = colTR; pV[1].x = right; pV[1].y = top;    pV[1].z = z;
        pV[2].u = u1; pV[2].v = v1; pV[2].col = colBR; pV[2].x = right; pV[2].y = bottom; pV[2].z = z;
        pV[3].u = u1; pV[3].v = v1; pV[3].col = colBR; pV[3].x = right; pV[3].y = bottom; pV[3].z = z;
        pV[4].u = u0; pV[4].v = v1; pV[4].col = colBL; pV[4].x = left;  pV[4].y = bottom; pV[4].z = z;
        pV[5].u = u0; pV[5].v = v0; pV[5].col = colTL; pV[5].x = left;  pV[5].y = top;    pV[5].z = z;

        _x += (float)pG->shift * s_scaleX;
    }
}

void CFontGM::Draw_String_Transformed(float x, float y, yywchar* str, float xsc, float ysc, float _angle, TColor col, float _alpha)
{
    int    len     = (int)yywcslen(str);
    uint32 baseCol = MakeFontColour(col, _alpha);
    uint32 colTL, colTR, colBR, colBL;

    if (g_MarkVerts)
    {
        colTL = baseCol & 0xFFFEFFFEu;
        colTR = colTL + 1u;
        colBR = colTL + 0x10000u;
        colBL = baseCol | 0x10001u;
    }
    else
    {
        colTL = baseCol;
        colTR = baseCol;
        colBR = baseCol;
        colBL = baseCol;
    }

    if (fabsf(_angle) < 0.001f)
    {
        if (s_spr >= 0)
        {
            if (Sprite_Exists(s_spr))
            {
                CSprite* pSpr = Sprite_Data(s_spr);
                for (int i = 0; i < len; ++i)
                {
                    yywchar ch = str[i];
                    if (ch != 0)
                    {
                        YYGlyph2* pG = GetGlyph(ch);
                        if (pG != NULL)
                        {
                            if (ch != ' ')
                            {
                                pSpr->Draw(pG->w, x + (float)pG->offset * xsc, y, xsc, ysc, _angle, col, _alpha);
                            }
                            x += (float)pG->shift * xsc;
                        }
                    }
                }
            }
            return;
        }

        void* pHwTex = NULL;
        if (s_pTPE != NULL)
        {
            pHwTex = tex_textures.arr[s_pTPE->tp]->tex;
        }
        else if (s_tex >= 0)
        {
            pHwTex = tex_textures.arr[s_tex]->tex;
        }

        for (int i = 0; i < len; ++i)
        {
            if (str[i] == 0)
            {
                continue;
            }
            YYGlyph2* pG = GetGlyph(str[i]);
            if (pG == NULL)
            {
                continue;
            }

            FontVertex* pV = (FontVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pHwTex, sizeof(FontVertex), 6);
            if (pV == NULL)
            {
                return;
            }

            float gx     = x + (float)pG->offset * xsc;
            float left   = gx - s_growth;
            float top    = y - s_growth;
            float right  = gx + (float)pG->w * xsc + s_growth;
            float bottom = y + (float)pG->h * ysc + s_growth;
            float z      = GR_Depth;

            float u0, v0, u1, v1;
            if (s_pTPE != NULL)
            {
                RTexture* pTex = tex_textures.arr[s_pTPE->tp];
                float tx = (float)pG->x + (float)s_pTPE->x;
                float ty = (float)pG->y + (float)s_pTPE->y;
                u0 = (tx - s_growth) * pTex->wt;
                v0 = (ty - s_growth) * pTex->ht;
                u1 = (tx + (float)pG->w + s_growth) * pTex->wt;
                v1 = (ty + (float)pG->h + s_growth) * pTex->ht;
            }
            else
            {
                RTexture* pTex = tex_textures.arr[s_tex];
                float tx = (float)pG->x;
                float ty = (float)pG->y;
                u0 = tx * pTex->wt;
                v0 = ty * pTex->ht;
                u1 = (tx + (float)pG->w) * pTex->wt;
                v1 = (ty + (float)pG->h) * pTex->ht;
            }

            pV[0].u = u0; pV[0].v = v0; pV[0].col = colTL; pV[0].x = left;  pV[0].y = top;    pV[0].z = z;
            pV[1].u = u1; pV[1].v = v0; pV[1].col = colTR; pV[1].x = right; pV[1].y = top;    pV[1].z = z;
            pV[2].u = u1; pV[2].v = v1; pV[2].col = colBR; pV[2].x = right; pV[2].y = bottom; pV[2].z = z;
            pV[3].u = u1; pV[3].v = v1; pV[3].col = colBR; pV[3].x = right; pV[3].y = bottom; pV[3].z = z;
            pV[4].u = u0; pV[4].v = v1; pV[4].col = colBL; pV[4].x = left;  pV[4].y = bottom; pV[4].z = z;
            pV[5].u = u0; pV[5].v = v0; pV[5].col = colTL; pV[5].x = left;  pV[5].y = top;    pV[5].z = z;

            x += (float)pG->shift * xsc;
        }
        return;
    }

    float rad = 0.017453292f * _angle;
    float sa  = sinf(rad);
    float ca  = cosf(rad);
    float sx  = sa * xsc;
    float cx  = ca * xsc;

    if (s_spr >= 0)
    {
        if (Sprite_Exists(s_spr))
        {
            CSprite* pSpr = Sprite_Data(s_spr);
            for (int i = 0; i < len; ++i)
            {
                yywchar ch = str[i];
                if (ch != 0)
                {
                    YYGlyph2* pG = GetGlyph(ch);
                    if (pG != NULL)
                    {
                        if (ch != ' ')
                        {
                            pSpr->Draw(pG->w, x + (float)pG->offset * cx, y - (float)pG->offset * sx, xsc, ysc, _angle, col, _alpha);
                        }
                        x += (float)pG->shift * cx;
                        y -= (float)pG->shift * sx;
                    }
                }
            }
        }
        return;
    }

    void* pHwTex = NULL;
    if (s_pTPE != NULL)
    {
        pHwTex = tex_textures.arr[s_pTPE->tp]->tex;
    }
    else if (s_tex >= 0)
    {
        pHwTex = tex_textures.arr[s_tex]->tex;
    }

    for (int i = 0; i < len; ++i)
    {
        if (str[i] == 0)
        {
            continue;
        }
        YYGlyph2* pG = GetGlyph(str[i]);
        if (pG == NULL)
        {
            continue;
        }

        FontVertex* pV = (FontVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pHwTex, sizeof(FontVertex), 6);
        if (pV == NULL)
        {
            return;
        }

        float w  = (float)pG->w;
        float h  = (float)pG->h;
        float gx = x + (float)pG->offset * cx;
        float gy = y - (float)pG->offset * sx;

        float gw  = w * xsc;
        float gh  = h * ysc;
        float dxW = ca * gw;
        float dyW = -(sa * gw);
        float dxH = sa * gh;
        float dyH = ca * gh;

        float tlX = gx - s_growth;
        float tlY = gy - s_growth;
        float trX = gx + dxW - s_growth;
        float trY = gy + dyW - s_growth;
        float brX = gx + dxW + dxH + s_growth;
        float brY = gy + dyW + dyH + s_growth;
        float blX = gx + dxH + s_growth;
        float blY = gy + dyH + s_growth;
        float z   = GR_Depth;

        float u0, v0, u1, v1;
        if (s_pTPE != NULL)
        {
            RTexture* pTex = tex_textures.arr[s_pTPE->tp];
            float tx = (float)pG->x + (float)s_pTPE->x;
            float ty = (float)pG->y + (float)s_pTPE->y;
            u0 = (tx - s_growth) * pTex->wt;
            v0 = (ty - s_growth) * pTex->ht;
            u1 = (tx + w + s_growth) * pTex->wt;
            v1 = (ty + h + s_growth) * pTex->ht;
        }
        else
        {
            RTexture* pTex = tex_textures.arr[s_tex];
            float tx = (float)pG->x;
            float ty = (float)pG->y;
            u0 = tx * pTex->wt;
            v0 = ty * pTex->ht;
            u1 = (tx + w) * pTex->wt;
            v1 = (ty + h) * pTex->ht;
        }

        pV[0].u = u0; pV[0].v = v0; pV[0].col = colTL; pV[0].x = tlX; pV[0].y = tlY; pV[0].z = z;
        pV[1].u = u1; pV[1].v = v0; pV[1].col = colTR; pV[1].x = trX; pV[1].y = trY; pV[1].z = z;
        pV[2].u = u1; pV[2].v = v1; pV[2].col = colBR; pV[2].x = brX; pV[2].y = brY; pV[2].z = z;
        pV[3].u = u1; pV[3].v = v1; pV[3].col = colBR; pV[3].x = brX; pV[3].y = brY; pV[3].z = z;
        pV[4].u = u0; pV[4].v = v1; pV[4].col = colBL; pV[4].x = blX; pV[4].y = blY; pV[4].z = z;
        pV[5].u = u0; pV[5].v = v0; pV[5].col = colTL; pV[5].x = tlX; pV[5].y = tlY; pV[5].z = z;

        x += (float)pG->shift * cx;
        y -= (float)pG->shift * sx;
    }
}

void CFontGM::Draw_String_Color(float x, float y, yywchar* str, TColor _c1, TColor _c2, TColor _c3, TColor _c4, float alpha)
{
    int   len        = (int)yywcslen(str);
    float totalWidth = (float)TextWidth(str);

    if (s_spr < 0)
    {
        float curX = 0.0f;
        for (int i = 0; i < len; ++i)
        {
            if (str[i] == 0)
            {
                continue;
            }
            YYGlyph2* pG = GetGlyph(str[i]);
            if (pG != NULL)
            {
                TColor c1 = Color_Merge(_c1, _c2, curX / totalWidth);
                TColor c2 = Color_Merge(_c1, _c2, (curX + (float)pG->shift) / totalWidth);
                TColor c3 = Color_Merge(_c4, _c3, (curX + (float)pG->shift) / totalWidth);
                TColor c4 = Color_Merge(_c4, _c3, curX / totalWidth);

                if (s_pTPE != NULL)
                {
                    GR_Texture_Draw_Part_Color(
                        s_pTPE,
                        (float)pG->x, (float)pG->y, (float)pG->w, (float)pG->h,
                        x + (float)pG->offset, y,
                        s_scaleX, s_scaleY, 0.0f,
                        c1, c2, c3, c4, alpha);
                }
                else
                {
                    GR_Texture_Draw_Part_Color(
                        s_tex,
                        (float)pG->x, (float)pG->y, (float)pG->w, (float)pG->h,
                        x + (float)pG->offset, y,
                        1.0f, 1.0f, 0.0f,
                        c1, c2, c3, c4, alpha);
                }
                x    += (float)pG->shift;
                curX += (float)pG->shift;
            }
        }
    }
    else if (Sprite_Exists(s_spr))
    {
        CSprite* pSpr = Sprite_Data(s_spr);
        float curX = 0.0f;
        for (int i = 0; i < len; ++i)
        {
            yywchar ch = str[i];
            if (ch == 0)
            {
                continue;
            }
            YYGlyph2* pG = GetGlyph(ch);
            if (pG != NULL)
            {
                if (ch == ' ')
                {
                    float adv = (float)pG->shift * s_scaleX;
                    x    += adv;
                    curX += adv;
                }
                else
                {
                    TColor c1 = Color_Merge(_c1, _c2, curX / totalWidth);
                    TColor c2 = Color_Merge(_c1, _c2, (curX + (float)pG->shift) / totalWidth);
                    TColor c3 = Color_Merge(_c4, _c3, (curX + (float)pG->shift) / totalWidth);
                    TColor c4 = Color_Merge(_c4, _c3, curX / totalWidth);

                    pSpr->DrawGeneral(
                        pG->w,
                        0.0f, 0.0f, (float)pSpr->i_w, (float)pSpr->i_h,
                        x + (float)pG->offset * s_scaleX, y,
                        s_scaleX, s_scaleY, 0.0f,
                        c1, c2, c3, c4, alpha);

                    curX += (float)pG->shift;
                    x    += (float)pG->shift * s_scaleX;
                }
            }
        }
    }
}

void CFontGM::Draw_String_Transformed_Color(float x, float y, yywchar* str, float xsc, float ysc, float angle, TColor _c1, TColor _c2, TColor _c3, TColor _c4, float alpha)
{
    int   len        = (int)yywcslen(str);
    float totalWidth = (float)TextWidth(str);
    float rad        = 0.017453292f * angle;
    float sa         = sinf(rad);
    float ca         = cosf(rad);

    if (s_spr < 0)
    {
        float curX = 0.0f;
        for (int i = 0; i < len; ++i)
        {
            if (str[i] == 0)
            {
                continue;
            }
            YYGlyph2* pG = GetGlyph(str[i]);
            if (pG != NULL)
            {
                TColor c1 = Color_Merge(_c1, _c2, curX / totalWidth);
                TColor c2 = Color_Merge(_c1, _c2, (curX + (float)pG->shift) / totalWidth);
                TColor c3 = Color_Merge(_c4, _c3, (curX + (float)pG->shift) / totalWidth);
                TColor c4 = Color_Merge(_c4, _c3, curX / totalWidth);

                float gx = x + (ca * (float)pG->offset) * xsc;
                float gy = y - (sa * (float)pG->offset) * xsc;

                if (s_pTPE != NULL)
                {
                    GR_Texture_Draw_Part_Color(
                        s_pTPE,
                        (float)pG->x, (float)pG->y, (float)pG->w, (float)pG->h,
                        gx, gy, xsc, ysc, rad,
                        c1, c2, c3, c4, alpha);
                }
                else
                {
                    GR_Texture_Draw_Part_Color(
                        s_tex,
                        (float)pG->x, (float)pG->y, (float)pG->w, (float)pG->h,
                        gx, gy, xsc, ysc, rad,
                        c1, c2, c3, c4, alpha);
                }

                x    += (ca * (float)pG->shift) * xsc;
                y    -= (sa * (float)pG->shift) * xsc;
                curX += (float)pG->shift;
            }
        }
    }
    else if (Sprite_Exists(s_spr))
    {
        CSprite* pSpr = Sprite_Data(s_spr);
        float sx   = sa * xsc;
        float cx   = ca * xsc;
        float curX = 0.0f;

        for (int i = 0; i < len; ++i)
        {
            yywchar ch = str[i];
            if (ch == 0)
            {
                continue;
            }
            YYGlyph2* pG = GetGlyph(ch);
            if (pG != NULL)
            {
                if (ch == ' ')
                {
                    x += (float)pG->shift * cx;
                    y -= (float)pG->shift * sx;
                }
                else
                {
                    TColor c1 = Color_Merge(_c1, _c2, curX / totalWidth);
                    TColor c2 = Color_Merge(_c1, _c2, (curX + (float)pG->shift) / totalWidth);
                    TColor c3 = Color_Merge(_c4, _c3, (curX + (float)pG->shift) / totalWidth);
                    TColor c4 = Color_Merge(_c4, _c3, curX / totalWidth);

                    pSpr->DrawGeneral(
                        pG->w,
                        0.0f, 0.0f, (float)pSpr->i_w, (float)pSpr->i_h,
                        x + (float)pG->offset * cx, y - (float)pG->offset * sx,
                        xsc, ysc, angle,
                        c1, c2, c3, c4, alpha);

                    x    += (float)pG->shift * cx;
                    y    -= (float)pG->shift * sx;
                    curX += (float)pG->shift;
                }
            }
        }
    }
}

int CFontGM::TextWidth(yywchar* str)
{
    int width = 0;
    if (str != NULL)
    {
        while (*str != 0)
        {
            YYGlyph2* pG = GetGlyph(*str++);
            if (pG != NULL)
            {
                width += pG->shift;
            }
        }
    }
    return width;
}

int CFontGM::TextHeight(yywchar* str)
{
    (void)str;
    return s_FontHeight;
}

// ============================================================================
// Legacy Delphi/C-bridge static wrappers (CFont_*)
// ============================================================================

TPointerToObject CFontGM::CFont_Create()
{
    return (TPointerToObject)(new CFontGM());
}

TPointerToObject CFontGM::CFont_CreateFont(String name, int size, int bold, int italic, int first, int last)
{
    return (TPointerToObject)(new CFontGM(name, size, bold == 1, italic == 1, first, last));
}

void CFontGM::CFont_Free(TPointerToObject instance_handle)
{
    if (instance_handle != NULL)
    {
        delete (CFontGM*)instance_handle;
    }
}

String CFontGM::CFont_GetName(TPointerToObject instance_handle)
{
    return (instance_handle != NULL) ? ((CFontGM*)instance_handle)->s_name : NULL;
}

int CFontGM::CFont_GetSize(TPointerToObject instance_handle)
{
    return (instance_handle != NULL) ? ((CFontGM*)instance_handle)->s_size : 0;
}

int CFontGM::CFont_GetBold(TPointerToObject instance_handle)
{
    return (instance_handle != NULL) ? (int)((CFontGM*)instance_handle)->s_bold : 0;
}

int CFontGM::CFont_GetItalic(TPointerToObject instance_handle)
{
    return (instance_handle != NULL) ? (int)((CFontGM*)instance_handle)->s_italic : 0;
}

int CFontGM::CFont_GetFirst(TPointerToObject instance_handle)
{
    return (instance_handle != NULL) ? ((CFontGM*)instance_handle)->s_first : 0;
}

int CFontGM::CFont_GetLast(TPointerToObject instance_handle)
{
    return (instance_handle != NULL) ? ((CFontGM*)instance_handle)->s_last : 0;
}

void CFontGM::CFont_Clear(TPointerToObject instance_handle)
{
    (void)instance_handle;
}

void CFontGM::CFont_Assign(TPointerToObject instance_handle, void* obj)
{
    if (instance_handle != NULL && obj != NULL)
    {
        ((CFontGM*)instance_handle)->Assign((CFontGM*)obj);
    }
}

int CFontGM::CFont_LoadFromStream(TPointerToObject instance_handle, void* str)
{
    if (instance_handle != NULL && str != NULL)
    {
        return ((CFontGM*)instance_handle)->LoadFromStream((CStream*)str) ? 1 : 0;
    }
    return 0;
}

void CFontGM::CFont_InitTexture(TPointerToObject instance_handle)
{
    if (instance_handle != NULL)
    {
        ((CFontGM*)instance_handle)->InitTexture();
    }
}

void CFontGM::CFont_FreeTexture(TPointerToObject instance_handle)
{
    if (instance_handle != NULL)
    {
        ((CFontGM*)instance_handle)->FreeTexture();
    }
}

void CFontGM::CFont_Draw_String(TPointerToObject _Instance_Handle, float _x, float _y, yywchar* _pStr, TColor _col, float _alpha)
{
    if (_Instance_Handle != NULL)
    {
        ((CFontGM*)_Instance_Handle)->Draw_String(_x, _y, _pStr, _col, _alpha);
    }
}

void CFontGM::CFont_Draw_String_Transformed(TPointerToObject instance_handle, float x, float y, yywchar* str, float xsc, float ysc, float angle, TColor col, float alpha)
{
    if (instance_handle != NULL)
    {
        ((CFontGM*)instance_handle)->Draw_String_Transformed(x, y, str, xsc, ysc, angle, col, alpha);
    }
}

void CFontGM::CFont_Draw_String_Color(TPointerToObject instance_handle, float x, float y, yywchar* str, TColor c1, TColor c2, TColor c3, TColor c4, float alpha)
{
    if (instance_handle != NULL)
    {
        ((CFontGM*)instance_handle)->Draw_String_Color(x, y, str, c1, c2, c3, c4, alpha);
    }
}

void CFontGM::CFont_Draw_String_Transformed_Color(TPointerToObject instance_handle, float x, float y, yywchar* str, float xsc, float ysc, float angle, TColor c1, TColor c2, TColor c3, TColor c4, float alpha)
{
    if (instance_handle != NULL)
    {
        ((CFontGM*)instance_handle)->Draw_String_Transformed_Color(x, y, str, xsc, ysc, angle, c1, c2, c3, c4, alpha);
    }
}

int CFontGM::CFont_TextWidth(TPointerToObject instance_handle, yywchar* str)
{
    if (instance_handle != NULL)
    {
        return ((CFontGM*)instance_handle)->TextWidth(str);
    }
    return 0;
}

int CFontGM::CFont_TextHeight(TPointerToObject instance_handle, yywchar* str)
{
    if (instance_handle != NULL)
    {
        return ((CFontGM*)instance_handle)->TextHeight(str);
    }
    return 0;
}
