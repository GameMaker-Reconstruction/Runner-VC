// ============================================================================
// Files/Function/Function_Resource.cpp
// GML runtime resource query, modification, creation, prefetch/flush, and
// asset lookup functions for sprites, backgrounds, sounds, fonts, paths,
// scripts, timelines, objects, rooms, and shaders.
// ============================================================================

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/LLVM/Ref.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Constant.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/VM.h"
#include "Files/Graphics/Graphics_Bitmap32.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Graphics/Graphics_Surface.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Background/Background_Class.h"
#include "Files/Background/Background_Main.h"
#include "Files/Sound/CSound.h"
#include "Files/Sound/Sound_Main.h"
#include "Files/Sound/Audio_Main.h"
#include "Files/Font/Font_Class.h"
#include "Files/Font/Font_Main.h"
#include "Files/Path/Path_Class.h"
#include "Files/Path/Path_Main.h"
#include "Files/Script/Script_Class.h"
#include "Files/Script/Script_Main.h"
#include "Files/TimeLine/TimeLine_Class.h"
#include "Files/TimeLine/TimeLine_Main.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Main.h"
#include "Files/Shader/Shader_Main.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Handle_Collision.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Runner/YYFile.h"

// ============================================================================
// External runtime helpers from JS / Array modules
// ============================================================================

extern bool JS_IsCallable_Object(YYObjectBase* _pObj);
extern void Call_RValue(YYObjectBase* _pSelf, RValue* _pRes, RValue* _pFunc, int _argc, RValue* _pArgs);
extern void CreateArray(RValue* _pResult, int _count, ...);

// ============================================================================
// Helper for resolving RTexture* from CSprite/CBackground texture handle
// ============================================================================

static inline RTexture* ResolveRTexture(intptr_t tex)
{
    uint32 utex = (uint32)tex;
    if ((utex > (uint32)tex_textures.length) && (utex != 0xFFFFFFFFu))
    {
        YYTPageEntry* pTPE = (YYTPageEntry*)(uintptr_t)tex;
        return tex_textures.arr[pTPE->tp];
    }
    return tex_textures.arr[utex];
}

// ============================================================================
// Sprite functions
// ============================================================================

void F_SpriteExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (Sprite_Exists(YYGetInt32(arg, 0)))
    {
        Result.val = 1.0;
    }
}

void F_SpriteGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    YYCreateString(&Result, Sprite_Name(YYGetInt32(arg, 0)));
}

void F_SpriteGetNumber(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_numb : -1.0;
}

void F_SpriteGetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_w : -1.0;
}

void F_SpriteGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_h : -1.0;
}

void F_SpriteGetTransparent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (pSpr->i_transp ? 1.0 : 0.0) : -1.0;
}

void F_SpriteGetSmooth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (pSpr->i_smooth ? 1.0 : 0.0) : -1.0;
}

void F_SpriteGetPreload(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (pSpr->i_preload ? 1.0 : 0.0) : -1.0;
}

void F_SpriteGetXoffset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_xorig : -1.0;
}

void F_SpriteGetYoffset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_yorig : -1.0;
}

void F_SpriteGetBboxMode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_bboxmode : -1.0;
}

void F_SpriteGetBboxLeft(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_bbox.left : -1.0;
}

void F_SpriteGetBboxRight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_bbox.right : -1.0;
}

void F_SpriteGetBboxTop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_bbox.top : -1.0;
}

void F_SpriteGetBboxBottom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (double)pSpr->i_bbox.bottom : -1.0;
}

void F_SpriteGetPrecise(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSpr != NULL) ? (pSpr->i_colcheck ? 1.0 : 0.0) : -1.0;
}

void MarkInstancesAsDirty(int spr)
{
    CInstance* pInst = Run_Room->m_Active.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->m_pNext;
        if (pInst->i_spriteindex == spr)
        {
            pInst->m_bbox_dirty = true;
            CollisionMarkDirty(pInst);
        }
        pInst = pNext;
    }

    pInst = Run_Room->m_Deactive.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->m_pNext;
        if (pInst->i_spriteindex == spr)
        {
            pInst->m_bbox_dirty = true;
            CollisionMarkDirty(pInst);
        }
        pInst = pNext;
    }
}

void F_SpriteSetOffset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int spr = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(spr);
    if (pSpr != NULL)
    {
        pSpr->i_xorig = YYGetInt32(arg, 1);
        pSpr->i_yorig = YYGetInt32(arg, 2);
        MarkInstancesAsDirty(spr);
    }
}

void F_SpriteSetBboxMode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int spr = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(spr);
    if (pSpr != NULL)
    {
        pSpr->SetBoundingBoxMode(YYGetInt32(arg, 1));
        MarkInstancesAsDirty(spr);
    }
}

void F_SpriteSetBbox(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int spr = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(spr);
    if (pSpr != NULL)
    {
        YYRECT bbox;
        bbox.left   = YYGetInt32(arg, 1);
        bbox.top    = YYGetInt32(arg, 2);
        bbox.right  = YYGetInt32(arg, 3);
        bbox.bottom = YYGetInt32(arg, 4);
        pSpr->SetBoundingBox(&bbox);
        MarkInstancesAsDirty(spr);
    }
}

void F_SpriteSetPrecise(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int spr = YYGetInt32(arg, 0);
    // Preserves the exact original runner call reading arg 0 twice.
    int val = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(spr);
    if (pSpr != NULL)
    {
        if ((val > 0) && (pSpr->m_type != SPRITETYPE_BITMAP) && (pSpr->i_colmask.length == 0))
        {
            Error_Show_Action("sprite_set_precise: can't set precise collision on vector sprite with no collision masks generated", false);
            return;
        }
        pSpr->SetCollisionChecking(val > 0);
        MarkInstancesAsDirty(spr);
    }
}

void F_SpriteSetAlphaFromSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind  = YYGetInt32(arg, 0);
    int src  = YYGetInt32(arg, 1);
    CSprite* pDst = Sprite_Data(ind);
    CSprite* pSrc = Sprite_Data(src);
    if ((pDst != NULL) && (pSrc != NULL))
    {
        if (pDst->m_type != SPRITETYPE_BITMAP)
        {
            Error_Show_Action("sprite_set_alpha_from_sprite: not supported with vector sprites - sprite to change is a vector sprite", false);
        }
        else if (pSrc->m_type != SPRITETYPE_BITMAP)
        {
            Error_Show_Action("sprite_set_alpha_from_sprite: not supported with vector sprites - sprite to derive transparency from is a vector sprite", false);
        }
        else
        {
            pDst->SetAlphaFromSprite(pSrc);
        }
    }
}

void F_SpriteCreateFromScreen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    int spr = Sprite_AddEmpty();
    Result.val = (double)spr;

    int x = YYGetInt32(arg, 0);
    int y = YYGetInt32(arg, 1);
    int w = YYGetInt32(arg, 2);
    int h = YYGetInt32(arg, 3);
    IBitmap* pBmp = GR_D3D_Screenshot_Part(x, y, w, h);
    if (pBmp != NULL)
    {
        if (argc == 8)
        {
            int  removeback = YYGetInt32(arg, 4);
            bool transp     = (removeback > 0);
            bool usealpha   = (removeback <= 0);
            CSprite* pSpr   = Sprite_Data(spr);
            bool smooth     = (YYGetInt32(arg, 5) > 0);
            int  xorig      = YYGetInt32(arg, 6);
            int  yorig      = YYGetInt32(arg, 7);
            pSpr->CreateFromBitmap(pBmp, true, transp, smooth, true, xorig, yorig, usealpha);
        }
        else
        {
            CSprite* pSpr = Sprite_Data(spr);
            bool precise  = (YYGetInt32(arg, 4) > 0);
            bool transp   = (YYGetInt32(arg, 5) > 0);
            bool smooth   = (YYGetInt32(arg, 6) > 0);
            bool preload  = (YYGetInt32(arg, 7) > 0);
            int  xorig    = YYGetInt32(arg, 8);
            int  yorig    = YYGetInt32(arg, 9);
            pSpr->CreateFromBitmap(pBmp, precise, transp, smooth, preload, xorig, yorig, false);
        }
        delete pBmp;
    }
}

void F_SpriteAddFromScreen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL)
    {
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            Error_Show_Action("sprite_add_from_screen: not supported with vector sprites", false);
        }
        else
        {
            int x = YYGetInt32(arg, 1);
            int y = YYGetInt32(arg, 2);
            int w = YYGetInt32(arg, 3);
            int h = YYGetInt32(arg, 4);
            IBitmap* pBmp = GR_D3D_Screenshot_Part(x, y, w, h);
            int  removeback = YYGetInt32(arg, 5);
            bool transp     = (removeback > 0);
            bool usealpha   = (removeback <= 0);
            bool smooth     = (YYGetInt32(arg, 6) > 0);
            pSpr->AddFromBitmap(pBmp, transp, smooth, usealpha);
            if (pBmp != NULL)
            {
                delete pBmp;
            }
        }
    }
}

void F_SpriteCreateFromSurface(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Sprite_AddEmpty();

    int id = YYGetInt32(arg, 0);
    int x  = YYGetInt32(arg, 1);
    int y  = YYGetInt32(arg, 2);
    int w  = YYGetInt32(arg, 3);
    int h  = YYGetInt32(arg, 4);
    IBitmap* pBmp = GR_Surface_Screenshot_Part(id, x, y, w, h);
    if (pBmp != NULL)
    {
        if (argc == 11)
        {
            CSprite* pSpr = Sprite_Data((int)lrint(Result.val));
            bool precise  = (YYGetInt32(arg, 5) > 0);
            bool transp   = (YYGetInt32(arg, 6) > 0);
            bool smooth   = (YYGetInt32(arg, 7) > 0);
            bool preload  = (YYGetInt32(arg, 8) > 0);
            int  xorig    = YYGetInt32(arg, 9);
            int  yorig    = YYGetInt32(arg, 10);
            pSpr->CreateFromBitmap(pBmp, precise, transp, smooth, preload, xorig, yorig, true);
        }
        else
        {
            int  removeback = YYGetInt32(arg, 5);
            bool transp     = (removeback > 0);
            bool usealpha   = (removeback <= 0);
            CSprite* pSpr   = Sprite_Data((int)lrint(Result.val));
            bool smooth     = (YYGetInt32(arg, 6) > 0);
            int  xorig      = YYGetInt32(arg, 7);
            int  yorig      = YYGetInt32(arg, 8);
            pSpr->CreateFromBitmap(pBmp, true, transp, smooth, false, xorig, yorig, usealpha);
        }
        delete pBmp;
    }
}

