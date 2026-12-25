// ============================================================================
// Files/Function/Function_File.cpp
// Binary & text file I/O, directory/path helpers, INI file runtime, HTTP
// async requests, JSON encode/decode, ZIP extraction, CSV loading, and CLI
// parameter GML functions.
// ============================================================================

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Platform/MemoryManager.h"
#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/Buffer/Buffer_Manager.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/Run/Run_Command.h"
#include "Files/Run/Run_Global.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_File.h"
#include "Files/Support/Support_Various.h"
#include "Files/Function/Function_File.h"

extern "C" {
#include "json-c-0.9/json_object.h"
#include "json-c-0.9/json_tokener.h"
#include "json-c-0.9/linkhash.h"
struct json_object* json_object_new_null(void);
}

// Peer JSON object serializer (owned by Files/Code/Code_Main.cpp or VM)
extern json_object* EncodeObject(RValue* pValue);

// ============================================================================
// StFile (Files/Function/Function_File.cpp:256, sizeof == 12)
// ============================================================================

struct StFile
{
    /* +0x0000 */ String name;
    /* +0x0004 */ int    mode;
    /* +0x0008 */ union
    {
        FILE*   file;
        HYYFILE hF;
    };
};

YY_LAYOUT_ASSERT(sizeof(StFile) == 12,             "StFile size mismatch");
YY_LAYOUT_ASSERT(offsetof(StFile, name) == 0x00,   "StFile::name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(StFile, mode) == 0x04,   "StFile::mode offset mismatch");
YY_LAYOUT_ASSERT(offsetof(StFile, file) == 0x08,   "StFile::file offset mismatch");
YY_LAYOUT_ASSERT(offsetof(StFile, hF)   == 0x08,   "StFile::hF offset mismatch");

// ============================================================================
// File-scope globals
// ============================================================================

yyFindData g_yyFindData;
bool       filesrused = false;
char       FileMode[10];
StFile     binfiles[32];
bool       bfilestatus[32];
StFile     textfiles[32];
int        filestatus[32];
IniFile*   g_IniFile = NULL;

static inline bool IsJsonErrorPtr(const json_object* ptr)
{
    return ((uintptr_t)ptr > (uintptr_t)-4000L);
}

// Forward declarations for mutually recursive JSON helpers
json_object* EncodeValue(RValue* pValue);
json_object* EncodeDSMap(CDS_Map* _map);
json_object* EncodeDSList(CDS_List* _list);
json_object* EncodeArray(RValue* pValue);
int          json_parse(json_object* _jobj);
void         json_parse_to_map(json_object* _jobj, CDS_Map* _map);
void         json_parse_array_to_list(json_object* _jobj, char* _key, CDS_List* _pList);

// ============================================================================
// yyFindData methods (0x00703960 .. 0x00703a9f)
// ============================================================================

yyFindData::yyFindData()
{
    m_nCurrentIndex = 0;
    m_numFiles      = 0;
    m_files         = NULL;
}

void yyFindData::Reset()
{
    for (int i = 0; i < m_numFiles; ++i)
    {
        free(m_files[i]);
    }
    free(m_files);
    m_files         = NULL;
    m_nCurrentIndex = 0;
    m_numFiles      = 0;
}

void yyFindData::AddFile(const char* _filename)
{
    if (strcmp(_filename, ".") == 0 || strcmp(_filename, "..") == 0)
    {
        return;
    }

    for (int i = 0; i < m_numFiles; ++i)
    {
        if (strcmp(_filename, m_files[i]) == 0)
        {
            return;
        }
    }

    int    oldCount = m_numFiles;
    char** pOld     = m_files;
    m_numFiles      = oldCount + 1;

    char** pNew = (char**)malloc((size_t)m_numFiles * sizeof(char*));
    if (oldCount > 0)
    {
        memcpy(pNew, pOld, (size_t)oldCount * sizeof(char*));
    }
    free(pOld);

    m_files                 = pNew;
    m_files[m_numFiles - 1] = strdup(_filename);
}

// ============================================================================
// File Find Functions (0x00703aa0 .. 0x00703cf9)
// ============================================================================

void F_FileFindFirst(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    filesrused        = false;

    const char* mask   = YYGetString(arg, 0);
    double      attrib = YYGetReal(arg, 1);

    g_yyFindData.Reset();

    char saveName[1024];
    char bundleName[1024];
    LoadSave::_GetSaveFileName(saveName, sizeof(saveName), mask);
    LoadSave::_GetBundleFileName(bundleName, sizeof(bundleName), mask);
    CreateFindData(&g_yyFindData, saveName, bundleName, attrib);

    if (g_yyFindData.m_nCurrentIndex < g_yyFindData.m_numFiles)
    {
        filesrused = true;
        YYCreateString(&Result, g_yyFindData.m_files[g_yyFindData.m_nCurrentIndex]);
    }
}

void F_FileFindNext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    if (filesrused)
    {
        ++g_yyFindData.m_nCurrentIndex;
        if (g_yyFindData.m_nCurrentIndex < g_yyFindData.m_numFiles)
        {
            YYCreateString(&Result, g_yyFindData.m_files[g_yyFindData.m_nCurrentIndex]);
        }
    }
}

void F_FileFindClose(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    if (filesrused)
    {
        g_yyFindData.Reset();
    }
    filesrused = false;
}

void EnsureDirectoryIsCreated(const char* _filename)
{
    char buf[2048];
    strcpy(buf, _filename);
    char* pSlash = strrchr(buf, '\\');
    if (pSlash == NULL)
    {
        pSlash = strrchr(buf, '/');
    }
    if (pSlash != NULL)
    {
        *pSlash = '\0';
        ForceDirectories(buf);
    }
}

// ============================================================================
// Binary File Functions (0x00703d00 .. 0x00704431)
// ============================================================================

void InitBinFiles()
{
    for (int i = 0; i < 32; ++i)
    {
        bfilestatus[i]   = false;
        binfiles[i].name = NULL;
        binfiles[i].hF   = NULL;
    }
}

void F_FileBinOpen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    int         mode  = YYGetInt32(arg, 1);

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int slot = 1;
    while (slot <= 32 && bfilestatus[slot])
    {
        ++slot;
    }
    if (slot > 32)
    {
        Error_Show_Action("Cannot open another file (maximum exceeded).", false);
        return;
    }

    if (binfiles[slot].hF != NULL)
    {
        if (binfiles[slot].mode == 0 || binfiles[slot].mode == 1 || binfiles[slot].mode == 2)
        {
            LoadSave::fclose(binfiles[slot].hF);
        }
        binfiles[slot].hF = NULL;
        MemoryManager::Free(binfiles[slot].name);
        binfiles[slot].name = NULL;
    }

    char fullPath[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), fname);
    }
    else
    {
        snprintf(FileMode, sizeof(FileMode), "ab+");
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
    }

    if (binfiles[slot].name != NULL)
    {
        YYFree(binfiles[slot].name);
    }
    binfiles[slot].name = YYStrDup(fullPath);

    HYYFILE hF = NULL;
    if (mode == 0)
    {
        snprintf(FileMode, sizeof(FileMode), "rb");
        hF = LoadSave::fopen(fullPath, FileMode);
    }
    else
    {
        if (mode == 1)
        {
            snprintf(FileMode, sizeof(FileMode), "wb");
        }
        else
        {
            snprintf(FileMode, sizeof(FileMode), "rw");
        }
        EnsureDirectoryIsCreated(fullPath);
        hF = LoadSave::fopen(fullPath, FileMode);
    }

    binfiles[slot].hF = hF;
    if (hF != NULL)
    {
        binfiles[slot].mode = mode;
        bfilestatus[slot]   = true;
        Result.val          = (double)slot;
    }
    else
    {
        dbg_csol.Output("Error opening binary file %s\n", fname);
    }
}

void F_FileBinRewrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind >= 1 && ind <= 31 && bfilestatus[ind])
    {
        if (binfiles[ind].hF != NULL)
        {
            LoadSave::fclose(binfiles[ind].hF);
        }
        binfiles[ind].hF = LoadSave::fopen(binfiles[ind].name, "wb+");
        binfiles[ind].hF->pBuff->Seek(eBuffer_Start, 0);
        binfiles[ind].mode = 1;
    }
    else
    {
        Error_Show_Action("Trying to rewrite unopened file.", false);
    }
}

void F_FileBinClose(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind >= 1 && ind <= 31 && bfilestatus[ind])
    {
        LoadSave::fclose(binfiles[ind].hF);
        binfiles[ind].hF = NULL;
        MemoryManager::Free(binfiles[ind].name);
        binfiles[ind].name = NULL;
        bfilestatus[ind]   = false;
    }
    else
    {
        Error_Show_Action("Trying to close unopened file.", false);
    }
}

