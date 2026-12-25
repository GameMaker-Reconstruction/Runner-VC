// ============================================================================
// Files/Runner/Linux/Runner_FormM.cpp
// ============================================================================

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/Runner/Runner_Form.h"

// Display name override defined in Files/Platform/Linux/TFormM.cpp
extern char* g_pIniDisplayName;

// ============================================================================
// Linux platform helpers (0x0063bc30 .. 0x0063bce9)
// ============================================================================

unsigned int LocalRandom(unsigned int& _z, unsigned int& _w)
{
    _z = 36969u * (_z & 0xFFFFu) + (_z >> 16);
    _w = 18000u * (_w & 0xFFFFu) + (_w >> 16);
    return (_z << 16) | (_w & 0xFFFFu);
}

void DecryptWad(char* _pFileBuffer, int _size)
{
    (void)_pFileBuffer;
    (void)_size;
}

void SetPriority()
{
}

char* YYGetFileName()
{
    return NULL;
}

void Platform_SetupM(IniFile* _pIni)
{
    Key* pKey = _pIni->GetKey("Linux", "DisplayName");
    if (pKey != NULL)
    {
        g_pIniDisplayName = pKey->m_pValue;
        dbg_csol.Output("INI DisplayName=%s\n", g_pIniDisplayName);
    }
}
