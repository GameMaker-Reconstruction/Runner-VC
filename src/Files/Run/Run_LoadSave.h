#ifndef __RUN_LOADSAVE_H__
#define __RUN_LOADSAVE_H__

// ============================================================================
// Files/Run/Run_LoadSave.h
// Full-game save/load state serialization and deferred load application.
// ============================================================================

#include "Platform/common.h"

class IBuffer;

int  Get_SaveGameVersion();
bool GlobalState_DeSerialise(IBuffer* _buffer);

bool Command_SaveGame(int _bufferIndex);
bool Command_LoadGame(int _bufferIndex);
bool Check_LoadGameState();

void Command_SaveGame(String fname);
void Command_LoadGame(String fname);

#endif // __RUN_LOADSAVE_H__
