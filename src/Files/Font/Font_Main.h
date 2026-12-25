#ifndef __FONT_MAIN_H__
#define __FONT_MAIN_H__

#include "Platform/common.h"
#include "Files/Font/Font_Class.h"

// ============================================================================
// Font registry, WAD loading, sprite-font creation, and texture lifecycle API
// ============================================================================

extern FT_Library g_FreeTypeLibrary;

namespace Font_Main
{
    extern DynamicArrayOfCFontGM items;
    extern String*               names;
    extern int                   number;
}

void     Font_Init();
bool     Font_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
int      Font_Number();
bool     Font_Exists(int index);
String   Font_Name(int index);
int      Font_Find(String name);
CFontGM* Font_Data(int index);
int      Font_Add(String name, int size, bool bold, bool italic, int first, int last);
int      Font_AddSprite(int spr, int first, bool prop, int sep);
int      Font_AddSpriteExt(int spr, const char* pChars, bool prop, int sep);
bool     Font_Replace(int index, String name, int size, bool bold, bool italic, int first, int last);
bool     Font_ReplaceSprite(int index, int spr, int first, bool prop, int sep);
bool     Font_ReplaceSpriteExt(int index, int spr, const char* pChars, bool prop, int sep);
bool     Font_Delete(int index);
void     Font_InitTextures();
void     Font_FreeTextures();
void     FINALIZE_Font_Main();

#endif // __FONT_MAIN_H__