void F_FileBinSeek(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    int pos = YYGetInt32(arg, 1);
    if (ind >= 1 && ind <= 31 && bfilestatus[ind])
    {
        LoadSave::fseek(binfiles[ind].hF, pos, SEEK_SET);
    }
    else
    {
        Error_Show_Action("File is not opened.", false);
    }
}

void F_FileBinSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind >= 1 && ind <= 31 && bfilestatus[ind])
    {
        Result.kind = VALUE_REAL;
        int curPos  = LoadSave::ftell(binfiles[ind].hF);
        LoadSave::fseek(binfiles[ind].hF, 0, SEEK_END);
        Result.val = (double)LoadSave::ftell(binfiles[ind].hF);
        LoadSave::fseek(binfiles[ind].hF, curPos, SEEK_SET);
    }
    else
    {
        Error_Show_Action("File is not opened.", false);
    }
}

void F_FileBinPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind >= 1 && ind <= 31 && bfilestatus[ind])
    {
        Result.kind = VALUE_REAL;
        Result.val  = (double)LoadSave::ftell(binfiles[ind].hF);
    }
    else
    {
        Error_Show_Action("File is not opened.", false);
    }
}

void F_FileBinReadByte(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind < 1 || ind > 31 || !bfilestatus[ind])
    {
        Error_Show_Action("File is not opened.", false);
        return;
    }

    Result.kind = VALUE_REAL;
    if (binfiles[ind].hF != NULL && binfiles[ind].name != NULL)
    {
        int mode = binfiles[ind].mode;
        if (mode == 0 || mode == 2)
        {
            unsigned char byteVal = 0;
            size_t        nRead   = LoadSave::fread(&byteVal, 1, 1, binfiles[ind].hF);
            Result.val = (double)byteVal;
            if (nRead != 0)
            {
                return;
            }
        }
        else if (mode != 1)
        {
            Result.val = 0.0;
        }
    }

    Error_Show_Action("Error reading byte.", false);
    Result.val = 0.0;
}

void F_FileBinWriteByte(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int           ind     = YYGetInt32(arg, 0);
    unsigned char byteVal = (unsigned char)YYGetInt32(arg, 1);
    if (ind >= 1 && ind <= 31 && bfilestatus[ind])
    {
        if (binfiles[ind].mode == 1 || binfiles[ind].mode == 2)
        {
            LoadSave::fwrite(&byteVal, 1, 1, binfiles[ind].hF);
        }
    }
    else
    {
        Error_Show_Action("File is not opened.", false);
    }
}

// ============================================================================
// Text File Functions (0x00704440 .. 0x007052c1)
// ============================================================================

void InitTextFiles()
{
    for (int i = 0; i < 32; ++i)
    {
        filestatus[i]     = 0;
        textfiles[i].name = NULL;
        textfiles[i].hF   = NULL;
    }
}

void F_FileTextSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    const char* str  = YYGetString(arg, 0);
    int         slot = 1;
    while (slot <= 31 && filestatus[slot] != 0)
    {
        ++slot;
    }
    if (slot > 31)
    {
        Error_Show_Action("Cannot open another file (maximum exceeded).", false);
        return;
    }

    if (textfiles[slot].name != NULL)
    {
        MemoryManager::Free(textfiles[slot].name);
        textfiles[slot].name = NULL;
    }

    if (arg[0].kind == VALUE_STRING)
    {
        HYYFILE hF = new _YYFILE();
        size_t  n  = strlen(str);
        hF->pBuff  = new Buffer_Standard((int)n, eBuffer_Format_Grow, 1);
        memcpy(hF->pBuff->m_pMemory, str, n);
        hF->pName = NULL;

        textfiles[slot].hF = hF;
        char* pLabel       = (char*)MemoryManager::Alloc(15, __FILE__, __LINE__, true);
        strcpy(pLabel, "FileFromString");
        textfiles[slot].name = pLabel;
        filestatus[slot]     = 1;
        Result.val           = (double)slot;
    }
    else
    {
        dbg_csol.Output("ERROR!!! :: wrong type for filename\n");
    }
}

void F_FileTextOpenRead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    const char* fname = YYGetString(arg, 0);
    int         slot  = 1;
    while (slot <= 31 && filestatus[slot] != 0)
    {
        ++slot;
    }
    if (slot > 31)
    {
        Error_Show_Action("Cannot open another file (maximum exceeded).", false);
        return;
    }

    if (textfiles[slot].name != NULL)
    {
        MemoryManager::Free(textfiles[slot].name);
        textfiles[slot].name = NULL;
    }

    char fullPath[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), fname);
    }
    else
    {
        dbg_csol.Output("ERROR!!! :: Failed to open file: %s\n", fname);
        return;
    }

    const char* pDup     = YYStrDup(fullPath);
    textfiles[slot].name = pDup;
    HYYFILE hF           = LoadSave::fopen(pDup, "rt");
    textfiles[slot].hF   = hF;
    if (hF != NULL)
    {
        filestatus[slot] = 1;
        Result.val       = (double)slot;
    }
    else
    {
        dbg_csol.Output("ERROR!!! :: Failed to open file: %s\n", pDup);
    }
}

void F_FileTextOpenWrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    Result.kind       = VALUE_REAL;
    Result.val        = -1.0;

    int slot = 1;
    while (slot <= 31 && filestatus[slot] != 0)
    {
        ++slot;
    }
    if (slot > 31)
    {
        Error_Show_Action("Cannot open another file (maximum exceeded).", false);
        return;
    }

    MemoryManager::Free(textfiles[slot].name);
    textfiles[slot].name = NULL;

    char fullPath[1024];
    LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
    EnsureDirectoryIsCreated(fullPath);

    char* pName = (char*)MemoryManager::Alloc((int)strlen(fullPath) + 1, __FILE__, __LINE__, true);
    strcpy(pName, fullPath);
    textfiles[slot].name = pName;

    HYYFILE hF         = LoadSave::fopen(pName, "w");
    textfiles[slot].hF = hF;
    if (hF != NULL)
    {
        filestatus[slot] = 2;
        Result.val       = (double)slot;
    }
    else
    {
        dbg_csol.Output("ERROR!!! :: Failed to open file: %s\n", pName);
    }
}

void F_FileTextOpenAppend(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    Result.kind       = VALUE_REAL;
    Result.val        = -1.0;

    int slot = 1;
    while (slot <= 31 && filestatus[slot] != 0)
    {
        ++slot;
    }
    if (slot > 31)
    {
        Error_Show_Action("Cannot open another file (maximum exceeded).", false);
        return;
    }

    MemoryManager::Free(textfiles[slot].name);
    textfiles[slot].name = NULL;

    char fullPath[1024];
    LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);

    if (!LoadSave::SaveFileExists(fname) && LoadSave::BundleFileExists(fname))
    {
        HYYFILE hSrc = LoadSave::fopen(fname, "rb");
        HYYFILE hDst = LoadSave::fopen(fullPath, "wb");
        LoadSave::fwrite(hSrc->pBuff->m_pMemory, 1, (size_t)hSrc->pBuff->m_Size, hDst);
        LoadSave::fclose(hSrc);
        LoadSave::fclose(hDst);
    }

    EnsureDirectoryIsCreated(fullPath);

    char* pName = (char*)MemoryManager::Alloc((int)strlen(fullPath) + 1, __FILE__, __LINE__, true);
    strcpy(pName, fullPath);
    textfiles[slot].name = pName;

    HYYFILE hF         = LoadSave::fopen(pName, "a+");
    textfiles[slot].hF = hF;
    if (hF != NULL)
    {
        filestatus[slot] = 2;
        Result.val       = (double)slot;
    }
    else
    {
        dbg_csol.Output("ERROR!!! :: Failed to open file: %s\n", pName);
    }
}

void F_FileTextClose(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind >= 1 && ind <= 31)
    {
        if (filestatus[ind] == 1 || filestatus[ind] == 2)
        {
            MemoryManager::Free(textfiles[ind].name);
            textfiles[ind].name = NULL;
            LoadSave::fclose(textfiles[ind].hF);
            textfiles[ind].hF = NULL;
        }
        filestatus[ind] = 0;
    }
    else
    {
        Error_Show_Action("Trying to close text file that has not been opened.", false);
    }
}

void F_FileTextEof(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind >= 1 && ind <= 31 && filestatus[ind] == 1)
    {
        Result.kind = VALUE_REAL;
        Result.val  = (LoadSave::yyfeof(textfiles[ind].hF) != 0) ? 1.0 : 0.0;
    }
    else
    {
        Error_Show_Action("File is not opened for reading.", false);
    }
}

