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
    int     length;
    uint32* arr;
};

typedef TDWordArray* PDWordArray;

// ============================================================================
// 32-bit software bitmap class (Files/Graphics/Graphics_Bitmap32.h:35)
// ============================================================================

class CBitmap32
{
public:
    // vptr$CBitmap32
    bool        s_created;
    int         s_w;
    int         s_h;
    TDWordArray s_data;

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

// ============================================================================
// Dynamic array of CBitmap32 pointers (Files/Graphics/Graphics_Bitmap32.h:99)
// ============================================================================

#ifndef __defined_DynamicArrayOfCBitmap32__
#define __defined_DynamicArrayOfCBitmap32__
struct DynamicArrayOfCBitmap32
{
    int         length;
    CBitmap32** arr;
};

#endif

// ============================================================================
// Bitmap32 namespace helper (Files/Graphics/Graphics_Bitmap32.cpp:72)
// ============================================================================

namespace Graphics_Bitmap32
{
    TColor Color_Merge(TColor col1, TColor col2, double value);
}

#endif // __GRAPHICS_BITMAP32_H__
