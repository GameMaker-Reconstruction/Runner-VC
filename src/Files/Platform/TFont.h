#ifndef __TFONT_H__
#define __TFONT_H__

// ============================================================================
// Files/Platform/TFont.h
// Concrete TFont implementation of IYYFont.
// ============================================================================

#include "Files/Platform/IFont.h"

// ============================================================================
// TFont (sizeof == 0x18 / 24 bytes on i386)
// ============================================================================
class TFont : public IYYFont
{
protected:
    TColor       m_color;
    String       m_name;
    int          m_size;
    unsigned int m_style;
    void*        m_hFont;

    void         Create();

public:
    TFont();
    virtual ~TFont();

    virtual TColor       GetColor();
    virtual void         SetColor(TColor c);
    virtual String       GetName();
    virtual void         SetName(String name);
    virtual int          GetSize();
    virtual void         SetSize(int sz);
    virtual void         SetStyle(unsigned int fs);
    virtual unsigned int GetStyle();
    virtual void*        GetYYHandle();

    virtual void         Assign(IYYFont* fnt);
};

YY_LAYOUT_ASSERT(sizeof(TFont) == 24, "TFont size mismatch");

#endif // __TFONT_H__