void F_FileTextEoln(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind >= 1 && ind <= 31 && filestatus[ind] == 1)
    {
        Result.kind = VALUE_REAL;
        Result.val  = (LoadSave::yyfeoln(textfiles[ind].hF) != 0) ? 1.0 : 0.0;
    }
    else
    {
        Error_Show_Action("File is not opened for reading.", false);
    }
}

void F_FileTextReadString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind < 1 || ind > 31 || filestatus[ind] != 1)
    {
        Error_Show_Action("File is not opened for reading.", false);
        return;
    }

    int   cap  = 1024;
    int   len  = 0;
    char* pBuf = (char*)MemoryManager::Alloc(cap, __FILE__, __LINE__, false);

    char ch = 0;
    for (;;)
    {
        ch = LoadSave::fgetc(textfiles[ind].hF);
        if (ch != '\n' && ch != '\r' && ch != (char)EOF)
        {
            if (len >= cap)
            {
                cap  += cap / 2;
                pBuf  = (char*)MemoryManager::ReAlloc(pBuf, cap);
            }
            pBuf[len++] = ch;
        }
        if (LoadSave::yyfeof(textfiles[ind].hF) != 0 || ch == '\n' || ch == '\r')
        {
            break;
        }
    }

    if (ch == '\n' || ch == '\r')
    {
        int pos = LoadSave::ftell(textfiles[ind].hF);
        LoadSave::fseek(textfiles[ind].hF, pos - 1, SEEK_SET);
    }

    if (len >= cap)
    {
        cap += cap / 2;
        pBuf = (char*)MemoryManager::ReAlloc(pBuf, cap);
    }
    pBuf[len] = '\0';

    YYCreateString(&Result, pBuf);
    MemoryManager::Free(pBuf);
}

void F_FileTextReadReal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind >= 1 && ind <= 31 && filestatus[ind] == 1)
    {
        Result.kind = VALUE_REAL;
        LoadSave::freadreal(textfiles[ind].hF, &Result.val);
    }
    else
    {
        Error_Show_Action("File is not opened for reading.", false);
    }
}

void F_FileTextReadLn(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind < 1 || ind > 31 || filestatus[ind] != 1)
    {
        Error_Show_Action("File is not opened for reading.", false);
        return;
    }

    int   cap  = 1024;
    int   len  = 0;
    char* pBuf = (char*)MemoryManager::Alloc(cap, __FILE__, __LINE__, true);
    memset(pBuf, 0, (size_t)cap);

    char ch = 0;
    do
    {
        ch = LoadSave::fgetc(textfiles[ind].hF);
        if (len > cap - 2)
        {
            pBuf = (char*)MemoryManager::ReAlloc(pBuf, cap + 1024);
            memset(pBuf + cap, 0, 1024);
            cap += 1024;
        }
        pBuf[len] = ch;
        if (LoadSave::yyfeof(textfiles[ind].hF) != 0)
        {
            break;
        }
        ++len;
    }
    while (ch != '\n');

    YYCreateString(&Result, pBuf);
    YYFree(pBuf);
}

void F_FileTextWriteString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int         ind = YYGetInt32(arg, 0);
    const char* str = YYGetString(arg, 1);
    if (ind >= 1 && ind <= 31 && filestatus[ind] == 2)
    {
        if (str != NULL)
        {
            LoadSave::fputs(textfiles[ind].hF, str);
        }
    }
    else
    {
        Error_Show_Action("File not opened for writing.", false);
    }
}

void F_FileTextWriteReal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int    ind = YYGetInt32(arg, 0);
    double val = YYGetReal(arg, 1);
    if (ind >= 1 && ind <= 31 && filestatus[ind] == 2)
    {
        char buf[1024];
        memset(buf, 0, sizeof(buf));
        sprintf(buf, "%g ", val);
        LoadSave::fputs(textfiles[ind].hF, buf);
    }
    else
    {
        Error_Show_Action("File not opened for writing.", false);
    }
}

void F_FileTextWriteLn(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (ind >= 1 && ind <= 31 && filestatus[ind] == 2)
    {
        LoadSave::fputs(textfiles[ind].hF, "\n");
    }
    else
    {
        Error_Show_Action("File not opened for writing.", false);
    }
}

// ============================================================================
// Legacy Single-Slot Text File Functions (0x007052d0 .. 0x007058bf)
// ============================================================================

void F_FileOpenRead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    if (filestatus[0] != 0)
    {
        MemoryManager::Free(textfiles[0].name);
        textfiles[0].name = NULL;
        fclose(textfiles[0].file);
        textfiles[0].file = NULL;
    }
    filestatus[0] = 0;

    if (FileExists(fname))
    {
        MemoryManager::Free(textfiles[0].name);
        textfiles[0].name = YYStrDup(fname);
        textfiles[0].file = fopen(textfiles[0].name, "rt");
        filestatus[0]     = 1;
    }
}

void F_FileOpenWrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    if (fname != NULL)
    {
        if (filestatus[0] != 0)
        {
            MemoryManager::Free(textfiles[0].name);
            textfiles[0].name = NULL;
            fclose(textfiles[0].file);
            textfiles[0].file = NULL;
        }
        filestatus[0] = 0;
        MemoryManager::Free(textfiles[0].name);
        textfiles[0].name = YYStrDup(fname);
        textfiles[0].file = fopen(textfiles[0].name, "w+");
        filestatus[0]     = 2;
    }
    else
    {
        Error_Show_Action("Error opening file for writing.", false);
    }
}

void F_FileOpenAppend(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    if (fname != NULL)
    {
        if (filestatus[0] != 0)
        {
            MemoryManager::Free(textfiles[0].name);
            textfiles[0].name = NULL;
            fclose(textfiles[0].file);
            textfiles[0].file = NULL;
        }
        filestatus[0] = 0;
        MemoryManager::Free(textfiles[0].name);
        textfiles[0].name = YYStrDup(fname);
        textfiles[0].file = fopen(textfiles[0].name, "a+");
        filestatus[0]     = 2;
    }
    else
    {
        Error_Show_Action("Error opening file for appending.", false);
    }
}

void F_FileClose(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    if (filestatus[0] != 0)
    {
        fclose(textfiles[0].file);
        textfiles[0].file = NULL;
        MemoryManager::Free(textfiles[0].name);
        textfiles[0].name = NULL;
        filestatus[0]     = 0;
    }
}

void F_FileEof(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    if (filestatus[0] == 1)
    {
        Result.kind = VALUE_REAL;
        Result.val  = (feof(textfiles[0].file) != 0) ? 1.0 : 0.0;
    }
    else
    {
        Error_Show_Action("File is not opened for reading.", false);
    }
}

void F_FileReadString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    if (filestatus[0] == 1)
    {
        char buf[1025];
        memset(buf, 0, sizeof(buf));
        int  len = 0;
        char ch  = 0;
        do
        {
            ch = (char)fgetc(textfiles[0].file);
            if (ch != '\n' && ch != '\r')
            {
                buf[len++] = ch;
            }
        }
        while (feof(textfiles[0].file) == 0 && ch != '\n' && ch != '\r' && len < 1024);

        YYCreateString(&Result, buf);
    }
    else
    {
        Error_Show_Action("File not opened for reading.", false);
    }
}

void F_FileReadReal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    if (filestatus[0] == 1)
    {
        Result.kind = VALUE_REAL;
        int n       = fscanf(textfiles[0].file, "%lf", &Result.val);
        (void)n;
    }
    else
    {
        Error_Show_Action("File not opened for reading.", false);
    }
}

void F_FileReadLn(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    if (filestatus[0] == 1)
    {
        char buf[1025];
        memset(buf, 0, sizeof(buf));
        int  len = 0;
        char ch  = 0;
        do
        {
            ch       = (char)fgetc(textfiles[0].file);
            buf[len] = ch;
            if (feof(textfiles[0].file) != 0 || ch == '\n')
            {
                break;
            }
            ++len;
        }
        while (len < 1024);

        YYCreateString(&Result, buf);
    }
    else
    {
        Error_Show_Action("File not opened for reading.", false);
    }
}

void F_FileWriteString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* str = YYGetString(arg, 0);
    if (filestatus[0] == 2)
    {
        if (str != NULL)
        {
            fputs(str, textfiles[0].file);
        }
    }
    else
    {
        Error_Show_Action("File not opened for writing.", false);
    }
}

void F_FileWriteReal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    double val = YYGetReal(arg, 0);
    if (filestatus[0] == 2)
    {
        fprintf(textfiles[0].file, "%10.4f", val);
    }
    else
    {
        Error_Show_Action("File not opened for writing.", false);
    }
}

void F_FileWriteLn(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    if (filestatus[0] == 2)
    {
        fputc('\n', textfiles[0].file);
    }
    else
    {
        Error_Show_Action("File not opened for writing.", false);
    }
}

