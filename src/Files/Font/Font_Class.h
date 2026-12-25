#ifndef __FONT_CLASS_H__
#define __FONT_CLASS_H__

#include <stddef.h>
#include <stdint.h>
#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Platform/IFont.h"

// ============================================================================
// Font resource definition, FreeType glyph LRU cache, and text rendering API
// ============================================================================

#ifndef __defined_TPointerToObject__
#define __defined_TPointerToObject__
typedef void* TPointerToObject;
#endif

#include <ft2build.h>
#include FT_FREETYPE_H


#include "Files/Runner/YYFile.h"


struct YYFTGlyph
{
    /* +0x0000 */ YYFTGlyph* pNext;
    /* +0x0004 */ YYFTGlyph* pPrev;
    /* +0x0008 */ YYGlyph2*  pYYGlyph;
    /* +0x000c */ int        x;
    /* +0x0010 */ int        y;
    /* +0x0014 */ int        framecount;
};
YY_LAYOUT_ASSERT(sizeof(YYFTGlyph) == 24, "YYFTGlyph size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyph, pNext) == 0x00, "YYFTGlyph::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyph, pPrev) == 0x04, "YYFTGlyph::pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyph, pYYGlyph) == 0x08, "YYFTGlyph::pYYGlyph offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyph, x) == 0x0c, "YYFTGlyph::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyph, y) == 0x10, "YYFTGlyph::y offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyph, framecount) == 0x14, "YYFTGlyph::framecount offset mismatch");

class YYFTGlyphCache
{
public:
    /* +0x0000 */ YYFTGlyph* m_pHead;
    /* +0x0004 */ YYFTGlyph* m_pTail;
    /* +0x0008 */ void*      m_texture;
    /* +0x000c */ int        m_tex;
    /* +0x0010 */ int        m_numGlyphs;
    /* +0x0014 */ FT_Face    m_face;
    /* +0x0018 */ int        m_glyphSizeW;
    /* +0x001c */ int        m_glyphSizeH;
    /* +0x0020 */ int        m_w;
    /* +0x0024 */ int        m_h;
    /* +0x0028 */ int        m_borderW;
    /* +0x002c */ int        m_borderH;

    YYFTGlyphCache()
    {
        m_pHead      = NULL;
        m_pTail      = NULL;
        m_texture    = NULL;
        m_tex        = -1;
        m_numGlyphs  = 0;
        m_face       = NULL;
        m_glyphSizeW = 0;
        m_glyphSizeH = 0;
        m_w          = 0;
        m_h          = 0;
        m_borderW    = 0;
        m_borderH    = 0;
    }

    ~YYFTGlyphCache()
    {
        Quit();
    }

    void Quit()
    {
        m_texture = NULL;
        m_tex     = -1;
        YYFTGlyph* pCurr = m_pHead;
        while (pCurr != NULL)
        {
            YYFTGlyph* pNext = pCurr->pNext;
            delete pCurr;
            pCurr = pNext;
        }
        m_pHead = NULL;
        m_pTail = NULL;
    }

    void       Init(int _w, int _h, int _glyphSize, FT_Face _face, int MaxGlyphs);
    void       CheckListIntegrity();
    YYFTGlyph* GetLRUSlot(YYGlyph2* _pG, int _frameCount, bool _aa);
};
YY_LAYOUT_ASSERT(sizeof(YYFTGlyphCache) == 48, "YYFTGlyphCache size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_pHead) == 0x00, "YYFTGlyphCache::m_pHead offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_pTail) == 0x04, "YYFTGlyphCache::m_pTail offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_texture) == 0x08, "YYFTGlyphCache::m_texture offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_tex) == 0x0c, "YYFTGlyphCache::m_tex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_numGlyphs) == 0x10, "YYFTGlyphCache::m_numGlyphs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_face) == 0x14, "YYFTGlyphCache::m_face offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_glyphSizeW) == 0x18, "YYFTGlyphCache::m_glyphSizeW offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_glyphSizeH) == 0x1c, "YYFTGlyphCache::m_glyphSizeH offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_w) == 0x20, "YYFTGlyphCache::m_w offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_h) == 0x24, "YYFTGlyphCache::m_h offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_borderW) == 0x28, "YYFTGlyphCache::m_borderW offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYFTGlyphCache, m_borderH) == 0x2c, "YYFTGlyphCache::m_borderH offset mismatch");