void F_SpriteAddFromSurface(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL)
    {
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            Error_Show_Action("sprite_add_from_surface: not supported with vector sprites", false);
        }
        else if (pSpr->i_bitmaps.arr != NULL)
        {
            int id = YYGetInt32(arg, 1);
            int x  = YYGetInt32(arg, 2);
            int y  = YYGetInt32(arg, 3);
            int w  = YYGetInt32(arg, 4);
            int h  = YYGetInt32(arg, 5);
            IBitmap* pBmp = GR_Surface_Screenshot_Part(id, x, y, w, h);
            if (pBmp != NULL)
            {
                int  removeback = YYGetInt32(arg, 6);
                bool transp     = (removeback > 0);
                bool usealpha   = (removeback <= 0);
                bool smooth     = (YYGetInt32(arg, 7) > 0);
                pSpr->AddFromBitmap(pBmp, transp, smooth, usealpha);
                delete pBmp;
            }
        }
        else
        {
            Error_Show_Action("sprite_add_from_surface() requires the destination sprite to have been duplicated", false);
        }
    }
}

void F_SpriteAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    String fname   = YYGetString(arg, 0);
    int    imgnumb = YYGetInt32(arg, 1);
    int    a2      = YYGetInt32(arg, 2);
    int    a3      = YYGetInt32(arg, 3);
    int    a4      = YYGetInt32(arg, 4);
    int    spr;
    if (argc == 6)
    {
        int yorig = YYGetInt32(arg, 5);
        spr = Sprite_Add(fname, imgnumb, false, a2 > 0, a3 > 0, false, a4, yorig);
    }
    else
    {
        bool precise     = (a2 > 0);
        bool transparent = (a3 > 0);
        bool smooth      = (a4 > 0);
        bool preload     = (YYGetInt32(arg, 5) > 0);
        int  xorig       = YYGetInt32(arg, 6);
        int  yorig       = YYGetInt32(arg, 7);
        spr = Sprite_Add(fname, imgnumb, precise, transparent, smooth, preload, xorig, yorig);
    }
    Result.val = (double)spr;
}

void F_SpriteAddSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    dbg_csol.Output("unsupported function");
}

void F_SpriteReplaceSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    dbg_csol.Output("unsupported function");
}

void F_BackgroundAddBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    dbg_csol.Output("unsupported function");
}

void F_BackgroundReplaceBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    dbg_csol.Output("unsupported function");
}

void F_SpriteReplace(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    int ind = YYGetInt32(arg, 0);
    int res = -1;
    if (Sprite_Data(ind) != NULL)
    {
        if (argc == 9)
        {
            String fname       = YYGetString(arg, 1);
            int    imgnumb     = YYGetInt32(arg, 2);
            bool   precise     = (YYGetInt32(arg, 3) > 0);
            bool   transparent = (YYGetInt32(arg, 4) > 0);
            bool   smooth      = (YYGetInt32(arg, 5) > 0);
            bool   preload     = (YYGetInt32(arg, 6) > 0);
            int    xorig       = YYGetInt32(arg, 7);
            int    yorig       = YYGetInt32(arg, 8);
            res = Sprite_Replace(ind, fname, imgnumb, precise, transparent, smooth, preload, xorig, yorig) ? 1 : 0;
        }
        else if (argc == 7)
        {
            String fname       = YYGetString(arg, 1);
            int    imgnumb     = YYGetInt32(arg, 2);
            bool   transparent = (YYGetInt32(arg, 3) > 0);
            bool   smooth      = (YYGetInt32(arg, 4) > 0);
            int    xorig       = YYGetInt32(arg, 5);
            int    yorig       = YYGetInt32(arg, 6);
            res = Sprite_Replace(ind, fname, imgnumb, true, transparent, smooth, true, xorig, yorig) ? 1 : 0;
        }
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)res;
}

void F_SpriteAddAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    String fname   = YYGetString(arg, 0);
    int    imgnumb = YYGetInt32(arg, 1);
    bool   smooth  = (YYGetInt32(arg, 2) > 0);
    bool   preload = YYGetBool(arg, 3);
    int    xorig   = YYGetInt32(arg, 4);
    int    yorig   = YYGetInt32(arg, 5);
    Result.val = (double)Sprite_Add_Alpha(fname, imgnumb, smooth, preload, xorig, yorig);
}

void F_SpriteReplaceAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (Sprite_Data(ind) != NULL)
    {
        String fname   = YYGetString(arg, 1);
        int    imgnumb = YYGetInt32(arg, 2);
        bool   smooth  = (YYGetInt32(arg, 3) > 0);
        bool   preload = (YYGetInt32(arg, 4) > 0);
        int    xorig   = YYGetInt32(arg, 5);
        int    yorig   = YYGetInt32(arg, 6);
        Sprite_Replace_Alpha(ind, fname, imgnumb, smooth, preload, xorig, yorig);
    }
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

void F_SpriteDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    if (Sprite_Data(ind) != NULL)
    {
        Result.val = (double)(Sprite_Delete(ind) ? 1 : 0);
    }
    else
    {
        Result.val = -1.0;
    }
}

void F_SpriteDuplicate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(ind);
    if (pSpr != NULL)
    {
        if (pSpr->m_type == SPRITETYPE_SPINE)
        {
            Error_Show_Action("sprite_duplicate: not supported for skeleton based sprites", false);
            return;
        }
        if (pSpr->m_type == SPRITETYPE_SWF)
        {
            Error_Show_Action("sprite_duplicate: not supported for vector sprites", false);
            return;
        }
        Result.kind = VALUE_REAL;
        Result.val  = (double)Sprite_Duplicate(ind);
    }
    else
    {
        Result.kind = VALUE_REAL;
        Result.val  = -1.0;
    }
}

void F_SpriteAssign(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int src = YYGetInt32(arg, 1);
    CSprite* pDst = Sprite_Data(ind);
    CSprite* pSrc = Sprite_Data(src);
    if ((pDst != NULL) && (pSrc != NULL))
    {
        if (pDst->m_type == SPRITETYPE_SWF)
        {
            Error_Show_Action("sprite_assign: not supported for vector sprites - destination sprite is a vector sprite", false);
        }
        else if (pSrc->m_type == SPRITETYPE_SWF)
        {
            Error_Show_Action("sprite_assign: not supported for vector sprites - source sprite is a vector sprite", false);
        }
        else if (pDst->m_type == SPRITETYPE_SPINE)
        {
            Error_Show_Action("sprite_assign: not supported for skeleton based sprites - destination sprite is a skeleton sprite", false);
        }
        else if (pSrc->m_type == SPRITETYPE_SPINE)
        {
            Error_Show_Action("sprite_assign: not supported for skeleton based sprites - source sprite is a skeleton sprite", false);
        }
        else if (!Sprite_Assign(ind, src))
        {
            Error_Show_Action("Error assigning a sprite.", false);
        }
    }
    else
    {
        Error_Show_Action("Cannot assign to or from non-existing sprite", false);
    }
}

void F_SpriteMerge(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int src = YYGetInt32(arg, 1);
    CSprite* pDst = Sprite_Data(ind);
    CSprite* pSrc = Sprite_Data(src);
    if ((pDst != NULL) && (pSrc != NULL))
    {
        if (pDst->m_type == SPRITETYPE_SWF)
        {
            Error_Show_Action("sprite_merge: not supported for vector sprites - destination sprite is a vector sprite", false);
        }
        else if (pSrc->m_type == SPRITETYPE_SWF)
        {
            Error_Show_Action("sprite_merge: not supported for vector sprites - source sprite is a vector sprite", false);
        }
        else if (pDst->m_type == SPRITETYPE_SPINE)
        {
            Error_Show_Action("sprite_merge: not supported for skeleton based sprites - destination sprite is a skeleton sprite", false);
        }
        else if (pSrc->m_type == SPRITETYPE_SPINE)
        {
            Error_Show_Action("sprite_merge: not supported for skeleton based sprites - source sprite is a skeleton sprite", false);
        }
        else
        {
            pDst->AddFromSprite(pSrc);
        }
    }
    else
    {
        Error_Show_Action("Cannot merge to or from non-existing sprite", false);
    }
}

void F_SpriteSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int    ind    = YYGetInt32(arg, 0);
    int    subimg = YYGetInt32(arg, 1);
    String fname  = YYGetString(arg, 2);
    CSprite* pSpr = Sprite_Data(ind);
    if (pSpr != NULL)
    {
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            Error_Show_Action("sprite_save: not supported for vector sprites", false);
        }
        else
        {
            IBitmap* pBmp = pSpr->GetBitmap32(subimg);
            if (pBmp != NULL)
            {
                int stride = 0;
                void* pBuffer = NULL;
                void* pToken = pBmp->LockBits(0, &pBuffer, &stride);
                if (pBuffer != NULL)
                {
                    WritePNG32((char*)fname, pBuffer, pSpr->i_w, pSpr->i_h);
                }
                pBmp->UnlockBits(pToken);
                delete pBmp;
            }
            else
            {
                dbg_csol.Output("sprite_save() failed - no bitmap data available\n");
            }
        }
    }
}

void F_SpriteSaveStrip(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int    ind   = YYGetInt32(arg, 0);
    String fname = YYGetString(arg, 1);
    CSprite* pSpr = Sprite_Data(ind);
    if ((pSpr != NULL) && (fname != NULL))
    {
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            Error_Show_Action("sprite_save_strip: not supported for vector sprites", false);
        }
        else if (pSpr->i_numb > 0)
        {
            CBitmap32* pStrip = new CBitmap32(pSpr->i_w * pSpr->i_numb, pSpr->i_h, 0xFF000000);
            bool ok = true;
            for (int i = 0; i < pSpr->i_numb; ++i)
            {
                if ((pSpr->i_bitmaps.arr == NULL) || (pSpr->i_bitmaps.arr[i] == NULL))
                {
                    dbg_csol.Output("sprite_save_strip() failed - Missing bitmap data\n");
                    ok = false;
                    break;
                }
                CBitmap32* pFrame = pSpr->i_bitmaps.arr[i];
                uint32* dst = pStrip->GetData()->arr + (i * pSpr->i_w);
                uint32* src = pFrame->GetData()->arr;
                for (int y = 0; y < pStrip->GetHeight(); ++y)
                {
                    memcpy(dst, src, (size_t)pFrame->GetWidth() * 4);
                    dst += pStrip->GetWidth();
                    src += pFrame->GetWidth();
                }
            }

            if (ok)
            {
                IBitmap* pBmp = pStrip->CreateBitmap32();
                if (pBmp != NULL)
                {
                    int stride = 0;
                    void* pBuffer = NULL;
                    void* pToken = pBmp->LockBits(0, &pBuffer, &stride);
                    if (pBuffer != NULL)
                    {
                        WritePNG32((char*)fname, pBuffer, pStrip->GetWidth(), pStrip->GetHeight());
                    }
                    pBmp->UnlockBits(pToken);
                    delete pBmp;
                }
            }
            delete pStrip;
        }
    }
}

