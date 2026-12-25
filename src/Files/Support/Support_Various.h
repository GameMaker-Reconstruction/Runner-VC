#ifndef __SUPPORT_VARIOUS_H__
#define __SUPPORT_VARIOUS_H__

// ============================================================================
// Files/Support/Support_Various.h
// Miscellaneous timing, string/hash replacement, endianness, environment, and
// CSV-to-DS-Grid loading utilities.
// ============================================================================

#include "Platform/common.h"
#include "Files/Support/Support_Timing.h"

class TFont;
class CDS_Grid;

extern int64 g_TimingStart;

// Files/Support/Support_Various.cpp
int    String_Replace_Hash(char* str);
void   StringToFont(String str, TFont& Result);
bool   IsBigEndian();
int    _CountLinesInText(char* _pText);
char** _BuildLineList(char* _pText, int _numLines);
int    _GetNumEntriesInLine(char* _pLine);
void   AddStringToGrid(CDS_Grid* _pGrid, int _x, int _y, char* _pString);
bool   _PopulateDSGrid(char** _pLineList, int _numlines, int _numentries, int _gridindex);
int    LoadCSV(char* _filename);

// Files/Support/Linux/Support_VariousM.cpp
char*  EnvironmentGetVariable(char* _pEnv);

#endif // __SUPPORT_VARIOUS_H__
