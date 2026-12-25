// ============================================================================
// Files/Function/Linux/Function_FileM.cpp
// Linux POSIX glob/iconv implementation of file enumeration and attributes.
// ============================================================================

#include <stdlib.h>
#include <string.h>
#include <glob.h>
#include <iconv.h>
#include <alloca.h>

#include "Files/Function/Function_File.h"

// ----------------------------------------------------------------------------
// CheckAttrib (0x0073b680)
// ----------------------------------------------------------------------------
bool CheckAttrib(double val)
{
    (void)val;
    return true;
}

// ----------------------------------------------------------------------------
// CreateFindData (0x0073b690)
// ----------------------------------------------------------------------------
void CreateFindData(yyFindData* _pFindData, const char* _pSaveFileName, const char* _pBundleFileName, double _attrib)
{
    (void)_attrib;

    char*       pLang     = getenv("LANG");
    const char* pEncoding = "UTF-8";
    if (pLang != NULL)
    {
        pEncoding = strchr(pLang, '.') + 1;
    }

    iconv_t convDes = iconv_open("UTF-8", pEncoding);

    glob_t vglob;
    glob(_pSaveFileName, 0, NULL, &vglob);
    for (size_t i = 0; i < vglob.gl_pathc; ++i)
    {
        const char* pPath = vglob.gl_pathv[i];
        int         idx   = (int)strlen(pPath);
        while (idx >= 0)
        {
            if (pPath[idx] == '/')
            {
                ++idx;
                break;
            }
            if (idx-- <= 0)
            {
                break;
            }
        }

        char*  pSrc    = (char*)(pPath + idx);
        size_t srcLen  = strlen(pSrc) + 1;
        size_t destLen = 3 * srcLen;
        char*  pBuf    = (char*)alloca(destLen);
        char*  pDest   = pBuf;
        iconv(convDes, &pSrc, &srcLen, &pDest, &destLen);
        _pFindData->AddFile(pBuf);
    }

    glob(_pBundleFileName, 0, NULL, &vglob);
    for (size_t i = 0; i < vglob.gl_pathc; ++i)
    {
        const char* pPath = vglob.gl_pathv[i];
        int         idx   = (int)strlen(pPath);
        while (idx >= 0)
        {
            if (pPath[idx] == '/')
            {
                ++idx;
                break;
            }
            if (idx-- <= 0)
            {
                break;
            }
        }

        char*  pSrc    = (char*)(pPath + idx);
        size_t srcLen  = strlen(pSrc) + 1;
        size_t destLen = 3 * srcLen;
        char*  pBuf    = (char*)alloca(destLen);
        char*  pDest   = pBuf;
        iconv(convDes, &pSrc, &srcLen, &pDest, &destLen);
        _pFindData->AddFile(pBuf);
    }

    iconv_close(convDes);
}

// ----------------------------------------------------------------------------
// YYGetFileAttributes (0x0073b8c0)
// ----------------------------------------------------------------------------
int YYGetFileAttributes(const char* _filename, bool _saveArea)
{
    (void)_filename;
    (void)_saveArea;
    return 0;
}