void F_SpriteCollisionMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if ((pSpr != NULL) && (pSpr->i_numb > 0))
    {
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            Error_Show_Action("sprite_collision_mask: not supported for vector sprites", false);
        }
        else
        {
            bool sepmasks = (YYGetInt32(arg, 1) > 0);
            int  bbmode   = YYGetInt32(arg, 2);
            YYRECT bbox;
            bbox.left     = YYGetInt32(arg, 3);
            bbox.top      = YYGetInt32(arg, 4);
            bbox.right    = YYGetInt32(arg, 5);
            bbox.bottom   = YYGetInt32(arg, 6);
            int kind      = YYGetInt32(arg, 7);
            int tolerance = YYGetInt32(arg, 8);
            pSpr->i_colcheck = true;
            pSpr->ComputeMask(sepmasks, bbmode, bbox, kind, tolerance);
        }
    }
}

// ============================================================================
// Background functions
// ============================================================================

void F_BackgroundExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (Background_Exists(YYGetInt32(arg, 0)))
    {
        Result.val = 1.0;
    }
}

void F_BackgroundGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    YYCreateString(&Result, Background_Name(YYGetInt32(arg, 0)));
}

void F_BackgroundGetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CBackground* pBg = Background_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pBg != NULL) ? (double)pBg->GetWidth() : -1.0;
}

void F_BackgroundGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CBackground* pBg = Background_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pBg != NULL) ? (double)pBg->GetHeight() : -1.0;
}

void F_BackgroundGetTransparent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CBackground* pBg = Background_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pBg != NULL) ? (pBg->GetTransparent() ? 1.0 : 0.0) : -1.0;
}

void F_BackgroundGetSmooth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CBackground* pBg = Background_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pBg != NULL) ? (pBg->Smooth() ? 1.0 : 0.0) : -1.0;
}

void F_BackgroundGetPreload(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CBackground* pBg = Background_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pBg != NULL) ? (pBg->GetPreload() ? 1.0 : 0.0) : -1.0;
}

void F_BackgroundSetAlphaFromBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CBackground* pDst = Background_Data(YYGetInt32(arg, 0));
    CBackground* pSrc = Background_Data(YYGetInt32(arg, 1));
    if ((pDst != NULL) && (pSrc != NULL))
    {
        pDst->SetAlphaFromBackground(pSrc);
    }
}

void F_BackgroundCreateFromScreen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    int ind = Background_AddEmpty();
    CBackground* pBg = Background_Data(ind);
    Result.val = (double)ind;

    int x = YYGetInt32(arg, 0);
    int y = YYGetInt32(arg, 1);
    int w = YYGetInt32(arg, 2);
    int h = YYGetInt32(arg, 3);
    IBitmap* pBmp = GR_D3D_Screenshot_Part(x, y, w, h);
    if (pBmp != NULL)
    {
        if (argc == 7)
        {
            bool transp  = (YYGetInt32(arg, 4) > 0);
            bool smooth  = (YYGetInt32(arg, 5) > 0);
            bool preload = (YYGetInt32(arg, 6) > 0);
            pBg->CreateFromBitmap(pBmp, transp, smooth, preload, false);
        }
        else if (argc == 6)
        {
            int  removeback = YYGetInt32(arg, 4);
            bool transp     = (removeback > 0);
            bool usealpha   = (removeback <= 0);
            bool smooth     = (YYGetInt32(arg, 5) > 0);
            pBg->CreateFromBitmap(pBmp, transp, smooth, false, usealpha);
        }
        delete pBmp;
    }
}

void F_BackgroundCreateFromSurface(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    int ind = Background_AddEmpty();
    CBackground* pBg = Background_Data(ind);
    Result.val = (double)ind;

    int id = YYGetInt32(arg, 0);
    int x  = YYGetInt32(arg, 1);
    int y  = YYGetInt32(arg, 2);
    int w  = YYGetInt32(arg, 3);
    int h  = YYGetInt32(arg, 4);
    IBitmap* pBmp = GR_Surface_Screenshot_Part(id, x, y, w, h);
    if (pBmp != NULL)
    {
        bool removeback = YYGetBool(arg, 5);
        bool smooth     = YYGetBool(arg, 6);
        bool preload    = (argc == 7) ? true : YYGetBool(arg, 7);
        pBg->CreateFromBitmap(pBmp, removeback, smooth, preload, !removeback);
        delete pBmp;
    }
}

void F_BackgroundCreateColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    int ind = Background_AddEmpty();
    CBackground* pBg = Background_Data(ind);
    Result.val = (double)ind;

    int    w   = YYGetInt32(arg, 0);
    int    h   = YYGetInt32(arg, 1);
    TColor col = (TColor)YYGetInt32(arg, 2);
    bool   preload = (argc == 4) ? YYGetBool(arg, 3) : true;
    pBg->CreateColor(w, h, col, preload);
}

void F_BackgroundCreateGradient(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    // Preserves the exact original runner sequence calling Background_AddEmpty() twice.
    CBackground* pBg = Background_Data(Background_AddEmpty());
    Result.val = (double)Background_AddEmpty();

    int    w    = YYGetInt32(arg, 0);
    int    h    = YYGetInt32(arg, 1);
    TColor col1 = (TColor)YYGetInt32(arg, 2);
    TColor col2 = (TColor)YYGetInt32(arg, 3);
    int    kind = YYGetInt32(arg, 4);
    bool   preload = (argc == 5) ? true : YYGetBool(arg, 5);
    pBg->CreateGradient(w, h, col1, col2, kind, preload);
}

void F_BackgroundAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    String fname       = YYGetString(arg, 0);
    bool   transparent = YYGetBool(arg, 1);
    bool   smooth      = YYGetBool(arg, 2);
    bool   preload     = (argc == 3) ? true : YYGetBool(arg, 3);
    Result.val = (double)Background_Add(fname, transparent, smooth, preload);
}

void F_BackgroundAddAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    String fname   = YYGetString(arg, 0);
    bool   preload = YYGetBool(arg, 1);
    Result.val = (double)Background_Add_Alpha(fname, preload);
}

void F_BackgroundReplace(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    int ind = YYGetInt32(arg, 0);
    bool res = false;
    if (Background_Data(ind) != NULL)
    {
        String fname       = YYGetString(arg, 1);
        bool   transparent = YYGetBool(arg, 2);
        bool   smooth      = YYGetBool(arg, 3);
        bool   preload     = (argc == 5) ? YYGetBool(arg, 4) : true;
        res = Background_Replace(ind, fname, transparent, smooth, preload);
    }
    else
    {
        Error_Show_Action("Trying to replace non-existing background.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_BackgroundReplaceAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    bool res = false;
    if (Background_Data(ind) != NULL)
    {
        String fname   = YYGetString(arg, 1);
        bool   preload = YYGetBool(arg, 2);
        res = Background_Replace_Alpha(ind, fname, preload);
    }
    else
    {
        Error_Show_Action("Trying to replace non-existing background.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_BackgroundDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    bool res = false;
    if (Background_Exists(ind))
    {
        res = Background_Delete(ind);
    }
    else
    {
        Error_Show_Action("Trying to delete non-existing background.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_BackgroundDuplicate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    double res = -1.0;
    if (Background_Exists(ind))
    {
        res = (double)Background_Duplicate(ind);
    }
    else
    {
        Error_Show_Action("Trying to duplicate non-existing background.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = res;
}

void F_BackgroundAssign(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int src = YYGetInt32(arg, 1);
    if (!Background_Assign(ind, src))
    {
        Error_Show_Action("Error assigning a background.", false);
    }
}

void F_BackgroundSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int    ind   = YYGetInt32(arg, 0);
    String fname = YYGetString(arg, 1);
    CBackground* pBg = Background_Data(ind);
    if ((pBg != NULL) && (fname != NULL))
    {
        CBitmap32* pBmp32 = pBg->GetBitmap32();
        IBitmap* pBmp = (pBmp32 != NULL) ? pBmp32->CreateBitmap32() : NULL;
        if (pBmp != NULL)
        {
            int stride = 0;
            void* pBuffer = NULL;
            void* pToken = pBmp->LockBits(0, &pBuffer, &stride);
            if (pBuffer != NULL)
            {
                WritePNG32((char*)fname, pBuffer, pBg->GetWidth(), pBg->GetHeight());
            }
            pBmp->UnlockBits(pToken);
            delete pBmp;
        }
        else
        {
            dbg_csol.Output("background_save() failed - no bitmap data available\n");
        }
    }
    else
    {
        Error_Show_Action("Trying to save non-existing background bitmap.", false);
    }
}

// ============================================================================
// Sound functions
// ============================================================================

void F_SoundExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    bool exists = g_UseNewAudio ? Audio_Exists(ind) : Sound_Exists(ind);
    Result.kind = VALUE_REAL;
    Result.val  = (double)(exists ? 1 : 0);
}

void F_SoundGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    String name = g_UseNewAudio ? Audio_GetName(ind) : Sound_Name(ind);
    YYCreateString(&Result, name);
}

void F_SoundGetKind(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSound* pSnd = Sound_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pSnd != NULL) ? (double)pSnd->s_kind : -1.0;
}

void F_SoundGetPreload(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CSound* pSnd = Sound_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (double)((pSnd != NULL) && pSnd->s_preload);
}

void F_SoundDiscard(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio)
    {
        CSound* pSnd = Sound_Data(YYGetInt32(arg, 0));
        if (pSnd != NULL)
        {
            pSnd->Discard();
        }
    }
}

void F_SoundRestore(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio)
    {
        CSound* pSnd = Sound_Data(YYGetInt32(arg, 0));
        if (pSnd != NULL)
        {
            pSnd->Restore();
        }
    }
}

void F_SoundAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio)
    {
        Result.kind = VALUE_REAL;
        String fname   = YYGetString(arg, 0);
        int    kind    = YYGetInt32(arg, 1);
        bool   preload = YYGetBool(arg, 2);
        Result.val = (double)Sound_Add(fname, kind, preload);
    }
}

void F_SoundReplace(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio)
    {
        int ind = YYGetInt32(arg, 0);
        bool res = false;
        if (Sound_Data(ind) != NULL)
        {
            String fname   = YYGetString(arg, 1);
            int    kind    = YYGetInt32(arg, 2);
            bool   preload = YYGetBool(arg, 3);
            res = Sound_Replace(ind, fname, kind, preload);
        }
        Result.kind = VALUE_REAL;
        Result.val  = (double)(res ? 1 : 0);
    }
}

void F_SoundDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio)
    {
        int ind = YYGetInt32(arg, 0);
        bool res = false;
        if (Sound_Data(ind) != NULL)
        {
            res = Sound_Delete(ind);
        }
        else
        {
            Error_Show_Action("Trying to delete non-existing sound.", false);
        }
        Result.kind = VALUE_REAL;
        Result.val  = (double)(res ? 1 : 0);
    }
}

// ============================================================================
// Font functions
// ============================================================================

void F_FontExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (Font_Exists(YYGetInt32(arg, 0)))
    {
        Result.val = 1.0;
    }
}

void F_FontGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    YYCreateString(&Result, Font_Name(YYGetInt32(arg, 0)));
}

