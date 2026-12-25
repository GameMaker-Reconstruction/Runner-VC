#ifndef __GRAPHICS_BITMAP32_H__
#define __GRAPHICS_BITMAP32_H__

// ============================================================================
// Files/Graphics/Graphics_Bitmap32.h
// Defines 32-bit RGBA/BGRA software bitmap representation (CBitmap32),
// TDWordArray, DynamicArrayOfCBitmap32, and color merging utility.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

class CStream;
struct IBitmap;

#ifndef __defined_TColor__
#define __defined_TColor__
typedef unsigned int TColor;
#endif

#ifndef __defined_PYYRECT__
#define __defined_PYYRECT__
typedef tagYYRECT* PYYRECT;
#endif

// ============================================================================
// Dynamic DWORD pixel buffer descriptor (Files/Graphics/Graphics_Bitmap32.h:25)
// ============================================================================

struct TDWordArray
{
    /* +0x0000 */ int     length;
    /* +0x0004 */ uint32* arr;
};

typedef TDWordArray* PDWordArray;

YY_LAYOUT_ASSERT(sizeof(TDWordArray) == 8, "TDWordArray size mismatch");
YY_LAYOUT_ASSERT(offsetof(TDWordArray, length) == 0x00, "TDWordArray::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TDWordArray, arr)    == 0x04, "TDWordArray::arr offset mismatch");

// ============================================================================
// 32-bit software bitmap class (Files/Graphics/Graphics_Bitmap32.h:35)
// ============================================================================

class CBitmap32
{
public:
    /* +0x0000 */ // vptr$CBitmap32
    /* +0x0004 */ bool        s_created;
    /* +0x0008 */ int         s_w;
    /* +0x000c */ int         s_h;
    /* +0x0010 */ TDWordArray s_data;

    void Assign(CBitmap32* from);

    CBitmap32()
    {
        s_created     = false;
        s_w           = 0;
        s_h           = 0;
        s_data.length = 0;
        s_data.arr    = NULL;
    }

    virtual ~CBitmap32();

    void __Free();

    CBitmap32(CStream* str);
    CBitmap32(CBitmap32* bb32);
    CBitmap32(CBitmap32* bb32, int x, int y, int w, int h);
    CBitmap32(int w, int h, TColor col);
    CBitmap32(int w, int h, TColor col1, TColor col2, int kind);
    CBitmap32(IBitmap* bbb, bool masked, bool smooth, bool usealpha);
    CBitmap32(IBitmap* bbb, bool masked, bool smooth);
    CBitmap32(int dum24, IBitmap* bbb, bool masked, bool smooth);
    CBitmap32(IBitmap* bbb, bool masked, bool smooth, int dum32);

    int         GetWidth();
    int         GetHeight();
    PDWordArray GetData();

    void     RemoveBackground();
    void     SmoothEdges();
    void     ImproveBoundary();
    void     SetAlpha(int alpha);
    void     SetAlphaFromBitmap(CBitmap32* bbb);
    void     Stretch(int neww, int newh);
    PYYRECT  BoundingBox();
    IBitmap* CreateBitmap24();
    IBitmap* CreateBitmap32();
    bool     SaveToStream(CStream* str);
    bool     SaveToFile(const char* file_name);
};

YY_LAYOUT_ASSERT(sizeof(CBitmap32) == 24, "CBitmap32 size mismatch");
YY_LAYOUT_ASSERT(offsetof(CBitmap32, s_created) == 0x04, "CBitmap32::s_created offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CBitmap32, s_w)       == 0x08, "CBitmap32::s_w offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CBitmap32, s_h)       == 0x0c, "CBitmap32::s_h offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CBitmap32, s_data)    == 0x10, "CBitmap32::s_data offset mismatch");

// ============================================================================
// Dynamic array of CBitmap32 pointers (Files/Graphics/Graphics_Bitmap32.h:99)
// ============================================================================

#ifndef __defined_DynamicArrayOfCBitmap32__
#define __defined_DynamicArrayOfCBitmap32__
struct DynamicArrayOfCBitmap32
{
    /* +0x0000 */ int         length;
    /* +0x0004 */ CBitmap32** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCBitmap32) == 8, "DynamicArrayOfCBitmap32 size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCBitmap32, length) == 0x00, "DynamicArrayOfCBitmap32::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCBitmap32, arr)    == 0x04, "DynamicArrayOfCBitmap32::arr offset mismatch");
#endif

// ============================================================================
// Bitmap32 namespace helper (Files/Graphics/Graphics_Bitmap32.cpp:72)
// ============================================================================

namespace Graphics_Bitmap32
{
    TColor Color_Merge(TColor col1, TColor col2, double value);
}

#endif // __GRAPHICS_BITMAP32_H__
