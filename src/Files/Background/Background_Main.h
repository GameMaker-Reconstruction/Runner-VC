#ifndef __BACKGROUND_MAIN_H__
#define __BACKGROUND_MAIN_H__

#include "Platform/common.h"
#include "Files/Background/Background_Class.h"

// ============================================================================
// Background registry, WAD loading, async HTTP download, and management API
// ============================================================================

struct HTTP_REQ_CONTEXT;

namespace Background_Main
{
    extern String* names;
    extern int     number;
}

void         Background_Init();
bool         Background_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
void         Background_Free();
void         Background_InitTextures();
void         Background_FreeTextures();
int          Background_Number();
bool         Background_Exists(int index);
String       Background_Name(int index);
int          Background_Find(String name);
CBackground* Background_Data(int index);
int          ASYNCFunc_BackgroundAdd(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap);
void         ASYNCFunc_BackgroundCleanup(HTTP_REQ_CONTEXT* _pContext);
void         Background_CreateNew();
int          Background_Add(String fname, bool transparent, bool smooth, bool preload);
bool         Background_Replace(int index, String fname, bool transparent, bool smooth, bool preload);
int          Background_Add_Alpha(String fname, bool preload);
bool         Background_Replace_Alpha(int index, String fname, bool preload);
bool         Background_Delete(int index);
int          Background_Duplicate(int index);
bool         Background_Assign(int index, int source);
int          Background_AddEmpty();
void         FINALIZE_Background();

#endif // __BACKGROUND_MAIN_H__
