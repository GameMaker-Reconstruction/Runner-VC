// ============================================================================
// Files/Platform/TFont.cpp
// Platform-independent TFont methods (TFont::~TFont and TFont::Create are
// implemented in Files/Platform/Linux/TFontM.cpp).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Platform/IFont.h"
#include "Files/Platform/TFont.h"

TFont::TFont()
{
    m_name  = NULL;
    m_color = 0;
    m_style = 0;
    m_size  = 0;
    m_hFont = NULL;
}

TColor TFont::GetColor()
{
    return m_color;
}

void TFont::SetColor(TColor c)
{
    m_color = c;
    Create();
}

String TFont::GetName()
{
    return m_name;
}

void TFont::SetName(String name)
{
    if (m_name != NULL)
    {
        YYFree(m_name);
    }
    m_name = YYStrDup(name);
    Create();
}

int TFont::GetSize()
{
    return m_size;
}

void TFont::SetSize(int sz)
{
    m_size = sz;
    Create();
}

void TFont::SetStyle(unsigned int fs)
{
    m_style = fs;
    Create();
}

unsigned int TFont::GetStyle()
{
    return m_style;
}

void* TFont::GetYYHandle()
{
    return m_hFont;
}

void TFont::Assign(IYYFont* fnt)
{
    m_color = fnt->GetColor();
    if (m_name != NULL)
    {
        YYFree(m_name);
    }
    m_name  = YYStrDup(fnt->GetName());
    m_size  = fnt->GetSize();
    m_style = fnt->GetStyle();
    Create();
    m_hFont = fnt->GetYYHandle();
}
