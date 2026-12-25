#ifndef __FUNCTION_FILE_H__
#define __FUNCTION_FILE_H__

// ============================================================================
// Files/Function/Function_File.h
// File-search enumeration container (`yyFindData`) and cross-platform file /
// directory / INI / HTTP / JSON GML function declarations.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// File search result container (Files/Function/Function_File.h:39, sizeof == 12)
// ============================================================================

struct yyFindData
{
    /* +0x0000 */ int    m_nCurrentIndex;
    /* +0x0004 */ int    m_numFiles;
    /* +0x0008 */ char** m_files;

    yyFindData();
    void Reset();
    void AddFile(const char* _filename);
};

YY_LAYOUT_ASSERT(sizeof(yyFindData) == 12,                     "yyFindData size mismatch");
YY_LAYOUT_ASSERT(offsetof(yyFindData, m_nCurrentIndex) == 0,   "yyFindData::m_nCurrentIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyFindData, m_numFiles)      == 4,   "yyFindData::m_numFiles offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyFindData, m_files)         == 8,   "yyFindData::m_files offset mismatch");

// ============================================================================
// Global file-find state (defined in Files/Function/Function_File.cpp)
// ============================================================================

extern yyFindData g_yyFindData;
extern bool       filesrused;

// ============================================================================
// Platform-specific helpers (defined in Files/Function/Linux/Function_FileM.cpp)
// ============================================================================

bool CheckAttrib(double val);
void CreateFindData(yyFindData* _pFindData, const char* _pSaveFileName, const char* _pBundleFileName, double _attrib);
int  YYGetFileAttributes(const char* _filename, bool _saveArea);

// ============================================================================
// Cross-platform helpers & lifecycle (defined in Files/Function/Function_File.cpp)
// ============================================================================

void   EnsureDirectoryIsCreated(const char* _pName);
void   InitBinFiles();
void   InitTextFiles();
double MyStrToFloat(const char* _pStr);
void   YYGML_ini_open_from_string(const char* _pContent);
void   YYGML_ini_open(const char* _pName);
char*  YYGML_ini_close();
double YYGML_ini_read_real(const char* _pSection, const char* _pKey, double _default);
void   YYGML_ini_write_real(const char* _pSection, const char* _pKey, double _val);
int    ParamCount();
void   ParamStr(const char*& _result, int _index);
void   GetSecure();
void   InitFileFunctions();
void   FINALIZE_Function_File();

#endif // __FUNCTION_FILE_H__
