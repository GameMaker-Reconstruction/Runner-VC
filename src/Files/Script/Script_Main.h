#ifndef __SCRIPT_MAIN_H__
#define __SCRIPT_MAIN_H__

#include "Platform/common.h"
#include "Files/Script/Script_Class.h"

// ============================================================================
// Script registry, WAD/stream loading, compilation, and invocation API
// ============================================================================

class CInstance;
class CStream;
struct RValue;
struct DynamicArrayOfRValue;

// Global script registry state (Files/Script/Script_Main.cpp:40-42)
extern DynamicArrayOfCScript Script_Main_items;
extern String*               Script_Main_names;
extern int                   Script_Main_number;

// Script lifecycle, lookup, and execution API
void     Script_Init();
bool     Script_Load(CStream* _str);
bool     Script_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool     Script_Prepare();
void     Script_Free();
CScript* Script_Find_Parent(const char* fn_name);
int      Script_Number();
bool     Script_Exists(int index);
String   Script_Name(int index);
int      Script_Find(String name);
CScript* Script_Data(int index);
CScript* Script_FindCompileIndex(int _index);
bool     Script_Perform(int ind, CInstance* selfinst, CInstance* otherinst, int argc, RValue* res, DynamicArrayOfRValue* arg);
void     FINALIZE_Script_Main();

#endif // __SCRIPT_MAIN_H__
