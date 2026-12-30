// ============================================================================
// Files/Function/Mac/Function_FileM.cpp
// macOS POSIX glob and iconv UTF-8-MAC -> UTF-8 file enumeration helpers.
// ============================================================================

#include <alloca.h>
#include <glob.h>
#include <iconv.h>
#include <stdlib.h>
#include <string.h>

#include "Files/Function/Function_File.h"

bool CheckAttrib(double val)
{
    (void)val;
    return true;
}

void CreateFindData(yyFindData* _pFindData, const char* _pSaveFileName, const char* _pBundleFileName, double _attrib)
{
    (void)_attrib;

    iconv_t convDes = iconv_open("UTF-8", "UTF-8-MAC");

    glob_t vglob;
    memset(&vglob, 0, sizeof(vglob));
    glob(_pSaveFileName, 0, NULL, &vglob);
    for (int i = 0; i < vglob.gl_matchc; ++i)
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
            if (idx <= 0)
            {
                break;
            }
            --idx;
        }

        char*  pSrc    = (char*)(pPath + idx);
        size_t srcLen  = strlen(pSrc) + 1;
        size_t destLen = 3 * srcLen;
        char*  pBuf    = (char*)alloca(destLen);
        char*  pDest   = pBuf;
        iconv(convDes, &pSrc, &srcLen, &pDest, &destLen);
        _pFindData->AddFile(pBuf);
    }
    globfree(&vglob);

    memset(&vglob, 0, sizeof(vglob));
    glob(_pBundleFileName, 0, NULL, &vglob);
    for (int i = 0; i < vglob.gl_matchc; ++i)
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
            if (idx <= 0)
            {
                break;
            }
            --idx;
        }

        char*  pSrc    = (char*)(pPath + idx);
        size_t srcLen  = strlen(pSrc) + 1;
        size_t destLen = 3 * srcLen;
        char*  pBuf    = (char*)alloca(destLen);
        char*  pDest   = pBuf;
        iconv(convDes, &pSrc, &srcLen, &pDest, &destLen);
        _pFindData->AddFile(pBuf);
    }
    globfree(&vglob);

    iconv_close(convDes);
}

int YYGetFileAttributes(const char* _filename, bool _saveArea)
{
    (void)_filename;
    (void)_saveArea;
    return 0;
}