// ============================================================================
// Filesystem, Path, Shell, CLI, and Environment Functions (0x007058c0 .. 0x007065ef)
// ============================================================================

void F_FileExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    Result.kind       = VALUE_REAL;
    bool exists       = LoadSave::BundleFileExists(fname) || LoadSave::SaveFileExists(fname);
    Result.val        = exists ? 1.0 : 0.0;
}

void F_FileDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    if (LoadSave::SaveFileExists(fname))
    {
        char savePath[2048];
        LoadSave::_GetSaveFileName(savePath, sizeof(savePath), fname);
        Result.val = (double)LoadSave::RemoveSaveFile(savePath);
    }
}

void F_FileRename(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* oldName = YYGetString(arg, 0);
    const char* newName = YYGetString(arg, 1);
    if (LoadSave::SaveFileExists(oldName))
    {
        char oldPath[2048];
        char newPath[2048];
        LoadSave::_GetSaveFileName(oldPath, sizeof(oldPath), oldName);
        LoadSave::_GetSaveFileName(newPath, sizeof(newPath), newName);
        Result.val = (rename(oldPath, newPath) == 0) ? 1.0 : 0.0;
    }
}

void F_FileCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* srcName = YYGetString(arg, 0);
    const char* dstName = YYGetString(arg, 1);

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    char srcPath[1024];
    srcPath[0] = '\0';
    if (LoadSave::SaveFileExists(srcName))
    {
        LoadSave::_GetSaveFileName(srcPath, sizeof(srcPath), srcName);
    }
    else if (LoadSave::BundleFileExists(srcName))
    {
        LoadSave::_GetBundleFileName(srcPath, sizeof(srcPath), srcName);
    }

    char dstPath[1024];
    LoadSave::_GetSaveFileName(dstPath, sizeof(dstPath), dstName);
    EnsureDirectoryIsCreated(dstPath);

    FILE* fpSrc       = fopen(srcPath, "rb");
    char* pBundleData = NULL;
    int   bundleSize  = 0;
    if (fpSrc != NULL || (pBundleData = LoadSave::ReadBundleFile(srcName, &bundleSize)) != NULL)
    {
        FILE* fpDst = fopen(dstPath, "wb");
        if (fpDst != NULL)
        {
            if (pBundleData != NULL)
            {
                fwrite(pBundleData, 1, (size_t)bundleSize, fpDst);
                MemoryManager::Free(pBundleData);
            }
            else
            {
                char   buf[4096];
                size_t nRead;
                while ((nRead = fread(buf, 1, sizeof(buf), fpSrc)) != 0)
                {
                    fwrite(buf, 1, nRead, fpDst);
                }
                fclose(fpSrc);
            }
            fclose(fpDst);
            Result.val = 0.0;
        }
        else
        {
            dbg_csol.Output("Unable to open destination file %s\n", dstName);
        }
    }
    else
    {
        dbg_csol.Output("Unable to open source file %s\n", srcName);
    }
}

void F_DirectoryExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* dirName = YYGetString(arg, 0);
    Result.kind         = VALUE_REAL;

    char fullPath[1024];
    LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), dirName);
    if (DirectoryExists(fullPath))
    {
        Result.val = 1.0;
    }
    else
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), dirName);
        Result.val = DirectoryExists(fullPath) ? 1.0 : 0.0;
    }
}

void F_DirectoryDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* dirName = YYGetString(arg, 0);
    if (dirName != NULL)
    {
        char fullPath[1024];
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), dirName);
        DestroyDir(fullPath);
    }
}

void F_DirectoryCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* dirName = YYGetString(arg, 0);
    Result.kind         = VALUE_REAL;
    Result.val          = 0.0;

    char fullPath[1024];
    LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), dirName);
    if (ForceDirectories(fullPath))
    {
        Result.val = 1.0;
    }
}

void F_FileAttributes(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    Result.kind       = VALUE_REAL;
    Result.val        = 0.0;

    char fullPath[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
        Result.val = (double)YYGetFileAttributes(fullPath, true);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), fname);
        Result.val = (double)YYGetFileAttributes(fullPath, false);
    }
}

void F_FilenameName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    if (fname != NULL)
    {
        String name = ExtractFileName(fname);
        YYCreateString(&Result, name);
        YYFree(name);
    }
}

void F_FilenamePath(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    if (fname == NULL)
    {
        Error_Show_Action("null string passed to filename_path", true);
        return;
    }

    String pPath = ExtractFilePath(fname);
    size_t len   = strlen(pPath);
    if (len == 0)
    {
        YYFree(pPath);
        char fullPath[1024];
        if (LoadSave::SaveFileExists(fname))
        {
            LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
        }
        else if (LoadSave::BundleFileExists(fname))
        {
            LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), fname);
        }
        else
        {
            return;
        }
        pPath = ExtractFilePath(fullPath);
        len   = strlen(pPath);
    }

    if (len > 0)
    {
        char* pOut = (char*)MemoryManager::Alloc((int)len + 2, __FILE__, __LINE__, true);
        strncpy(pOut, pPath, len);
        pOut[len]     = '/';
        pOut[len + 1] = '\0';
        MemoryManager::Free(pPath);
        YYCreateString(&Result, pOut);
    }
}

void F_FilenameDir(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    if (fname == NULL)
    {
        Error_Show_Action("null string passed to filename_dir", true);
        return;
    }

    char* pPath = (char*)ExtractFilePath(fname);
    if (pPath == NULL)
    {
        return;
    }

    size_t len     = strlen(pPath);
    int    lastIdx = (int)len - 1;
    if (len == 0)
    {
        char fullPath[1024];
        if (LoadSave::SaveFileExists(fname))
        {
            LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
            pPath   = (char*)ExtractFilePath(fullPath);
            lastIdx = (int)strlen(pPath) - 1;
        }
        else if (LoadSave::BundleFileExists(fname))
        {
            LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), fname);
            pPath   = (char*)ExtractFilePath(fullPath);
            lastIdx = (int)strlen(pPath) - 1;
        }
    }

    if (lastIdx > 0 && (pPath[lastIdx] == '/' || pPath[lastIdx] == '\\'))
    {
        pPath[lastIdx] = '\0';
    }

    YYCreateString(&Result, pPath);
    YYFree(pPath);
}

void F_FilenameDrive(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    if (fname != NULL)
    {
        String drv = ExtractFileDrive(fname);
        YYCreateString(&Result, drv);
        YYFree(drv);
    }
}

void F_FilenameExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    if (fname != NULL)
    {
        String ext = ExtractFileExt(fname);
        YYCreateString(&Result, ext);
        YYFree(ext);
    }
}

void F_FilenameChangeExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;

    const char* fname  = YYGetString(arg, 0);
    const char* newExt = YYGetString(arg, 1);
    if (fname != NULL)
    {
        const char* pDot = strrchr(fname, '.');
        char*       pOut = NULL;
        if (pDot != NULL)
        {
            size_t baseLen = (size_t)(pDot - fname);
            size_t extLen  = strlen(newExt);
            pOut = (char*)MemoryManager::Alloc((int)(baseLen + extLen + 2), __FILE__, __LINE__, true);
            strncpy(pOut, fname, baseLen);
            pOut[baseLen] = '\0';
            strcat(pOut, newExt);
        }
        else
        {
            size_t total = strlen(fname) + strlen(newExt) + 2;
            pOut = (char*)MemoryManager::Alloc((int)total, __FILE__, __LINE__, true);
            if (*newExt != '\0' && *newExt != '.')
            {
                snprintf(pOut, total, "%s.%s", fname, newExt);
            }
            else
            {
                snprintf(pOut, total, "%s%s", fname, newExt);
            }
        }

        if (pOut != NULL)
        {
            YYCreateString(&Result, pOut);
            YYFree(pOut);
        }
    }
}

void F_ExecuteProgram(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* prog = YYGetString(arg, 0);
    const char* args = YYGetString(arg, 1);
    bool        wait = YYGetBool(arg, 2);

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    String workDir = GetCurrentDir();
    if (!File_Execute(prog, args, workDir, wait))
    {
        Result.val = -1.0;
        dbg_csol.Output("Cannot execute %s\n", prog);
    }
    MemoryManager::Free(workDir);
}

void F_ExecuteShell(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* fname = YYGetString(arg, 0);
    const char* args  = YYGetString(arg, 1);

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (fname != NULL)
    {
        String workDir = GetCurrentDir();
        if (!File_ShellExecute(fname, args, workDir))
        {
            Result.val = -1.0;
            dbg_csol.Output("Cannot execute %s\n", fname);
        }
        MemoryManager::Free(workDir);
    }
}

int ParamCount()
{
    return g_nArgC;
}

void ParamStr(String& Result, int p)
{
    if (p >= 0 && p < g_nArgC)
    {
        Result = YYStrDup(g_pArgV[p]);
    }
    else
    {
        Result = NULL;
    }
}

