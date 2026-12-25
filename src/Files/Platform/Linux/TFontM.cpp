// ============================================================================
// Files/Platform/Linux/TFontM.cpp
// Linux platform-specific TFont methods (~TFont and Create).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Platform/IFont.h"
#include "Files/Platform/TFont.h"

TFont::~TFont()
{
    MemoryManager::Free(m_name);
    m_name = NULL;
}

void TFont::Create()
{
}
