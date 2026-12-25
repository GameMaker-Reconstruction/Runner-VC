#ifndef __LANGUAGE_MANAGER_H__
#define __LANGUAGE_MANAGER_H__

// ============================================================================
// Files/Language/Language_Manager.h
// Localization string table container (CLanguage) and static language manager
// (CLangMan) populated from the WAD LANG chunk.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// CLanguage (Files/Language/Language_Manager.h:6, sizeof == 12)
// ============================================================================

class CLanguage
{
public:
    char*  pLang;
    char*  pRegion;
    char** pStrings;
};

// ============================================================================
// CLangMan (Files/Language/Language_Manager.h:14, sizeof == 1)
// ============================================================================

class CLangMan
{
private:
    static int        m_NumLanguages;
    static int        m_NumStrings;
    static char**     m_StringIDs;
    static CLanguage* m_pLanguages;
    static int        m_nActiveLanguage;

public:
    static void Language_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
    static void SetActiveLanguage(char* _pLang, char* _pRegion);
    static void GetActiveLanguage(const char** _ppLangOut, const char** _ppRegionOut);
};

#endif // __LANGUAGE_MANAGER_H__