void F_ParameterCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)ParamCount();
}

void F_ParameterString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int    idx = YYGetInt32(arg, 0);
    String str = NULL;
    ParamStr(str, idx);
    YYCreateString(&Result, str);
    YYFree(str);
}

void F_EnvironmentGetVariable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;

    char* varName = (char*)YYGetString(arg, 0);
    if (varName != NULL)
    {
        char* pVal = EnvironmentGetVariable(varName);
        YYCreateString(&Result, pVal);
        YYFree(pVal);
    }
}

// ============================================================================
// INI File Functions (0x007065f0 .. 0x00706ea9)
// ============================================================================

double MyStrToFloat(String str)
{
    if (str == NULL)
    {
        return 0.0;
    }
    size_t len = strlen(str);
    if (len == 0 || *str == '\0' || len > 63)
    {
        return 0.0;
    }

    char buf[64];
    memset(buf, 0, sizeof(buf));
    snprintf(buf, sizeof(buf), "%s", str);
    for (char* pComma = strchr(buf, ','); pComma != NULL; pComma = strchr(buf, ','))
    {
        *pComma = '.';
    }
    return strtod(buf, NULL);
}

char* YYGML_ini_close()
{
    char* pOut = NULL;
    if (g_IniFile != NULL)
    {
        pOut = g_IniFile->WriteIniFile();
        delete g_IniFile;
        g_IniFile = NULL;
    }
    return pOut;
}

void F_IniClose(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    char* pOut = YYGML_ini_close();
    YYCreateString(&Result, pOut);
    MemoryManager::Free(pOut);
}

void YYGML_ini_open_from_string(const char* _pContent)
{
    if (g_IniFile != NULL)
    {
        char* pOut = g_IniFile->WriteIniFile();
        MemoryManager::Free(pOut);
        delete g_IniFile;
        g_IniFile = NULL;
    }
    g_IniFile = new IniFile();
    g_IniFile->SetText(_pContent);
}

void F_IniOpenFromString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* str = YYGetString(arg, 0);
    YYGML_ini_open_from_string((str != NULL) ? str : "");
}

void YYGML_ini_open(const char* _pFilename)
{
    if (_pFilename != NULL)
    {
        if (g_IniFile != NULL)
        {
            char* pOut = g_IniFile->WriteIniFile();
            MemoryManager::Free(pOut);
            delete g_IniFile;
            g_IniFile = NULL;
        }
        g_IniFile = new IniFile((char*)_pFilename, false);
    }
}

void F_IniOpen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    YYGML_ini_open(YYGetString(arg, 0));
}

void F_IniReadString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    if (g_IniFile != NULL)
    {
        const char* sec = YYGetString(arg, 0);
        const char* key = YYGetString(arg, 1);
        Key*        pK  = g_IniFile->GetKey(sec, key);
        if (pK != NULL)
        {
            YYCreateString(&Result, pK->m_pValue);
        }
        else
        {
            int   maxLen = 16;
            char* pBase  = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
            char* pCurr  = pBase;
            *pBase       = '\0';
            STRING_RValue(&pCurr, &pBase, &maxLen, &arg[2]);
            YYCreateString(&Result, pBase);
            YYFree(pBase);
        }
    }
    else
    {
        Error_Show_Action("Trying to read from undefined INI file", false);
    }
}

double YYGML_ini_read_real(const char* _pSection, const char* _pKey, double _default)
{
    if (g_IniFile != NULL)
    {
        Key* pK = g_IniFile->GetKey(_pSection, _pKey);
        if (pK != NULL)
        {
            return strtod(pK->m_pValue, NULL);
        }
    }
    else
    {
        Error_Show_Action("Trying to read from undefined INI file", false);
    }
    return _default;
}

void F_IniReadReal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* sec = YYGetString(arg, 0);
    const char* key = YYGetString(arg, 1);
    double      def = YYGetReal(arg, 2);

    Result.kind = VALUE_REAL;
    Result.val  = YYGML_ini_read_real(sec, key, def);
}

void F_IniWriteString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* sec = YYGetString(arg, 0);
    const char* key = YYGetString(arg, 1);
    const char* val = YYGetString(arg, 2);
    if (g_IniFile != NULL)
    {
        g_IniFile->SetKey(sec, key, val);
    }
    else
    {
        Error_Show_Action("Trying to read from undefined INI file", false);
    }
}

void YYGML_ini_write_real(const char* _pSection, const char* _pKey, double _value)
{
    if (g_IniFile != NULL)
    {
        char buf[268];
        snprintf(buf, 256, "%f", _value);
        g_IniFile->SetKey(_pSection, _pKey, buf);
    }
    else
    {
        Error_Show_Action("Trying to read from undefined INI file", false);
    }
}

void F_IniWriteReal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* sec = YYGetString(arg, 0);
    const char* key = YYGetString(arg, 1);
    double      val = YYGetReal(arg, 2);
    YYGML_ini_write_real(sec, key, val);
}

void F_IniKeyExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* sec = YYGetString(arg, 0);
    const char* key = YYGetString(arg, 1);
    if (g_IniFile != NULL)
    {
        Key* pK     = g_IniFile->GetKey(sec, key);
        Result.kind = VALUE_REAL;
        Result.val  = (pK != NULL) ? 1.0 : 0.0;
    }
    else
    {
        Error_Show_Action("Trying to read from undefined INI file", false);
    }
}

void F_IniSectionExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* sec = YYGetString(arg, 0);
    if (g_IniFile != NULL)
    {
        Section* pS = g_IniFile->GetSection(sec);
        Result.kind = VALUE_REAL;
        Result.val  = (pS != NULL) ? 1.0 : 0.0;
    }
    else
    {
        Error_Show_Action("Trying to read from undefined INI file", false);
    }
}

void F_IniKeyDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* sec = YYGetString(arg, 0);
    const char* key = YYGetString(arg, 1);
    if (g_IniFile != NULL)
    {
        g_IniFile->DeleteKey(sec, key);
    }
    else
    {
        Error_Show_Action("Trying to change undefined INI file", false);
    }
}

void F_IniSectionDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* sec = YYGetString(arg, 0);
    if (g_IniFile != NULL)
    {
        g_IniFile->DeleteSection(sec);
    }
    else
    {
        Error_Show_Action("Trying to change undefined INI file", false);
    }
}

// ============================================================================
// HTTP Async Functions & Callbacks (0x00706eb0 .. 0x007079c9)
// ============================================================================

int HttpRequestCallback(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;

    char* pResult = (char*)MemoryManager::Alloc(_pContext->nDownloadOffset + 1, __FILE__, __LINE__, false);
    memcpy(pResult, _pContext->pDownloadBuffer, (size_t)_pContext->nDownloadOffset);
    pResult[_pContext->nDownloadOffset] = '\0';

    *_pMap = CreateDsMap(
        6,
        "id",               (double)_pContext->ID,                         NULL,
        "url",              0.0,                                           _pContext->pFilename,
        "result",           0.0,                                           pResult,
        "http_status",      (double)_pContext->httpStatus,                 NULL,
        "response_headers", (double)_pContext->ResponseHeadersMap,         NULL,
        "status",           (_pContext->nDownloadOffset > 0) ? 0.0 : -1.0, NULL);

    MemoryManager::Free(pResult);
    if (_pContext->pPayload != NULL)
    {
        MemoryManager::Free(_pContext->pPayload);
    }
    return 62;
}

int HttpBufferRequestCallback(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;

    IBuffer* pBuf = (IBuffer*)_pContext->pPayload;
    int      len  = IBuffer::CopyMemoryToBuffer(
        pBuf,
        (unsigned char*)_pContext->pDownloadBuffer,
        _pContext->nDownloadOffset,
        0,
        -1,
        pBuf->m_BufferIndex,
        true,
        false,
        false);
    pBuf->Seek(eBuffer_Start, len);

    *_pMap = CreateDsMap(
        8,
        "id",               (double)_pContext->ID,                         NULL,
        "url",              0.0,                                           _pContext->pFilename,
        "result",           (double)pBuf->m_BufferIndex,                   NULL,
        "http_status",      (double)_pContext->httpStatus,                 NULL,
        "response_headers", (double)_pContext->ResponseHeadersMap,         NULL,
        "contentLength",    (double)_pContext->nDownloadOffset,            NULL,
        "sizeDownloaded",   (double)_pContext->nDownloadOffset,            NULL,
        "status",           (_pContext->nDownloadOffset > 0) ? 0.0 : -1.0, NULL);

    return 62;
}