void F_FontGetFontName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CFontGM* pFont = Font_Data(YYGetInt32(arg, 0));
    String name = (pFont != NULL) ? pFont->GetName() : NULL;
    YYCreateString(&Result, name);
}

void F_FontGetSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CFontGM* pFont = Font_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pFont != NULL) ? (double)pFont->GetSize() : 0.0;
}

void F_FontGetBold(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CFontGM* pFont = Font_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (double)((pFont != NULL) && pFont->GetBold());
}

void F_FontGetItalic(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CFontGM* pFont = Font_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (double)((pFont != NULL) && pFont->GetItalic());
}

void F_FontGetFirst(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CFontGM* pFont = Font_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pFont != NULL) ? (double)pFont->GetFirst() : -1.0;
}

void F_FontGetLast(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CFontGM* pFont = Font_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pFont != NULL) ? (double)pFont->GetLast() : -1.0;
}

void F_FontAddEnableAA(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_FontAntialias = YYGetBool(arg, 0);
}

void F_FontAddGetEnableAA(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = g_FontAntialias ? 1.0 : 0.0;
}

void F_FontAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    String name   = YYGetString(arg, 0);
    int    size   = YYGetInt32(arg, 1);
    bool   bold   = YYGetBool(arg, 2);
    bool   italic = YYGetBool(arg, 3);
    int    first  = YYGetInt32(arg, 4);
    int    last   = YYGetInt32(arg, 5);
    Result.val = (double)Font_Add(name, size, bold, italic, first, last);
}

void F_FontAddSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int spr = YYGetInt32(arg, 0);
    double res = -1.0;
    if (Sprite_Exists(spr))
    {
        int  first = (int16)YYGetInt32(arg, 1);
        bool prop  = YYGetBool(arg, 2);
        int  sep   = (int16)YYGetInt32(arg, 3);
        res = (double)Font_AddSprite(spr, first, prop, sep);
    }
    else
    {
        Error_Show_Action("Trying to create font from non-existing sprite.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = res;
}

void F_FontAddSpriteExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int spr = YYGetInt32(arg, 0);
    double res = -1.0;
    if (Sprite_Exists(spr))
    {
        String pChars = YYGetString(arg, 1);
        bool   prop   = YYGetBool(arg, 2);
        int    sep    = (int16)YYGetInt32(arg, 3);
        res = (double)Font_AddSpriteExt(spr, pChars, prop, sep);
    }
    else
    {
        Error_Show_Action("Trying to create font from non-existing sprite.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = res;
}

void F_FontReplace(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    bool res = false;
    if (Font_Exists(ind))
    {
        String name   = YYGetString(arg, 1);
        int    size   = YYGetInt32(arg, 2);
        bool   bold   = YYGetBool(arg, 3);
        bool   italic = YYGetBool(arg, 4);
        int    first  = YYGetInt32(arg, 5);
        int    last   = YYGetInt32(arg, 6);
        res = Font_Replace(ind, name, size, bold, italic, first, last);
    }
    else
    {
        Error_Show_Action("Trying to replace non-existing font.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_FontReplaceSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int spr = YYGetInt32(arg, 1);
    if (!Font_Exists(ind))
    {
        Error_Show_Action("Trying to replace non-existing font.", false);
    }
    bool res = false;
    // Preserves exact original runner check against ind rather than spr.
    if (Sprite_Exists(ind))
    {
        int  first = (int16)YYGetInt32(arg, 2);
        bool prop  = YYGetBool(arg, 3);
        int  sep   = (int16)YYGetInt32(arg, 4);
        res = Font_ReplaceSprite(ind, spr, first, prop, sep);
    }
    else
    {
        Error_Show_Action("Trying to replace font from non-existing sprite.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_FontReplaceSpriteExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int spr = YYGetInt32(arg, 1);
    if (!Font_Exists(ind))
    {
        Error_Show_Action("Trying to replace non-existing font.", false);
    }
    bool res = false;
    // Preserves exact original runner check against ind rather than spr.
    if (Sprite_Exists(ind))
    {
        String pChars = YYGetString(arg, 2);
        bool   prop   = YYGetBool(arg, 3);
        int    sep    = (int16)YYGetInt32(arg, 4);
        res = Font_ReplaceSpriteExt(ind, spr, pChars, prop, sep);
    }
    else
    {
        Error_Show_Action("Trying to replace font from non-existing sprite.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_FontDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    bool res = false;
    if (Font_Exists(ind))
    {
        res = Font_Delete(ind);
    }
    else
    {
        Error_Show_Action("Trying to delete non-existing font.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_FontSetDynamicTextureSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_nFontTextureSize = YYGetInt32(arg, 0);
}

void F_FontGetDynamicTextureSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_nFontTextureSize;
}

// ============================================================================
// Path functions
// ============================================================================

void F_PathExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Path_Exists(YYGetInt32(arg, 0));
}

void F_PathGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    YYCreateString(&Result, Path_Name(YYGetInt32(arg, 0)));
}

void F_PathGetLength(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->GetPathLength() : -1.0;
}

void F_PathGetTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    if (pPath != NULL)
    {
        float t = pPath->GetPathTime();
        float s = YYGetFloat(arg, 1);
        Result.val = (double)(t * s);
    }
    else
    {
        Result.val = -1.0;
    }
}

void F_PathGetKind(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->GetKind() : -1.0;
}

void F_PathGetClosed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (double)((pPath != NULL) && pPath->GetClosed());
}

void F_PathGetPrecision(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->GetPrecision() : -1.0;
}

void F_PathGetNumber(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->GetCount() : -1.0;
}

void F_PathGetPointX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->GetPoint(YYGetInt32(arg, 1))->x : -1.0;
}

void F_PathGetPointY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->GetPoint(YYGetInt32(arg, 1))->y : -1.0;
}

void F_PathGetPointSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->GetPoint(YYGetInt32(arg, 1))->speed : -1.0;
}

void F_PathGetX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->XPosition(YYGetFloat(arg, 1)) : -1.0;
}

void F_PathGetY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->YPosition(YYGetFloat(arg, 1)) : -1.0;
}

void F_PathGetSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pPath != NULL) ? (double)pPath->Speed(YYGetFloat(arg, 1)) : -1.0;
}

void F_PathSetKind(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        pPath->SetKind(YYGetInt32(arg, 1));
    }
}

void F_PathSetClosed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        pPath->SetClosed(YYGetBool(arg, 1));
    }
}

void F_PathSetPrecision(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        pPath->SetPrecision(YYGetInt32(arg, 1));
    }
}

void F_PathAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Path_Add();
}

void F_PathDuplicate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    double res = 0.0;
    if (Path_Data(ind) != NULL)
    {
        res = (double)Path_Duplicate(ind);
    }
    else
    {
        Error_Show_Action("Trying to duplicate non-existing path.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = res;
}

void F_PathAssign(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int src = YYGetInt32(arg, 1);
    if (!Path_Assign(ind, src))
    {
        Error_Show_Action("Error assigning a path.", false);
    }
}

void F_PathAppend(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int src = YYGetInt32(arg, 1);
    CPath* pDst = Path_Data(ind);
    CPath* pSrc = Path_Data(src);
    if (pDst != NULL)
    {
        pDst->Append(pSrc);
    }
    else
    {
        Error_Show_Action("Appending to non-existing path.", false);
        Error_Show_Action("Appending a non-existing path.", false);
    }
}

void F_PathDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    bool res = false;
    if (Path_Data(ind) != NULL)
    {
        res = Path_Delete(ind);
    }
    else
    {
        Error_Show_Action("Trying to delete non-existing path.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_PathAddPoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        float x = YYGetFloat(arg, 1);
        float y = YYGetFloat(arg, 2);
        float s = YYGetFloat(arg, 3);
        pPath->AddPoint(x, y, s);
    }
}

void F_PathInsertPoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        int   n = YYGetInt32(arg, 1);
        float x = YYGetFloat(arg, 2);
        float y = YYGetFloat(arg, 3);
        float s = YYGetFloat(arg, 4);
        pPath->InsertPoint(n, x, y, s);
    }
}

void F_PathChangePoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        int   n = YYGetInt32(arg, 1);
        float x = YYGetFloat(arg, 2);
        float y = YYGetFloat(arg, 3);
        float s = YYGetFloat(arg, 4);
        pPath->ChangePoint(n, x, y, s);
    }
}

void F_PathDeletePoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        pPath->DeletePoint(YYGetInt32(arg, 1));
    }
}

void F_PathClearPoints(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        pPath->Clear();
    }
}

void F_PathReverse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        pPath->Reverse();
    }
}

void F_PathMirror(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        pPath->Mirror();
    }
}

void F_PathFlip(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        pPath->Flip();
    }
}

void F_PathRotate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        pPath->Rotate(YYGetFloat(arg, 1));
    }
}

void F_PathReScale(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        float xscale = YYGetFloat(arg, 1);
        float yscale = YYGetFloat(arg, 2);
        pPath->Scale(xscale, yscale);
    }
}

void F_PathShift(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPath* pPath = Path_Data(YYGetInt32(arg, 0));
    if (pPath != NULL)
    {
        float xshift = YYGetFloat(arg, 1);
        float yshift = YYGetFloat(arg, 2);
        pPath->Shift(xshift, yshift);
    }
}

// ============================================================================
// Script functions
// ============================================================================

void F_ScriptExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Script_Exists(YYGetInt32(arg, 0));
}

void F_ScriptGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    YYCreateString(&Result, Script_Name(YYGetInt32(arg, 0)));
}

void F_ScriptGetText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CScript* pScr = Script_Data(YYGetInt32(arg, 0));
    String text = (pScr != NULL) ? pScr->GetText() : NULL;
    YYCreateString(&Result, text);
}

void F_ScriptExecute(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    RValue args[16];
    memset(args, 0, sizeof(args));
    RValue res;
    memset(&res, 0, sizeof(res));

    if (g_fJSGarbageCollection && ((arg[0].kind & MASK_KIND_RVALUE) == VALUE_OBJECT) && JS_IsCallable_Object(arg[0].pObj))
    {
        Call_RValue(selfinst, &Result, &arg[0], argc - 1, &arg[1]);
        return;
    }

    int ind = YYGetInt32(arg, 0);
    if (!Script_Exists(ind))
    {
        Error_Show_Action("Trying to execute non-existing script.", false);
        return;
    }

    int n = argc;
    if (n > 16)
    {
        n = 16;
    }
    for (int i = 1; i < n; ++i)
    {
        COPY_RValue(&args[i - 1], &arg[i]);
    }

    DynamicArrayOfRValue argArr;
    argArr.length = n - 1;
    argArr.arr    = args;

    int prevArgCount = g_ArgumentCount;
    g_ArgumentCount = n - 1;
    Script_Perform(YYGetInt32(arg, 0), selfinst, otherinst, n - 1, &res, &argArr);
    g_ArgumentCount = prevArgCount;

    if (Code_Error_Occured)
    {
        Error_Show_Action(Code_Error_String->get(), false);
    }

    COPY_RValue(&Result, &res);
    FREE_RValue(&res);
    for (int i = 0; i < n - 1; ++i)
    {
        FREE_RValue(&args[i]);
    }
}

