// ============================================================================
// Files/Runner/Mac/Runner_FormM.cpp
// macOS platform-specific runner bootstrap, PRNG, and INI metadata setup.
// ============================================================================

#include <stdlib.h>
#include "Platform/common.h"
#include "Files/Base/IniFile.h"
#include "Files/Runner/Runner_Form.h"
#include "Mac_Runner/InterfaceFuncs.h"

int g_MajorVersion = 1;
int g_MinorVersion = 0;
int g_BuildVersion = 0;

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
    const char* pPlatform = "Mac";

    Key* pDisplayName = _pIni->GetKey(pPlatform, "DisplayName");
    if (pDisplayName != NULL)
    {
        PropagateGameName(pDisplayName->m_pValue);
    }

    Key* pCopyrightMessage = _pIni->GetKey(pPlatform, "Copyright");
    if (pCopyrightMessage != NULL)
    {
        PropagateCopyright(pCopyrightMessage->m_pValue);
    }

    Key* pMajorVersion = _pIni->GetKey(pPlatform, "MajorVersion");
    if (pMajorVersion != NULL)
    {
        g_MajorVersion = atoi(pMajorVersion->m_pValue);
    }

    Key* pMinorVersion = _pIni->GetKey(pPlatform, "MinorVersion");
    if (pMinorVersion != NULL)
    {
        g_MinorVersion = atoi(pMinorVersion->m_pValue);
    }

    Key* pBuildVersion = _pIni->GetKey(pPlatform, "BuildVersion");
    if (pBuildVersion != NULL)
    {
        g_BuildVersion = atoi(pBuildVersion->m_pValue);
    }
}