int HttpGetFileCallback(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;

    bool ok = LoadSave::WriteFile(
        (const char*)_pContext->pPayload,
        (const char*)_pContext->pDownloadBuffer,
        _pContext->nDownloadOffset);

    *_pMap = CreateDsMap(
        6,
        "id",               (double)_pContext->ID,                 NULL,
        "url",              0.0,                                   _pContext->pFilename,
        "result",           0.0,                                   (const char*)_pContext->pPayload,
        "http_status",      (double)_pContext->httpStatus,         NULL,
        "response_headers", (double)_pContext->ResponseHeadersMap, NULL,
        "status",           ok ? 0.0 : -1.0,                       NULL);

    MemoryManager::Free(_pContext->pPayload);
    return 62;
}

void F_HttpPostString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    g_fHttpOutput   = true;
    const char* url = YYGetString(arg, 0);
    const char* str = YYGetString(arg, 1);

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (url != NULL && (strncmp("http://", url, 7) == 0 || strncmp("https://", url, 8) == 0))
    {
        int id = g_HTTP_ID;
        LoadSave::HTTP_Post(url, str, HttpRequestCallback, NULL, NULL);
        Result.val = (double)id;
    }
}

void F_HttpGet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    g_fHttpOutput   = true;
    const char* url = YYGetString(arg, 0);

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (url != NULL && (strncmp("http://", url, 7) == 0 || strncmp("https://", url, 8) == 0))
    {
        int id = g_HTTP_ID;
        LoadSave::HTTP_Get(url, -1, HttpRequestCallback, NULL, NULL);
        Result.val = (double)id;
    }
}

void F_HttpGetFile(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    g_fHttpOutput     = true;
    const char* url   = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (url != NULL && (strncmp("http://", url, 7) == 0 || strncmp("https://", url, 8) == 0))
    {
        char savePath[1024];
        LoadSave::_GetSaveFileName(savePath, sizeof(savePath), fname);
        EnsureDirectoryIsCreated(savePath);

        char* pDest = (char*)MemoryManager::Alloc((int)strlen(savePath) + 1, __FILE__, __LINE__, true);
        strcpy(pDest, savePath);

        int id = g_HTTP_ID;
        LoadSave::HTTP_Get(url, -1, HttpGetFileCallback, NULL, pDest);
        Result.val = (double)id;
    }
}

void F_HttpRequest(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    g_fHttpOutput       = true;
    const char* url     = YYGetString(arg, 0);
    const char* method  = YYGetString(arg, 1);
    int         hdrMap  = YYGetInt32(arg, 2);

    const char* pBodyStr = NULL;
    bool        isBuffer = false;
    int         bufIdx   = -1;

    if ((arg[3].kind & MASK_KIND_RVALUE) == VALUE_STRING &&
        arg[3].pRefString != NULL &&
        arg[3].pRefString->m_thing != NULL)
    {
        pBodyStr = arg[3].pRefString->m_thing;
    }
    else
    {
        isBuffer = true;
        bufIdx   = YYGetInt32(arg, 3);
    }

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int   contentLength = -1;
    char* pHeaders      = NULL;
    {
        DS_AutoMutex lockOuter;
        size_t       totalLen = 1;
        {
            DS_AutoMutex lockInner;
            RValue       keyCopy;
            for (MapStore* pEntry = themaps.arr[hdrMap]->FindFirst();
                 pEntry != NULL;
                 pEntry = themaps.arr[hdrMap]->FindNext(&keyCopy))
            {
                keyCopy       = pEntry->key;
                keyCopy.kind &= MASK_KIND_RVALUE;

                const char* k = NULL;
                if (keyCopy.kind == VALUE_STRING && keyCopy.pRefString != NULL)
                {
                    k = keyCopy.pRefString->m_thing;
                }

                const char* v = NULL;
                if ((pEntry->value.kind & MASK_KIND_RVALUE) == VALUE_STRING && pEntry->value.pRefString != NULL)
                {
                    v = pEntry->value.pRefString->m_thing;
                }

                if (keyCopy.kind == VALUE_STRING && strcmp("Content-Length", k) == 0)
                {
                    contentLength = (int)strtol(v, NULL, 10);
                }

                totalLen += strlen(k) + strlen(v) + 4;
            }
        }

        pHeaders    = (char*)MemoryManager::Alloc((int)totalLen, __FILE__, __LINE__, true);
        pHeaders[0] = '\0';

        RValue keyCopy;
        for (MapStore* pEntry = themaps.arr[hdrMap]->FindFirst();
             pEntry != NULL;
             pEntry = themaps.arr[hdrMap]->FindNext(&keyCopy))
        {
            keyCopy       = pEntry->key;
            keyCopy.kind &= MASK_KIND_RVALUE;

            const char* k = NULL;
            if (keyCopy.kind == VALUE_STRING && keyCopy.pRefString != NULL)
            {
                k = keyCopy.pRefString->m_thing;
            }

            const char* v = NULL;
            if ((pEntry->value.kind & MASK_KIND_RVALUE) == VALUE_STRING && pEntry->value.pRefString != NULL)
            {
                v = pEntry->value.pRefString->m_thing;
            }

            sprintf(&pHeaders[strlen(pHeaders)], "%s%s%s%s", k, ": ", v, "\r\n");
        }
    }

    if (strncmp("http://", url, 7) == 0 || strncmp("https://", url, 8) == 0)
    {
        int id = g_HTTP_ID;
        if (isBuffer)
        {
            IBuffer* pBuf = GetIBuffer(bufIdx);
            if (pBuf == NULL || pBuf->m_BufferIndex == 0)
            {
                LoadSave::HTTP_Request(url, method, pHeaders, NULL, HttpBufferRequestCallback, NULL, pBuf, -1);
            }
            else
            {
                LoadSave::HTTP_Request(url, method, pHeaders, (const char*)pBuf->m_pMemory, HttpRequestCallback, NULL, NULL, contentLength);
            }
        }
        else
        {
            LoadSave::HTTP_Request(url, method, pHeaders, pBodyStr, HttpRequestCallback, NULL, NULL, -1);
        }
        MemoryManager::Free(pHeaders);
        Result.val = (double)id;
    }
}

// ============================================================================
// JSON Encode / Decode Functions (0x007079d0 .. 0x007087be)
// ============================================================================

json_object* EncodeArray(RValue* pValue)
{
    json_object* pArr = json_object_new_array();
    if (pValue->pRefArray != NULL)
    {
        RefDynamicArrayOfRValue* pRef = pValue->pRefArray;
        for (int row = 0; row < pRef->length; ++row)
        {
            DynamicArrayOfRValue* pSub = &pRef->pArray[row];
            for (int col = 0; col < pSub->length; ++col)
            {
                json_object_array_add(pArr, EncodeValue(&pSub->arr[col]));
            }
        }
    }
    return pArr;
}

json_object* EncodeDSList(CDS_List* _list)
{
    json_object* pArr = json_object_new_array();
    for (int i = 0; i < _list->i_numb; ++i)
    {
        json_object_array_add(pArr, EncodeValue(&_list->i_val.arr[i]));
    }
    return pArr;
}

json_object* EncodeDSMap(CDS_Map* _map)
{
    json_object*    pObj   = json_object_new_object();
    Hash<MapStore>* pTable = _map->m_pHashTable;
    for (int b = 0; b <= pTable->m_HashingMask; ++b)
    {
        for (HashNode<MapStore>* pNode = pTable->m_pHashingTable[b].m_pFirst;
             pNode != NULL;
             pNode = pNode->m_pNext)
        {
            MapStore* pEntry = pNode->m_pObj;
            if (pEntry == NULL)
            {
                return pObj;
            }

            char        numBuf[144];
            const char* pKey = NULL;
            if ((pEntry->key.kind & MASK_KIND_RVALUE) == VALUE_STRING && pEntry->key.pRefString != NULL)
            {
                pKey = pEntry->key.pRefString->m_thing;
            }
            if (pEntry->key.kind == VALUE_REAL)
            {
                _itoa((int)pEntry->key.val, numBuf, 10);
                pKey = numBuf;
            }

            json_object_object_add(pObj, pKey, EncodeValue(&pEntry->value));
        }
    }
    return pObj;
}