// ============================================================================
// Timeline functions
// ============================================================================

void F_TimeLineExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)TimeLine_Exists(YYGetInt32(arg, 0));
}

void F_TimeLineGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    YYCreateString(&Result, TimeLine_Name(YYGetInt32(arg, 0)));
}

void F_TimeLineAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)TimeLine_Add();
}

void F_TimeLineDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    bool res = false;
    if (TimeLine_Exists(ind))
    {
        res = TimeLine_Delete(ind);
    }
    else
    {
        Error_Show_Action("Trying to delete non-existing timeline.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_TimeLineMomentClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CTimeLine* pTL = TimeLine_Data(YYGetInt32(arg, 0));
    if (pTL != NULL)
    {
        pTL->DeleteMoment(YYGetInt32(arg, 1));
    }
}

void F_TimeLineClearAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CTimeLine* pTL = TimeLine_Data(YYGetInt32(arg, 0));
    if (pTL != NULL)
    {
        pTL->Clear();
    }
}

void F_TimeLineSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CTimeLine* pTL = TimeLine_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pTL != NULL) ? (double)pTL->GetCount() : -1.0;
}

void F_TimeLineMaxMoment(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CTimeLine* pTL = TimeLine_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pTL != NULL) ? (double)pTL->GetStep(pTL->GetCount() - 1) : -1.0;
}

void F_TimeLineMomentAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("timeline_moment_add :: deprecated function\n");
}

void F_TimeLineMomentAddScript(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CTimeLine* pTL = TimeLine_Data(YYGetInt32(arg, 0));
    if (pTL != NULL)
    {
        int step   = YYGetInt32(arg, 1);
        int script = YYGetInt32(arg, 2);
        if (pTL->Find(step) < 0)
        {
            pTL->AddMomentScript(step, script);
        }
        else
        {
            pTL->MakeMomentScript(step, script);
        }
    }
}

// ============================================================================
// Object functions
// ============================================================================

void F_ObjectExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Object_Exists(YYGetInt32(arg, 0));
}

void F_ObjectGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    YYCreateString(&Result, Object_Name(YYGetInt32(arg, 0)));
}

void F_ObjectGetSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pObj != NULL) ? (double)pObj->GetSpriteIndex() : -1.0;
}

void F_ObjectGetSolid(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (double)((pObj != NULL) && pObj->GetSolid());
}

void F_ObjectGetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (double)((pObj != NULL) && pObj->GetVisible());
}

void F_ObjectGetDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pObj != NULL) ? (double)pObj->GetDepth() : -1.0;
}

void F_ObjectGetPersistent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (double)((pObj != NULL) && pObj->GetPersistent());
}

void F_ObjectGetMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pObj != NULL) ? (double)pObj->GetMask() : -1.0;
}

void F_ObjectGetParent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (pObj != NULL) ? (double)pObj->GetParent() : -1.0;
}

void F_ObjectGetPhysics(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (double)((pObj != NULL) && pObj->GetPhysicsData()->m_physicsObject);
}

void F_ObjectIsAncestor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double res = 0.0;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    if (pObj != NULL)
    {
        int par = YYGetInt32(arg, 1);
        while (pObj != NULL)
        {
            int curParent = pObj->GetParent();
            if (curParent == par)
            {
                res = 1.0;
                break;
            }
            pObj = Object_Data(curParent);
        }
    }
    Result.kind = VALUE_REAL;
    Result.val  = res;
}

void F_ObjectSetSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    if (pObj != NULL)
    {
        pObj->SetSpriteIndex(YYGetInt32(arg, 1));
    }
}

void F_ObjectSetSolid(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    if (pObj != NULL)
    {
        pObj->SetSolid(YYGetBool(arg, 1));
    }
}

void F_ObjectSetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    if (pObj != NULL)
    {
        pObj->SetVisible(YYGetBool(arg, 1));
    }
}

void F_ObjectSetDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    if (pObj != NULL)
    {
        pObj->SetDepth(YYGetInt32(arg, 1));
    }
}

void F_ObjectSetPersistent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    if (pObj != NULL)
    {
        pObj->SetPersistent(YYGetBool(arg, 1));
    }
}

void F_ObjectSetMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    if (pObj != NULL)
    {
        pObj->SetMask(YYGetInt32(arg, 1));
    }
}

void F_ObjectSetCollisions(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    if (pObj != NULL)
    {
        pObj->SetFastCollision(YYGetBool(arg, 1));
    }
}

void F_ObjectSetParent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int par = YYGetInt32(arg, 1);
    if (ind == par)
    {
        return;
    }
    CObjectGM* pObj = Object_Data(ind);
    if (pObj == NULL)
    {
        return;
    }
    if (par < 0)
    {
        pObj->SetParent(-1);
        return;
    }
    CObjectGM* pPar = Object_Data(par);
    if (pPar == NULL)
    {
        Error_Show_Action("Setting a non-existing parent.", false);
        return;
    }
    if (pPar->IsDecendentOf(ind))
    {
        Error_Show_Action("Creating a cycle in the parent relation.", false);
        return;
    }
    pObj->SetParent(par);
    if ((unsigned int)par <= 999999u)
    {
        pObj->SetParentPointer(Object_Data(par));
    }
    Create_Object_Lists();
}

void F_ObjectAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Object_Add();
}

void F_ObjectDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    bool res = false;
    if (Object_Exists(ind))
    {
        res = Object_Delete(ind);
    }
    else
    {
        Error_Show_Action("Trying to delete non-existing object.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)(res ? 1 : 0);
}

void F_ObjectEventClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CObjectGM* pObj = Object_Data(YYGetInt32(arg, 0));
    if (pObj != NULL)
    {
        int etype = YYGetInt32(arg, 1);
        int enumb = YYGetInt32(arg, 2);
        CEvent* pEv = pObj->GetEventDirect(etype, enumb);
        if (pEv != NULL)
        {
            pEv->Clear();
            Create_Object_Lists();
        }
    }
}

void F_ObjectEventAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("object_event_add :: deprecated function\n");
}

// ============================================================================
// Room functions
// ============================================================================

void F_RoomExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Room_Exists(YYGetInt32(arg, 0));
}

void F_RoomGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    YYCreateString(&Result, Room_Name(YYGetInt32(arg, 0)));
}

void F_RoomSetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    if (pRoom != NULL)
    {
        pRoom->r_width = YYGetInt32(arg, 1);
    }
}

void F_RoomSetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    if (pRoom != NULL)
    {
        pRoom->r_height = YYGetInt32(arg, 1);
    }
}

void F_RoomSetCaption(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    if (pRoom != NULL)
    {
        String str = YYGetString(arg, 1);
        if (pRoom->r_caption != NULL)
        {
            YYFree(pRoom->r_caption);
        }
        pRoom->r_caption = YYStrDup(str);
    }
}

void F_RoomSetPersistent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    if (pRoom != NULL)
    {
        pRoom->r_persistent = YYGetBool(arg, 1);
    }
}

void F_RoomSetCode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    if (pRoom != NULL)
    {
        String str = YYGetString(arg, 1);
        if (pRoom->r_code != NULL)
        {
            YYFree(pRoom->r_code);
        }
        pRoom->r_code = YYStrDup(str);
    }
}

void F_RoomSetBackgroundColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    if (pRoom != NULL)
    {
        pRoom->r_color     = (TColor)YYGetInt32(arg, 1);
        pRoom->r_showcolor = YYGetBool(arg, 2);
    }
}

void F_RoomSetBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    unsigned int bind = (unsigned int)YYGetInt32(arg, 1);
    CRoom* pRoom = Room_Data(ind);
    if ((pRoom != NULL) && (bind < MAX_BACKGROUND))
    {
        CBackGM* pBack = pRoom->r_background[bind];
        if (pBack != NULL)
        {
            pBack->visible    = YYGetBool(arg, 2);
            pBack->foreground = YYGetBool(arg, 3);
            pBack->index      = YYGetInt32(arg, 4);
            pBack->x          = YYGetFloat(arg, 5);
            pBack->y          = YYGetFloat(arg, 6);
            pBack->htiled     = YYGetBool(arg, 7);
            pBack->vtiled     = YYGetBool(arg, 8);
            pBack->xscale     = 1.0f;
            pBack->yscale     = 1.0f;
            pBack->hspeed     = YYGetFloat(arg, 9);
            pBack->vspeed     = YYGetFloat(arg, 10);
            pBack->alpha      = YYGetFloat(arg, 11);
        }
    }
}

void F_RoomSetView(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    unsigned int vind = (unsigned int)YYGetInt32(arg, 1);
    CRoom* pRoom = Room_Data(ind);
    if ((pRoom != NULL) && (vind < MAX_VIEW))
    {
        CViewGM* pView = pRoom->r_view[vind];
        if (pView != NULL)
        {
            pView->visible = YYGetBool(arg, 2);
            pView->xview   = YYGetFloat(arg, 3);
            pView->yview   = YYGetFloat(arg, 4);
            pView->wview   = YYGetFloat(arg, 5);
            pView->hview   = YYGetFloat(arg, 6);
            pView->xport   = YYGetInt32(arg, 7);
            pView->yport   = YYGetInt32(arg, 8);
            pView->wport   = YYGetInt32(arg, 9);
            pView->hport   = YYGetInt32(arg, 10);
            pView->hborder = YYGetInt32(arg, 11);
            pView->vborder = YYGetInt32(arg, 12);
            pView->hspeed  = YYGetInt32(arg, 13);
            pView->vspeed  = YYGetInt32(arg, 14);
            pView->index   = YYGetInt32(arg, 15);
        }
    }
}

void F_RoomSetViewport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    unsigned int vind = (unsigned int)YYGetInt32(arg, 1);
    CRoom* pRoom = Room_Data(ind);
    if ((pRoom != NULL) && (vind < MAX_VIEW))
    {
        CViewGM* pView = pRoom->r_view[vind];
        if (pView != NULL)
        {
            pView->visible = YYGetBool(arg, 2);
            pView->xport   = YYGetInt32(arg, 3);
            pView->yport   = YYGetInt32(arg, 4);
            pView->wport   = YYGetInt32(arg, 5);
            pView->hport   = YYGetInt32(arg, 6);
        }
    }
}

void F_RoomGetViewport(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    unsigned int vind = (unsigned int)YYGetInt32(arg, 1);
    CRoom* pRoom = Room_Data(ind);
    if ((pRoom != NULL) && (vind < MAX_VIEW) && (pRoom->r_view[vind] != NULL))
    {
        CViewGM* pView = pRoom->r_view[vind];
        CreateArray(&Result, 5,
                    (double)(pView->visible ? 1 : 0),
                    (double)pView->xport,
                    (double)pView->yport,
                    (double)pView->wport,
                    (double)pView->hport);
    }
    else
    {
        CreateArray(&Result, 5, 0.0, 0.0, 0.0, 0.0, 0.0);
    }
}

