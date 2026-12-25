#ifndef __SPRITE_MAIN_H__
#define __SPRITE_MAIN_H__

// ============================================================================
// Files/Sprite/Sprite_Main.h
// Declares the global sprite resource registry, asynchronous HTTP sprite load
// context (YYSpriteAsync), string hash specializations for CHashMap, and the
// Sprite_* management API.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Support/yoyo_unordered_hash.h"

class CStream;
struct HTTP_REQ_CONTEXT;

// ============================================================================
// YYSpriteAsync (Files/Sprite/Sprite_Main.h:49, sizeof == 20 / 0x14)
// User payload attached to HTTP_REQ_CONTEXT during asynchronous sprite loads.
// ============================================================================

struct YYSpriteAsync
{
    /* +0x0000 */ int _spriteNumber;
    /* +0x0004 */ int _imgNumber;
    /* +0x0008 */ int _xOff;
    /* +0x000c */ int _yOff;
    /* +0x0010 */ int _flags;
};
YY_LAYOUT_ASSERT(sizeof(YYSpriteAsync) == 20, "YYSpriteAsync size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYSpriteAsync, _spriteNumber) == 0x00, "YYSpriteAsync::_spriteNumber offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYSpriteAsync, _imgNumber) == 0x04, "YYSpriteAsync::_imgNumber offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYSpriteAsync, _xOff) == 0x08, "YYSpriteAsync::_xOff offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYSpriteAsync, _yOff) == 0x0c, "YYSpriteAsync::_yOff offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYSpriteAsync, _flags) == 0x10, "YYSpriteAsync::_flags offset mismatch");

// ============================================================================
// Global sprite registry state (defined in Sprite_Main.cpp)
// ============================================================================

extern CHashMap<const char*, int, 7> g_spriteLookup;
extern String*                       g_SpriteNames;
extern int                           g_NumberOfSprites;
extern DynamicArrayOfCSprite         g_SpriteItems;

// ============================================================================
// MurmurHash3 and CHashMap<const char*, ...> specializations
// ============================================================================

uint32 murmurhash(const char* key, uint32 len, uint32 seed);

template <>
unsigned int CHashMapCalculateHash<const char*>(const char* _k);

template <>
bool CHashMapCompareKeys<const char*>(const char* _k, const char* _k2);

// ============================================================================
// Sprite resource manager API
// ============================================================================

void     Sprite_Init();
bool     Sprite_Load(CStream* str);
bool     Sprite_Load(uint8* _pData, int _size, uint8* _pBase);
void     Sprite_Free();
void     Sprite_InitTextures();
void     Sprite_FreeTextures();

int      Sprite_Number();
bool     Sprite_Exists(int ind);
String   Sprite_Name(int ind);
int      Sprite_Find(String name);
CSprite* Sprite_Data(int ind);

int      ASYNCFunc_SpriteAdd(HTTP_REQ_CONTEXT* _pContext, void* _pData, int* _pMap);
void     ASYNCFunc_SpriteCleanup(HTTP_REQ_CONTEXT* _pContext);

int      Sprite_Add(String fname, int imgnumb, bool precise, bool transp, bool smooth, bool preload, int xorig, int yorig);
int      Sprite_Add_BIN(void* _pBuff, int _w, int _h, int imgnumb, bool transp, bool smooth, int xorig, int yorig);
bool     Sprite_Replace(int ind, String fname, int imgnumb, bool precise, bool transp, bool smooth, bool preload, int xorig, int yorig);
int      Sprite_Add_Alpha(String fname, int imgnumb, bool smooth, bool preload, int xorig, int yorig);
bool     Sprite_Replace_Alpha(int ind, String fname, int imgnumb, bool smooth, bool preload, int xorig, int yorig);
bool     Sprite_Delete(int ind);
int      Sprite_Duplicate(int ind);
bool     Sprite_Assign(int ind, int source);
int      Sprite_AddEmpty();

void     FINALIZE_Sprite_Main();

#endif // __SPRITE_MAIN_H__
