// ============================================================================
// Files/Language/Language_Manager.cpp
// ============================================================================

#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Runner/YYFile.h"
#include "Files/Language/Language_Manager.h"

// WAD base pointer defined in Files/Runner/Runner_Form.cpp
extern uint8* g_pWADBaseAddress;

// ============================================================================
// CLangMan static storage definitions
// ============================================================================

int        CLangMan::m_NumLanguages    = 0;
int        CLangMan::m_NumStrings      = 0;
char**     CLangMan::m_StringIDs       = NULL;
CLanguage* CLangMan::m_pLanguages      = NULL;
int        CLangMan::m_nActiveLanguage = -1;

// ============================================================================
// CLangMan implementation (0x0074cb50 .. 0x0074ce5b)
// ============================================================================

void CLangMan::Language_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    YYLanguages* pLangs = (YYLanguages*)_pChunk;
    m_NumLanguages = pLangs->numlanguages;
    m_NumStrings   = pLangs->numstrings;

    if (m_NumLanguages > 0 && m_NumStrings > 0)
    {
        m_pLanguages = (CLanguage*)MemoryManager::Alloc(
            sizeof(CLanguage) * (size_t)m_NumLanguages,
            __FILE__, __LINE__, true);
        m_StringIDs = (char**)MemoryManager::Alloc(
            sizeof(char*) * (size_t)m_NumStrings,
            __FILE__, __LINE__, true);

        uint32* pStrIDOffsets = (uint32*)(pLangs + 1);
        for (int i = 0; i < m_NumStrings; ++i)
        {
            uint32 off = pStrIDOffsets[i];
            m_StringIDs[i] = (off != 0) ? (char*)(g_pWADBaseAddress + off) : NULL;
        }

        uint8* pEntry = (uint8*)(pStrIDOffsets + m_NumStrings);
        size_t stride = sizeof(YYLanguage) + (size_t)m_NumStrings * sizeof(uint32);

        for (int i = 0; i < m_NumLanguages; ++i)
        {
            YYLanguage* pLang = (YYLanguage*)(pEntry + (size_t)i * stride);
            m_pLanguages[i].pLang    = (pLang->lang != 0) ? (char*)(g_pWADBaseAddress + pLang->lang) : NULL;
            m_pLanguages[i].pRegion  = (pLang->region != 0) ? (char*)(g_pWADBaseAddress + pLang->region) : NULL;
            m_pLanguages[i].pStrings = (char**)MemoryManager::Alloc(
                sizeof(char*) * (size_t)m_NumStrings,
                __FILE__, __LINE__, true);

            uint32* pStrOffsets = (uint32*)(pLang + 1);
            for (int j = 0; j < m_NumStrings; ++j)
            {
                uint32 off = pStrOffsets[j];
                m_pLanguages[i].pStrings[j] = (off != 0) ? (char*)(g_pWADBaseAddress + off) : NULL;
            }
        }

        m_nActiveLanguage = 0;
    }
    else
    {
        m_NumLanguages    = 0;
        m_NumStrings      = 0;
        m_nActiveLanguage = -1;
    }
}

void CLangMan::SetActiveLanguage(char* _pLang, char* _pRegion)
{
    if (_pLang == NULL || _pRegion == NULL)
    {
        return;
    }

    if (m_NumLanguages == 0)
    {
        return;
    }

    int bestMatch = -1;
    for (int i = 0; i < m_NumLanguages; ++i)
    {
        if (strcmp(_pLang, m_pLanguages[i].pLang) == 0)
        {
            if (strcmp(_pRegion, m_pLanguages[i].pRegion) == 0)
            {
                bestMatch = i;
                break;
            }

            if (m_pLanguages[i].pRegion[0] == '\0')
            {
                bestMatch = i;
            }
            else if (bestMatch == -1)
            {
                bestMatch = i;
            }
        }
    }

    m_nActiveLanguage = (bestMatch != -1) ? bestMatch : 0;
}

void CLangMan::GetActiveLanguage(const char** _ppLangOut, const char** _ppRegionOut)
{
    if (_ppLangOut == NULL || _ppRegionOut == NULL)
    {
        return;
    }

    if (m_nActiveLanguage >= 0 && m_nActiveLanguage < m_NumLanguages)
    {
        *_ppLangOut   = YYStrDup(m_pLanguages[m_nActiveLanguage].pLang);
        *_ppRegionOut = YYStrDup(m_pLanguages[m_nActiveLanguage].pRegion);
    }
    else
    {
        *_ppLangOut   = NULL;
        *_ppRegionOut = NULL;
    }
}