json_object* EncodeValue(RValue* pValue)
{
    DS_AutoMutex lock;

    uint32 kind = pValue->kind;
    if ((kind & kDS_MapFlag) != 0)
    {
        int idx = (int)pValue->val;
        if (idx < themaps.length && themaps.arr[idx] != NULL)
        {
            return EncodeDSMap(themaps.arr[idx]);
        }
        return NULL;
    }
    else if ((kind & kDS_ListFlag) != 0)
    {
        int idx = (int)pValue->val;
        if (idx < thelists.length && thelists.arr[idx] != NULL)
        {
            return EncodeDSList(thelists.arr[idx]);
        }
        return NULL;
    }

    switch (kind)
    {
        case VALUE_REAL:
            return json_object_new_double(pValue->val);

        case VALUE_STRING:
        {
            const char* pStr = (pValue->pRefString != NULL) ? pValue->pRefString->m_thing : NULL;
            return json_object_new_string(pStr);
        }

        case VALUE_ARRAY:
            return EncodeArray(pValue);

        case VALUE_PTR:
        {
            char buf[32];
            memset(buf, 0, sizeof(buf));
            snprintf(buf, 16, "%p", pValue->ptr);
            return json_object_new_string(buf);
        }

        case VALUE_UNDEFINED:
            return json_object_new_null();

        case VALUE_OBJECT:
            return EncodeObject(pValue);

        case VALUE_INT32:
            return json_object_new_int(pValue->v32);

        case VALUE_INT64:
            return json_object_new_int((int)pValue->v64);

        case VALUE_BOOL:
            return json_object_new_boolean(pValue->val != 0.0 ? 1 : 0);

        default:
            return NULL;
    }
}

void F_JsonEncode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    int ind           = YYGetInt32(arg, 0);
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;

    if (ind >= 0 && ind < mapnumb)
    {
        DS_AutoMutex lock;
        if (themaps.arr[ind] != NULL)
        {
            json_object* jobj = EncodeDSMap(themaps.arr[ind]);
            const char*  str  = json_object_to_json_string(jobj);
            YYCreateString(&Result, str);
            json_object_put(jobj);
        }
    }
}

void DSMapToJSON(int _map, char** _ppJsonStr)
{
    if (_map >= 0 && _map < mapnumb)
    {
        DS_AutoMutex lock;
        if (themaps.arr[_map] != NULL)
        {
            json_object* jobj = EncodeDSMap(themaps.arr[_map]);
            if (*_ppJsonStr != NULL)
            {
                YYFree(*_ppJsonStr);
            }
            const char* str = json_object_to_json_string(jobj);
            *_ppJsonStr     = (char*)YYStrDup(str);
            json_object_put(jobj);
        }
    }
}

int JSONToDSMap(char* _jsonData, int _map)
{
    json_object* jobj = json_tokener_parse(_jsonData);
    int          res  = -1;
    if (!IsJsonErrorPtr(jobj))
    {
        DS_AutoMutex lock;
        if (_map < 0)
        {
            res = json_parse(jobj);
        }
        else
        {
            json_parse_to_map(jobj, themaps.arr[_map]);
        }
        json_object_put(jobj);
    }
    return res;
}

int JSONToDSList(char* _jsonListData, char* _key, int _list)
{
    json_object* jobj = json_tokener_parse(_jsonListData);
    int          res  = -1;
    if (!IsJsonErrorPtr(jobj))
    {
        json_object* pArr = json_object_object_get(jobj, _key);
        if (json_object_array_length(pArr) > 0)
        {
            if (_list < 0)
            {
                CDS_List* pList = new CDS_List();
                json_parse_array_to_list(jobj, _key, pList);
                res               = FindFreeDsListIndex();
                thelists.arr[res] = pList;
            }
            else
            {
                json_parse_array_to_list(jobj, _key, thelists.arr[_list]);
            }
        }
        json_object_put(jobj);
    }
    return res;
}

void json_value(json_object* _jobj, RValue* pVal)
{
    if (_jobj == NULL)
    {
        pVal->kind = VALUE_UNDEFINED;
        pVal->v64  = 0;
        return;
    }

    switch (json_object_get_type(_jobj))
    {
        case json_type_null:
            pVal->kind = VALUE_UNDEFINED;
            pVal->v64  = 0;
            break;

        case json_type_boolean:
            pVal->kind = VALUE_REAL;
            pVal->val  = json_object_get_boolean(_jobj) ? 1.0 : 0.0;
            break;

        case json_type_double:
            pVal->kind = VALUE_REAL;
            pVal->val  = json_object_get_double(_jobj);
            break;

        case json_type_int:
            pVal->kind = VALUE_REAL;
            pVal->val  = (double)json_object_get_int(_jobj);
            break;

        case json_type_string:
            YYCreateString(pVal, json_object_get_string(_jobj));
            break;

        default:
            break;
    }
}

void json_parse_array_to_list(json_object* _jobj, char* _key, CDS_List* _pList)
{
    json_object* pArr = (_key != NULL) ? json_object_object_get(_jobj, _key) : _jobj;
    int          len  = json_object_array_length(pArr);
    for (int i = 0; i < len; ++i)
    {
        json_object* pElem = json_object_array_get_idx(pArr, i);
        RValue       val;
        memset(&val, 0, sizeof(val));

        if (pElem != NULL)
        {
            json_type t = json_object_get_type(pElem);
            if (t == json_type_object)
            {
                val.val   = (double)json_parse(pElem);
                val.kind |= kDS_MapFlag;
            }
            else if (t == json_type_array)
            {
                CDS_List* pSubList = new CDS_List();
                json_parse_array_to_list(pElem, NULL, pSubList);
                int idx           = FindFreeDsListIndex();
                thelists.arr[idx] = pSubList;
                val.val           = (double)idx;
                val.kind         |= kDS_ListFlag;
            }
            else
            {
                json_value(pElem, &val);
            }
        }

        _pList->Add(&val);
    }
}

int json_parse_array(json_object* _jobj, char* _key)
{
    CDS_List* pList = new CDS_List();
    json_parse_array_to_list(_jobj, _key, pList);
    int idx           = FindFreeDsListIndex();
    thelists.arr[idx] = pList;
    return idx;
}

void json_parse_to_map(json_object* _jobj, CDS_Map* _map)
{
    lh_table* pTable = json_object_get_object(_jobj);
    for (lh_entry* entry = pTable->head; entry != NULL; entry = entry->next)
    {
        json_object* v = (json_object*)entry->v;
        if (v == NULL)
        {
            continue;
        }

        char*     k = (char*)entry->k;
        json_type t = json_object_get_type(v);

        RValue key;
        RValue val;
        memset(&key, 0, sizeof(key));
        memset(&val, 0, sizeof(val));
        YYSetString(&key, k);

        switch (t)
        {
            case json_type_boolean:
            case json_type_double:
            case json_type_int:
            case json_type_string:
                json_value(v, &val);
                break;

            case json_type_object:
            {
                json_object* pSub = json_object_object_get(_jobj, k);
                val.val           = (double)json_parse(pSub);
                val.kind         |= kDS_MapFlag;
                break;
            }

            case json_type_array:
            {
                CDS_List* pList = new CDS_List();
                json_parse_array_to_list(_jobj, k, pList);
                int idx           = FindFreeDsListIndex();
                thelists.arr[idx] = pList;
                val.val           = (double)idx;
                val.kind         |= kDS_ListFlag;
                break;
            }

            default:
                break;
        }

        _map->Add(&key, &val);
        FREE_RValue(&key);
        FREE_RValue(&val);
    }
}

int json_parse(json_object* _jobj)
{
    DS_AutoMutex lock;
    CDS_Map*     pMap = new CDS_Map();
    json_parse_to_map(_jobj, pMap);
    int idx          = FindFreeDsMapIndex();
    themaps.arr[idx] = pMap;
    return idx;
}

const char* findfirstnonspace(const char* _pString, int _dir, int _len)
{
    while (_len > 0 && isspace((unsigned char)*_pString))
    {
        _pString += _dir;
        --_len;
    }
    return _pString;
}

void F_JsonDecode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    char* pStr  = NULL;
    bool  bFree = false;
    if ((arg[0].kind & MASK_KIND_RVALUE) == VALUE_STRING &&
        arg[0].pRefString != NULL &&
        arg[0].pRefString->m_thing != NULL)
    {
        pStr = (char*)arg[0].pRefString->m_thing;
    }
    else
    {
        pStr = (char*)MemoryManager::Alloc(54, __FILE__, __LINE__, true);
        if (pStr == NULL)
        {
            Result.kind = VALUE_REAL;
            Result.val  = -1.0;
            return;
        }
        double val = YYGetReal(arg, 0);
        sprintf(pStr, "{ \"default\" : \"%.2f\" }", val);
        bFree = true;
    }

    int         len    = (int)strlen(pStr);
    const char* pStart = findfirstnonspace(pStr, 1, len);
    const char* pEnd   = findfirstnonspace(pStr + len - 1, -1, len);

    char* pWrapped = pStr;
    if (*pStart == '[' && *pEnd == ']')
    {
        const char* fmt = "{ \"default\" : %s }";
        pWrapped = (char*)MemoryManager::Alloc((int)(strlen(pStr) + strlen(fmt)), __FILE__, __LINE__, true);
        sprintf(pWrapped, fmt, pStr);
        if (bFree)
        {
            YYFree(pStr);
        }
        bFree = true;
    }
    else if (*pStart != '{' || *pEnd != '}' || pEnd < pStart)
    {
        const char* fmt = "{ \"default\" : \"%s\" }";
        pWrapped = (char*)MemoryManager::Alloc((int)(strlen(pStr) + strlen(fmt)), __FILE__, __LINE__, true);
        sprintf(pWrapped, fmt, pStr);
        if (bFree)
        {
            YYFree(pStr);
        }
        bFree = true;
    }

    json_object* jobj = json_tokener_parse(pWrapped);
    if (IsJsonErrorPtr(jobj))
    {
        char* pRetry = (char*)MemoryManager::Alloc((int)strlen(pWrapped) + 20, __FILE__, __LINE__, true);
        sprintf(pRetry, "{ \"default\" : \"%s\" }", pWrapped);
        if (bFree)
        {
            YYFree(pWrapped);
        }
        pWrapped = pRetry;
        bFree    = true;
        jobj     = json_tokener_parse(pWrapped);
    }

    double retVal = -1.0;
    if (!IsJsonErrorPtr(jobj))
    {
        int mapIdx = json_parse(jobj);
        json_object_put(jobj);
        retVal = (double)mapIdx;
    }

    if (bFree)
    {
        YYFree(pWrapped);
    }

    Result.kind = VALUE_REAL;
    Result.val  = retVal;
}

