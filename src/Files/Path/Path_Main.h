#ifndef __PATH_MAIN_H__
#define __PATH_MAIN_H__

#include "Platform/common.h"
#include "Files/Path/Path_Class.h"

// ============================================================================
// Path registry, WAD/stream loading, lookup, and editing API
// ============================================================================

class CStream;

namespace Path_Main
{
    extern String* names;
    extern int     number;
}

void   Path_Quit();
void   Path_Init();
bool   Path_Load(CStream* _str);
bool   Path_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
int    Path_Number();
bool   Path_Exists(int index);
String Path_Name(int index);
int    Path_Find(String name);
CPath* Path_Data(int index);
int    Path_Add();
bool   Path_Delete(int index);
int    Path_Duplicate(int index);
bool   Path_Assign(int index, int source);
void   INITIALIZE_Path();

#endif // __PATH_MAIN_H__
