// ============================================================================
// Files/Font/Font_Main.cpp
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Font/Font_Class.h"
#include "Files/Font/Font_Main.h"


#include "Files/Sprite/Sprite_Class.h"


#include "Files/Sprite/Sprite_Main.h"


extern "C"
{
    void utf8_add_char(char** _ppStr, yywchar _ch);
}

extern uint8* g_pWADBaseAddress;

// ============================================================================
// Global FreeType library and font registry state (Files/Font/Font_Main.cpp)
// ============================================================================

FT_Library g_FreeTypeLibrary = NULL;

namespace Font_Main
{
    DynamicArrayOfCFontGM items  = { 0, NULL };
    String*               names  = NULL;
    int                   number = 0;
}

// ============================================================================
// Font registry lifecycle, loading, lookup, and editing API
// ============================================================================

void Font_Init()
{
    FT_Error err = FT_Init_FreeType(&g_FreeTypeLibrary);
    if (err != 0)
    {
        dbg_csol.Output("Error while initialising FreeType %d\n", err);
    }

    if (Font_Main::items.arr != NULL)
    {
        for (int i = 0; i < Font_Main::number; ++i)
        {
            if (Font_Main::items.arr[i] != NULL)
            {
                delete Font_Main::items.arr[i];
            }
            Font_Main::items.arr[i] = NULL;
            if (Font_Main::names[i] != NULL)
            {
                MemoryManager::Free(Font_Main::names[i]);
                Font_Main::names[i] = NULL;
            }
        }
        MemoryManager::Free(Font_Main::items.arr);
        Font_Main::items.arr    = NULL;
        Font_Main::items.length = 0;
        MemoryManager::Free(Font_Main::names);
        Font_Main::names  = NULL;
        Font_Main::number = 0;
    }
}

bool Font_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;

    uint32 count = *(uint32*)_pChunk;
    Font_Main::number = (int)count;
    MemoryManager::SetLength((void**)&Font_Main::items.arr, sizeof(CFontGM*) * count, __FILE__, __LINE__);
    Font_Main::items.length = (int)count;
    MemoryManager::SetLength((void**)&Font_Main::names, sizeof(String) * count, __FILE__, __LINE__);

    for (uint32 i = 0; i < count; ++i)
    {
        uint32   offset    = *(uint32*)(_pChunk + 4 + i * 4);
        char*    pNameCopy = NULL;
        CFontGM* pFont     = NULL;

        if (offset != 0)
        {
            YYFont* pEntry = (YYFont*)(g_pWADBaseAddress + offset);
            if (pEntry != NULL)
            {
                pFont = new CFontGM();
                pFont->LoadFromChunk(pEntry, _pBase);

                const char* pName = (pEntry->pName != 0)
                    ? (const char*)(g_pWADBaseAddress + pEntry->pName)
                    : NULL;
                size_t len = strlen(pName);
                pNameCopy = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
                strcpy(pNameCopy, pName);
            }
        }

        if (Font_Main::names[i] != NULL)
        {
            MemoryManager::Free(Font_Main::names[i]);
            Font_Main::names[i] = NULL;
        }

        Font_Main::items.arr[i] = pFont;
        Font_Main::names[i]     = pNameCopy;
    }

    return true;
}

int Font_Number()
{
    return Font_Main::number;
}

bool Font_Exists(int index)
{
    return (index >= 0) && (index < Font_Main::number) && (Font_Main::items.arr[index] != NULL);
}

String Font_Name(int index)
{
    if (index >= 0 && index < Font_Main::number && Font_Main::items.arr[index] != NULL)
    {
        return Font_Main::names[index];
    }
    return "<undefined>";
}

int Font_Find(String name)
{
    for (int i = 0; i < Font_Main::number; ++i)
    {
        if (Font_Main::items.arr[i] != NULL && strcmp(Font_Main::names[i], name) == 0)
        {
            return i;
        }
    }
    return -1;
}

CFontGM* Font_Data(int index)
{
    if (index >= 0 && index < Font_Main::number)
    {
        return Font_Main::items.arr[index];
    }
    return NULL;
}

int Font_Add(String name, int size, bool bold, bool italic, int first, int last)
{
    if (Font_Main::number == Font_Main::items.length)
    {
        MemoryManager::SetLength((void**)&Font_Main::items.arr, sizeof(CFontGM*) * (Font_Main::number + 5), __FILE__, __LINE__);
        Font_Main::items.length = Font_Main::number + 5;
        MemoryManager::SetLength((void**)&Font_Main::names, sizeof(String) * (Font_Main::number + 5), __FILE__, __LINE__);
    }

    int idx = Font_Main::number++;
    Font_Main::items.arr[idx] = new CFontGM(name, size, bold, italic, first, last);

    char buf[256];
    snprintf(buf, sizeof(buf), "__newfont%d", idx);
    Font_Main::names[idx] = YYStrDup(buf);
    return Font_Main::number - 1;
}