void F_RoomSetViewEnabled(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    if (pRoom != NULL)
    {
        pRoom->r_enableviews = YYGetBool(arg, 1);
    }
}

void F_RoomGetCamera(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int ind = YYGetInt32(arg, 0);
    unsigned int vind = (unsigned int)YYGetInt32(arg, 1);
    CRoom* pRoom = Room_Data(ind);
    if ((pRoom != NULL) && (vind < MAX_VIEW) && (pRoom->r_view[vind] != NULL))
    {
        Result.val = (double)pRoom->r_view[vind]->cameraID;
    }
    else
    {
        Result.val = -1.0;
    }
}

void F_RoomSetCamera(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    unsigned int vind = (unsigned int)YYGetInt32(arg, 1);
    int cam = YYGetInt32(arg, 2);
    CRoom* pRoom = Room_Data(ind);
    if ((pRoom != NULL) && (vind < MAX_VIEW) && (pRoom->r_view[vind] != NULL))
    {
        pRoom->r_view[vind]->cameraID = cam;
    }
}

void F_RoomAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Room_Add();
}

void F_RoomDuplicate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = (Room_Data(ind) != NULL) ? (double)Room_Duplicate(ind) : -1.0;
}

void F_RoomAssign(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int src = YYGetInt32(arg, 1);
    if (!Room_Assign(ind, src))
    {
        Error_Show_Action("Error assigning a room.", false);
    }
}

void F_RoomInstanceAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    if (pRoom != NULL)
    {
        float x   = YYGetFloat(arg, 1);
        float y   = YYGetFloat(arg, 2);
        int   obj = YYGetInt32(arg, 3);
        Result.val = (double)pRoom->AddInstanceToStorage(x, y, obj);
    }
    else
    {
        Result.val = -1.0;
    }
}

void F_RoomInstanceClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    if (pRoom != NULL)
    {
        pRoom->ClearStorageInstances();
    }
}

void F_RoomTileAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind  = YYGetInt32(arg, 0);
    int back = YYGetInt32(arg, 1);
    double res = -1.0;
    if (Background_Exists(back))
    {
        CRoom* pRoom = Room_Data(ind);
        if (pRoom != NULL)
        {
            int xo    = YYGetInt32(arg, 2);
            int yo    = YYGetInt32(arg, 3);
            int w     = YYGetInt32(arg, 4);
            int h     = YYGetInt32(arg, 5);
            int x     = YYGetInt32(arg, 6);
            int y     = YYGetInt32(arg, 7);
            int depth = YYGetInt32(arg, 8);
            res = (double)pRoom->AddTileToStorage(back, xo, yo, w, h, x, y, depth, 1.0f, 1.0f, 0xFFFFFFFFu);
        }
    }
    else
    {
        Error_Show_Action("Background does not exist.", false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = res;
}

void F_RoomTileAddExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int ind  = YYGetInt32(arg, 0);
    int back = YYGetInt32(arg, 1);
    double res = -1.0;
    if (!Background_Exists(back))
    {
        Error_Show_Action("Background does not exist.", false);
    }
    else
    {
        CRoom* pRoom = Room_Data(ind);
        if (pRoom != NULL)
        {
            float alpha = YYGetFloat(arg, 11);
            if (alpha < 0.0f) alpha = 0.0f;
            if (alpha > 1.0f) alpha = 1.0f;
            int   xo     = YYGetInt32(arg, 2);
            int   yo     = YYGetInt32(arg, 3);
            int   w      = YYGetInt32(arg, 4);
            int   h      = YYGetInt32(arg, 5);
            int   x      = YYGetInt32(arg, 6);
            int   y      = YYGetInt32(arg, 7);
            int   depth  = YYGetInt32(arg, 8);
            float xscale = YYGetFloat(arg, 9);
            float yscale = YYGetFloat(arg, 10);
            uint32 blend = ((uint32)(int)(alpha * 255.0f) << 24) | 0x00FFFFFFu;
            res = (double)pRoom->AddTileToStorage(back, xo, yo, w, h, x, y, depth, xscale, yscale, blend);
        }
    }
    Result.kind = VALUE_REAL;
    Result.val  = res;
}

void F_RoomTileClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Room_Data(YYGetInt32(arg, 0));
    if (pRoom != NULL)
    {
        pRoom->ClearStorageTiles();
    }
}

// ============================================================================
// Legacy cache / TPE stubs & generic asset lookup functions
// ============================================================================

void F_FontSetCacheSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_SpriteSetCacheSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void YYGML_sprite_set_cache_size(int _sprite_index, int _cache_size)
{
    (void)_sprite_index;
    (void)_cache_size;
}

void F_SpriteSetCacheSizeExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_SpriteGetTPE(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_ResourceGetIndex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Code_Constant_Find(YYGetString(arg, 0), &Result);
}

void F_ResourceGetType(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    String name = YYGetString(arg, 0);
    if (Object_Find(name) >= 0)
    {
        Result.val = 0.0;
    }
    else if (Sprite_Find(name) >= 0)
    {
        Result.val = 1.0;
    }
    else if ((Sound_Find(name) >= 0) || (Audio_Find(name) >= 0))
    {
        Result.val = 2.0;
    }
    else if (Background_Find(name) >= 0)
    {
        Result.val = 4.0;
    }
    else if (Path_Find(name) >= 0)
    {
        Result.val = 5.0;
    }
    else if (Font_Find(name) >= 0)
    {
        Result.val = 7.0;
    }
    else if (TimeLine_Find(name) >= 0)
    {
        Result.val = 8.0;
    }
    else if (Script_Find(name) >= 0)
    {
        Result.val = 6.0;
    }
    else if (Room_Find(name) >= 0)
    {
        Result.val = 3.0;
    }
    else if (Shader_Find(name) >= 0)
    {
        Result.val = 10.0;
    }
}

// ============================================================================
// Texture prefetch / flush and Zeus sprite playback speed functions
// ============================================================================

void F_SpritePrefetch(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int ind = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(ind);
    if (pSpr != NULL)
    {
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            dbg_csol.Output("sprite_prefetch: not supported for vector sprites (sprite id %d)\n", ind);
            return;
        }
        for (int i = 0; i < pSpr->i_numb; ++i)
        {
            RTexture* pTex = ResolveRTexture(pSpr->GetTexture(i));
            if (pTex != NULL)
            {
                Graphics::PrefetchTexture(pTex->tex);
            }
        }
    }
    else
    {
        dbg_csol.Output("sprite_prefetch: Sprite id %d not found\n", ind);
    }
    Result.val = 0.0;
}

void F_SpritePrefetchMulti(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (arg[0].kind != VALUE_ARRAY)
    {
        dbg_csol.Output("sprite_prefetch_multi: parameter should be array of sprite indices\n");
        return;
    }
    RefDynamicArrayOfRValue* pRefArr = arg[0].pRefArray;
    if ((pRefArr == NULL) || (pRefArr->pArray == NULL) || (pRefArr->length != 1))
    {
        dbg_csol.Output("sprite_prefetch_multi: array parameter invalid\n");
        return;
    }

    for (int i = 0; i < pRefArr->pArray->length; ++i)
    {
        RValue* pEntry = &pRefArr->pArray->arr[i];
        if (pEntry->kind != VALUE_REAL)
        {
            dbg_csol.Output("sprite_prefetch_multi: array entry %d has wrong type\n", i);
            continue;
        }
        int ind = YYGetInt32(pEntry, 0);
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr == NULL)
        {
            dbg_csol.Output("sprite_prefetch_multi: Sprite id %d not found\n", ind);
            continue;
        }
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            dbg_csol.Output("sprite_prefetch_multi: not supported for vector sprites (sprite id %d)\n", ind);
            return;
        }
        for (int f = 0; f < pSpr->i_numb; ++f)
        {
            RTexture* pTex = ResolveRTexture(pSpr->GetTexture(f));
            if (pTex != NULL)
            {
                Graphics::PrefetchTexture(pTex->tex);
            }
        }
    }
    Result.val = 0.0;
}

void F_BackgroundPrefetch(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int ind = YYGetInt32(arg, 0);
    CBackground* pBg = Background_Data(ind);
    if (pBg == NULL)
    {
        dbg_csol.Output("background_prefetch: Background id %d not found\n", ind);
    }
    else
    {
        RTexture* pTex = ResolveRTexture(pBg->GetTexture());
        if (pTex != NULL)
        {
            Graphics::PrefetchTexture(pTex->tex);
        }
    }
    Result.val = 0.0;
}

void F_BackgroundPrefetchMulti(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (arg[0].kind != VALUE_ARRAY)
    {
        dbg_csol.Output("background_prefetch_multi: parameter should be array of sprite indices\n");
        return;
    }
    RefDynamicArrayOfRValue* pRefArr = arg[0].pRefArray;
    if ((pRefArr == NULL) || (pRefArr->pArray == NULL) || (pRefArr->length != 1))
    {
        dbg_csol.Output("background_prefetch_multi: array parameter invalid\n");
        return;
    }

    for (int i = 0; i < pRefArr->pArray->length; ++i)
    {
        RValue* pEntry = &pRefArr->pArray->arr[i];
        if (pEntry->kind != VALUE_REAL)
        {
            dbg_csol.Output("background_prefetch_multi: array entry %d has wrong type\n", i);
            continue;
        }
        int ind = YYGetInt32(pEntry, 0);
        CBackground* pBg = Background_Data(ind);
        if (pBg == NULL)
        {
            dbg_csol.Output("background_prefetch_multi: Background id %d not found\n", ind);
            continue;
        }
        RTexture* pTex = ResolveRTexture(pBg->GetTexture());
        if (pTex != NULL)
        {
            Graphics::PrefetchTexture(pTex->tex);
        }
    }
    Result.val = 0.0;
}

void F_SpriteFlush(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int ind = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(ind);
    if (pSpr != NULL)
    {
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            dbg_csol.Output("sprite_flush: not supported for vector sprites (sprite id %d)\n", ind);
            return;
        }
        Graphics::Flush();
        for (int i = 0; i < pSpr->i_numb; ++i)
        {
            RTexture* pTex = ResolveRTexture(pSpr->GetTexture(i));
            if (pTex != NULL)
            {
                Graphics::FlushTexture(pTex->tex);
            }
        }
    }
    else
    {
        dbg_csol.Output("sprite_flush: Sprite id %d not found\n", ind);
    }
    Result.val = 0.0;
}