class CStream;

// ----------------------------------------------------------------------------
// CFontGM (Files/Font/Font_Class.h:39, sizeof == 144)
// Represents a bitmap, sprite, embedded, or runtime FreeType font asset.
// ----------------------------------------------------------------------------
class CFontGM
{
public:
    /* +0x0004 */ String             s_name;
    /* +0x0008 */ int                s_size;
    /* +0x000c */ bool               s_bold;
    /* +0x000d */ bool               s_italic;
    /* +0x0010 */ int                s_charset;
    /* +0x0014 */ int                s_AntiAlias;
    /* +0x0018 */ int                s_first;
    /* +0x001c */ int                s_last;
    /* +0x0020 */ int                s_spr;
    /* +0x0024 */ int                s_bw;
    /* +0x0028 */ int                s_bh;
    /* +0x002c */ int                s_FontHeight;
    /* +0x0030 */ DynamicArrayOfByte s_bytes;
    /* +0x0038 */ int                s_tex;
    /* +0x003c */ YYTPageEntry*      s_pTPE;
    /* +0x0040 */ int                s_numGlyphs;
    /* +0x0044 */ YYGlyph2**         s_ppGlyphs;
    /* +0x0048 */ float              s_scaleX;
    /* +0x004c */ float              s_scaleY;
    /* +0x0050 */ float              s_growth;
    /* +0x0054 */ uint8*             s_fileMem;
    /* +0x0058 */ int                s_fileSize;
    /* +0x005c */ YYFTGlyphCache     s_glyphCache;
    /* +0x008c */ YYFTGlyph**        s_ppGlyphCacheEntry;

    YYGlyph2* GetGlyph(int ch);
    void      CreateIt();
    void      Draw_Char(float x, float y, float alpha, TColor col, char ch);

    CFontGM();
    CFontGM(String name, int size, bool bold, bool italic, int first, int last);
    CFontGM(uint8* _pFontPosAndSize, int first, int last, int nTexture);
    CFontGM(int ind, const char* pCharacters, bool prop, int sep);
    CFontGM(YYEmbeddedFont* _pEmbeddedFont);
    virtual ~CFontGM();
    void Free();

    int GetShift(int ch);

    static TPointerToObject CFont_Create();
    static TPointerToObject CFont_CreateFont(String name, int size, int bold, int italic, int first, int last);
    static void             CFont_Free(TPointerToObject instance_handle);

    String   GetName();
    int      GetSize();
    bool     GetBold();
    bool     GetItalic();
    int      GetFirst();
    int      GetLast();
    IYYFont* GetFont();
    intptr_t GetTexture();

    static String CFont_GetName(TPointerToObject instance_handle);
    static int    CFont_GetSize(TPointerToObject instance_handle);
    static int    CFont_GetBold(TPointerToObject instance_handle);
    static int    CFont_GetItalic(TPointerToObject instance_handle);
    static int    CFont_GetFirst(TPointerToObject instance_handle);
    static int    CFont_GetLast(TPointerToObject instance_handle);

    void Clear();
    void Assign(CFontGM* obj);
    bool LoadFromStream(CStream* str);
    bool LoadFromChunk(YYFont* _pFont, uint8* _pBase);
    void InitTexture();
    void FreeTexture();
    void Draw_String(float _x, float _y, yywchar* _pStr, TColor _col, float _alpha);
    void Draw_String_Transformed(float x, float y, yywchar* str, float xsc, float ysc, float _angle, TColor col, float _alpha);
    void Draw_String_Color(float x, float y, yywchar* str, TColor _c1, TColor _c2, TColor _c3, TColor _c4, float alpha);
    void Draw_String_Transformed_Color(float x, float y, yywchar* str, float xsc, float ysc, float angle, TColor _c1, TColor _c2, TColor _c3, TColor _c4, float alpha);
    int  TextWidth(yywchar* str);
    int  TextHeight(yywchar* str);

