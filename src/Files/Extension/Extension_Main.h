#ifndef __EXTENSION_MAIN_H__
#define __EXTENSION_MAIN_H__

// ============================================================================
// Files/Extension/Extension_Main.h
// Extension package WAD loader, runtime constant/DLL binding preparation,
// init/final lifecycle hooks, and extension function lookup/dispatch API.
// ============================================================================

#include "Platform/common.h"
#include "Files/Code/Code_Main.h"
#include "Files/Extension/Extension_Class.h"

struct RValue;

// ============================================================================
// Global extension dispatch tables (defined in Files/Extension/Extension_Main.cpp)
// ============================================================================

extern int                  Extension_Main_number;
extern int*                 calllist;
extern int*                 callkind;
extern CExtensionFunction** callextfuncs;
extern DynamicArrayOfCCode  callcode;
extern int                  maxfunction;

// ============================================================================
// Extension subsystem lifecycle & lookup API
// ============================================================================

void   Extension_Init();
bool   Extension_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool   Extension_Prepare();
bool   Extension_Initialize();
bool   Extension_Finalize();

int    Extension_Function_GetId(String name);
int    Extension_Function_GetArguments(int ind);
String Extension_Function_GetName(int ind);
int    Extension_Function_GetKind(int _ind);
CCode* Extension_Function_GetCode(int _ind);

bool   Extension_Call_DLL_Function(int funcid, int anumb, RValue* arg, RValue* Result);

#endif // __EXTENSION_MAIN_H__