void F_SpriteFlushMulti(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (arg[0].kind != VALUE_ARRAY)
    {
        dbg_csol.Output("sprite_flush_multi: parameter should be array of sprite indices\n");
        return;
    }
    RefDynamicArrayOfRValue* pRefArr = arg[0].pRefArray;
    if ((pRefArr == NULL) || (pRefArr->pArray == NULL) || (pRefArr->length != 1))
    {
        dbg_csol.Output("sprite_flush_multi: array parameter invalid\n");
        return;
    }

    Graphics::Flush();
    for (int i = 0; i < pRefArr->pArray->length; ++i)
    {
        RValue* pEntry = &pRefArr->pArray->arr[i];
        if (pEntry->kind != VALUE_REAL)
        {
            dbg_csol.Output("sprite_flush_multi: array entry %d has wrong type\n", i);
            continue;
        }
        int ind = YYGetInt32(pEntry, 0);
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr == NULL)
        {
            dbg_csol.Output("sprite_flush_multi: Sprite id %d not found\n", ind);
            continue;
        }
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            dbg_csol.Output("sprite_flush_multi: not supported for vector sprites (sprite id %d)\n", ind);
            return;
        }
        for (int f = 0; f < pSpr->i_numb; ++f)
        {
            RTexture* pTex = ResolveRTexture(pSpr->GetTexture(f));
            if (pTex != NULL)
            {
                Graphics::FlushTexture(pTex->tex);
            }
        }
    }
    Result.val = 0.0;
}

void F_SpriteSetSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL)
    {
        pSpr->m_playbackSpeed     = YYGetFloat(arg, 1);
        pSpr->m_playbackSpeedType = YYGetInt32(arg, 2);
    }
    else
    {
        dbg_csol.Output("Sprite id %d not found\n", ind);
    }
}

void F_SpriteGetSpeedType(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    int ind = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL)
    {
        Result.val = (double)pSpr->m_playbackSpeedType;
    }
    else
    {
        dbg_csol.Output("Sprite id %d not found\n", ind);
    }
}

void F_SpriteGetSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    int ind = YYGetInt32(arg, 0);
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL)
    {
        Result.val = (double)pSpr->m_playbackSpeed;
    }
    else
    {
        dbg_csol.Output("Sprite id %d not found\n", ind);
    }
}

void F_BackgroundFlush(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int ind = YYGetInt32(arg, 0);
    CBackground* pBg = Background_Data(ind);
    if (pBg == NULL)
    {
        dbg_csol.Output("background_flush: Background id %d not found\n", ind);
    }
    else
    {
        Graphics::Flush();
        RTexture* pTex = ResolveRTexture(pBg->GetTexture());
        if (pTex != NULL)
        {
            Graphics::FlushTexture(pTex->tex);
        }
    }
    Result.val = 0.0;
}

void F_BackgroundFlushMulti(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (arg[0].kind != VALUE_ARRAY)
    {
        dbg_csol.Output("background_flush_multi: parameter should be array of sprite indices\n");
        return;
    }
    RefDynamicArrayOfRValue* pRefArr = arg[0].pRefArray;
    if ((pRefArr == NULL) || (pRefArr->pArray == NULL) || (pRefArr->length != 1))
    {
        dbg_csol.Output("background_flush_multi: array parameter invalid\n");
        return;
    }

    Graphics::Flush();
    for (int i = 0; i < pRefArr->pArray->length; ++i)
    {
        RValue* pEntry = &pRefArr->pArray->arr[i];
        if (pEntry->kind != VALUE_REAL)
        {
            dbg_csol.Output("background_flush_multi: array entry %d has wrong type\n", i);
            continue;
        }
        int ind = YYGetInt32(pEntry, 0);
        CBackground* pBg = Background_Data(ind);
        if (pBg == NULL)
        {
            dbg_csol.Output("background_flush_multi: Background id %d not found\n", ind);
            continue;
        }
        RTexture* pTex = ResolveRTexture(pBg->GetTexture());
        if (pTex != NULL)
        {
            Graphics::FlushTexture(pTex->tex);
        }
    }
    Result.val = 0.0;
}

// ============================================================================
// Registration of all built-in resource functions
// ============================================================================