    static void CFont_Clear(TPointerToObject instance_handle);
    static void CFont_Assign(TPointerToObject instance_handle, void* obj);
    static int  CFont_LoadFromStream(TPointerToObject instance_handle, void* str);
    static void CFont_InitTexture(TPointerToObject instance_handle);
    static void CFont_FreeTexture(TPointerToObject instance_handle);
    static void CFont_Draw_String(TPointerToObject _Instance_Handle, float _x, float _y, yywchar* _pStr, TColor _col, float _alpha);
    static void CFont_Draw_String_Transformed(TPointerToObject instance_handle, float x, float y, yywchar* str, float xsc, float ysc, float angle, TColor col, float alpha);
    static void CFont_Draw_String_Color(TPointerToObject instance_handle, float x, float y, yywchar* str, TColor c1, TColor c2, TColor c3, TColor c4, float alpha);
    static void CFont_Draw_String_Transformed_Color(TPointerToObject instance_handle, float x, float y, yywchar* str, float xsc, float ysc, float angle, TColor c1, TColor c2, TColor c3, TColor c4, float alpha);
    static int  CFont_TextWidth(TPointerToObject instance_handle, yywchar* str);
    static int  CFont_TextHeight(TPointerToObject instance_handle, yywchar* str);
};

YY_LAYOUT_ASSERT(sizeof(CFontGM) == 144, "CFontGM size mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_name) == 0x04, "CFontGM::s_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_size) == 0x08, "CFontGM::s_size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_bold) == 0x0c, "CFontGM::s_bold offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_italic) == 0x0d, "CFontGM::s_italic offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_charset) == 0x10, "CFontGM::s_charset offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_AntiAlias) == 0x14, "CFontGM::s_AntiAlias offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_first) == 0x18, "CFontGM::s_first offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_last) == 0x1c, "CFontGM::s_last offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_spr) == 0x20, "CFontGM::s_spr offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_bw) == 0x24, "CFontGM::s_bw offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_bh) == 0x28, "CFontGM::s_bh offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_FontHeight) == 0x2c, "CFontGM::s_FontHeight offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_bytes) == 0x30, "CFontGM::s_bytes offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_tex) == 0x38, "CFontGM::s_tex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_pTPE) == 0x3c, "CFontGM::s_pTPE offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_numGlyphs) == 0x40, "CFontGM::s_numGlyphs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_ppGlyphs) == 0x44, "CFontGM::s_ppGlyphs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_scaleX) == 0x48, "CFontGM::s_scaleX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_scaleY) == 0x4c, "CFontGM::s_scaleY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_growth) == 0x50, "CFontGM::s_growth offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_fileMem) == 0x54, "CFontGM::s_fileMem offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_fileSize) == 0x58, "CFontGM::s_fileSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_glyphCache) == 0x5c, "CFontGM::s_glyphCache offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFontGM, s_ppGlyphCacheEntry) == 0x8c, "CFontGM::s_ppGlyphCacheEntry offset mismatch");

// ----------------------------------------------------------------------------
// DynamicArrayOfCFontGM (Files/Font/Font_Class.h:163, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfCFontGM
{
    /* +0x0000 */ int       length;
    /* +0x0004 */ CFontGM** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCFontGM) == 8, "DynamicArrayOfCFontGM size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCFontGM, length) == 0x00, "DynamicArrayOfCFontGM::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCFontGM, arr) == 0x04, "DynamicArrayOfCFontGM::arr offset mismatch");

// Global font configuration and utility helpers (Files/Font/Font_Class.cpp)
extern int        g_nFontTextureSize;
extern bool       g_FontAntialias;
extern bool       g_MarkVerts;
extern YYGlyph2** g_ppGlyphs;

size_t yywcslen(const yywchar* _pStr);
int    FindFaceIndex(uint8* _pMem, int _size, FT_Long _style);

#endif // __FONT_CLASS_H__
