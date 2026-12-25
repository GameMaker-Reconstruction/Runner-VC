#ifndef __GRAPHICS_TEXTURE_H__
#define __GRAPHICS_TEXTURE_H__

// ============================================================================
// Files/Graphics/Graphics_Texture.h
// Texture table structures (RTexture, DynamicArrayOfRTexture, EmbeddedImage),
// texture lifecycle management, 2D textured quad rendering, and embedded
// WAD image lookup.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

typedef unsigned int TColor;

// Forward declarations
struct YYTPageEntry;
struct TDWordArray;
struct DynamicArrayOfByte;
class  CBitmap32;
class  IBitmap;

typedef TDWordArray* PDWordArray;

// ============================================================================
// RTexture (Files/Graphics/Graphics_Texture.h:58, sizeof == 0x14 / 20 bytes)
// ============================================================================
struct RTexture
{
    /* +0x0000 */ void* tex;
    /* +0x0004 */ short w;
    /* +0x0006 */ short h;
    /* +0x0008 */ float wt;
    /* +0x000c */ float ht;
    /* +0x0010 */ bool  used;
};

YY_LAYOUT_ASSERT(sizeof(RTexture) == 20,              "RTexture size mismatch");
YY_LAYOUT_ASSERT(offsetof(RTexture, tex)  == 0x0000,  "RTexture::tex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTexture, w)    == 0x0004,  "RTexture::w offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTexture, h)    == 0x0006,  "RTexture::h offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTexture, wt)   == 0x0008,  "RTexture::wt offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTexture, ht)   == 0x000c,  "RTexture::ht offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTexture, used) == 0x0010,  "RTexture::used offset mismatch");

// ============================================================================
// DynamicArrayOfRTexture (Files/Graphics/Graphics_Texture.h:73, sizeof == 8B)
// ============================================================================
struct DynamicArrayOfRTexture
{
    /* +0x0000 */ int        length;
    /* +0x0004 */ RTexture** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfRTexture) == 8,              "DynamicArrayOfRTexture size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRTexture, length) == 0x00, "DynamicArrayOfRTexture::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRTexture, arr)    == 0x04, "DynamicArrayOfRTexture::arr offset mismatch");

// ============================================================================
// EmbeddedImage (Files/Graphics/Graphics_Texture.h:83, sizeof == 8 bytes)
// ============================================================================
struct EmbeddedImage
{
    /* +0x0000 */ const char*   pName;
    /* +0x0004 */ YYTPageEntry* pTPE;
};

YY_LAYOUT_ASSERT(sizeof(EmbeddedImage) == 8,              "EmbeddedImage size mismatch");
YY_LAYOUT_ASSERT(offsetof(EmbeddedImage, pName) == 0x00,  "EmbeddedImage::pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(EmbeddedImage, pTPE)  == 0x04,  "EmbeddedImage::pTPE offset mismatch");

// ============================================================================
// Globals owned by Graphics_Texture.cpp (and shared solid white texture ptr)
// ============================================================================

extern DynamicArrayOfRTexture tex_textures;
extern int                    tex_numb;
extern int                    g_DefaultTextureStage;
extern bool                   g_createsurfacedepthbuffers;
extern EmbeddedImage*         g_EmbeddedImages;
extern int                    g_NumEmbeddedImages;

extern RTexture*              g_SolidWhiteTexturePtr;

// ============================================================================
// Texture lifecycle & management functions
// ============================================================================

int   AllocTexture();
int   GR_Texture_Create_Empty(int w, int h, bool rendertarget = false, bool rendertargetlinear = false, int channels = 4);
int   GR_Texture_Create_From_File(uint8* _pF, uint32 _sz);
int   GR_Texture_Add(void* _pTexture, int _w, int _h);
int   GR_Texture_Create_And_Fill(int w, int h, uint8* _pF, uint32 _sz);
int   GR_Texture_Create(uint8* _pF, uint32 _sz, bool _rendertarget = false, bool _allowScaling = true);
bool  GR_Texture_Fill(int id, PDWordArray buf);
void  GR_Texture_Init();
void  GR_Texture_End();
void  GR_Texture_Free(int id);
bool  GR_Texture_Exists(int id);
int   GR_Texture_Create_Direct(CBitmap32* bb32);
int   GR_Texture_Create_Bytes(int w, int h, DynamicArrayOfByte* buf);
int   GR_Texture_Create_Bitmap(IBitmap* bbb, bool masked, bool smooth);
float GR_Texture_Get_Width(int id);
float GR_Texture_Get_Height(int id);
void  GR_Texture_Preload(int id);
void  GR_Texture_Set_Priority(int id, int prio);
void  GR_Texture_Set(int id);
void* GR_Texture_Get_Surface(int id);

// ============================================================================
// 2D textured drawing functions
// ============================================================================

bool  DrawIt_Color(void* tex, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, float u1, float v1, float u2, float v2, TColor c1, TColor c2, TColor c3, TColor c4);
bool  GR_Texture_Draw_Simple(int id, float x, float y);
bool  GR_Texture_Draw_Pos(YYTPageEntry* pTPE, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, unsigned int _col, float _alpha);
bool  GR_Texture_Draw_Simple(YYTPageEntry* pTPE, float x, float y);
bool  GR_Texture_Draw_Stretched(int id, float x, float y, float width, float height, TColor col, float _alpha);
bool  GR_Texture_Draw(int id, float xorig, float yorig, float x, float y, float xsc, float ysc, float rot, TColor col, float _alpha);
bool  GR_Texture_Draw(YYTPageEntry* pTPE, float xorig, float yorig, float x, float y, float xsc, float ysc, float rot, TColor col, float _alpha);
bool  GR_Texture_Draw_Part(int id, float xs, float ys, float ws, float hs, float x, float y, float xsc, float ysc, float rot, TColor col, float _alpha);
bool  GR_Texture_Draw_Part(YYTPageEntry* pTPE, float xs, float ys, float ws, float hs, float x, float y, float xsc, float ysc, float rot, TColor col, float _alpha);
bool  GR_Texture_Draw_Part_Color(int id, float xs, float ys, float ws, float hs, float x, float y, float xsc, float ysc, float rot, TColor c1, TColor c2, TColor c3, TColor c4, float _alpha);
bool  GR_Texture_Draw_Part_Color(YYTPageEntry* pTPE, float xs, float ys, float ws, float hs, float x, float y, float xsc, float ysc, float rot, TColor c1, TColor c2, TColor c3, TColor c4, float alpha);
bool  GR_Texture_Draw_Tiled(int id, float xorig, float yorig, float x, float y, float xsc, float ysc, bool htiled, bool vtiled, float xr, float yr, float wr, float hr, TColor col, float alpha);
bool  GR_Texture_Draw_Tiled(YYTPageEntry* pTPE, float xorig, float yorig, float x, float y, float xsc, float ysc, bool htiled, bool vtiled, float xr, float yr, float wr, float hr, TColor col, float alpha);

void  FINALIZE_Graphics_Texture();

// ============================================================================
// Embedded WAD image table
// ============================================================================

bool           EmbeddedImages_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
EmbeddedImage* EmbeddedImage_Find(char* _pName, bool _substring);

#endif // __GRAPHICS_TEXTURE_H__