void InitResourceFunctions()
{
    Function_Add("sprite_name", F_SpriteGetName, 1, false);
    Function_Add("sprite_exists", F_SpriteExists, 1, false);
    Function_Add("sprite_get_name", F_SpriteGetName, 1, false);
    Function_Add("sprite_get_number", F_SpriteGetNumber, 1, false);
    Function_Add("sprite_get_width", F_SpriteGetWidth, 1, false);
    Function_Add("sprite_get_height", F_SpriteGetHeight, 1, false);
    Function_Add("sprite_get_transparent", F_SpriteGetTransparent, 1, false);
    Function_Add("sprite_get_smooth", F_SpriteGetSmooth, 1, false);
    Function_Add("sprite_get_preload", F_SpriteGetPreload, 1, false);
    Function_Add("sprite_get_xoffset", F_SpriteGetXoffset, 1, false);
    Function_Add("sprite_get_yoffset", F_SpriteGetYoffset, 1, false);
    Function_Add("sprite_get_bbox_mode", F_SpriteGetBboxMode, 1, false);
    Function_Add("sprite_get_bbox_left", F_SpriteGetBboxLeft, 1, false);
    Function_Add("sprite_get_bbox_right", F_SpriteGetBboxRight, 1, false);
    Function_Add("sprite_get_bbox_top", F_SpriteGetBboxTop, 1, false);
    Function_Add("sprite_get_bbox_bottom", F_SpriteGetBboxBottom, 1, false);
    Function_Add("sprite_get_precise", F_SpriteGetPrecise, 1, false);
    Function_Add("sprite_collision_mask", F_SpriteCollisionMask, 9, false);
    Function_Add("sprite_set_cache_size", F_SpriteSetCacheSize, 2, false);
    Function_Add("sprite_set_cache_size_ext", F_SpriteSetCacheSizeExt, 3, false);
    Function_Add("font_set_cache_size", F_FontSetCacheSize, 2, false);
    Function_Add("sprite_get_tpe", F_SpriteGetTPE, 2, false);
    Function_Add("sprite_set_offset", F_SpriteSetOffset, 3, true);
    Function_Add("sprite_set_bbox_mode", F_SpriteSetBboxMode, 2, true);
    Function_Add("sprite_set_bbox", F_SpriteSetBbox, 5, true);
    Function_Add("sprite_set_precise", F_SpriteSetPrecise, 2, true);
    Function_Add("sprite_set_alpha_from_sprite", F_SpriteSetAlphaFromSprite, 2, true);

    if (g_fileVersion < 800)
    {
        Function_Add("sprite_add", F_SpriteAdd, 8, true);
        Function_Add("sprite_create_from_screen", F_SpriteCreateFromScreen, 10, true);
        Function_Add("sprite_add_from_screen", F_SpriteAddFromScreen, 5, true);
        Function_Add("sprite_create_from_surface", F_SpriteCreateFromSurface, 11, true);
        Function_Add("sprite_add_from_surface", F_SpriteAddFromSurface, 6, true);
        Function_Add("sprite_replace", F_SpriteReplace, 9, true);
        Function_Add("sprite_add_alpha", F_SpriteAddAlpha, 6, true);
        Function_Add("sprite_replace_alpha", F_SpriteReplaceAlpha, 7, true);
    }
    else
    {
        Function_Add("sprite_add", F_SpriteAdd, 6, true);
        Function_Add("sprite_create_from_screen", F_SpriteCreateFromScreen, 8, true);
        Function_Add("sprite_add_from_screen", F_SpriteAddFromScreen, 7, true);
        Function_Add("sprite_create_from_surface", F_SpriteCreateFromSurface, 9, true);
        Function_Add("sprite_add_from_surface", F_SpriteAddFromSurface, 8, true);
        Function_Add("sprite_replace", F_SpriteReplace, 7, true);
        Function_Add("sprite_add_sprite", F_SpriteAddSprite, 1, true);
        Function_Add("sprite_replace_sprite", F_SpriteReplaceSprite, 2, true);
        Function_Add("sprite_save_strip", F_SpriteSaveStrip, 2, true);
    }

    Function_Add("sprite_delete", F_SpriteDelete, 1, true);
    Function_Add("sprite_duplicate", F_SpriteDuplicate, 1, true);
    Function_Add("sprite_assign", F_SpriteAssign, 2, true);
    Function_Add("sprite_merge", F_SpriteMerge, 2, true);
    Function_Add("sprite_save", F_SpriteSave, 3, true);
    Function_Add("sprite_prefetch", F_SpritePrefetch, 1, true);
    Function_Add("sprite_prefetch_multi", F_SpritePrefetchMulti, 1, true);
    Function_Add("sprite_flush", F_SpriteFlush, 1, true);
    Function_Add("sprite_flush_multi", F_SpriteFlushMulti, 1, true);

    if (g_isZeus)
    {
        Function_Add("sprite_set_speed", F_SpriteSetSpeed, 3, true);
        Function_Add("sprite_get_speed_type", F_SpriteGetSpeedType, 1, true);
        Function_Add("sprite_get_speed", F_SpriteGetSpeed, 1, true);
    }

    Function_Add("background_name", F_BackgroundGetName, 1, false);
    Function_Add("background_exists", F_BackgroundExists, 1, false);
    Function_Add("background_get_name", F_BackgroundGetName, 1, false);
    Function_Add("background_get_width", F_BackgroundGetWidth, 1, false);
    Function_Add("background_get_height", F_BackgroundGetHeight, 1, false);
    Function_Add("background_get_transparent", F_BackgroundGetTransparent, 1, false);
    Function_Add("background_get_smooth", F_BackgroundGetSmooth, 1, false);
    Function_Add("background_get_preload", F_BackgroundGetPreload, 1, false);
    Function_Add("background_set_alpha_from_background", F_BackgroundSetAlphaFromBackground, 2, true);

    if (g_fileVersion < 800)
    {
        Function_Add("background_create_color", F_BackgroundCreateColor, 4, true);
        Function_Add("background_create_colour", F_BackgroundCreateColor, 4, true);
        Function_Add("background_replace", F_BackgroundReplace, 5, true);
        Function_Add("background_create_from_screen", F_BackgroundCreateFromScreen, 7, true);
        Function_Add("background_create_from_surface", F_BackgroundCreateFromSurface, 8, true);
        Function_Add("background_create_gradient", F_BackgroundCreateGradient, 6, true);
        Function_Add("background_add", F_BackgroundAdd, 4, true);
        Function_Add("background_add_alpha", F_BackgroundAddAlpha, 2, true);
        Function_Add("background_replace_alpha", F_BackgroundReplaceAlpha, 3, true);
    }
    else
    {
        Function_Add("background_create_color", F_BackgroundCreateColor, 3, true);
        Function_Add("background_create_colour", F_BackgroundCreateColor, 3, true);
        Function_Add("background_replace", F_BackgroundReplace, 4, true);
        Function_Add("background_create_from_screen", F_BackgroundCreateFromScreen, 6, true);
        Function_Add("background_create_from_surface", F_BackgroundCreateFromSurface, 7, true);
        Function_Add("background_create_gradient", F_BackgroundCreateGradient, 5, true);
        Function_Add("background_add", F_BackgroundAdd, 3, true);
        Function_Add("background_add_background", F_BackgroundAddBackground, 1, true);
        Function_Add("background_replace_background", F_BackgroundReplaceBackground, 2, true);
    }

    Function_Add("background_delete", F_BackgroundDelete, 1, true);
    Function_Add("background_duplicate", F_BackgroundDuplicate, 1, true);
    Function_Add("background_assign", F_BackgroundAssign, 2, true);
    Function_Add("background_save", F_BackgroundSave, 2, true);
    Function_Add("background_prefetch", F_BackgroundPrefetch, 1, true);
    Function_Add("background_prefetch_multi", F_BackgroundPrefetchMulti, 1, true);
    Function_Add("background_flush", F_BackgroundFlush, 1, true);
    Function_Add("background_flush_multi", F_BackgroundFlushMulti, 1, true);

    Function_Add("sound_name", F_SoundGetName, 1, false);
    Function_Add("sound_exists", F_SoundExists, 1, false);
    Function_Add("sound_get_name", F_SoundGetName, 1, false);
    Function_Add("sound_get_kind", F_SoundGetKind, 1, false);
    Function_Add("sound_get_preload", F_SoundGetPreload, 1, false);
    Function_Add("sound_discard", F_SoundDiscard, 1, false);
    Function_Add("sound_restore", F_SoundRestore, 1, false);
    Function_Add("sound_add", F_SoundAdd, 3, true);
    Function_Add("sound_replace", F_SoundReplace, 4, true);
    Function_Add("sound_delete", F_SoundDelete, 1, true);
    Function_Add("audio_delete", F_SoundDelete, 1, true);

    Function_Add("font_name", F_FontGetName, 1, false);
    Function_Add("font_exists", F_FontExists, 1, false);
    Function_Add("font_get_name", F_FontGetName, 1, false);
    Function_Add("font_get_fontname", F_FontGetFontName, 1, false);
    Function_Add("font_get_size", F_FontGetSize, 1, false);
    Function_Add("font_get_bold", F_FontGetBold, 1, false);
    Function_Add("font_get_italic", F_FontGetItalic, 1, false);
    Function_Add("font_get_first", F_FontGetFirst, 1, false);
    Function_Add("font_get_last", F_FontGetLast, 1, false);
    Function_Add("font_add_enable_aa", F_FontAddEnableAA, 1, true);
    Function_Add("font_add_get_enable_aa", F_FontAddGetEnableAA, 0, true);
    Function_Add("font_add", F_FontAdd, 6, true);
    Function_Add("font_add_sprite", F_FontAddSprite, 4, true);
    Function_Add("font_add_sprite_ext", F_FontAddSpriteExt, 4, true);
    Function_Add("font_replace_sprite", F_FontReplaceSprite, 5, true);
    Function_Add("font_replace_sprite_ext", F_FontReplaceSpriteExt, 5, true);
    Function_Add("font_delete", F_FontDelete, 1, true);
    Function_Add("font_set_dynamic_texture_size", F_FontSetDynamicTextureSize, 1, true);
    Function_Add("font_get_dynamic_texture_size", F_FontGetDynamicTextureSize, 0, true);

    Function_Add("script_exists", F_ScriptExists, 1, false);
    Function_Add("script_get_name", F_ScriptGetName, 1, false);
    Function_Add("script_get_text", F_ScriptGetText, 1, false);
    Function_Add("script_execute", F_ScriptExecute, -1, false);

    Function_Add("path_name", F_PathGetName, 1, false);
    Function_Add("path_exists", F_PathExists, 1, false);
    Function_Add("path_get_name", F_PathGetName, 1, false);
    Function_Add("path_get_length", F_PathGetLength, 1, false);
    Function_Add("path_get_time", F_PathGetTime, 2, false);
    Function_Add("path_get_kind", F_PathGetKind, 1, false);
    Function_Add("path_get_closed", F_PathGetClosed, 1, false);
    Function_Add("path_get_precision", F_PathGetPrecision, 1, false);
    Function_Add("path_get_number", F_PathGetNumber, 1, false);
    Function_Add("path_get_point_x", F_PathGetPointX, 2, false);
    Function_Add("path_get_point_y", F_PathGetPointY, 2, false);
    Function_Add("path_get_point_speed", F_PathGetPointSpeed, 2, false);
    Function_Add("path_get_x", F_PathGetX, 2, false);
    Function_Add("path_get_y", F_PathGetY, 2, false);
    Function_Add("path_get_speed", F_PathGetSpeed, 2, false);
    Function_Add("path_set_kind", F_PathSetKind, 2, true);
    Function_Add("path_set_closed", F_PathSetClosed, 2, true);
    Function_Add("path_set_precision", F_PathSetPrecision, 2, true);
    Function_Add("path_add", F_PathAdd, 0, true);
    Function_Add("path_duplicate", F_PathDuplicate, 1, true);
    Function_Add("path_assign", F_PathAssign, 2, true);
    Function_Add("path_append", F_PathAppend, 2, true);
    Function_Add("path_delete", F_PathDelete, 1, true);
    Function_Add("path_add_point", F_PathAddPoint, 4, true);
    Function_Add("path_insert_point", F_PathInsertPoint, 5, true);
    Function_Add("path_change_point", F_PathChangePoint, 5, true);
    Function_Add("path_delete_point", F_PathDeletePoint, 2, true);
    Function_Add("path_clear_points", F_PathClearPoints, 1, true);
    Function_Add("path_reverse", F_PathReverse, 1, true);
    Function_Add("path_mirror", F_PathMirror, 1, true);
    Function_Add("path_flip", F_PathFlip, 1, true);
    Function_Add("path_rotate", F_PathRotate, 2, true);
    Function_Add("path_rescale", F_PathReScale, 3, true);
    Function_Add("path_shift", F_PathShift, 3, true);

    Function_Add("timeline_name", F_TimeLineGetName, 1, false);
    Function_Add("timeline_exists", F_TimeLineExists, 1, false);
    Function_Add("timeline_get_name", F_TimeLineGetName, 1, false);
    Function_Add("timeline_add", F_TimeLineAdd, 0, true);
    Function_Add("timeline_delete", F_TimeLineDelete, 1, true);
    Function_Add("timeline_moment_clear", F_TimeLineMomentClear, 2, true);
    Function_Add("timeline_clear", F_TimeLineClearAll, 1, true);
    Function_Add("timeline_moment_add", F_TimeLineMomentAdd, 3, true);
    Function_Add("timeline_moment_add_script", F_TimeLineMomentAddScript, 3, true);
    Function_Add("timeline_size", F_TimeLineSize, 1, true);
    Function_Add("timeline_max_moment", F_TimeLineMaxMoment, 1, true);

    Function_Add("object_name", F_ObjectGetName, 1, false);
    Function_Add("object_exists", F_ObjectExists, 1, false);
    Function_Add("object_get_name", F_ObjectGetName, 1, false);
    Function_Add("object_get_sprite", F_ObjectGetSprite, 1, false);
    Function_Add("object_get_solid", F_ObjectGetSolid, 1, false);
    Function_Add("object_get_visible", F_ObjectGetVisible, 1, false);
    if (!g_isZeus)
    {
        Function_Add("object_get_depth", F_ObjectGetDepth, 1, false);
        Function_Add("object_set_depth", F_ObjectSetDepth, 2, true);
    }
    Function_Add("object_get_persistent", F_ObjectGetPersistent, 1, false);
    Function_Add("object_get_mask", F_ObjectGetMask, 1, false);
    Function_Add("object_get_parent", F_ObjectGetParent, 1, false);
    Function_Add("object_get_physics", F_ObjectGetPhysics, 1, false);
    Function_Add("object_is_ancestor", F_ObjectIsAncestor, 2, false);
    Function_Add("object_set_sprite", F_ObjectSetSprite, 2, true);
    Function_Add("object_set_solid", F_ObjectSetSolid, 2, true);
    Function_Add("object_set_visible", F_ObjectSetVisible, 2, true);
    Function_Add("object_set_persistent", F_ObjectSetPersistent, 2, true);
    Function_Add("object_set_mask", F_ObjectSetMask, 2, true);
    Function_Add("object_set_parent", F_ObjectSetParent, 2, true);
    Function_Add("object_set_collisions", F_ObjectSetCollisions, 2, true);
    Function_Add("object_add", F_ObjectAdd, 0, true);
    Function_Add("object_delete", F_ObjectDelete, 1, true);
    Function_Add("object_event_clear", F_ObjectEventClear, 3, true);
    Function_Add("object_event_add", F_ObjectEventAdd, 4, true);

    Function_Add("room_name", F_RoomGetName, 1, false);
    Function_Add("room_exists", F_RoomExists, 1, false);
    Function_Add("room_get_name", F_RoomGetName, 1, false);
    Function_Add("room_set_width", F_RoomSetWidth, 2, true);
    Function_Add("room_set_height", F_RoomSetHeight, 2, true);
    Function_Add("room_set_caption", F_RoomSetCaption, 2, true);
    Function_Add("room_set_persistent", F_RoomSetPersistent, 2, true);
    Function_Add("room_set_code", F_RoomSetCode, 2, true);
    Function_Add("room_set_background_color", F_RoomSetBackgroundColor, 3, true);
    Function_Add("room_set_background_colour", F_RoomSetBackgroundColor, 3, true);
    Function_Add("room_set_background", F_RoomSetBackground, 12, true);
    if (!g_isZeus)
    {
        Function_Add("room_set_view", F_RoomSetView, 16, true);
    }
    if (g_isZeus)
    {
        Function_Add("room_set_viewport", F_RoomSetViewport, 7, true);
        Function_Add("room_get_viewport", F_RoomGetViewport, 2, true);
    }
    Function_Add("room_set_view_enabled", F_RoomSetViewEnabled, 2, true);
    Function_Add("room_add", F_RoomAdd, 0, true);
    Function_Add("room_duplicate", F_RoomDuplicate, 1, true);
    Function_Add("room_assign", F_RoomAssign, 2, true);
    Function_Add("room_instance_add", F_RoomInstanceAdd, 4, true);
    Function_Add("room_instance_clear", F_RoomInstanceClear, 1, true);
    Function_Add("room_tile_add", F_RoomTileAdd, 9, true);
    Function_Add("room_tile_add_ext", F_RoomTileAddExt, 12, true);
    Function_Add("room_tile_clear", F_RoomTileClear, 1, true);
    if (g_isZeus)
    {
        Function_Add("room_get_camera", F_RoomGetCamera, 2, true);
        Function_Add("room_set_camera", F_RoomSetCamera, 3, true);
    }

    Function_Add("asset_get_index", F_ResourceGetIndex, 1, true);
    Function_Add("asset_get_type", F_ResourceGetType, 1, true);
}
