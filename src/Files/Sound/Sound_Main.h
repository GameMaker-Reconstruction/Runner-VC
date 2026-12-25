#ifndef __SOUND_MAIN_H__
#define __SOUND_MAIN_H__

// ============================================================================
// Files/Sound/Sound_Main.h
// Legacy sound asset table and lifecycle API (Files/Sound/Sound_Main.cpp).
// ============================================================================

#include "Platform/common.h"
#include "Files/Sound/CSound.h"

void    Sound_Init();
void    FINALIZE_Sound();
bool    Sound_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool    Sound_WAVs(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool    Sound_Prepare();
void    Sound_End();
int     Sound_Number();
bool    Sound_Exists(int index);
String  Sound_Name(int index);
int     Sound_Find(String name);
CSound* Sound_Data(int index);
int     Sound_Add(String fname, int kind, bool preload);
bool    Sound_Replace(int numb, String fname, int kind, bool preload);
bool    Sound_Delete(int numb);

#endif // __SOUND_MAIN_H__