// ============================================================================
// ZIP & CSV Functions (0x007087c0 .. 0x00708948)
// ============================================================================

void F_ZipUnzip(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* zipName = YYGetString(arg, 0);
    const char* dstDir  = YYGetString(arg, 1);

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    char zipPath[1024];
    if (LoadSave::SaveFileExists(zipName))
    {
        LoadSave::_GetSaveFileName(zipPath, sizeof(zipPath), zipName);
    }
    else if (LoadSave::BundleFileExists(zipName))
    {
        LoadSave::_GetBundleFileName(zipPath, sizeof(zipPath), zipName);
    }
    else
    {
        snprintf(FileMode, sizeof(FileMode), "ab+");
        LoadSave::_GetSaveFileName(zipPath, sizeof(zipPath), zipName);
    }

    char targetPath[1024];
    LoadSave::_GetSaveFileName(targetPath, sizeof(targetPath), dstDir);
    Result.val = (double)Command_Unzip(zipPath, targetPath, 0, 0, NULL);
}

void F_LoadCSV(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if ((arg[0].kind & MASK_KIND_RVALUE) == VALUE_STRING)
    {
        Result.kind = VALUE_REAL;
        Result.val  = (double)LoadCSV((char*)YYGetString(arg, 0));
    }
    else
    {
        Error_Show_Action("load_csv - parameter should be a filename", false);
    }
}

void GetSecure()
{
    Secure_Mode = false;
}

// ============================================================================
// Init & Finalize (0x00708950 .. 0x007095d8)
// ============================================================================

void InitFileFunctions()
{
    GetSecure();
    InitBinFiles();
    InitTextFiles();

    Function_Add("file_bin_open",              F_FileBinOpen,            2, false);
    Function_Add("file_bin_rewrite",           F_FileBinRewrite,         1, false);
    Function_Add("file_bin_close",             F_FileBinClose,           1, false);
    Function_Add("file_bin_position",          F_FileBinPosition,        1, false);
    Function_Add("file_bin_size",              F_FileBinSize,            1, false);
    Function_Add("file_bin_seek",              F_FileBinSeek,            2, false);
    Function_Add("file_bin_read_byte",         F_FileBinReadByte,        1, false);
    Function_Add("file_bin_write_byte",        F_FileBinWriteByte,       2, false);

    Function_Add("file_text_open_from_string", F_FileTextSet,            1, false);
    Function_Add("file_text_open_read",        F_FileTextOpenRead,       1, false);
    Function_Add("file_text_open_write",       F_FileTextOpenWrite,      1, false);
    Function_Add("file_text_open_append",      F_FileTextOpenAppend,     1, false);
    Function_Add("file_text_close",            F_FileTextClose,          1, false);
    Function_Add("file_text_read_string",      F_FileTextReadString,     1, false);
    Function_Add("file_text_read_real",        F_FileTextReadReal,       1, false);
    Function_Add("file_text_readln",           F_FileTextReadLn,         1, false);
    Function_Add("file_text_eof",              F_FileTextEof,            1, false);
    Function_Add("file_text_eoln",             F_FileTextEoln,           1, false);
    Function_Add("file_text_write_string",     F_FileTextWriteString,    2, false);
    Function_Add("file_text_write_real",       F_FileTextWriteReal,      2, false);
    Function_Add("file_text_writeln",          F_FileTextWriteLn,        1, false);

    Function_Add("file_open_read",             F_FileOpenRead,           1, false);
    Function_Add("file_open_write",            F_FileOpenWrite,          1, false);
    Function_Add("file_open_append",           F_FileOpenAppend,         1, false);
    Function_Add("file_close",                 F_FileClose,              0, false);
    Function_Add("file_read_string",           F_FileReadString,         0, false);
    Function_Add("file_read_real",             F_FileReadReal,           0, false);
    Function_Add("file_readln",                F_FileReadLn,             0, false);
    Function_Add("file_eof",                   F_FileEof,                0, false);
    Function_Add("file_write_string",          F_FileWriteString,        1, false);
    Function_Add("file_write_real",            F_FileWriteReal,          1, false);
    Function_Add("file_writeln",               F_FileWriteLn,            0, false);

    Function_Add("file_exists",                F_FileExists,             1, false);
    Function_Add("file_delete",                F_FileDelete,             1, false);
    Function_Add("file_rename",                F_FileRename,             2, false);
    Function_Add("file_copy",                  F_FileCopy,               2, false);
    Function_Add("directory_exists",           F_DirectoryExists,        1, false);
    Function_Add("directory_create",           F_DirectoryCreate,        1, false);
    Function_Add("directory_destroy",          F_DirectoryDelete,        1, false);
    Function_Add("file_find_first",            F_FileFindFirst,          2, false);
    Function_Add("file_find_next",             F_FileFindNext,           0, false);
    Function_Add("file_find_close",            F_FileFindClose,          0, false);
    Function_Add("file_attributes",            F_FileAttributes,         2, false);

    Function_Add("filename_name",              F_FilenameName,           1, false);
    Function_Add("filename_path",              F_FilenamePath,           1, false);
    Function_Add("filename_dir",               F_FilenameDir,            1, false);
    Function_Add("filename_drive",             F_FilenameDrive,          1, false);
    Function_Add("filename_ext",               F_FilenameExt,            1, false);
    Function_Add("filename_change_ext",        F_FilenameChangeExt,      2, false);

    Function_Add("execute_program",            F_ExecuteProgram,         3, false);
    Function_Add("execute_shell",              F_ExecuteShell,           2, false);
    Function_Add("parameter_count",            F_ParameterCount,         0, false);
    Function_Add("parameter_string",           F_ParameterString,        1, false);
    Function_Add("environment_get_variable",   F_EnvironmentGetVariable, 1, false);

    Function_Add("ini_open_from_string",       F_IniOpenFromString,      1, false);
    Function_Add("ini_open",                   F_IniOpen,                1, false);
    Function_Add("ini_close",                  F_IniClose,               0, false);
    Function_Add("ini_read_string",            F_IniReadString,          3, false);
    Function_Add("ini_read_real",              F_IniReadReal,            3, false);
    Function_Add("ini_write_string",           F_IniWriteString,         3, false);
    Function_Add("ini_write_real",             F_IniWriteReal,           3, false);
    Function_Add("ini_key_exists",             F_IniKeyExists,           2, false);
    Function_Add("ini_section_exists",         F_IniSectionExists,       1, false);
    Function_Add("ini_key_delete",             F_IniKeyDelete,           2, false);
    Function_Add("ini_section_delete",         F_IniSectionDelete,       1, false);

    Function_Add("http_post_string",           F_HttpPostString,         2, false);
    Function_Add("http_get",                   F_HttpGet,                1, false);
    Function_Add("http_get_file",              F_HttpGetFile,            2, false);
    Function_Add("http_request",               F_HttpRequest,            4, false);

    Function_Add("json_encode",                F_JsonEncode,             1, false);
    Function_Add("json_decode",                F_JsonDecode,             1, false);
    Function_Add("zip_unzip",                  F_ZipUnzip,               2, false);
    Function_Add("load_csv",                   F_LoadCSV,                1, true);
}

void FINALIZE_Function_File()
{
    for (int i = 0; i < 32; ++i)
    {
        if (binfiles[i].file != NULL)
        {
            fclose(binfiles[i].file);
            binfiles[i].file = NULL;
        }
        MemoryManager::Free(binfiles[i].name);
        binfiles[i].name = NULL;
    }
    g_pHttpHead = NULL;
}
