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
    YYFTGlyph* pNext;
    YYFTGlyph* pPrev;
    YYGlyph2*  pYYGlyph;
    int        x;
    int        y;
    int        framecount;
};

class YYFTGlyphCache
{
public:
    YYFTGlyph* m_pHead;
    YYFTGlyph* m_pTail;
    void*      m_texture;
    int        m_tex;
    int        m_numGlyphs;
    FT_Face    m_face;
    int        m_glyphSizeW;
    int        m_glyphSizeH;
    int        m_w;
    int        m_h;
    int        m_borderW;
    int        m_borderH;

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

class CStream;

// ----------------------------------------------------------------------------
// CFontGM (Files/Font/Font_Class.h:39, sizeof == 144)
// Represents a bitmap, sprite, embedded, or runtime FreeType font asset.
// ----------------------------------------------------------------------------
class CFontGM
{
public:
    String             s_name;
    int                s_size;
    bool               s_bold;
    bool               s_italic;
    int                s_charset;
    int                s_AntiAlias;
    int                s_first;
    int                s_last;
    int                s_spr;
    int                s_bw;
    int                s_bh;
    int                s_FontHeight;
    DynamicArrayOfByte s_bytes;
    int                s_tex;
    YYTPageEntry*      s_pTPE;
    int                s_numGlyphs;
    YYGlyph2**         s_ppGlyphs;
    float              s_scaleX;
    float              s_scaleY;
    float              s_growth;
    uint8*             s_fileMem;
    int                s_fileSize;
    YYFTGlyphCache     s_glyphCache;
    YYFTGlyph**        s_ppGlyphCacheEntry;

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

// ----------------------------------------------------------------------------
// DynamicArrayOfCFontGM (Files/Font/Font_Class.h:163, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfCFontGM
{
    int       length;
    CFontGM** arr;
};

// Global font configuration and utility helpers (Files/Font/Font_Class.cpp)
extern int        g_nFontTextureSize;
extern bool       g_FontAntialias;
extern bool       g_MarkVerts;
extern YYGlyph2** g_ppGlyphs;

size_t yywcslen(const yywchar* _pStr);
int    FindFaceIndex(uint8* _pMem, int _size, FT_Long _style);

#endif // __FONT_CLASS_H__