int Font_AddSprite(int spr, int first, bool prop, int sep)
{
    if (Font_Main::number == Font_Main::items.length)
    {
        MemoryManager::SetLength((void**)&Font_Main::items.arr, sizeof(CFontGM*) * (Font_Main::number + 5), __FILE__, __LINE__);
        Font_Main::items.length = Font_Main::number + 5;
        MemoryManager::SetLength((void**)&Font_Main::names, sizeof(String) * (Font_Main::number + 5), __FILE__, __LINE__);
    }

    int idx = Font_Main::number++;
    CSprite* pSpr = Sprite_Data(spr);

    char* pCharacters = (char*)alloca((size_t)(pSpr->i_numb * 4 + 4));
    char* pC = pCharacters;
    for (int i = 0; i < pSpr->i_numb; ++i)
    {
        utf8_add_char(&pC, (yywchar)(first + i));
    }
    *pC = '\0';

    Font_Main::items.arr[idx] = new CFontGM(spr, pCharacters, prop, sep);

    char buf[256];
    snprintf(buf, sizeof(buf), "__newfont%d", idx);
    Font_Main::names[idx] = YYStrDup(buf);
    return Font_Main::number - 1;
}

int Font_AddSpriteExt(int spr, const char* pChars, bool prop, int sep)
{
    if (Font_Main::number == Font_Main::items.length)
    {
        MemoryManager::SetLength((void**)&Font_Main::items.arr, sizeof(CFontGM*) * (Font_Main::number + 5), __FILE__, __LINE__);
        Font_Main::items.length = Font_Main::number + 5;
        MemoryManager::SetLength((void**)&Font_Main::names, sizeof(String) * (Font_Main::number + 5), __FILE__, __LINE__);
    }

    int idx = Font_Main::number++;
    Font_Main::items.arr[idx] = new CFontGM(spr, pChars, prop, sep);

    char buf[256];
    snprintf(buf, sizeof(buf), "__newfont%d", idx);
    Font_Main::names[idx] = YYStrDup(buf);
    return Font_Main::number - 1;
}

bool Font_Replace(int index, String name, int size, bool bold, bool italic, int first, int last)
{
    if (index < 0 || index >= Font_Main::number)
    {
        return false;
    }

    CFontGM* pNew = new CFontGM(name, size, bold, italic, first, last);
    if (Font_Main::items.arr[index] != NULL)
    {
        delete Font_Main::items.arr[index];
    }
    Font_Main::items.arr[index] = pNew;
    return true;
}

bool Font_ReplaceSprite(int index, int spr, int first, bool prop, int sep)
{
    if (index < 0 || index >= Font_Main::number)
    {
        return false;
    }

    CSprite* pSpr = Sprite_Data(spr);
    char* pCharacters = (char*)alloca((size_t)(pSpr->i_numb * 4 + 4));
    char* pC = pCharacters;
    for (int i = 0; i < pSpr->i_numb; ++i)
    {
        utf8_add_char(&pC, (yywchar)(first + i));
    }
    *pC = '\0';

    CFontGM* pNew = new CFontGM(spr, pCharacters, prop, sep);
    if (Font_Main::items.arr[index] != NULL)
    {
        delete Font_Main::items.arr[index];
    }
    Font_Main::items.arr[index] = pNew;
    return true;
}

bool Font_ReplaceSpriteExt(int index, int spr, const char* pChars, bool prop, int sep)
{
    if (index < 0 || index >= Font_Main::number)
    {
        return false;
    }

    CFontGM* pNew = new CFontGM(spr, pChars, prop, sep);
    if (Font_Main::items.arr[index] != NULL)
    {
        delete Font_Main::items.arr[index];
    }
    Font_Main::items.arr[index] = pNew;
    return true;
}

bool Font_Delete(int index)
{
    if (index < 0 || index >= Font_Main::number || Font_Main::items.arr[index] == NULL)
    {
        return false;
    }

    delete Font_Main::items.arr[index];
    Font_Main::items.arr[index] = NULL;
    MemoryManager::Free(Font_Main::names[index]);
    Font_Main::names[index] = NULL;
    return true;
}

void Font_InitTextures()
{
    for (int i = 0; i < Font_Main::number; ++i)
    {
        if (Font_Main::items.arr[i] != NULL)
        {
            Font_Main::items.arr[i]->InitTexture();
        }
    }
}

void Font_FreeTextures()
{
    for (int i = 0; i < Font_Main::number; ++i)
    {
        if (Font_Main::items.arr[i] != NULL)
        {
            Font_Main::items.arr[i]->FreeTexture();
        }
    }
}

void FINALIZE_Font_Main()
{
    Font_FreeTextures();
    Font_Init();
}
