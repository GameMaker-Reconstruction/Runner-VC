// ============================================================================
// Files/Support/Linux/Support_FileM.cpp
// Linux file, path, and directory support helpers.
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

extern "C" const char* utf8_strrchr(const char* _str, int _c1, int _c2);

// ============================================================================
// File-scope globals (Files/Support/Linux/Support_FileM.cpp:82-83)
// ============================================================================

String tempmain = NULL;
String tempdir  = NULL;

// ============================================================================
// File_ShellExecute (Files/Support/Linux/Support_FileM.cpp:34, 0x00672760)
// ============================================================================

bool File_ShellExecute(String _filename, String _arguments, String _workingdir)
{
    (void)_filename;
    (void)_arguments;
    (void)_workingdir;
    return false;
}

// ============================================================================
// File_Execute (Files/Support/Linux/Support_FileM.cpp:67, 0x00672770)
// ============================================================================

bool File_Execute(String _progname, String _arguments, String _workingdir, bool wait)
{
    (void)_progname;
    (void)_arguments;
    (void)_workingdir;
    (void)wait;
    return false;
}

// ============================================================================
// CreateTempDir (Files/Support/Linux/Support_FileM.cpp:96, 0x00672780)
// ============================================================================

bool CreateTempDir(String mainname)
{
    (void)mainname;
    return true;
}

// ============================================================================
// MakeTempDir (Files/Support/Linux/Support_FileM.cpp:127, 0x00672790)
// ============================================================================

void MakeTempDir()
{
}

// ============================================================================
// DestroyTempDir (Files/Support/Linux/Support_FileM.cpp:139, 0x006727a0)
// ============================================================================

void DestroyTempDir()
{
}

// ============================================================================
// File_TempDir (Files/Support/Linux/Support_FileM.cpp:151, 0x006727b0)
// ============================================================================

String File_TempDir()
{
    return YYStrDup(tempdir);
}

// ============================================================================
// File_TempFile (Files/Support/Linux/Support_FileM.cpp:166, 0x006727d0)
// ============================================================================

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

// ============================================================================
// INITIALIZE_Support_File / FINALIZE_Support_File (0x00672890, 0x006728a0)
// ============================================================================

void INITIALIZE_Support_File()
{
}

void FINALIZE_Support_File()
{
}

// ============================================================================
// DestroyDir (Files/Support/Linux/Support_FileM.cpp:227, 0x006728b0)
// ============================================================================

void DestroyDir(String dir)
{
    (void)dir;
}

// ============================================================================
// GetCurrentDir (Files/Support/Linux/Support_FileM.cpp:231, 0x006728c0)
// ============================================================================

String GetCurrentDir()
{
    char* pResult = (char*)MemoryManager::Alloc(1, __FILE__, __LINE__, false);
    *pResult = '\0';
    return pResult;
}

// ============================================================================
// FileExists (Files/Support/Linux/Support_FileM.cpp:238, 0x00672860)
// ============================================================================

bool FileExists(String fname)
{
    if (LoadSave::SaveFileExists(fname))
    {
        return true;
    }
    return LoadSave::BundleFileExists(fname);
}

// ============================================================================
// DirectoryExists (Files/Support/Linux/Support_FileM.cpp:243, 0x006728f0)
// ============================================================================

bool DirectoryExists(const String _directory)
{
    struct stat stat_buf;
    if (stat(_directory, &stat_buf) == 0 && S_ISDIR(stat_buf.st_mode))
    {
        return true;
    }
    return false;
}

// ============================================================================
// ExtractFilePath (Files/Support/Linux/Support_FileM.cpp:249, 0x00672930)
// ============================================================================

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

// ============================================================================
// ExtractFileDrive (Files/Support/Linux/Support_FileM.cpp:269, 0x006729c0)
// ============================================================================

String ExtractFileDrive(String fn)
{
    return YYStrDup(fn);
}

// ============================================================================
// ExtractFileName (Files/Support/Linux/Support_FileM.cpp:274, 0x006729d0)
// ============================================================================

String ExtractFileName(String fn)
{
    const char* pSlash = utf8_strrchr(fn, '\\', '/');
    if (pSlash != NULL)
    {
        return YYStrDup(pSlash + 1);
    }
    return YYStrDup(fn);
}

// ============================================================================
// ExtractFileExt (Files/Support/Linux/Support_FileM.cpp:287, 0x00672a10)
// ============================================================================

String ExtractFileExt(String fn)
{
    const char* pDot = utf8_strrchr(fn, '.', '.');
    if (pDot != NULL)
    {
        return YYStrDup(pDot);
    }
    return YYStrDup("");
}

// ============================================================================
// IsPathDelimiter (Files/Support/Linux/Support_FileM.cpp:325, 0x00672a50)
// ============================================================================

bool IsPathDelimiter(String S, int Index)
{
    if (Index <= 0 || Index >= (int)strlen(S))
    {
        return false;
    }
    char c = S[Index];
    return (c == '/' || c == '\\');
}

// ============================================================================
// ExcludeTrailingPathDelimiter (Files/Support/Linux/Support_FileM.cpp:338, 0x00672a90)
// ============================================================================

String ExcludeTrailingPathDelimiter(String S)
{
    char* p = (char*)S;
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

// ============================================================================
// ForceDirectories (Files/Support/Linux/Support_FileM.cpp:347, 0x00672ad0)
// ============================================================================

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

    if (ForceDirectories(ExtractFilePath(Dir)))
    {
        return mkdir(Dir, 0775) == 0;
    }

    return false;
}
