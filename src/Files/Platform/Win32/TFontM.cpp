// ============================================================================
// Files/Platform/Win32/TFontM.cpp
// Win32 GDI TFont destructor and CreateFontA implementation.
// ============================================================================

#include "Win32/yoyo_typesM.h"

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Platform/IFont.h"
#include "Files/Platform/TFont.h"

TFont::~TFont()
{
    DeleteObject((HGDIOBJ)m_hFont);
    MemoryManager::Free(m_name);
    m_name = NULL;
}

void TFont::Create()
{
    DeleteObject((HGDIOBJ)m_hFont);
    m_hFont = (void*)CreateFontA(
        m_size,
        0,
        0,
        0,
        (m_style & fsBold) ? FW_BOLD : FW_NORMAL,
        (DWORD)(m_style & fsItalic),
        (DWORD)(m_style & fsUnderline),
        (DWORD)(m_style & fsStrikeOut),
        ANSI_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY,
        FF_SWISS,
        m_name);
}
