#ifndef __OBJECT_MAIN_H__
#define __OBJECT_MAIN_H__

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Files/Object/Object_Class.h"

// ============================================================================
// Object registry, WAD loading, compilation, and lookup API
// ============================================================================

// Special object / scope selector constants (Files/Object/Object_Main.h:38-51)
const int OBJECT_SELF         = -1;
const int OBJECT_OTHER        = -2;
const int OBJECT_ALL          = -3;
const int OBJECT_NOONE        = -4;
const int OBJECT_GLOBAL       = -5;
const int OBJECT_LOCAL        = -7;
const int OBJECT_NOTSPECIFIED = -6;

const int OBJECT_REF          = -9;
const int OBJECT_ARRAY_REF    = -10;
const int OBJECT_SCOPE_CHAIN  = -11;
const int OBJECT_LOCAL_CHAIN  = -12;

const int OBJECT_UNSET        = -14;

// Global object registry state (Files/Object/Object_Main.cpp:28-29)
extern Hash<CObjectGM>* g_ObjectHash;
extern int              g_ObjectNumber;

// Object lifecycle and management functions
void   Object_Init();
void   PatchParents();
bool   Object_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool   Object_Prepare();
bool   Object_Exists(int _index);
String Object_Name(int _index);
int    Object_Find(String name);
int    Object_Add();
bool   Object_Delete(int _index);
void   FINALIZE_Object_Main();
void   Object_ClearAllInstanceInfo();

// Inline accessors (Files/Object/Object_Main.h:100, 116)
inline int Object_Number()
{
    return g_ObjectNumber;
}

inline CObjectGM* Object_Data(int _index)
{
    return g_ObjectHash->Find((unsigned int)_index);
}

#endif // __OBJECT_MAIN_H__
