#ifndef __IFONT_H__
#define __IFONT_H__

// ============================================================================
// Files/Platform/IFont.h
// Font style bitflags and abstract IYYFont interface.
// ============================================================================

#include "Platform/common.h"

#ifndef __defined_TColor__
#define __defined_TColor__
typedef unsigned int TColor;
#endif

enum TFontStyle
{
    fsBold      = 1,
    fsItalic    = 2,
    fsUnderline = 4,
    fsStrikeOut = 8,
};

// ============================================================================
// IYYFont (sizeof == 4 on i386)
// Abstract font interface; vtable order strictly matches _ZTV7IYYFont.
// ============================================================================
struct IYYFont
{
    virtual ~IYYFont() {}

    virtual TColor       GetColor() = 0;
    virtual void         SetColor(TColor c) = 0;
    virtual String       GetName() = 0;
    virtual void         SetName(String name) = 0;
    virtual int          GetSize() = 0;
    virtual void         SetSize(int sz) = 0;
    virtual void         SetStyle(unsigned int fs) = 0;
    virtual unsigned int GetStyle() = 0;
    virtual void         Assign(IYYFont* fnt) = 0;
    virtual void*        GetYYHandle() = 0;
};

YY_LAYOUT_ASSERT(sizeof(IYYFont) == 4, "IYYFont size mismatch");

#endif // __IFONT_H__
