// ============================================================================
// Files/Support/Mac/Support_FileM.cpp
// macOS file, path, and directory support helpers.
// ============================================================================

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/LoadSave.h"
#include "Files/Support/Support_File.h"
#include "Mac_Runner/InterfaceFuncs.h"

extern "C" const char* utf8_strrchr(const char* _str, int _c1, int _c2);

String tempmain = NULL;
String tempdir  = NULL;

bool File_ShellExecute(String _filename, String _arguments, String _workingdir)
{
    (void)_filename;
    (void)_arguments;
    (void)_workingdir;
    return false;
}

bool File_Execute(String _progname, String _arguments, String _workingdir, bool wait)
{
    (void)_progname;
    (void)_arguments;
    (void)_workingdir;
    (void)wait;
    return false;
}

bool CreateTempDir(String mainname)
{
    (void)mainname;
    return true;
}

void MakeTempDir()
{
}

void DestroyTempDir()
{
}

String File_TempDir()
{
    return YYStrDup(tempdir);
}

String File_TempFile(String ext)
{
    char buff[1024];
    memset(buff, 0, sizeof(buff));

    do
    {
        snprintf(buff, sizeof(buff), "%s\\a%d%s", tempdir, (int)YYRandom(100000), ext);
    }
    while (LoadSave::SaveFileExists(buff) || LoadSave::BundleFileExists(buff));

    return YYStrDup(buff);
}

bool FileExists(String fname)
{
    if (LoadSave::SaveFileExists(fname))
    {
        return true;
    }
    return LoadSave::BundleFileExists(fname);
}

void INITIALIZE_Support_File()
{
}

void FINALIZE_Support_File()
{
}

void DestroyDir(String dir)
{
    iDeleteDirectory(dir);
}

String ExtractFilePath(String fn)
{
    const char* pSlash = utf8_strrchr(fn, '\\', '/');
    if (pSlash != NULL)
    {
        int len = (int)(pSlash - fn);
        if (len > 0)
        {
            char* dest = (char*)MemoryManager::Alloc((size_t)(len + 1), __FILE__, __LINE__, true);
            strncpy(dest, fn, (size_t)len);
            dest[len] = '\0';
            if (dest != NULL)
            {
                return dest;
            }
        }
    }
    return YYStrDup("");
}

String ExtractFileDrive(String fn)
{
    return YYStrDup(fn);
}

String ExtractFileName(String fn)
{
    const char* pSlash = utf8_strrchr(fn, '\\', '/');
    if (pSlash != NULL)
    {
        return YYStrDup(pSlash + 1);
    }
    return YYStrDup(fn);
}

String ExtractFileExt(String fn)
{
    const char* pDot = utf8_strrchr(fn, '.', '.');
    if (pDot != NULL)
    {
        return YYStrDup(pDot);
    }
    return YYStrDup("");
}

bool IsPathDelimiter(String S, int Index)
{
    if (Index <= 0 || Index >= (int)strlen(S))
    {
        return false;
    }
    char c = S[Index];
    return (c == '/' || c == '\\');
}

String ExcludeTrailingPathDelimiter(String S)
{
    char* p   = (char*)S;
    int   len = (int)strlen(p);
    if (len > 1)
    {
        char c = p[len - 1];
        if (c == '/' || c == '\\')
        {
            p[strlen(p) - 1] = '\0';
        }
    }
    return p;
}

bool ForceDirectories(String Dir)
{
    if (Dir == NULL || *Dir == '\0')
    {
        return false;
    }

    Dir = ExcludeTrailingPathDelimiter(Dir);

    if (strlen(Dir) < 3 || DirectoryExists(Dir))
    {
        return true;
    }

    String parent = ExtractFilePath(Dir);
    if (strcmp(parent, Dir) == 0)
    {
        return true;
    }

    bool res = ForceDirectories(ExtractFilePath(Dir));
    if (!DirectoryExists(Dir))
    {
        res = (mkdir(Dir, 0775) == 0);
    }

    return res;
}
