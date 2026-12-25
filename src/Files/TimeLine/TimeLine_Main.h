#ifndef __TIMELINE_MAIN_H__
#define __TIMELINE_MAIN_H__

#include "Platform/common.h"
#include "Files/TimeLine/TimeLine_Class.h"

// ============================================================================
// Timeline registry, WAD loading, compilation, and management API
// ============================================================================

void       TimeLine_Quit();
void       TimeLine_Init();
bool       TimeLine_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool       TrackView_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
int        TimeLine_Number();
bool       TimeLine_Exists(int index);
String     TimeLine_Name(int index);
int        TimeLine_Find(String name);
CTimeLine* TimeLine_Data(int index);
bool       TimeLine_Prepare();
int        TimeLine_Add();
bool       TimeLine_Delete(int index);
void       FINALIZE_Timeline_Main();

#endif // __TIMELINE_MAIN_H__
