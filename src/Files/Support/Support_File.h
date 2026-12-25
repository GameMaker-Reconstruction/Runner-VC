#ifndef __SUPPORT_FILE_H__
#define __SUPPORT_FILE_H__

// ============================================================================
// Files/Support/Support_File.h
// Cross-platform file, directory, path manipulation, and temporary file API.
// ============================================================================

#include "Platform/common.h"

extern String tempmain;
extern String tempdir;

bool   File_ShellExecute(String _filename, String _arguments, String _workingdir);
bool   File_Execute(String _progname, String _arguments, String _workingdir, bool wait);
bool   CreateTempDir(String mainname);
void   MakeTempDir();
void   DestroyTempDir();
String File_TempDir();
String File_TempFile(String ext);
void   INITIALIZE_Support_File();
void   FINALIZE_Support_File();
void   DestroyDir(String dir);
String GetCurrentDir();
bool   FileExists(String fname);
bool   DirectoryExists(const String _directory);
String ExtractFilePath(String fn);
String ExtractFileDrive(String fn);
String ExtractFileName(String fn);
String ExtractFileExt(String fn);
bool   IsPathDelimiter(String S, int Index);
String ExcludeTrailingPathDelimiter(String S);
bool   ForceDirectories(String Dir);

// Defined in Files/IO/LoadSaveFOpen.cpp (or platform LoadSave)
void   EnsureDirectoryIsCreated(const char* _pFilename);

#endif // __SUPPORT_FILE_H__
