#ifndef __ROOM_MAIN_H__
#define __ROOM_MAIN_H__

// ============================================================================
// Files/Room/Room_Main.h
// Declares the global room registry, room ordering API, and room ID counters.
// ============================================================================

#include "Platform/common.h"

class CRoom;
class CStream;
struct YYHeader;

void   Room_Init();
bool   Room_Prepare();
bool   Room_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
void   Room_Free();

int    Room_Number();
bool   Room_Exists(int _ind);
CRoom* Room_Data(int _ind);
String Room_Name(int _ind);
int    Room_Find(String _name);

int    Room_Add();
int    Room_Duplicate(int _ind);
bool   Room_Assign(int _ind, int _src);

bool   Room_LoadOrder(YYHeader* _pHeader, int _wadVersionNumber);
int    Room_First();
int    Room_Last();
int    Room_Previous(int _ind);
int    Room_Next(int _ind);

int    Room_Get_maxid();
void   Room_Set_maxid(int _val);
int    Room_Get_maxtileid();
void   Room_Set_maxtileid(int _val);

void   FINALIZE_Room_Main();

#endif // __ROOM_MAIN_H__
