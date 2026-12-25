// ============================================================================
// Files/Function/Function_Graphics.cpp
// Built-in GML graphics, display, window, color, 2D drawing, primitive,
// texture/UV, font/text, sprite, background, tile, surface, and Spine
// skeleton animation functions, plus InitGraphicFunctions() registration.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Base/VCL.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Main.h"
#include "Files/Debug/Debug_NetworkInterface.h"
#include "Files/Function/YoYo_Functions.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/PNG_main.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Graphics/Graphics_Surface.h"
#include "Files/Graphics/Graphics_Text.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Animation/SkeletonAnimation_Class.h"
#include "Files/Background/Background_Main.h"
#include "Files/Font/Font_Main.h"
#include "Files/Path/Path_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Support/Support_Color.h"
#include "Files/Support/Support_Data_Structures.h"

// ============================================================================
// External platform display / window symbols (defined in platform *M.cpp)
// ============================================================================

extern bool g_Visible;

extern int  Graphics_DisplayWidth();
extern int  Graphics_DisplayHeight();
extern int  DisplayColorDepth();
extern int  DisplayFrequency();
extern bool DisplaySetSize(int _w, int _h);
extern bool DisplaySetColorDepth(int coldepth);
extern bool DisplaySetFrequency(int _freq);
extern bool DisplaySet(int w, int h, int freq, int coldepth);
extern bool DisplayTest(int w, int h, int freq, int coldepth);
extern int  DisplayGetMouseX();
extern int  DisplayGetMouseY();
extern void DisplaySetMouse(int _x, int _y);

// ============================================================================
// Image pixel buffer utility helpers
// ============================================================================

void SetImageALPHA(unsigned char* pBuffer, int region_width, int region_height)
{
    if (region_height > 0 && region_width > 0)
    {
        for (int y = 0; y < region_height; ++y)
        {
            for (int x = 0; x < region_width; ++x)
            {
                pBuffer[4 * x + 3] = 0xFFu;
            }
            pBuffer += 4 * region_width;
        }
    }
}

void ImageBGRAtoRGBA(unsigned char* pBuffer, int region_width, int region_height)
{
    if (region_height > 0 && region_width > 0)
    {
        for (int y = 0; y < region_height; ++y)
        {
            for (int x = 0; x < region_width; ++x)
            {
                unsigned char b = pBuffer[4 * x];
                pBuffer[4 * x]     = pBuffer[4 * x + 2];
                pBuffer[4 * x + 2] = b;
            }
            pBuffer += 4 * region_width;
        }
    }
}

// ============================================================================
// Display & timing functions
// ============================================================================

void F_DisplayGetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Graphics_DisplayWidth();
}

void F_DisplayGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Graphics_DisplayHeight();
}

void F_DisplayGetColordepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)DisplayColorDepth();
}

void F_DisplayGetFrequency(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)DisplayFrequency();
}

void F_DisplayGetOrientation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GetOrientation();
}

void F_DisplaySetSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int w = YYGetInt32(arg, 0);
    int h = YYGetInt32(arg, 1);
    Result.val = (double)DisplaySetSize(w, h);
    GR_D3D_Reset();
}

void F_DisplaySetColordepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int depth = YYGetInt32(arg, 0);
    Result.val = (double)DisplaySetColorDepth(depth);
    GR_D3D_Reset();
}

void F_DisplaySetFrequency(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int freq = YYGetInt32(arg, 0);
    Result.val = (double)DisplaySetFrequency(freq);
    GR_D3D_Reset();
}

void F_DisplaySetAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int w        = YYGetInt32(arg, 0);
    int h        = YYGetInt32(arg, 1);
    int freq     = YYGetInt32(arg, 2);
    int coldepth = YYGetInt32(arg, 3);
    Result.val = (double)DisplaySet(w, h, freq, coldepth);
    GR_D3D_Reset();
}

void F_DisplayTestAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int w        = YYGetInt32(arg, 0);
    int h        = YYGetInt32(arg, 1);
    int freq     = YYGetInt32(arg, 2);
    int coldepth = YYGetInt32(arg, 3);
    Result.val = (double)DisplayTest(w, h, freq, coldepth);
}

void F_DisplayReset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    unsigned char aa = (unsigned char)YYGetInt32(arg, 0);
    Graphics::SetMultiSample((int)aa);
    bool vsync = YYGetBool(arg, 1);
    Graphics::SetVSync(vsync);
    g_DoReset = 1;
}

void F_DisplayMouseGetX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)DisplayGetMouseX();
}

void F_DisplayMouseGetY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)DisplayGetMouseY();
}

void F_DisplayMouseSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int x = YYGetInt32(arg, 0);
    int y = YYGetInt32(arg, 1);
    DisplaySetMouse(x, y);
}

void F_DrawEnableDrawEvent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Draw_Automatic = YYGetBool(arg, 0);
}

void F_DrawGetWindowsVertexBufferMethod(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_DrawGetWindowsAlternateSync(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_DrawSetWindowsVertexBufferMethod(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_DisplaySetUIVisibility(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_DrawSetWindowsAlternateSync(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_DisplaySetTimingMethod(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int32 method = YYGetInt32(arg, 0);
    if (method == 1)
    {
        g_ForceSleepTiming = false;
    }
    else if (method == 0)
    {
        g_ForceSleepTiming = true;
    }
}

void F_DisplayGetTimingMethod(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = g_ForceSleepTiming ? 1.0 : 0.0;
}

void F_DisplaySetSleepMargin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    g_SleepMargin = (unsigned int)YYGetInt32(arg, 0);
}

void F_DisplayGetSleepMargin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_SleepMargin;
}

void F_DrawEnableSWFAA(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    g_SWF_AA = YYGetBool(arg, 0);
}

void F_DrawSetSWFAAlevel(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float level = YYGetFloat(arg, 0);
    if (level < 0.0f) level = 0.0f;
    if (level > 1.0f) level = 1.0f;
    g_AA_extrascale = level;
}

void F_DrawGetSWFAAlevel(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_AA_extrascale;
}

// ============================================================================
// Window & view mouse functions
// ============================================================================

void F_WindowSetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_WindowGetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_Visible;
}

void F_WindowSetFullscreen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    bool full = YYGetBool(arg, 0);
    GR_Window_Set_FullScreen(full);
}

void F_WindowGetFullscreen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Get_FullScreen();
}

void F_WindowSetShowborder(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_WindowGetShowborder(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_WindowSetShowicons(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_WindowGetShowicons(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_WindowSetStayontop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_WindowGetStayontop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_WindowSetSizeable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_WindowGetSizeable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_WindowSetCaption(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    const char* pCap = YYGetString(arg, 0);
    GR_Window_Set_Caption(pCap, false);
}

void F_WindowSetMinWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Window_Set_Min_Width(YYGetInt32(arg, 0));
}

void F_WindowSetMaxWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Window_Set_Max_Width(YYGetInt32(arg, 0));
}

void F_WindowSetMinHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Window_Set_Min_Height(YYGetInt32(arg, 0));
}

void F_WindowSetMaxHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Window_Set_Max_Height(YYGetInt32(arg, 0));
}

void YYGML_window_set_caption(const char* _pStr)
{
    GR_Window_Set_Caption(_pStr, false);
}

void F_WindowGetCaption(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    YYCreateString(&Result, GR_Window_Get_Caption());
}

void F_WindowSetCursor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Window_Set_Cursor(YYGetInt32(arg, 0));
}

void F_WindowGetCursor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Get_Cursor();
}

void F_WindowSetColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Window_Set_Color((TColor)YYGetInt32(arg, 0));
}

void F_WindowGetColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Get_Color();
}

void F_WindowSetPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int x = YYGetInt32(arg, 0);
    int y = YYGetInt32(arg, 1);
    GR_Window_Set_Position(x, y);
}

void F_WindowSetSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int w = YYGetInt32(arg, 0);
    int h = YYGetInt32(arg, 1);
    GR_Window_Set_Size(w, h);
}

void F_WindowSetRectangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int x = YYGetInt32(arg, 0);
    int y = YYGetInt32(arg, 1);
    int w = YYGetInt32(arg, 2);
    int h = YYGetInt32(arg, 3);
    GR_Window_Set_Rectangle(x, y, w, h);
}

void F_WindowCenter(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    GR_Window_Center();
}

void F_WindowDefault(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_WindowGetX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Get_X();
}

void F_WindowGetY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Get_Y();
}

void F_WindowGetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Get_Width();
}

void F_WindowGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Get_Height();
}

void F_DisplayGetVisibleRects(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    double x1 = YYGetReal(arg, 0);
    double y1 = YYGetReal(arg, 1);
    double x2 = YYGetReal(arg, 2);
    double y2 = YYGetReal(arg, 3);
    double* pRes = NULL;
    int numRects = GR_Display_Get_Visible_Rects(x1, y1, x2, y2, &pRes);

    Result.kind = VALUE_ARRAY;
    Result.pRefArray = ARRAY_RefAlloc(&Result);
    Result.pRefArray->length = 1;
    Result.pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(sizeof(DynamicArrayOfRValue), __FILE__, __LINE__, true);
    int totalElems = numRects * 8;
    Result.pRefArray->pArray->arr    = (RValue*)MemoryManager::Alloc((size_t)totalElems * sizeof(RValue), __FILE__, __LINE__, true);
    Result.pRefArray->pArray->length = totalElems;

    if (numRects > 0)
    {
        RValue* pArr = Result.pRefArray->pArray->arr;
        for (int i = 0; i < totalElems; ++i)
        {
            pArr[i].kind = VALUE_REAL;
            pArr[i].val  = pRes[i];
        }
    }

    if (pRes != NULL)
    {
        MemoryManager::Free(pRes);
    }
}

void F_WindowMouseGetX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Mouse_Get_X();
}

void F_WindowMouseGetY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Mouse_Get_Y();
}

void F_WindowMouseSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int x = YYGetInt32(arg, 0);
    int y = YYGetInt32(arg, 1);
    GR_Window_Mouse_Set(x, y);
}

void F_WindowViewMouseGetX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_View_Mouse_Get_X(YYGetInt32(arg, 0));
}

void F_WindowViewMouseGetY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_View_Mouse_Get_Y(YYGetInt32(arg, 0));
}

void F_WindowViewMouseSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_WindowViewsMouseGetX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Views_Mouse_Get_X(0);
}

void F_WindowViewsMouseGetY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Window_Views_Mouse_Get_Y(0);
}

void F_WindowViewsMouseSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

// ============================================================================
// Screen capture & pixel readback functions
// ============================================================================

void F_ScreenSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    const char* pFilename = YYGetString(arg, 0);
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    Get_FullScreenOffset(left, top, right, bottom);
    int w = right - left;
    int h = bottom - top;
    unsigned char* pBuffer = (unsigned char*)Graphics::GrabScreenRect(w, h, left, top, &w, &h);
    if (pBuffer != NULL)
    {
        SetImageALPHA(pBuffer, w, h);
        WritePNG32((char*)pFilename, pBuffer, w, h);
        MemoryManager::Free(pBuffer);
    }
}

void F_ScreenSavePart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    const char* pFilename = YYGetString(arg, 0);
    int x = YYGetInt32(arg, 1);
    int y = YYGetInt32(arg, 2);
    int w = YYGetInt32(arg, 3);
    int h = YYGetInt32(arg, 4);

    if (x < 0)
    {
        w += x;
        x = 0;
    }
    if (y < 0)
    {
        h += y;
        y = 0;
    }

    int maxW = GR_Window_Get_Width() - x;
    int maxH = GR_Window_Get_Height() - y;
    if (w > maxW) w = maxW;
    if (h > maxH) h = maxH;

    if (w > 0 && h > 0)
    {
        unsigned char* pBuffer = (unsigned char*)Graphics::GrabScreenRect(w, h, x, y, &w, &h);
        if (pBuffer != NULL)
        {
            SetImageALPHA(pBuffer, w, h);
            WritePNG32((char*)pFilename, pBuffer, w, h);
            MemoryManager::Free(pBuffer);
        }
    }
}

void F_DrawGetPixelExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int xx = 0;
    int yy = 0;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    GR_Window_View_Convert_World(Current_View, x, y, xx, yy);
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_D3D_GetPixel(xx, yy);
}

void F_DrawGetPixel(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int xx = 0;
    int yy = 0;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    GR_Window_View_Convert_World(Current_View, x, y, xx, yy);
    Result.kind = VALUE_REAL;
    Result.val  = (double)(GR_D3D_GetPixel(xx, yy) & 0x00FFFFFFu);
}

// ============================================================================
// Color & alpha state and color math functions
// ============================================================================

void F_DrawSetColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    YYGML_draw_set_colour((TColor)YYGetInt32(arg, 0));
}

void F_DrawSetAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    YYGML_draw_set_alpha(YYGetFloat(arg, 0));
}

void F_DrawGetColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)(GR_Draw_Get_Color() & 0x00FFFFFFu);
}

void F_DrawGetAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Draw_Get_Alpha();
}

void F_MakeColorRGB(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int r = YYGetInt32(arg, 0);
    int g = YYGetInt32(arg, 1);
    int b = YYGetInt32(arg, 2);
    Result.val = (double)(r + (g << 8) + (b << 16));
}

int YYGML_make_color_rgb(int _red, int _green, int _blue)
{
    return _red + (_green << 8) + (_blue << 16);
}

void F_MakeColorHSV(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int h = YYGetInt32(arg, 0);
    int s = YYGetInt32(arg, 1);
    int v = YYGetInt32(arg, 2);
    THSV hsv = Color_HSV(h, s, v);
    Result.val = (double)Color_HSVToColor(hsv);
}

int YYGML_color_get_red(int _colour)
{
    return _colour % 256;
}

void F_ColorGetRed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)(YYGetInt32(arg, 0) % 256);
}

int YYGML_color_get_green(int _colour)
{
    return (_colour / 256) % 256;
}

void F_ColorGetGreen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)((YYGetInt32(arg, 0) / 256) % 256);
}

int YYGML_color_get_blue(int _colour)
{
    return (_colour / 65536) % 256;
}

void F_ColorGetBlue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)((YYGetInt32(arg, 0) / 65536) % 256);
}

void F_ColorGetHue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    THSV hsv = Color_ColorToHSV((TColor)YYGetInt32(arg, 0));
    Result.val = (double)hsv.h;
}

void F_ColorGetSaturation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    THSV hsv = Color_ColorToHSV((TColor)YYGetInt32(arg, 0));
    Result.val = (double)hsv.s;
}

void F_ColorGetValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    THSV hsv = Color_ColorToHSV((TColor)YYGetInt32(arg, 0));
    Result.val = (double)hsv.v;
}

void F_MergeColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    TColor col1 = (TColor)YYGetInt32(arg, 0);
    TColor col2 = (TColor)YYGetInt32(arg, 1);
    float val   = YYGetFloat(arg, 2);
    Result.val  = (double)Color_Merge(col1, col2, val);
}

// ============================================================================
// Blend mode, colour write mask, alpha test, and clearing functions
// ============================================================================

void F_DrawSetBlendMode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_D3D_Set_Blend(YYGetInt32(arg, 0));
}

void YYGML_draw_set_blend_mode(int _blendmode)
{
    GR_D3D_Set_Blend(_blendmode);
}

void F_DrawSetBlendModeExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int sblend = YYGetInt32(arg, 0);
    int dblend = YYGetInt32(arg, 1);
    GR_D3D_Set_Blend_Ext(sblend, dblend);
}

void F_DrawSetColorWriteEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    bool red   = YYGetBool(arg, 0);
    bool green = YYGetBool(arg, 1);
    bool blue  = YYGetBool(arg, 2);
    bool alpha = YYGetBool(arg, 3);
    GR_D3D_Set_Colour_Write_Enable(red, green, blue, alpha);
}

void F_DrawSetAlphaTest(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_D3D_Set_Alpha_Test_Enable(YYGetBool(arg, 0));
}

void F_DrawGetAlphaTest(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_D3D_Get_Alpha_Test_Enable();
}

void F_DrawSetAlphaTestRefValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_D3D_Set_Alpha_Test_Ref((uint32)YYGetInt32(arg, 0));
}

void F_DrawGetAlphaTestRefValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_D3D_Get_Alpha_Test_Ref();
}

void F_DrawClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Draw_Clear((TColor)YYGetInt32(arg, 0) | 0xFF000000u);
}

void F_DrawClearAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    TColor col  = (TColor)YYGetInt32(arg, 0);
    float alpha = YYGetFloat(arg, 1);
    GR_Draw_Clear_Alpha(col, alpha);
}

// ============================================================================
// 2D geometric shape drawing functions
// ============================================================================

void F_DrawPoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    YYGML_draw_point(x, y);
}

void F_DrawPointExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x    = YYGetFloat(arg, 0);
    float y    = YYGetFloat(arg, 1);
    TColor col = (TColor)YYGetInt32(arg, 2);
    YYGML_draw_point_ext(x, y, col);
}

void F_DrawLine(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    GR_Draw_Line(x1, y1, x2, y2);
}

void F_DrawLineWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    float w  = YYGetFloat(arg, 4);
    GR_Draw_Line_Width(x1, y1, x2, y2, w);
}

void F_DrawRectangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1     = YYGetFloat(arg, 0);
    float y1     = YYGetFloat(arg, 1);
    float x2     = YYGetFloat(arg, 2);
    float y2     = YYGetFloat(arg, 3);
    bool outline = YYGetBool(arg, 4);
    YYGML_draw_rectangle(x1, y1, x2, y2, outline);
}

void F_DrawRoundRect(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1     = YYGetFloat(arg, 0);
    float y1     = YYGetFloat(arg, 1);
    float x2     = YYGetFloat(arg, 2);
    float y2     = YYGetFloat(arg, 3);
    bool outline = YYGetBool(arg, 4);
    GR_Draw_RoundRect(x1, y1, x2, y2, 10.0f, 10.0f, outline);
}

void F_DrawRoundRect_EXT(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float w       = YYGetFloat(arg, 4);
    float h       = YYGetFloat(arg, 5);
    float x1      = YYGetFloat(arg, 0);
    float y1      = YYGetFloat(arg, 1);
    float x2      = YYGetFloat(arg, 2);
    float y2      = YYGetFloat(arg, 3);
    float outline = YYGetFloat(arg, 6);
    GR_Draw_RoundRect(x1, y1, x2, y2, w, h, outline > 0.0f);
}

void F_DrawTriangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1      = YYGetFloat(arg, 0);
    float y1      = YYGetFloat(arg, 1);
    float x2      = YYGetFloat(arg, 2);
    float y2      = YYGetFloat(arg, 3);
    float x3      = YYGetFloat(arg, 4);
    float y3      = YYGetFloat(arg, 5);
    float outline = YYGetFloat(arg, 6);
    GR_Draw_Triangle(x1, y1, x2, y2, x3, y3, outline > 0.0f);
}

void F_DrawCircle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x      = YYGetFloat(arg, 0);
    float y      = YYGetFloat(arg, 1);
    float r      = YYGetFloat(arg, 2);
    bool outline = YYGetBool(arg, 3);
    GR_Draw_Circle(x, y, r, outline);
}

void F_DrawEllipse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1     = YYGetFloat(arg, 0);
    float y1     = YYGetFloat(arg, 1);
    float x2     = YYGetFloat(arg, 2);
    float y2     = YYGetFloat(arg, 3);
    bool outline = YYGetBool(arg, 4);
    GR_Draw_Ellipse(x1, y1, x2, y2, outline);
}

void F_DrawArrow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1   = YYGetFloat(arg, 0);
    float y1   = YYGetFloat(arg, 1);
    float x2   = YYGetFloat(arg, 2);
    float y2   = YYGetFloat(arg, 3);
    float size = YYGetFloat(arg, 4);
    GR_Draw_Arrow(x1, y1, x2, y2, size);
}

void F_DrawButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1  = YYGetFloat(arg, 0);
    float y1  = YYGetFloat(arg, 1);
    float x2  = YYGetFloat(arg, 2);
    float y2  = YYGetFloat(arg, 3);
    bool down = YYGetBool(arg, 4);
    GR_Draw_Button(x1, y1, x2, y2, down);
}

void F_DrawHealthbar(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1        = YYGetFloat(arg, 0);
    float y1        = YYGetFloat(arg, 1);
    float x2        = YYGetFloat(arg, 2);
    float y2        = YYGetFloat(arg, 3);
    float amount    = YYGetFloat(arg, 4);
    TColor backcol  = (TColor)YYGetInt32(arg, 5);
    TColor mincol   = (TColor)YYGetInt32(arg, 6);
    TColor maxcol   = (TColor)YYGetInt32(arg, 7);
    int direction   = YYGetInt32(arg, 8);
    bool showborder = YYGetBool(arg, 9);
    bool showback   = YYGetBool(arg, 10);
    TColor midcol   = Color_Merge(mincol, maxcol, 0.5f);
    GR_Draw_Healthbar(x1, y1, x2, y2, amount, backcol, mincol, midcol, maxcol, direction, showborder, showback);
}

void F_DrawPath(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    CPath* pPath = Path_Data(ind);
    if (pPath != NULL)
    {
        if (YYGetBool(arg, 3))
        {
            pPath->Draw(0.0f, 0.0f, true);
        }
        else
        {
            float x = YYGetFloat(arg, 1);
            float y = YYGetFloat(arg, 2);
            pPath->Draw(x, y, false);
        }
    }
    else
    {
        Error_Show_Action("Trying to drawn non-existing path.", false);
    }
}

void F_DrawLineExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1  = YYGetFloat(arg, 0);
    float y1  = YYGetFloat(arg, 1);
    float x2  = YYGetFloat(arg, 2);
    float y2  = YYGetFloat(arg, 3);
    TColor c1 = (TColor)YYGetInt32(arg, 4);
    TColor c2 = (TColor)YYGetInt32(arg, 5);
    GR_Draw_Line_Ext(x1, y1, x2, y2, c1, c2);
}

void F_DrawLineWidthExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1  = YYGetFloat(arg, 0);
    float y1  = YYGetFloat(arg, 1);
    float x2  = YYGetFloat(arg, 2);
    float y2  = YYGetFloat(arg, 3);
    float w   = YYGetFloat(arg, 4);
    TColor c1 = (TColor)YYGetInt32(arg, 5);
    TColor c2 = (TColor)YYGetInt32(arg, 6);
    GR_Draw_Line_Width_Ext(x1, y1, x2, y2, w, c1, c2);
}

void F_DrawRectangleExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1     = YYGetFloat(arg, 0);
    float y1     = YYGetFloat(arg, 1);
    float x2     = YYGetFloat(arg, 2);
    float y2     = YYGetFloat(arg, 3);
    TColor c1    = (TColor)YYGetInt32(arg, 4);
    TColor c2    = (TColor)YYGetInt32(arg, 5);
    TColor c3    = (TColor)YYGetInt32(arg, 6);
    TColor c4    = (TColor)YYGetInt32(arg, 7);
    bool outline = YYGetBool(arg, 8);
    GR_Draw_Rectangle_Ext(x1, y1, x2, y2, c1, c2, c3, c4, outline);
}

void F_DrawRoundRectColour(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1     = YYGetFloat(arg, 0);
    float y1     = YYGetFloat(arg, 1);
    float x2     = YYGetFloat(arg, 2);
    float y2     = YYGetFloat(arg, 3);
    TColor c1    = (TColor)YYGetInt32(arg, 4);
    TColor c2    = (TColor)YYGetInt32(arg, 5);
    bool outline = YYGetBool(arg, 6);
    GR_Draw_RoundRect_Ext(x1, y1, x2, y2, 10.0f, 10.0f, c1, c2, outline);
}

void F_DrawRoundRectColour_EXT(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float w      = YYGetFloat(arg, 4);
    float h      = YYGetFloat(arg, 5);
    float x1     = YYGetFloat(arg, 0);
    float y1     = YYGetFloat(arg, 1);
    float x2     = YYGetFloat(arg, 2);
    float y2     = YYGetFloat(arg, 3);
    TColor c1    = (TColor)YYGetInt32(arg, 6);
    TColor c2    = (TColor)YYGetInt32(arg, 7);
    bool outline = YYGetBool(arg, 8);
    GR_Draw_RoundRect_Ext(x1, y1, x2, y2, w, h, c1, c2, outline);
}

void F_DrawTriangleExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1     = YYGetFloat(arg, 0);
    float y1     = YYGetFloat(arg, 1);
    float x2     = YYGetFloat(arg, 2);
    float y2     = YYGetFloat(arg, 3);
    float x3     = YYGetFloat(arg, 4);
    float y3     = YYGetFloat(arg, 5);
    TColor c1    = (TColor)YYGetInt32(arg, 6);
    TColor c2    = (TColor)YYGetInt32(arg, 7);
    TColor c3    = (TColor)YYGetInt32(arg, 8);
    bool outline = YYGetBool(arg, 9);
    GR_Draw_Triangle_Ext(x1, y1, x2, y2, x3, y3, c1, c2, c3, outline);
}

void F_DrawCircleExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x      = YYGetFloat(arg, 0);
    float y      = YYGetFloat(arg, 1);
    float r      = YYGetFloat(arg, 2);
    TColor c1    = (TColor)YYGetInt32(arg, 3);
    TColor c2    = (TColor)YYGetInt32(arg, 4);
    bool outline = YYGetBool(arg, 5);
    GR_Draw_Circle_Ext(x, y, r, c1, c2, outline);
}

void F_DrawEllipseExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x1     = YYGetFloat(arg, 0);
    float y1     = YYGetFloat(arg, 1);
    float x2     = YYGetFloat(arg, 2);
    float y2     = YYGetFloat(arg, 3);
    TColor c1    = (TColor)YYGetInt32(arg, 4);
    TColor c2    = (TColor)YYGetInt32(arg, 5);
    bool outline = YYGetBool(arg, 6);
    GR_Draw_Ellipse_Ext(x1, y1, x2, y2, c1, c2, outline);
}

void F_DrawSetCirclePrecision(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Draw_Circle_Precision(YYGetInt32(arg, 0));
}

// ============================================================================
// 2D immediate-mode primitive functions
// ============================================================================

void F_DrawPrimitiveBegin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Draw_Primitive_Begin(YYGetInt32(arg, 0), -1);
}

void F_DrawPrimitiveBeginTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int kind     = YYGetInt32(arg, 0);
    intptr_t tex = YYGetPtrOrInt(arg, 1);
    GR_Draw_Primitive_Begin(kind, tex);
}

void F_DrawPrimitiveEnd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    GR_Draw_Primitive_End();
}

void F_DrawVertex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    GR_Draw_Vertex(x, y);
}

void F_DrawVertexColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x     = YYGetFloat(arg, 0);
    float y     = YYGetFloat(arg, 1);
    TColor col  = (TColor)YYGetInt32(arg, 2);
    float alpha = YYGetFloat(arg, 3);
    GR_Draw_Vertex_Color(x, y, col, alpha);
}

void F_DrawVertexTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float u = YYGetFloat(arg, 2);
    float v = YYGetFloat(arg, 3);
    GR_Draw_Vertex_Texture(x, y, u, v);
}

void F_DrawVertexTextureColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float x     = YYGetFloat(arg, 0);
    float y     = YYGetFloat(arg, 1);
    float u     = YYGetFloat(arg, 2);
    float v     = YYGetFloat(arg, 3);
    TColor col  = (TColor)YYGetInt32(arg, 4);
    float alpha = YYGetFloat(arg, 5);
    GR_Draw_Vertex_Texture_Color(x, y, u, v, col, alpha);
}

// ============================================================================
// Variadic GML 1D array creation helpers & texture / UV query functions
// ============================================================================

void F_SpriteGetTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    int img = YYGetInt32(arg, 1);
    if (img < 0)
    {
        img = (int)floorf(selfinst->i_imageindex);
    }
    CSprite* pSpr = Sprite_Data(ind);
    if (pSpr != NULL)
    {
        if (pSpr->m_type == SPRITETYPE_SWF)
        {
            Result.kind = VALUE_REAL;
            Result.val  = -1.0;
            Error_Show_Action("sprite_get_texture: not supported for vector sprites", false);
        }
        else if (pSpr->m_type == SPRITETYPE_SPINE)
        {
            Result.kind = VALUE_REAL;
            Result.val  = -1.0;
            Error_Show_Action("sprite_get_texture: not supported for skeleton based sprites", false);
        }
        else
        {
            Result.kind = VALUE_PTR;
            Result.ptr  = (void*)pSpr->GetTexture(img);
        }
    }
    else
    {
        Error_Show_Action("Trying to get texture from non-existing sprite.", false);
    }
}

void CreateArray(RValue* pRValue, int n_args, ...)
{
    pRValue->kind = VALUE_ARRAY;
    pRValue->pRefArray = ARRAY_RefAlloc(pRValue);
    pRValue->pRefArray->length = 1;
    pRValue->pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(sizeof(DynamicArrayOfRValue), __FILE__, __LINE__, true);
    pRValue->pRefArray->pArray->arr    = (RValue*)MemoryManager::Alloc((size_t)n_args * sizeof(RValue), __FILE__, __LINE__, true);
    pRValue->pRefArray->pArray->length = n_args;

    va_list vl;
    va_start(vl, n_args);
    for (int i = 0; i < n_args; ++i)
    {
        double val = va_arg(vl, double);
        RValue* pArr = pRValue->pRefArray->pArray->arr;
        pArr[i].kind = VALUE_REAL;
        pArr[i].val  = val;
    }
    va_end(vl);
}

void CreateArrayValOrString(RValue* pRValue, int n_args, ...)
{
    pRValue->kind = VALUE_ARRAY;
    pRValue->pRefArray = ARRAY_RefAlloc(pRValue);
    pRValue->pRefArray->length = 1;
    pRValue->pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(sizeof(DynamicArrayOfRValue), __FILE__, __LINE__, true);
    pRValue->pRefArray->pArray->arr    = (RValue*)MemoryManager::Alloc((size_t)n_args * sizeof(RValue), __FILE__, __LINE__, true);
    pRValue->pRefArray->pArray->length = n_args;

    va_list vl;
    va_start(vl, n_args);
    for (int i = 0; i < n_args; ++i)
    {
        double val      = va_arg(vl, double);
        const char* str = va_arg(vl, const char*);
        RValue* pArr = pRValue->pRefArray->pArray->arr;
        pArr[i].kind = VALUE_REAL;
        pArr[i].val  = val;
        if (str != NULL)
        {
            pArr[i].kind = VALUE_STRING;
            YYSetString(&pArr[i], str);
        }
        else
        {
            pArr[i].kind = VALUE_REAL;
            pArr[i].val  = val;
        }
    }
    va_end(vl);
}

void F_SpriteGetBaseUV(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    int img = YYGetInt32(arg, 1);
    if (img < 0)
    {
        img = (int)floorf(selfinst->i_imageindex);
    }
    CSprite* pSpr = Sprite_Data(ind);
    if (pSpr != NULL)
    {
        if (pSpr->m_type != SPRITETYPE_BITMAP)
        {
            Error_Show_Action("sprite_get_uvs: not supported for vector sprites", false);
        }
        else
        {
            intptr_t tex = pSpr->GetTexture(img);
            if ((uintptr_t)tex <= (uintptr_t)tex_textures.length || tex == -1)
            {
                CreateArray(&Result, 8, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0, 1.0, 1.0);
            }
            else
            {
                YYTPageEntry* pTPE = (YYTPageEntry*)tex;
                Texture* pTex = (Texture*)tex_textures.arr[pTPE->tp]->tex;
                float invW = 1.0f / (float)pTex->width;
                float invH = 1.0f / (float)pTex->height;
                double u0 = (double)((float)pTPE->x * invW);
                double v0 = (double)((float)pTPE->y * invH);
                double u1 = (double)((float)(pTPE->x + pTPE->CropWidth) * invW);
                double v1 = (double)((float)(pTPE->y + pTPE->CropHeight) * invH);
                double xoff = (double)pTPE->XOffset;
                double yoff = (double)pTPE->YOffset;
                double wscale = (double)pTPE->w / (double)pTPE->ow;
                double hscale = (double)pTPE->h / (double)pTPE->oh;
                CreateArray(&Result, 8, u0, v0, u1, v1, xoff, yoff, wscale, hscale);
            }
        }
    }
    else
    {
        Error_Show_Action("Trying to get texture from non-existing sprite.", false);
    }
}

void F_BackgroundGetBaseUV(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (Background_Exists(ind))
    {
        intptr_t tex = Background_Data(ind)->GetTexture();
        if (tex < 0 || tex <= (intptr_t)tex_textures.length)
        {
            CreateArray(&Result, 8, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0, 1.0, 1.0);
        }
        else
        {
            YYTPageEntry* pTPE = (YYTPageEntry*)tex;
            Texture* pTex = (Texture*)tex_textures.arr[pTPE->tp]->tex;
            float invW = 1.0f / (float)pTex->width;
            float invH = 1.0f / (float)pTex->height;
            double u0 = (double)((float)pTPE->x * invW);
            double v0 = (double)((float)pTPE->y * invH);
            double u1 = (double)((float)(pTPE->x + pTPE->CropWidth) * invW);
            double v1 = (double)((float)(pTPE->y + pTPE->CropHeight) * invH);
            double xoff = (double)pTPE->XOffset;
            double yoff = (double)pTPE->YOffset;
            double wscale = (double)pTPE->w / (double)pTPE->ow;
            double hscale = (double)pTPE->h / (double)pTPE->oh;
            CreateArray(&Result, 8, u0, v0, u1, v1, xoff, yoff, wscale, hscale);
        }
    }
    else
    {
        Error_Show_Action("Trying to get texture from non-existing background.", false);
    }
}

void F_FontGetBaseUV(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (Font_Exists(ind))
    {
        Result.kind = VALUE_REAL;
        intptr_t tex = Font_Data(ind)->GetTexture();
        if (tex < 0 || tex <= (intptr_t)tex_textures.length)
        {
            CreateArray(&Result, 4, 0.0, 0.0, 1.0, 1.0);
        }
        else
        {
            YYTPageEntry* pTPE = (YYTPageEntry*)tex;
            Texture* pTex = (Texture*)tex_textures.arr[pTPE->tp]->tex;
            float invW = 1.0f / (float)pTex->width;
            float invH = 1.0f / (float)pTex->height;
            double u0 = (double)((float)pTPE->x * invW);
            double v0 = (double)((float)pTPE->y * invH);
            double u1 = (double)((float)(pTPE->x + pTPE->CropWidth) * invW);
            double v1 = (double)((float)(pTPE->y + pTPE->CropHeight) * invH);
            CreateArray(&Result, 4, u0, v0, u1, v1);
        }
    }
    else
    {
        Error_Show_Action("trying to get texture from non-existing font", false);
    }
}

void F_BackgroundGetTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (Background_Exists(ind))
    {
        Result.kind = VALUE_PTR;
        Result.ptr  = (void*)Background_Data(ind)->GetTexture();
    }
    else
    {
        Error_Show_Action("Trying to get texture from non-existing background.", false);
    }
}

void F_FontGetTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (Font_Exists(ind))
    {
        Result.kind = VALUE_PTR;
        Result.ptr  = (void*)Font_Data(ind)->GetTexture();
    }
    else
    {
        Error_Show_Action("trying to get texture from non-existing font", false);
    }
}

void F_TextureExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Texture_Exists((int)YYGetPtrOrInt(arg, 0));
}

void F_TextureGetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Texture_Get_Width((int)YYGetPtrOrInt(arg, 0));
}

void F_TextureGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Texture_Get_Height((int)YYGetPtrOrInt(arg, 0));
}

void F_TextureSetInterpolation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_D3D_Set_Texture_Interpolation(YYGetBool(arg, 0));
}

void F_TextureSetInterpolationExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int stage = YYGetInt32(arg, 0);
    bool lin  = YYGetBool(arg, 1);
    GR_D3D_Set_Texture_Interpolation_Ext(stage, lin);
}

void F_TextureSetBlending(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_D3D_Set_Texture_Blending(YYGetBool(arg, 0));
}

void F_TextureSetRepeat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_D3D_Set_Texture_Repeat(YYGetBool(arg, 0));
}

void F_TextureSetRepeatExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int stage = YYGetInt32(arg, 0);
    bool rep  = YYGetBool(arg, 1);
    GR_D3D_Set_Texture_Repeat_Ext(stage, rep);
}

void F_TexturePreload(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Texture_Preload((int)YYGetPtrOrInt(arg, 0));
}

void F_TextureSetPriority(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tex  = (int)YYGetPtrOrInt(arg, 0);
    int prio = YYGetInt32(arg, 1);
    GR_Texture_Set_Priority(tex, prio);
}

// ============================================================================
// Font & text measurement / rendering functions
// ============================================================================

void F_DrawSetFont(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Text_Set_Font(YYGetInt32(arg, 0));
}

void YYGML_draw_set_font(int _font_index)
{
    GR_Text_Set_Font(_font_index);
}

void F_DrawSetHAlign(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Text_Set_HAlign(YYGetInt32(arg, 0));
}

void YYGML_draw_set_halign(int _type)
{
    GR_Text_Set_HAlign(_type);
}

void F_DrawSetVAlign(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    GR_Text_Set_VAlign(YYGetInt32(arg, 0));
}

void YYGML_draw_set_valign(int _type)
{
    GR_Text_Set_VAlign(_type);
}

void F_StringWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    const char* pStr = YYStrDup(YYGetString(arg, 0));
    Result.val = (double)GR_Text_Width(pStr, -1, -1);
    MemoryManager::Free(pStr);
}

void F_StringHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    const char* pStr = YYStrDup(YYGetString(arg, 0));
    Result.val = (double)GR_Text_Height(pStr, -1, -1);
    MemoryManager::Free(pStr);
}

void GetTextFromArg(const RValue* _arg, const int _len, char** _ppStr)
{
    int maxLen = _len;
    char* pBase = (char*)MemoryManager::Alloc((size_t)_len, __FILE__, __LINE__, true);
    char* pCurr = pBase;
    *pBase = '\0';
    STRING_RValue(&pCurr, &pBase, &maxLen, _arg);
    *_ppStr = (char*)MemoryManager::ReAlloc(pBase, (size_t)(pCurr - pBase + 1), __FILE__, __LINE__, false);
}

void F_DrawText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    char* pStr = NULL;
    GetTextFromArg(&arg[2], 1024, &pStr);
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    GR_Text_Draw(x, y, pStr, -1, -1);
    MemoryManager::Free(pStr);
}

void YYGML_draw_text(float _x, float _y, const char* _string)
{
    const char* pStr = YYStrDup(_string);
    GR_Text_Draw(_x, _y, pStr, -1, -1);
    MemoryManager::Free(pStr);
}

void F_DrawTextTransformed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    char* pStr = NULL;
    GetTextFromArg(&arg[2], 1024, &pStr);
    float x     = YYGetFloat(arg, 0);
    float y     = YYGetFloat(arg, 1);
    float xsc   = YYGetFloat(arg, 3);
    float ysc   = YYGetFloat(arg, 4);
    float angle = YYGetFloat(arg, 5);
    GR_Text_Draw_Transformed(x, y, pStr, -1, -1, xsc, ysc, angle);
    MemoryManager::Free(pStr);
}

void YYGML_draw_text_transformed(float _x, float _y, const char* _pStr, float _xscale, float _yscale, float _angle)
{
    const char* pStr = YYStrDup(_pStr);
    GR_Text_Draw_Transformed(_x, _y, pStr, -1, -1, _xscale, _yscale, _angle);
    MemoryManager::Free(pStr);
}

void F_StringWidthExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    const char* pStr = YYStrDup(YYGetString(arg, 0));
    int linesep   = YYGetInt32(arg, 1);
    int linewidth = YYGetInt32(arg, 2);
    Result.val = (double)GR_Text_Width(pStr, linesep, linewidth);
    YYFree(pStr);
}

void F_StringHeightExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    const char* pStr = YYStrDup(YYGetString(arg, 0));
    int linesep   = YYGetInt32(arg, 1);
    int linewidth = YYGetInt32(arg, 2);
    Result.val = (double)GR_Text_Height(pStr, linesep, linewidth);
    YYFree(pStr);
}

void F_DrawTextExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    char* pStr = NULL;
    GetTextFromArg(&arg[2], 1024, &pStr);
    float x       = YYGetFloat(arg, 0);
    float y       = YYGetFloat(arg, 1);
    int linesep   = YYGetInt32(arg, 3);
    int linewidth = YYGetInt32(arg, 4);
    GR_Text_Draw(x, y, pStr, linesep, linewidth);
    MemoryManager::Free(pStr);
}

void F_DrawTextExtTransformed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    char* pStr = NULL;
    GetTextFromArg(&arg[2], 1024, &pStr);
    float x       = YYGetFloat(arg, 0);
    float y       = YYGetFloat(arg, 1);
    int linesep   = YYGetInt32(arg, 3);
    int linewidth = YYGetInt32(arg, 4);
    float xsc     = YYGetFloat(arg, 5);
    float ysc     = YYGetFloat(arg, 6);
    float angle   = YYGetFloat(arg, 7);
    GR_Text_Draw_Transformed(x, y, pStr, linesep, linewidth, xsc, ysc, angle);
    MemoryManager::Free(pStr);
}

void F_DrawTextColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    char* pStr = NULL;
    GetTextFromArg(&arg[2], 1024, &pStr);
    float x     = YYGetFloat(arg, 0);
    float y     = YYGetFloat(arg, 1);
    TColor c1   = (TColor)YYGetInt32(arg, 3);
    TColor c2   = (TColor)YYGetInt32(arg, 4);
    TColor c3   = (TColor)YYGetInt32(arg, 5);
    TColor c4   = (TColor)YYGetInt32(arg, 6);
    float alpha = YYGetFloat(arg, 7);
    GR_Text_Draw_Color(x, y, pStr, -1, -1, c1, c2, c3, c4, alpha);
    MemoryManager::Free(pStr);
}

void YYGML_draw_text_color(float _x, float _y, const char* _pStr, int _colTL, int _colTR, int _colBR, int _colBL, float _alpha)
{
    const char* pStr = YYStrDup(_pStr);
    GR_Text_Draw_Color(_x, _y, pStr, -1, -1, (TColor)_colTL, (TColor)_colTR, (TColor)_colBR, (TColor)_colBL, _alpha);
    MemoryManager::Free(pStr);
}

void F_DrawTextTransformedColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    char* pStr = NULL;
    GetTextFromArg(&arg[2], 1024, &pStr);
    float x     = YYGetFloat(arg, 0);
    float y     = YYGetFloat(arg, 1);
    float xsc   = YYGetFloat(arg, 3);
    float ysc   = YYGetFloat(arg, 4);
    float angle = YYGetFloat(arg, 5);
    TColor c1   = (TColor)YYGetInt32(arg, 6);
    TColor c2   = (TColor)YYGetInt32(arg, 7);
    TColor c3   = (TColor)YYGetInt32(arg, 8);
    TColor c4   = (TColor)YYGetInt32(arg, 9);
    float alpha = YYGetFloat(arg, 10);
    GR_Text_Draw_Transformed_Color(x, y, pStr, -1, -1, xsc, ysc, angle, c1, c2, c3, c4, alpha);
    MemoryManager::Free(pStr);
}

void YYGML_draw_text_transformed_color(float _x, float _y, const char* _pStr, float _xscale, float _yscale, float _angle, int _colTL, int _colTR, int _colBR, int _colBL, float _alpha)
{
    // Original GMS 1.4.9999 bug preserved: passes _colBR for both c3 and c4
    // (ignoring _colBL), verified against ELF disassembly at 0x007264ad.
    (void)_colBL;
    const char* pStr = YYStrDup(_pStr);
    GR_Text_Draw_Transformed_Color(_x, _y, pStr, -1, -1, _xscale, _yscale, _angle, (TColor)_colTL, (TColor)_colTR, (TColor)_colBR, (TColor)_colBR, _alpha);
    MemoryManager::Free(pStr);
}

void F_DrawTextExtColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    char* pStr = NULL;
    GetTextFromArg(&arg[2], 1024, &pStr);
    float x       = YYGetFloat(arg, 0);
    float y       = YYGetFloat(arg, 1);
    int linesep   = YYGetInt32(arg, 3);
    int linewidth = YYGetInt32(arg, 4);
    TColor c1     = (TColor)YYGetInt32(arg, 5);
    TColor c2     = (TColor)YYGetInt32(arg, 6);
    TColor c3     = (TColor)YYGetInt32(arg, 7);
    TColor c4     = (TColor)YYGetInt32(arg, 8);
    float alpha   = YYGetFloat(arg, 9);
    GR_Text_Draw_Color(x, y, pStr, linesep, linewidth, c1, c2, c3, c4, alpha);
    MemoryManager::Free(pStr);
}

void YYGML_draw_text_ext_color(float _x, float _y, const char* _pStr, int _linesep, int _linewidth, int _colTL, int _colTR, int _colBR, int _colBL, float _alpha)
{
    const char* pStr = YYStrDup(_pStr);
    GR_Text_Draw_Color(_x, _y, pStr, _linesep, _linewidth, (TColor)_colTL, (TColor)_colTR, (TColor)_colBR, (TColor)_colBL, _alpha);
    MemoryManager::Free(pStr);
}

void F_DrawTextExtTransformedColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    char* pStr = NULL;
    GetTextFromArg(&arg[2], 1024, &pStr);
    float x       = YYGetFloat(arg, 0);
    float y       = YYGetFloat(arg, 1);
    int linesep   = YYGetInt32(arg, 3);
    int linewidth = YYGetInt32(arg, 4);
    float xsc     = YYGetFloat(arg, 5);
    float ysc     = YYGetFloat(arg, 6);
    float angle   = YYGetFloat(arg, 7);
    TColor c1     = (TColor)YYGetInt32(arg, 8);
    TColor c2     = (TColor)YYGetInt32(arg, 9);
    TColor c3     = (TColor)YYGetInt32(arg, 10);
    TColor c4     = (TColor)YYGetInt32(arg, 11);
    float alpha   = YYGetFloat(arg, 12);
    GR_Text_Draw_Transformed_Color(x, y, pStr, linesep, linewidth, xsc, ysc, angle, c1, c2, c3, c4, alpha);
    MemoryManager::Free(pStr);
}

void YYGML_draw_text_ext_transformed_color(float _x, float _y, const char* _pStr, int _linesep, int _linewidth, float _xscale, float _yscale, float _angle, int _colTL, int _colTR, int _colBR, int _colBL, float _alpha)
{
    const char* pStr = YYStrDup(_pStr);
    GR_Text_Draw_Transformed_Color(_x, _y, pStr, _linesep, _linewidth, _xscale, _yscale, _angle, (TColor)_colTL, (TColor)_colTR, (TColor)_colBR, (TColor)_colBL, _alpha);
    MemoryManager::Free(pStr);
}


// ============================================================================
// Sprite drawing functions
// ============================================================================

bool GetSpriteIndices(CInstance* selfinst, RValue* arg, int& _index, int& _n)
{
    _n = YYGetInt32(arg, 1);
    if (_n < 0)
    {
        _n = (int)floorf(selfinst->i_imageindex);
    }
    _index = YYGetInt32(arg, 0);
    if (!Sprite_Exists(_index))
    {
        Error_Show_Action("Trying to draw non-existing sprite.", false);
        return false;
    }
    return true;
}

void F_DrawSelf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    (void)arg;
    CSprite* pSpr = Sprite_Data(selfinst->i_spriteindex);
    if (pSpr != NULL)
    {
        CSkeletonSprite::SetDrawInstance(selfinst);
        pSpr->Draw(
            (int)floorf(selfinst->i_imageindex),
            selfinst->i_x,
            selfinst->i_y,
            selfinst->i_imagescalex,
            selfinst->i_imagescaley,
            selfinst->i_imageangle,
            selfinst->i_imageblend,
            selfinst->i_imagealpha);
        CSkeletonSprite::SetDrawInstance(NULL);
    }
    else
    {
        Error_Show_Action("Trying to draw non-existing sprite.", false);
    }
}

void YYGML_draw_self(CInstance* _pSelf)
{
    CSprite* pSpr = Sprite_Data(_pSelf->i_spriteindex);
    if (pSpr != NULL)
    {
        CSkeletonSprite::SetDrawInstance(_pSelf);
        pSpr->Draw(
            (int)floorf(_pSelf->i_imageindex),
            _pSelf->i_x,
            _pSelf->i_y,
            _pSelf->i_imagescalex,
            _pSelf->i_imagescaley,
            _pSelf->i_imageangle,
            _pSelf->i_imageblend,
            _pSelf->i_imagealpha);
        CSkeletonSprite::SetDrawInstance(NULL);
    }
    else
    {
        Error_Show_Action("Trying to draw non-existing sprite.", false);
    }
}

void F_DrawSpritePos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL)
    {
        if (pSpr->m_type == SPRITETYPE_SPINE)
        {
            Error_Show_Action("draw_sprite_pos: not supported for skeleton based sprites", false);
        }
        else if (pSpr->m_type == SPRITETYPE_SWF)
        {
            Error_Show_Action("draw_sprite_pos: not supported for vector sprites", false);
        }
        else
        {
            int img     = YYGetInt32(arg, 1);
            float x1    = YYGetFloat(arg, 2);
            float y1    = YYGetFloat(arg, 3);
            float x2    = YYGetFloat(arg, 4);
            float y2    = YYGetFloat(arg, 5);
            float x3    = YYGetFloat(arg, 6);
            float y3    = YYGetFloat(arg, 7);
            float x4    = YYGetFloat(arg, 8);
            float y4    = YYGetFloat(arg, 9);
            float alpha = YYGetFloat(arg, 10);
            pSpr->DrawPos(img, x1, y1, x2, y2, x3, y3, x4, y4, 0xFFFFFFFFu, alpha);
        }
    }
    else
    {
        Error_Show_Action("Trying to draw non-existing sprite.", false);
    }
}

void F_DrawSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    int ind = 0;
    int img = 0;
    if (GetSpriteIndices(selfinst, arg, ind, img))
    {
        CSprite* pSpr = Sprite_Data(ind);
        float x = YYGetFloat(arg, 2);
        float y = YYGetFloat(arg, 3);
        pSpr->DrawSimple(img, x, y);
    }
}

void YYGML_draw_sprite(CInstance* _pSelf, int _sprite_index, int _image_index, float _x, float _y)
{
    int img = _image_index;
    if (img < 0)
    {
        img = (int)_pSelf->i_imageindex;
    }
    CSprite* pSpr = Sprite_Data(_sprite_index);
    pSpr->DrawSimple(img, _x, _y);
}

void F_DrawSpriteExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    int ind = 0;
    int img = 0;
    if (GetSpriteIndices(selfinst, arg, ind, img))
    {
        CSprite* pSpr = Sprite_Data(ind);
        float x      = YYGetFloat(arg, 2);
        float y      = YYGetFloat(arg, 3);
        float xscale = YYGetFloat(arg, 4);
        float yscale = YYGetFloat(arg, 5);
        float angle  = YYGetFloat(arg, 6);
        TColor color = (TColor)YYGetInt32(arg, 7);
        float alpha  = YYGetFloat(arg, 8);
        pSpr->Draw(img, x, y, xscale, yscale, angle, color, alpha);
    }
}

void YYGML_draw_sprite_ext(CInstance* _pSelf, int _sprite_index, int _image_index, float _x, float _y, float _xscale, float _yscale, float _angle, int _colour, float _alpha)
{
    int img = _image_index;
    if (img < 0)
    {
        img = (int)_pSelf->i_imageindex;
    }
    CSprite* pSpr = Sprite_Data(_sprite_index);
    pSpr->Draw(img, _x, _y, _xscale, _yscale, _angle, (TColor)_colour, _alpha);
}

void F_CollisionShape(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int spr = YYGetInt32(arg, 0);
    if (!Sprite_Exists(spr))
    {
        Error_Show_Action("Trying to draw non-existing sprite.", false);
    }
    CSprite* pSpr = Sprite_Data(spr);
    int img       = YYGetInt32(arg, 1);
    float x       = YYGetFloat(arg, 2);
    float y       = YYGetFloat(arg, 3);
    float angle   = YYGetFloat(arg, 4);
    float xscale  = YYGetFloat(arg, 5);
    float yscale  = YYGetFloat(arg, 6);
    float tx      = YYGetFloat(arg, 7);
    float ty      = YYGetFloat(arg, 8);
    bool hit      = pSpr->Collision(img, x, y, angle, xscale, yscale, tx, ty);
    Result.kind   = VALUE_BOOL;
    Result.val    = (double)hit;
}

void F_DrawShape(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int spr = YYGetInt32(arg, 0);
    if (!Sprite_Exists(spr))
    {
        Error_Show_Action("Trying to draw non-existing sprite.", false);
    }
    CSprite* pSpr   = Sprite_Data(spr);
    int char_id     = YYGetInt32(arg, 1);
    int depth       = YYGetInt32(arg, 2);
    int clipdepth   = YYGetInt32(arg, 3);
    float x         = YYGetFloat(arg, 4);
    float y         = YYGetFloat(arg, 5);
    float xscale    = YYGetFloat(arg, 6);
    float yscale    = YYGetFloat(arg, 7);
    float angle     = YYGetFloat(arg, 8);
    TColor colormul = (TColor)YYGetInt32(arg, 9);
    TColor coloradd = (TColor)YYGetInt32(arg, 10);
    float alpha     = YYGetFloat(arg, 11);
    pSpr->DrawShape(char_id, depth, clipdepth, x, y, xscale, yscale, angle, colormul, coloradd, alpha);
}

void F_DrawShapeString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int spr = YYGetInt32(arg, 0);
    if (!Sprite_Exists(spr))
    {
        Error_Show_Action("Trying to draw non-existing sprite.", false);
    }
    CSprite* pSpr   = Sprite_Data(spr);
    int char_id     = YYGetInt32(arg, 1);
    const char* str = YYGetString(arg, 2);
    float x         = YYGetFloat(arg, 3);
    float y         = YYGetFloat(arg, 4);
    float xscale    = YYGetFloat(arg, 5);
    float yscale    = YYGetFloat(arg, 6);
    float angle     = YYGetFloat(arg, 7);
    TColor colormul = (TColor)YYGetInt32(arg, 8);
    TColor coloradd = (TColor)YYGetInt32(arg, 9);
    float alpha     = YYGetFloat(arg, 10);
    pSpr->DrawShapeString(char_id, str, x, y, xscale, yscale, angle, colormul, coloradd, alpha);
}

void F_DrawSpritePart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    int ind = 0;
    int img = 0;
    if (GetSpriteIndices(selfinst, arg, ind, img))
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr->m_type == SPRITETYPE_SPINE)
        {
            Error_Show_Action("draw_sprite_part: not supported for skeleton based sprites", false);
        }
        else if (pSpr->m_type == SPRITETYPE_SWF)
        {
            Error_Show_Action("draw_sprite_part: not supported for vector sprites", false);
        }
        else
        {
            float xo    = YYGetFloat(arg, 2);
            float yo    = YYGetFloat(arg, 3);
            float w     = YYGetFloat(arg, 4);
            float h     = YYGetFloat(arg, 5);
            float x     = YYGetFloat(arg, 6);
            float y     = YYGetFloat(arg, 7);
            float alpha = GR_Draw_Get_Alpha();
            pSpr->DrawPart(img, xo, yo, w, h, x, y, 1.0f, 1.0f, 0x00FFFFFFu, alpha);
        }
    }
}

void YYGML_draw_sprite_part(CInstance* _pSelf, int _sprite_index, int _image_index, float _left, float _top, float _width, float _height, float _x, float _y)
{
    int img = _image_index;
    if (img < 0)
    {
        img = (int)_pSelf->i_imageindex;
    }
    CSprite* pSpr = Sprite_Data(_sprite_index);
    float alpha   = GR_Draw_Get_Alpha();
    pSpr->DrawPart(img, _left, _top, _width, _height, _x, _y, 1.0f, 1.0f, 0x00FFFFFFu, alpha);
}

void F_DrawSpritePartExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    int ind = 0;
    int img = 0;
    if (GetSpriteIndices(selfinst, arg, ind, img))
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr->m_type == SPRITETYPE_SPINE)
        {
            Error_Show_Action("draw_sprite_part_ext: not supported for skeleton based sprites", false);
        }
        else if (pSpr->m_type == SPRITETYPE_SWF)
        {
            Error_Show_Action("draw_sprite_part_ext: not supported for vector sprites", false);
        }
        else
        {
            float xo     = YYGetFloat(arg, 2);
            float yo     = YYGetFloat(arg, 3);
            float w      = YYGetFloat(arg, 4);
            float h      = YYGetFloat(arg, 5);
            float x      = YYGetFloat(arg, 6);
            float y      = YYGetFloat(arg, 7);
            float xscale = YYGetFloat(arg, 8);
            float yscale = YYGetFloat(arg, 9);
            TColor color = (TColor)YYGetInt32(arg, 10);
            float alpha  = YYGetFloat(arg, 11);
            pSpr->DrawPart(img, xo, yo, w, h, x, y, xscale, yscale, color, alpha);
        }
    }
}

void F_DrawSpriteGeneral(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    int ind = 0;
    int img = 0;
    if (GetSpriteIndices(selfinst, arg, ind, img))
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr->m_type == SPRITETYPE_SPINE)
        {
            Error_Show_Action("draw_sprite_general: not supported for skeleton based sprites", false);
        }
        else if (pSpr->m_type == SPRITETYPE_SWF)
        {
            Error_Show_Action("draw_sprite_general: not supported for vector sprites", false);
        }
        else
        {
            float xo     = YYGetFloat(arg, 2);
            float yo     = YYGetFloat(arg, 3);
            float w      = YYGetFloat(arg, 4);
            float h      = YYGetFloat(arg, 5);
            float x      = YYGetFloat(arg, 6);
            float y      = YYGetFloat(arg, 7);
            float xscale = YYGetFloat(arg, 8);
            float yscale = YYGetFloat(arg, 9);
            float angle  = YYGetFloat(arg, 10);
            TColor c1    = (TColor)YYGetInt32(arg, 11);
            TColor c2    = (TColor)YYGetInt32(arg, 12);
            TColor c3    = (TColor)YYGetInt32(arg, 13);
            TColor c4    = (TColor)YYGetInt32(arg, 14);
            float alpha  = YYGetFloat(arg, 15);
            pSpr->DrawGeneral(img, xo, yo, w, h, x, y, xscale, yscale, angle, c1, c2, c3, c4, alpha);
        }
    }
}

void F_DrawSpriteStretched(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    int ind = 0;
    int img = 0;
    if (GetSpriteIndices(selfinst, arg, ind, img))
    {
        CSprite* pSpr = Sprite_Data(ind);
        float x     = YYGetFloat(arg, 2);
        float y     = YYGetFloat(arg, 3);
        float w     = YYGetFloat(arg, 4);
        float h     = YYGetFloat(arg, 5);
        float alpha = GR_Draw_Get_Alpha();
        pSpr->DrawStretched(img, x, y, w, h, 0x00FFFFFFu, alpha);
    }
}

void F_DrawSpriteStretchedExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    int ind = 0;
    int img = 0;
    if (GetSpriteIndices(selfinst, arg, ind, img))
    {
        CSprite* pSpr = Sprite_Data(ind);
        float x      = YYGetFloat(arg, 2);
        float y      = YYGetFloat(arg, 3);
        float w      = YYGetFloat(arg, 4);
        float h      = YYGetFloat(arg, 5);
        TColor color = (TColor)YYGetInt32(arg, 6);
        float alpha  = YYGetFloat(arg, 7);
        pSpr->DrawStretched(img, x, y, w, h, color, alpha);
    }
}

void F_DrawSpriteTiled(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    int ind = 0;
    int img = 0;
    if (GetSpriteIndices(selfinst, arg, ind, img))
    {
        CSprite* pSpr = Sprite_Data(ind);
        float x     = YYGetFloat(arg, 2);
        float y     = YYGetFloat(arg, 3);
        float wr    = (float)Run_Room->r_width;
        float hr    = (float)Run_Room->r_height;
        float alpha = GR_Draw_Get_Alpha();
        pSpr->DrawTiled(img, x, y, 1.0f, 1.0f, true, true, 0.0f, 0.0f, wr, hr, 0x00FFFFFFu, alpha);
    }
}

void F_DrawSpriteTiledExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    int ind = 0;
    int img = 0;
    if (GetSpriteIndices(selfinst, arg, ind, img))
    {
        CSprite* pSpr = Sprite_Data(ind);
        float x      = YYGetFloat(arg, 2);
        float y      = YYGetFloat(arg, 3);
        float xscale = YYGetFloat(arg, 4);
        float yscale = YYGetFloat(arg, 5);
        float wr     = (float)Run_Room->r_width;
        float hr     = (float)Run_Room->r_height;
        TColor color = (TColor)YYGetInt32(arg, 6);
        float alpha  = YYGetFloat(arg, 7);
        pSpr->DrawTiled(img, x, y, xscale, yscale, true, true, 0.0f, 0.0f, wr, hr, color, alpha);
    }
}

// ============================================================================
// Background drawing functions
// ============================================================================

void F_DrawBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr != NULL)
        {
            float x = YYGetFloat(arg, 1);
            float y = YYGetFloat(arg, 2);
            pSpr->DrawSimple(0, x, y);
            return;
        }
    }
    else
    {
        CBackground* pBack = Background_Data(ind);
        if (pBack != NULL)
        {
            float x = YYGetFloat(arg, 1);
            float y = YYGetFloat(arg, 2);
            pBack->DrawSimple(x, y);
            return;
        }
    }
    Error_Show_Action("Trying to draw non-existing background.", false);
}

void F_DrawBackgroundExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr != NULL)
        {
            float x      = YYGetFloat(arg, 1);
            float y      = YYGetFloat(arg, 2);
            float xscale = YYGetFloat(arg, 3);
            float yscale = YYGetFloat(arg, 4);
            float angle  = YYGetFloat(arg, 5);
            TColor color = (TColor)YYGetInt32(arg, 6);
            float alpha  = YYGetFloat(arg, 7);
            pSpr->Draw(0, x, y, xscale, yscale, angle, color, alpha);
            return;
        }
    }
    else
    {
        CBackground* pBack = Background_Data(ind);
        if (pBack != NULL)
        {
            float x      = YYGetFloat(arg, 1);
            float y      = YYGetFloat(arg, 2);
            float xscale = YYGetFloat(arg, 3);
            float yscale = YYGetFloat(arg, 4);
            float angle  = YYGetFloat(arg, 5);
            uint32 color = (uint32)YYGetInt32(arg, 6);
            float alpha  = YYGetFloat(arg, 7);
            pBack->Draw(x, y, xscale, yscale, angle, color, alpha);
            return;
        }
    }
    Error_Show_Action("Trying to draw non-existing background.", false);
}

void F_DrawBackgroundPart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr != NULL)
        {
            float xo    = YYGetFloat(arg, 1);
            float yo    = YYGetFloat(arg, 2);
            float w     = YYGetFloat(arg, 3);
            float h     = YYGetFloat(arg, 4);
            float x     = YYGetFloat(arg, 5);
            float y     = YYGetFloat(arg, 6);
            float alpha = GR_Draw_Get_Alpha();
            pSpr->DrawPart(0, xo, yo, w, h, x, y, 1.0f, 1.0f, 0x00FFFFFFu, alpha);
            return;
        }
    }
    else
    {
        CBackground* pBack = Background_Data(ind);
        if (pBack != NULL)
        {
            float xo    = YYGetFloat(arg, 1);
            float yo    = YYGetFloat(arg, 2);
            float w     = YYGetFloat(arg, 3);
            float h     = YYGetFloat(arg, 4);
            float x     = YYGetFloat(arg, 5);
            float y     = YYGetFloat(arg, 6);
            float alpha = GR_Draw_Get_Alpha();
            pBack->DrawPart(xo, yo, w, h, x, y, 1.0f, 1.0f, 0x00FFFFFFu, alpha);
            return;
        }
    }
    Error_Show_Action("Trying to draw non-existing background.", false);
}

void F_DrawBackgroundPartExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr != NULL)
        {
            float xo     = YYGetFloat(arg, 1);
            float yo     = YYGetFloat(arg, 2);
            float w      = YYGetFloat(arg, 3);
            float h      = YYGetFloat(arg, 4);
            float x      = YYGetFloat(arg, 5);
            float y      = YYGetFloat(arg, 6);
            float xscale = YYGetFloat(arg, 7);
            float yscale = YYGetFloat(arg, 8);
            TColor color = (TColor)YYGetInt32(arg, 9);
            float alpha  = YYGetFloat(arg, 10);
            pSpr->DrawPart(0, xo, yo, w, h, x, y, xscale, yscale, color, alpha);
            return;
        }
    }
    else
    {
        CBackground* pBack = Background_Data(ind);
        if (pBack != NULL)
        {
            float xo     = YYGetFloat(arg, 1);
            float yo     = YYGetFloat(arg, 2);
            float w      = YYGetFloat(arg, 3);
            float h      = YYGetFloat(arg, 4);
            float x      = YYGetFloat(arg, 5);
            float y      = YYGetFloat(arg, 6);
            float xscale = YYGetFloat(arg, 7);
            float yscale = YYGetFloat(arg, 8);
            uint32 color = (uint32)YYGetInt32(arg, 9);
            float alpha  = YYGetFloat(arg, 10);
            pBack->DrawPart(xo, yo, w, h, x, y, xscale, yscale, color, alpha);
            return;
        }
    }
    Error_Show_Action("Trying to draw non-existing background.", false);
}

void F_DrawBackgroundGeneral(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr != NULL)
        {
            float xo     = YYGetFloat(arg, 1);
            float yo     = YYGetFloat(arg, 2);
            float w      = YYGetFloat(arg, 3);
            float h      = YYGetFloat(arg, 4);
            float x      = YYGetFloat(arg, 5);
            float y      = YYGetFloat(arg, 6);
            float xscale = YYGetFloat(arg, 7);
            float yscale = YYGetFloat(arg, 8);
            float angle  = YYGetFloat(arg, 9);
            TColor c1    = (TColor)YYGetInt32(arg, 10);
            TColor c2    = (TColor)YYGetInt32(arg, 11);
            TColor c3    = (TColor)YYGetInt32(arg, 12);
            TColor c4    = (TColor)YYGetInt32(arg, 13);
            float alpha  = YYGetFloat(arg, 14);
            pSpr->DrawGeneral(0, xo, yo, w, h, x, y, xscale, yscale, angle, c1, c2, c3, c4, alpha);
            return;
        }
    }
    else
    {
        CBackground* pBack = Background_Data(ind);
        if (pBack != NULL)
        {
            float xo     = YYGetFloat(arg, 1);
            float yo     = YYGetFloat(arg, 2);
            float w      = YYGetFloat(arg, 3);
            float h      = YYGetFloat(arg, 4);
            float x      = YYGetFloat(arg, 5);
            float y      = YYGetFloat(arg, 6);
            float xscale = YYGetFloat(arg, 7);
            float yscale = YYGetFloat(arg, 8);
            float angle  = YYGetFloat(arg, 9);
            uint32 c1    = (uint32)YYGetInt32(arg, 10);
            uint32 c2    = (uint32)YYGetInt32(arg, 11);
            uint32 c3    = (uint32)YYGetInt32(arg, 12);
            uint32 c4    = (uint32)YYGetInt32(arg, 13);
            float alpha  = YYGetFloat(arg, 14);
            pBack->DrawGeneral(xo, yo, w, h, x, y, xscale, yscale, angle, c1, c2, c3, c4, alpha);
            return;
        }
    }
    Error_Show_Action("Trying to draw non-existing background.", false);
}

void F_DrawBackgroundStretched(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr != NULL)
        {
            float x     = YYGetFloat(arg, 1);
            float y     = YYGetFloat(arg, 2);
            float w     = YYGetFloat(arg, 3);
            float h     = YYGetFloat(arg, 4);
            float alpha = GR_Draw_Get_Alpha();
            pSpr->DrawStretched(0, x, y, w, h, 0x00FFFFFFu, alpha);
            return;
        }
    }
    else
    {
        CBackground* pBack = Background_Data(ind);
        if (pBack != NULL)
        {
            float x     = YYGetFloat(arg, 1);
            float y     = YYGetFloat(arg, 2);
            float w     = YYGetFloat(arg, 3);
            float h     = YYGetFloat(arg, 4);
            float alpha = GR_Draw_Get_Alpha();
            pBack->DrawStretched(x, y, w, h, 0x00FFFFFFu, alpha);
            return;
        }
    }
    Error_Show_Action("Trying to draw non-existing background.", false);
}

void F_DrawBackgroundStretchedExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr != NULL)
        {
            float x      = YYGetFloat(arg, 1);
            float y      = YYGetFloat(arg, 2);
            float w      = YYGetFloat(arg, 3);
            float h      = YYGetFloat(arg, 4);
            TColor color = (TColor)YYGetInt32(arg, 5);
            float alpha  = YYGetFloat(arg, 6);
            pSpr->DrawStretched(0, x, y, w, h, color, alpha);
            return;
        }
    }
    else
    {
        CBackground* pBack = Background_Data(ind);
        if (pBack != NULL)
        {
            float x      = YYGetFloat(arg, 1);
            float y      = YYGetFloat(arg, 2);
            float w      = YYGetFloat(arg, 3);
            float h      = YYGetFloat(arg, 4);
            uint32 color = (uint32)YYGetInt32(arg, 5);
            float alpha  = YYGetFloat(arg, 6);
            pBack->DrawStretched(x, y, w, h, color, alpha);
            return;
        }
    }
    Error_Show_Action("Trying to draw non-existing background.", false);
}

void F_DrawBackgroundTiled(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr != NULL)
        {
            float x     = YYGetFloat(arg, 1);
            float y     = YYGetFloat(arg, 2);
            float wr    = (float)Run_Room->r_width;
            float hr    = (float)Run_Room->r_height;
            float alpha = GR_Draw_Get_Alpha();
            pSpr->DrawTiled(0, x, y, 1.0f, 1.0f, true, true, 0.0f, 0.0f, wr, hr, 0x00FFFFFFu, alpha);
            return;
        }
    }
    else
    {
        CBackground* pBack = Background_Data(ind);
        if (pBack != NULL)
        {
            float x     = YYGetFloat(arg, 1);
            float y     = YYGetFloat(arg, 2);
            float wr    = (float)Run_Room->r_width;
            float hr    = (float)Run_Room->r_height;
            float alpha = GR_Draw_Get_Alpha();
            pBack->DrawTiled(x, y, 1.0f, 1.0f, true, true, 0.0f, 0.0f, wr, hr, 0x00FFFFFFu, alpha);
            return;
        }
    }
    Error_Show_Action("Trying to draw non-existing background.", false);
}

void F_DrawBackgroundTiledExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(ind);
        if (pSpr != NULL)
        {
            float x      = YYGetFloat(arg, 1);
            float y      = YYGetFloat(arg, 2);
            float xscale = YYGetFloat(arg, 3);
            float yscale = YYGetFloat(arg, 4);
            float wr     = (float)Run_Room->r_width;
            float hr     = (float)Run_Room->r_height;
            TColor color = (TColor)YYGetInt32(arg, 5);
            float alpha  = YYGetFloat(arg, 6);
            pSpr->DrawTiled(0, x, y, xscale, yscale, true, true, 0.0f, 0.0f, wr, hr, color, alpha);
            return;
        }
    }
    else
    {
        CBackground* pBack = Background_Data(ind);
        if (pBack != NULL)
        {
            float x      = YYGetFloat(arg, 1);
            float y      = YYGetFloat(arg, 2);
            float xscale = YYGetFloat(arg, 3);
            float yscale = YYGetFloat(arg, 4);
            float wr     = (float)Run_Room->r_width;
            float hr     = (float)Run_Room->r_height;
            uint32 color = (uint32)YYGetInt32(arg, 5);
            float alpha  = YYGetFloat(arg, 6);
            pBack->DrawTiled(x, y, xscale, yscale, true, true, 0.0f, 0.0f, wr, hr, color, alpha);
            return;
        }
    }
    Error_Show_Action("Trying to draw non-existing background.", false);
}

// ============================================================================
// Room tile query, mutation, and layer functions
// ============================================================================

void F_TileGetX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].x;
    }
}

void F_TileGetY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].y;
    }
}

void F_TileGetLeft(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].xo;
    }
}

void F_TileGetTop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].yo;
    }
}

void F_TileGetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].w;
    }
}

void F_TileGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].h;
    }
}

void F_TileGetDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].depth;
    }
}

void F_TileGetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].visible;
    }
}

void F_TileGetXscale(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].xscale;
    }
}

void F_TileGetYscale(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].yscale;
    }
}

void F_TileGetBlend(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].blend;
    }
}

void F_TileGetAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].alpha;
    }
}

void F_TileGetBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Result.val = 0.0;
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Result.val = (double)Run_Room->r_tile.Array[tile].index;
    }
}

void F_TileSetPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        RTile* pTile = Run_Room->GetTile(tile);
        pTile->x = YYGetFloat(arg, 1);
        pTile->y = YYGetFloat(arg, 2);
        Run_Room->SetTile(tile, pTile);
    }
}

void F_TileSetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        RTile* pTile = Run_Room->GetTile(tile);
        pTile->visible = YYGetBool(arg, 1);
        Run_Room->SetTile(tile, pTile);
    }
}

void F_TileSetBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        RTile* pTile = Run_Room->GetTile(tile);
        pTile->index = YYGetInt32(arg, 1);
        Run_Room->SetTile(tile, pTile);
    }
}

void F_TileSetRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        RTile* pTile = Run_Room->GetTile(tile);
        pTile->xo = YYGetInt32(arg, 1);
        pTile->yo = YYGetInt32(arg, 2);
        pTile->w  = YYGetInt32(arg, 3);
        pTile->h  = YYGetInt32(arg, 4);
        Run_Room->SetTile(tile, pTile);
    }
}

void F_TileSetDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        RTile* pTile = Run_Room->GetTile(tile);
        pTile->depth = YYGetFloat(arg, 1);
        Run_Room->SetTile(tile, pTile);
    }
}

void F_TileSetScale(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        RTile* pTile = Run_Room->GetTile(tile);
        pTile->xscale = YYGetFloat(arg, 1);
        pTile->yscale = YYGetFloat(arg, 2);
        Run_Room->SetTile(tile, pTile);
    }
}

void F_TileSetBlend(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        RTile* pTile = Run_Room->GetTile(tile);
        pTile->blend = YYGetInt32(arg, 1);
        Run_Room->SetTile(tile, pTile);
    }
}

void F_TileSetAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        RTile* pTile = Run_Room->GetTile(tile);
        pTile->alpha = YYGetFloat(arg, 1);
        Run_Room->SetTile(tile, pTile);
    }
}

void F_TileAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int back    = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    if (Background_Exists(back))
    {
        RTile tile;
        tile.index   = back;
        tile.xo      = YYGetInt32(arg, 1);
        tile.yo      = YYGetInt32(arg, 2);
        tile.w       = YYGetInt32(arg, 3);
        tile.h       = YYGetInt32(arg, 4);
        tile.x       = YYGetFloat(arg, 5);
        tile.y       = YYGetFloat(arg, 6);
        tile.depth   = YYGetFloat(arg, 7);
        tile.xscale  = 1.0f;
        tile.yscale  = 1.0f;
        tile.blend   = 0x00FFFFFF;
        tile.alpha   = 1.0f;
        tile.visible = true;
        int idx = Run_Room->AddTile(&tile);
        if (idx >= 0)
        {
            Result.val = (double)Run_Room->r_tile.Array[idx].id;
        }
    }
    else
    {
        Error_Show_Action("Background does not exist.", false);
    }
}

void F_TileDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile = Run_Room->FindTile(YYGetInt32(arg, 0));
    if (tile < 0)
    {
        Error_Show_Action("Tile does not exist.", false);
    }
    else
    {
        Run_Room->DeleteTile(tile);
    }
}

void F_TileExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int tile    = Run_Room->FindTile(YYGetInt32(arg, 0));
    Result.kind = VALUE_REAL;
    Result.val  = (double)(tile >= 0);
}

void F_TileLayerHide(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Run_Room->HideTilesDepth(YYGetFloat(arg, 0));
}

void F_TileLayerShow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Run_Room->ShowTilesDepth(YYGetFloat(arg, 0));
}

void F_TileLayerDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Run_Room->DeleteTilesDepth(YYGetFloat(arg, 0));
}

void F_TileLayerShift(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float depth = YYGetFloat(arg, 0);
    float x     = YYGetFloat(arg, 1);
    float y     = YYGetFloat(arg, 2);
    Run_Room->ShiftTilesDepth(depth, x, y);
}

void F_TileLayerFind(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    float depth = YYGetFloat(arg, 0);
    float x     = YYGetFloat(arg, 1);
    float y     = YYGetFloat(arg, 2);
    int idx     = Run_Room->FindTileAtDepth(depth, x, y);
    if (idx >= 0)
    {
        Result.val = (double)Run_Room->r_tile.Array[idx].id;
    }
}

void F_TileLayerDeleteAt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float depth = YYGetFloat(arg, 0);
    float x     = YYGetFloat(arg, 1);
    float y     = YYGetFloat(arg, 2);
    Run_Room->DeleteTilesAtDepth(depth, x, y);
}

void F_TileLayerDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    float oldDepth = YYGetFloat(arg, 0);
    float newDepth = YYGetFloat(arg, 1);
    Run_Room->ChangeTilesDepth(oldDepth, newDepth);
}

void F_TileCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Run_Room->r_tnumb;
}

void F_TileGetID(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    RTile* pTile = Run_Room->GetTile(YYGetInt32(arg, 0));
    if (pTile != NULL)
    {
        Result.val = (double)pTile->id;
    }
    else
    {
        Result.val = -1.0;
    }
}

void F_TileGetIDs(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;
    int numTiles = Run_Room->r_tnumb;
    if (numTiles != 0)
    {
        if (argc != 0)
        {
            Error_Show_Action("Incorrect argument count", false);
        }
        else
        {
            CreateArray(&Result, 1, 0.0);
            DynamicArrayOfRValue* pDyn = Result.pRefArray->pArray;
            if (numTiles >= pDyn->length)
            {
                void* pMem = pDyn->arr;
                MemoryManager::SetLength(&pMem, (size_t)numTiles * sizeof(RValue), __FILE__, __LINE__);
                pDyn = Result.pRefArray->pArray;
                pDyn->arr    = (RValue*)pMem;
                pDyn->length = numTiles;
            }
            for (int i = 0; i < numTiles; ++i)
            {
                RTile* pTile = Run_Room->GetTile(i);
                pDyn->arr[i].kind = VALUE_REAL;
                pDyn->arr[i].val  = (double)pTile->id;
            }
        }
    }
}

void F_TileGetIDsAtDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int numTiles = Run_Room->r_tnumb;
    if (numTiles != 0)
    {
        float targetDepth = YYGetFloat(arg, 0);
        int matchCount = 0;
        for (int i = 0; i < numTiles; ++i)
        {
            if (Run_Room->r_tile.Array[i].depth == targetDepth)
            {
                ++matchCount;
            }
        }

        CreateArray(&Result, 1, 0.0);
        DynamicArrayOfRValue* pDyn = Result.pRefArray->pArray;
        if (matchCount >= pDyn->length)
        {
            void* pMem = pDyn->arr;
            MemoryManager::SetLength(&pMem, (size_t)matchCount * sizeof(RValue), __FILE__, __LINE__);
            pDyn = Result.pRefArray->pArray;
            pDyn->arr    = (RValue*)pMem;
            pDyn->length = matchCount;
        }

        int outIdx = 0;
        for (int i = 0; i < numTiles; ++i)
        {
            RTile* pTile = Run_Room->GetTile(i);
            if (pTile->depth == targetDepth)
            {
                pDyn->arr[outIdx].kind = VALUE_REAL;
                pDyn->arr[outIdx].val  = (double)pTile->id;
                ++outIdx;
            }
        }
    }
}

// ============================================================================
// Surface creation, render-target, drawing, capture, and copy functions
// ============================================================================

void F_SurfaceCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int w = YYGetInt32(arg, 0);
    int h = YYGetInt32(arg, 1);
    if (w == 0 || h == 0)
    {
        YYError("Can't create a surface with either a width or height of 0");
    }
    Result.val = (double)GR_Surface_Create(w, h, -1);
    if (g_isZeus && (g_DebugBuild == 0))
    {
        Debug_AddTag(eTagGraphicsEvent, "Create %ix%i surface (id %i)", w, h, Result.val);
    }
}

void F_SurfaceCreateSpecial(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int w = YYGetInt32(arg, 0);
    int h = YYGetInt32(arg, 1);
    if (w == 0 || h == 0)
    {
        YYError("Can't create a surface with either a width or height of 0");
    }
    int channels = YYGetInt32(arg, 2);
    Result.val   = (double)GR_Surface_Create_Special(w, h, -1, channels);
    if (g_isZeus && (g_DebugBuild == 0))
    {
        Debug_AddTag(eTagGraphicsEvent, "Create %ix%i surface (id %i)", w, h, Result.val);
    }
}

void F_SurfaceCreateEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Error_Show_Action("surface_create_ext() not supported", false);
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

void F_SurfaceResize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    int w  = YYGetInt32(arg, 1);
    int h  = YYGetInt32(arg, 2);
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192)
    {
        Error_Show_Action("Invalid surface dimensions", false);
        return;
    }

    if (id == g_ApplicationSurface)
    {
        g_NewApplicationSize   = true;
        g_NewApplicationWidth  = w;
        g_NewApplicationHeight = h;
        Result.val             = 1.0;
    }
    else if (GR_Surface_Exists(id))
    {
        if (GR_Surface_Resize(id, w, h))
        {
            Result.val = 1.0;
            if (g_isZeus && (g_DebugBuild == 0))
            {
                Debug_AddTag(eTagGraphicsEvent, "Resize surface to %ix%i (id %i)", w, h, id);
            }
        }
    }
    else
    {
        Error_Show_Action("Surface does not exist", false);
    }
}

void F_SurfaceExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Surface_Exists(YYGetInt32(arg, 0));
}

void F_SurfaceFree(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    GR_Surface_Free(YYGetInt32(arg, 0), false);
    if (g_isZeus && (g_DebugBuild == 0))
    {
        Debug_AddTag(eTagGraphicsEvent, "Free surface (id %i)", id);
    }
}

void F_SurfaceGetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Surface_Get_Width(YYGetInt32(arg, 0));
}

void F_SurfaceGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_Surface_Get_Height(YYGetInt32(arg, 0));
}

void F_SurfaceGetTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_PTR;
    Result.ptr  = (void*)GR_Surface_Get_Texture(YYGetInt32(arg, 0));
}

void F_SurfaceSetTarget(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int id      = YYGetInt32(arg, 0);
    Result.val  = (double)YYGML_surface_set_target_ext(0, id);
}

bool YYGML_surface_set_target(int _surfaceid)
{
    return YYGML_surface_set_target_ext(0, _surfaceid);
}

void F_SurfaceSetTargetExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int stage   = YYGetInt32(arg, 0);
    int id      = YYGetInt32(arg, 1);
    Result.val  = (double)YYGML_surface_set_target_ext(stage, id);
}

void F_SurfaceResetTarget(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = YYGML_surface_reset_target() ? 1.0 : 0.0;
}

void F_SurfaceDepthDisable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    g_createsurfacedepthbuffers = !YYGetBool(arg, 0);
}

void F_SurfaceGetDepthDisable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = !g_createsurfacedepthbuffers ? 1.0 : 0.0;
}

void F_DrawSurface(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(id))
    {
        float x = YYGetFloat(arg, 1);
        float y = YYGetFloat(arg, 2);
        GR_Surface_DrawSimple(id, x, y);
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_DrawSurfaceExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(id))
    {
        float x      = YYGetFloat(arg, 1);
        float y      = YYGetFloat(arg, 2);
        float xscale = YYGetFloat(arg, 3);
        float yscale = YYGetFloat(arg, 4);
        float angle  = YYGetFloat(arg, 5);
        TColor color = (TColor)YYGetInt32(arg, 6);
        float alpha  = YYGetFloat(arg, 7);
        GR_Surface_Draw(id, x, y, xscale, yscale, angle, color, alpha);
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_DrawSurfacePart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id      = YYGetInt32(arg, 0);
    float xo    = YYGetFloat(arg, 1);
    float yo    = YYGetFloat(arg, 2);
    float w     = YYGetFloat(arg, 3);
    float h     = YYGetFloat(arg, 4);
    float x     = YYGetFloat(arg, 5);
    float y     = YYGetFloat(arg, 6);
    float alpha = GR_Draw_Get_Alpha();
    if (!YYGML_draw_surface_part_ext(id, xo, yo, w, h, x, y, 1.0f, 1.0f, 0x00FFFFFF, alpha))
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_DrawSurfacePartExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id       = YYGetInt32(arg, 0);
    float xo     = YYGetFloat(arg, 1);
    float yo     = YYGetFloat(arg, 2);
    float w      = YYGetFloat(arg, 3);
    float h      = YYGetFloat(arg, 4);
    float x      = YYGetFloat(arg, 5);
    float y      = YYGetFloat(arg, 6);
    float xscale = YYGetFloat(arg, 7);
    float yscale = YYGetFloat(arg, 8);
    int color    = YYGetInt32(arg, 9);
    float alpha  = YYGetFloat(arg, 10);
    if (!YYGML_draw_surface_part_ext(id, xo, yo, w, h, x, y, xscale, yscale, color, alpha))
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_DrawSurfaceGeneral(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(id))
    {
        float xo     = YYGetFloat(arg, 1);
        float yo     = YYGetFloat(arg, 2);
        float w      = YYGetFloat(arg, 3);
        float h      = YYGetFloat(arg, 4);
        float x      = YYGetFloat(arg, 5);
        float y      = YYGetFloat(arg, 6);
        float xscale = YYGetFloat(arg, 7);
        float yscale = YYGetFloat(arg, 8);
        float angle  = YYGetFloat(arg, 9);
        TColor c1    = (TColor)YYGetInt32(arg, 10);
        TColor c2    = (TColor)YYGetInt32(arg, 11);
        TColor c3    = (TColor)YYGetInt32(arg, 12);
        TColor c4    = (TColor)YYGetInt32(arg, 13);
        float alpha  = YYGetFloat(arg, 14);
        GR_Surface_DrawGeneral(id, xo, yo, w, h, x, y, xscale, yscale, angle, c1, c2, c3, c4, alpha);
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_DrawSurfaceStretched(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(id))
    {
        float x     = YYGetFloat(arg, 1);
        float y     = YYGetFloat(arg, 2);
        float w     = YYGetFloat(arg, 3);
        float h     = YYGetFloat(arg, 4);
        float alpha = GR_Draw_Get_Alpha();
        GR_Surface_DrawStretched(id, x, y, w, h, 0x00FFFFFFu, alpha);
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_DrawSurfaceStretchedExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(id))
    {
        float x      = YYGetFloat(arg, 1);
        float y      = YYGetFloat(arg, 2);
        float w      = YYGetFloat(arg, 3);
        float h      = YYGetFloat(arg, 4);
        TColor color = (TColor)YYGetInt32(arg, 5);
        float alpha  = YYGetFloat(arg, 6);
        GR_Surface_DrawStretched(id, x, y, w, h, color, alpha);
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_DrawSurfaceTiled(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(id))
    {
        float x     = YYGetFloat(arg, 1);
        float y     = YYGetFloat(arg, 2);
        float wr    = (float)Run_Room->r_width;
        float hr    = (float)Run_Room->r_height;
        float alpha = GR_Draw_Get_Alpha();
        GR_Surface_DrawTiled(id, x, y, 1.0f, 1.0f, true, true, 0.0f, 0.0f, wr, hr, 0x00FFFFFFu, alpha);
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_DrawSurfaceTiledExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(id))
    {
        float x      = YYGetFloat(arg, 1);
        float y      = YYGetFloat(arg, 2);
        float xscale = YYGetFloat(arg, 3);
        float yscale = YYGetFloat(arg, 4);
        float wr     = (float)Run_Room->r_width;
        float hr     = (float)Run_Room->r_height;
        TColor color = (TColor)YYGetInt32(arg, 5);
        float alpha  = YYGetFloat(arg, 6);
        GR_Surface_DrawTiled(id, x, y, xscale, yscale, true, true, 0.0f, 0.0f, wr, hr, color, alpha);
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_SurfaceSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id            = YYGetInt32(arg, 0);
    const char* fname = YYGetString(arg, 1);
    if (GR_Surface_Exists(id))
    {
        int w       = GR_Surface_Get_Width(id);
        int h       = GR_Surface_Get_Height(id);
        void* pSurf = GR_Texture_Get_Surface((int)GR_Surface_Get_Texture(id));
        unsigned char* pBuf = Graphics::Surface_GrabRect(pSurf, 0, 0, w, h);
        if (pBuf != NULL)
        {
            WritePNG32((char*)fname, pBuf, w, h);
            MemoryManager::Free(pBuf);
        }
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_SurfaceSavePart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id            = YYGetInt32(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int x             = YYGetInt32(arg, 2);
    int y             = YYGetInt32(arg, 3);
    int w             = YYGetInt32(arg, 4);
    int h             = YYGetInt32(arg, 5);
    if (GR_Surface_Exists(id))
    {
        void* pSurf = GR_Texture_Get_Surface((int)GR_Surface_Get_Texture(id));
        unsigned char* pBuf = Graphics::Surface_GrabRect(pSurf, x, y, w, h);
        if (pBuf != NULL)
        {
            WritePNG32((char*)fname, pBuf, w, h);
            MemoryManager::Free(pBuf);
        }
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_SurfaceGetPixelExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int id = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(id))
    {
        Result.kind = VALUE_REAL;
        Result.val  = 0.0;
        if (GR_Surface_Exists(id))
        {
            void* pSurf = GR_Texture_Get_Surface((int)GR_Surface_Get_Texture(id));
            int x       = YYGetInt32(arg, 1);
            int y       = YYGetInt32(arg, 2);
            unsigned char* pBuf = Graphics::Surface_GrabRect(pSurf, x, y, 1, 1);
            if (pBuf != NULL)
            {
                Result.val = (double)(*(uint32*)pBuf);
                MemoryManager::Free(pBuf);
            }
        }
    }
    else
    {
        Error_Show_Action("Trying to use non-existing surface.", false);
    }
}

void F_SurfaceGetPixel(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    F_SurfaceGetPixelExt(Result, selfinst, otherinst, argc, arg);
    Result.val  = (double)((unsigned int)Result.val & 0x00FFFFFFu);
    Result.kind = VALUE_REAL;
}

void F_SurfaceCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int dest = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(dest))
    {
        int src = YYGetInt32(arg, 3);
        if (GR_Surface_Exists(src))
        {
            YYGML_surface_set_target_ext(0, dest);
            g_States.SaveStates();
            // Original GMS 1.4.9999 quirk verified in ELF (0x0072bd96):
            // passes YYGetInt32(arg, 0) as the value for AlphaBlendEnable.
            g_States.SetRenderState(eRenderState_AlphaBlendEnable, (uint32)YYGetInt32(arg, 0));
            g_States.SetRenderState(eRenderState_ZEnable, 0);
            void* pSrc  = GR_Texture_Get_Surface((int)GR_Surface_Get_Texture(src));
            void* pDest = GR_Texture_Get_Surface((int)GR_Surface_Get_Texture(dest));
            int dx      = YYGetInt32(arg, 1);
            int dy      = YYGetInt32(arg, 2);
            int w       = GR_Surface_Get_Width(src);
            int h       = GR_Surface_Get_Height(src);
            Graphics::SurfaceCopy(pDest, dx, dy, pSrc, 0, 0, w, h);
            g_States.RestoreStates();
            YYGML_surface_reset_target();
            return;
        }
    }
    Error_Show_Action("Trying to use non-existing surface.", false);
}

void F_SurfaceCopyPart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int dest = YYGetInt32(arg, 0);
    if (GR_Surface_Exists(dest))
    {
        int src = YYGetInt32(arg, 3);
        if (GR_Surface_Exists(src))
        {
            YYGML_surface_set_target_ext(0, dest);
            g_States.SaveStates();
            // Original GMS 1.4.9999 quirk verified in ELF (0x0072bf16):
            // passes YYGetInt32(arg, 0) as the value for AlphaBlendEnable.
            g_States.SetRenderState(eRenderState_AlphaBlendEnable, (uint32)YYGetInt32(arg, 0));
            g_States.SetRenderState(eRenderState_ZEnable, 0);
            void* pSrc  = GR_Texture_Get_Surface((int)GR_Surface_Get_Texture(src));
            void* pDest = GR_Texture_Get_Surface((int)GR_Surface_Get_Texture(dest));
            int dx      = YYGetInt32(arg, 1);
            int dy      = YYGetInt32(arg, 2);
            int sx      = YYGetInt32(arg, 4);
            int sy      = YYGetInt32(arg, 5);
            int w       = YYGetInt32(arg, 6);
            int h       = YYGetInt32(arg, 7);
            Graphics::SurfaceCopy(pDest, dx, dy, pSrc, sx, sy, w, h);
            g_States.RestoreStates();
            YYGML_surface_reset_target();
            return;
        }
    }
    Error_Show_Action("Trying to use non-existing surface.", false);
}

// ============================================================================
// Shader corner ID & Spine skeletal animation functions
// ============================================================================

void F_DrawEnableCornerID(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    g_MarkVerts = YYGetBool(arg, 0);
}

void F_SkeletonSetAnimation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    double ret = 0.0;
    if (pSkel != NULL)
    {
        pSkel->SelectAnimation(YYGetString(arg, 0));
        selfinst->i_imageindex = 0.0f;
        ret = 1.0;
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SkeletonGetAnimation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        int track = (argc == 1) ? YYGetInt32(arg, 0) : 0;
        YYCreateString(&Result, pSkel->GetAnimation(track));
    }
}

void F_SkeletonGetDuration(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        Result.val = pSkel->GetDuration((char*)YYGetString(arg, 0));
    }
}

void F_SkeletonGetFrames(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        Result.val = (double)pSkel->GetFrames((char*)YYGetString(arg, 0));
    }
}

void F_SkeletonClearAnimation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        pSkel->ClearAnimation(YYGetInt32(arg, 0));
    }
}

void F_SkeletonAnimationGetFrame(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        Result.val = (double)pSkel->ImageIndex(YYGetInt32(arg, 0));
    }
}

void F_SkeletonAnimationSetFrame(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        int track   = YYGetInt32(arg, 0);
        float frame = YYGetFloat(arg, 1);
        pSkel->SetImageIndex(track, frame);
    }
}

void F_SkeletonGetMinmax(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_ARRAY;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    float minX = 0.0f;
    float minY = 0.0f;
    float maxX = 0.0f;
    float maxY = 0.0f;
    if (pSkel != NULL && pSkel->GetBoundingBox(minX, minY, maxX, maxY))
    {
        CreateArray(&Result, 4, (double)minX, (double)minY, (double)maxX, (double)maxY);
    }
    else
    {
        CreateArray(&Result, 4, 0.0, 0.0, 0.0, 0.0);
    }
}

void F_SkeletonGetNumBounds(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        Result.val = (double)pSkel->GetNumBoundingBoxAttachments();
    }
}

void F_SkeletonGetBounds(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_ARRAY;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    const char* pName = NULL;
    int numPoints = 0;
    if (pSkel != NULL && pSkel->GetBoundingBoxAttachment(YYGetInt32(arg, 0), &pName, &numPoints, NULL))
    {
        float* pPoints = (float*)alloca((size_t)(numPoints * 2) * sizeof(float));
        pSkel->GetBoundingBoxAttachment(YYGetInt32(arg, 0), &pName, &numPoints, pPoints);

        Result.kind              = VALUE_ARRAY;
        Result.pRefArray         = ARRAY_RefAlloc(&Result);
        Result.pRefArray->length = 1;
        Result.pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(sizeof(DynamicArrayOfRValue), __FILE__, __LINE__, true);
        Result.pRefArray->pArray->arr    = (RValue*)MemoryManager::Alloc((size_t)(2 * numPoints + 2) * sizeof(RValue), __FILE__, __LINE__, true);
        Result.pRefArray->pArray->length = 2 * numPoints + 2;

        RValue* pArr = Result.pRefArray->pArray->arr;
        pArr[0].kind = VALUE_REAL;
        pArr[0].val  = (double)numPoints;
        pArr[1].kind = VALUE_STRING;
        YYSetString(&pArr[1], pName);

        for (int i = 0; i < numPoints; ++i)
        {
            RValue* pOut = Result.pRefArray->pArray->arr;
            pOut[2 + 2 * i].kind     = VALUE_REAL;
            pOut[2 + 2 * i].val      = (double)pPoints[2 * i];
            pOut[2 + 2 * i + 1].kind = VALUE_REAL;
            pOut[2 + 2 * i + 1].val  = (double)pPoints[2 * i + 1];
        }
    }
    else
    {
        CreateArrayValOrString(&Result, 2, 0.0, (const char*)NULL, 0.0, "");
    }
}

void F_SkeletonAnimationMix(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    const char* from = YYGetString(arg, 0);
    const char* to   = YYGetString(arg, 1);
    float duration   = YYGetFloat(arg, 2);
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        pSkel->SetAnimationMix(from, to, duration);
        Result.val = 1.0;
    }
}

void F_SkeletonSetAnimationExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        int track        = YYGetInt32(arg, 1);
        const char* name = YYGetString(arg, 0);
        pSkel->SelectAnimationExt(name, track);
        if (track == 0)
        {
            selfinst->i_imageindex = 0.0f;
        }
        Result.val = 1.0;
    }
}

void F_SkeletonSetAttachment(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    const char* slotName     = YYGetString(arg, 0);
    if (pSkel != NULL)
    {
        if (arg[1].kind == VALUE_STRING)
        {
            pSkel->SetAttachment(slotName, YYGetString(arg, 1), false);
        }
        else
        {
            int sprIdx = YYGetInt32(arg, 1);
            if (Sprite_Exists(sprIdx))
            {
                CSprite* pSpr = Sprite_Data(sprIdx);
                if (pSkel->FindAttachment(slotName, pSpr->m_name) == NULL)
                {
                    pSkel->CreateAttachment(pSpr->m_name, pSpr, 0, (float)pSpr->i_xorig, (float)pSpr->i_yorig, 1.0f, 1.0f, 0.0f);
                }
                pSkel->SetAttachment(slotName, pSpr->m_name, false);
            }
            else
            {
                pSkel->SetAttachment(slotName, NULL, false);
            }
        }
        Result.val = 1.0;
    }
}

void F_SkeletonGetAttachment(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        YYCreateString(&Result, pSkel->GetAttachment((char*)YYGetString(arg, 0)));
    }
}

void F_SkeletonCreateAttachment(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        int sprIdx = YYGetInt32(arg, 1);
        int ind    = YYGetInt32(arg, 2);
        if (Sprite_Exists(sprIdx) && ind >= 0)
        {
            const char* name = YYGetString(arg, 0);
            CSprite* pSpr    = Sprite_Data(sprIdx);
            float xo         = YYGetFloat(arg, 3);
            float yo         = YYGetFloat(arg, 4);
            float xs         = YYGetFloat(arg, 5);
            float ys         = YYGetFloat(arg, 6);
            float angle      = YYGetFloat(arg, 7);
            pSkel->CreateAttachment(name, pSpr, ind, xo, yo, xs, ys, angle);
            Result.val = 1.0;
        }
    }
}

void F_SkeletonSetSkin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        pSkel->SelectSkin(YYGetString(arg, 0));
        Result.val = 1.0;
    }
}

void F_SkeletonGetSkin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        YYCreateString(&Result, pSkel->GetSkin());
    }
}

void F_SkeletonSetDrawCollision(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        pSkel->SetDrawCollision(YYGetBool(arg, 0));
        Result.val = 1.0;
    }
}

void F_SkeletonGetBoneData(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        const char* boneName = YYGetString(arg, 0);
        int dsMap            = YYGetInt32(arg, 1);
        Result.val = pSkel->GetBoneData(boneName, dsMap) ? 1.0 : 0.0;
    }
}

void F_SkeletonSetBoneData(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        const char* boneName = YYGetString(arg, 0);
        int dsMap            = YYGetInt32(arg, 1);
        Result.val = pSkel->SetBoneData(boneName, dsMap) ? 1.0 : 0.0;
    }
}

void F_SkeletonGetBoneState(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        const char* boneName = YYGetString(arg, 0);
        int dsMap            = YYGetInt32(arg, 1);
        Result.val = pSkel->GetBoneState(boneName, dsMap) ? 1.0 : 0.0;
    }
}

void F_SkeletonSetBoneState(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSkeletonInstance* pSkel = selfinst->SkeletonAnimation();
    if (pSkel != NULL)
    {
        const char* boneName = YYGetString(arg, 0);
        int dsMap            = YYGetInt32(arg, 1);
        Result.val = pSkel->SetBoneState(boneName, dsMap) ? 1.0 : 0.0;
    }
}

void F_SkeletonDraw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL && pSpr->m_type == SPRITETYPE_SPINE)
    {
        const char* anim = YYGetString(arg, 1);
        const char* skin = YYGetString(arg, 2);
        int frame        = YYGetInt32(arg, 3);
        float x          = YYGetFloat(arg, 4);
        float y          = YYGetFloat(arg, 5);
        float xs         = YYGetFloat(arg, 6);
        float ys         = YYGetFloat(arg, 7);
        float angle      = YYGetFloat(arg, 8);
        TColor col       = (TColor)YYGetInt32(arg, 9);
        float alpha      = YYGetFloat(arg, 10);
        pSpr->m_pSkeleton->Draw(anim, skin, frame, x, y, xs, ys, angle, col, alpha, selfinst);
    }
}

void F_SkeletonDrawTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL && pSpr->m_type == SPRITETYPE_SPINE)
    {
        const char* anim = YYGetString(arg, 1);
        const char* skin = YYGetString(arg, 2);
        float time       = YYGetFloat(arg, 3);
        float x          = YYGetFloat(arg, 4);
        float y          = YYGetFloat(arg, 5);
        float xs         = YYGetFloat(arg, 6);
        float ys         = YYGetFloat(arg, 7);
        float angle      = YYGetFloat(arg, 8);
        TColor col       = (TColor)YYGetInt32(arg, 9);
        float alpha      = YYGetFloat(arg, 10);
        pSpr->m_pSkeleton->DrawTime(anim, skin, time, x, y, xs, ys, angle, col, alpha);
    }
}

void F_SkeletonDrawInstance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    int instId = YYGetInt32(arg, 0);
    CInstance* pInst = CInstance::Find(instId);
    if (pInst == NULL)
    {
        dbg_csol.Output("skeleton_draw_instance: could not find specified instance %d\n", instId);
        return;
    }

    CSkeletonInstance* pSkel = pInst->SkeletonAnimation();
    if (pSkel == NULL)
    {
        dbg_csol.Output("skeleton_draw_instance: specified instance %d does not have skeleton data\n", instId);
        return;
    }

    CSprite* pSpr = Sprite_Data(pInst->i_spriteindex);
    if (pSpr != NULL && pSpr->m_type == SPRITETYPE_SPINE)
    {
        const char* anim = YYGetString(arg, 1);
        const char* skin = YYGetString(arg, 2);
        float frame      = YYGetFloat(arg, 3);
        float x          = YYGetFloat(arg, 4);
        float y          = YYGetFloat(arg, 5);
        float xs         = YYGetFloat(arg, 6);
        float ys         = YYGetFloat(arg, 7);
        float angle      = YYGetFloat(arg, 8);
        TColor col       = (TColor)YYGetInt32(arg, 9);
        float alpha      = YYGetFloat(arg, 10);
        pSpr->m_pSkeleton->DrawFrame(pSkel, anim, skin, frame, x, y, xs, ys, angle, col, alpha);
    }
}

void F_SkeletonDrawCollision(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL && pSpr->m_type == SPRITETYPE_SPINE)
    {
        const char* anim = YYGetString(arg, 1);
        int ind          = YYGetInt32(arg, 2);
        float x          = YYGetFloat(arg, 3);
        float y          = YYGetFloat(arg, 4);
        float xscale     = YYGetFloat(arg, 5);
        float yscale     = YYGetFloat(arg, 6);
        float angle      = YYGetFloat(arg, 7);
        TColor color     = (TColor)YYGetInt32(arg, 8);
        pSpr->m_pSkeleton->DrawCollision(anim, ind, x, y, xscale, yscale, angle, color);
    }
}

void F_SkeletonAnimationList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL && pSpr->m_type == SPRITETYPE_SPINE)
    {
        int listIdx = YYGetInt32(arg, 1);
        if (listIdx >= 0 && listIdx < listnumb && thelists.arr[listIdx] != NULL)
        {
            pSpr->m_pSkeleton->GetAnimationList(thelists.arr[listIdx]);
        }
        else
        {
            Error_Show_Action("Data structure with index does not exist.", false);
        }
    }
    else
    {
        Error_Show_Action("skeleton_animation_list: Sprite is not a Skeleton", false);
    }
}

void F_SkeletonSkinList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL && pSpr->m_type == SPRITETYPE_SPINE)
    {
        int listIdx = YYGetInt32(arg, 1);
        if (listIdx >= 0 && listIdx < listnumb && thelists.arr[listIdx] != NULL)
        {
            pSpr->m_pSkeleton->GetSkinList(thelists.arr[listIdx]);
        }
        else
        {
            Error_Show_Action("Data structure with index does not exist.", false);
        }
    }
    else
    {
        Error_Show_Action("skeleton_skin_list: Sprite is not a Skeleton", false);
    }
}

void F_SkeletonSlotData(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 0));
    if (pSpr != NULL && pSpr->m_type == SPRITETYPE_SPINE)
    {
        int listIdx = YYGetInt32(arg, 1);
        if (listIdx >= 0 && listIdx < listnumb && thelists.arr[listIdx] != NULL)
        {
            pSpr->m_pSkeleton->GetSlotData(thelists.arr[listIdx]);
        }
        else
        {
            Error_Show_Action("Data structure with index does not exist.", false);
        }
    }
    else
    {
        Error_Show_Action("skeleton_slot_map: Sprite is not a Skeleton", false);
    }
}

// ============================================================================
// Texture global scale & raw texture UV lookup functions
// ============================================================================

void F_TextureGlobalScale(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int scale = YYGetInt32(arg, 0);
    // Original GMS 1.4.9999 condition preserved verbatim from ELF (0x0072d6ca):
    // uses `&&` instead of `||`.
    if (scale <= 0 && (scale & (scale - 1)) != 0)
    {
        YYError("texture global scale needs to be a positive power of 2 integer (i.e. 1, 2, 4, 8....)");
    }
    g_TextureScale = scale;
}

void F_TextureGetUVs(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    intptr_t tex = YYGetPtrOrInt(arg, 0);
    if ((uintptr_t)tex <= (uintptr_t)tex_textures.length || tex == -1)
    {
        CreateArray(&Result, 8, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0, 1.0, 1.0);
    }
    else
    {
        YYTPageEntry* pTPE = (YYTPageEntry*)tex;
        Texture* pTex      = (Texture*)tex_textures.arr[pTPE->tp]->tex;
        float invW         = 1.0f / (float)pTex->width;
        float invH         = 1.0f / (float)pTex->height;
        double u0          = (double)((float)pTPE->x * invW);
        double v0          = (double)((float)pTPE->y * invH);
        double u1          = (double)((float)(pTPE->x + pTPE->CropWidth) * invW);
        double v1          = (double)((float)(pTPE->y + pTPE->CropHeight) * invH);
        double xoff        = (double)pTPE->XOffset;
        double yoff        = (double)pTPE->YOffset;
        double wscale      = (double)pTPE->w / (double)pTPE->ow;
        double hscale      = (double)pTPE->h / (double)pTPE->oh;
        CreateArray(&Result, 8, u0, v0, u1, v1, xoff, yoff, wscale, hscale);
    }
}

// ============================================================================
// InitGraphicFunctions() — registers all 306 built-in graphics GML functions
// Exact order, names, handlers, argument counts, and regonly flags verified
// against Linux i386 ELF (0x0072d8b0 .. 0x007303bf).
// ============================================================================

void InitGraphicFunctions()
{
    Function_Add("display_get_width", F_DisplayGetWidth, 0, false);
    Function_Add("display_get_height", F_DisplayGetHeight, 0, false);
    Function_Add("display_get_colordepth", F_DisplayGetColordepth, 0, false);
    Function_Add("display_get_frequency", F_DisplayGetFrequency, 0, false);
    Function_Add("display_get_orientation", F_DisplayGetOrientation, 0, false);
    Function_Add("display_set_size", F_DisplaySetSize, 2, true);
    Function_Add("display_set_colordepth", F_DisplaySetColordepth, 1, true);
    Function_Add("display_set_frequency", F_DisplaySetFrequency, 1, true);
    Function_Add("display_set_all", F_DisplaySetAll, 4, true);
    Function_Add("display_test_all", F_DisplayTestAll, 4, true);
    Function_Add("display_reset", F_DisplayReset, 1, true);
    Function_Add("display_mouse_get_x", F_DisplayMouseGetX, 0, false);
    Function_Add("display_mouse_get_y", F_DisplayMouseGetY, 0, false);
    Function_Add("display_mouse_set", F_DisplayMouseSet, 2, false);
    Function_Add("draw_enable_drawevent", F_DrawEnableDrawEvent, 1, false);
    Function_Add("display_get_windows_vertex_buffer_method", F_DrawGetWindowsVertexBufferMethod, 0, false);
    Function_Add("display_get_windows_alternate_sync", F_DrawGetWindowsAlternateSync, 0, false);
    Function_Add("display_set_windows_vertex_buffer_method", F_DrawSetWindowsVertexBufferMethod, 1, false);
    Function_Add("display_set_windows_alternate_sync", F_DrawSetWindowsAlternateSync, 1, false);
    Function_Add("display_set_ui_visibility", F_DisplaySetUIVisibility, 1, false);
    Function_Add("display_set_timing_method", F_DisplaySetTimingMethod, 1, false);
    Function_Add("display_get_timing_method", F_DisplayGetTimingMethod, 0, false);
    Function_Add("display_set_sleep_margin", F_DisplaySetSleepMargin, 1, false);
    Function_Add("display_get_sleep_margin", F_DisplayGetSleepMargin, 0, false);

    Function_Add("window_set_visible", F_WindowSetVisible, 1, false);
    Function_Add("window_get_visible", F_WindowGetVisible, 0, false);
    Function_Add("window_set_fullscreen", F_WindowSetFullscreen, 1, false);
    Function_Add("window_get_fullscreen", F_WindowGetFullscreen, 0, false);
    Function_Add("window_set_showborder", F_WindowSetShowborder, 1, false);
    Function_Add("window_get_showborder", F_WindowGetShowborder, 0, false);
    Function_Add("window_set_showicons", F_WindowSetShowicons, 1, false);
    Function_Add("window_get_showicons", F_WindowGetShowicons, 0, false);
    Function_Add("window_set_stayontop", F_WindowSetStayontop, 1, false);
    Function_Add("window_get_stayontop", F_WindowGetStayontop, 0, false);
    Function_Add("window_set_sizeable", F_WindowSetSizeable, 1, false);
    Function_Add("window_get_sizeable", F_WindowGetSizeable, 0, false);
    Function_Add("window_set_caption", F_WindowSetCaption, 1, false);
    Function_Add("window_get_caption", F_WindowGetCaption, 0, false);
    Function_Add("window_set_cursor", F_WindowSetCursor, 1, false);
    Function_Add("window_get_cursor", F_WindowGetCursor, 0, false);
    Function_Add("window_set_color", F_WindowSetColor, 1, false);
    Function_Add("window_set_colour", F_WindowSetColor, 1, false);
    Function_Add("window_get_color", F_WindowGetColor, 0, false);
    Function_Add("window_get_colour", F_WindowGetColor, 0, false);
    Function_Add("window_set_min_width", F_WindowSetMinWidth, 1, false);
    Function_Add("window_set_max_width", F_WindowSetMaxWidth, 1, false);
    Function_Add("window_set_min_height", F_WindowSetMinHeight, 1, false);
    Function_Add("window_set_max_height", F_WindowSetMaxHeight, 1, false);
    Function_Add("window_set_position", F_WindowSetPosition, 2, false);
    Function_Add("window_set_size", F_WindowSetSize, 2, false);
    Function_Add("window_set_rectangle", F_WindowSetRectangle, 4, false);
    Function_Add("window_center", F_WindowCenter, 0, false);
    Function_Add("window_default", F_WindowDefault, 0, false);
    Function_Add("window_get_x", F_WindowGetX, 0, false);
    Function_Add("window_get_y", F_WindowGetY, 0, false);
    Function_Add("window_get_width", F_WindowGetWidth, 0, false);
    Function_Add("window_get_height", F_WindowGetHeight, 0, false);
    Function_Add("window_get_visible_rects", F_DisplayGetVisibleRects, 4, false);
    Function_Add("window_mouse_get_x", F_WindowMouseGetX, 0, false);
    Function_Add("window_mouse_get_y", F_WindowMouseGetY, 0, false);
    Function_Add("window_mouse_set", F_WindowMouseSet, 2, false);
    Function_Add("window_view_mouse_get_x", F_WindowViewMouseGetX, 1, false);
    Function_Add("window_view_mouse_get_y", F_WindowViewMouseGetY, 1, false);
    Function_Add("window_view_mouse_set", F_WindowViewMouseSet, 3, false);
    Function_Add("window_views_mouse_get_x", F_WindowViewsMouseGetX, 0, false);
    Function_Add("window_views_mouse_get_y", F_WindowViewsMouseGetY, 0, false);
    Function_Add("window_views_mouse_set", F_WindowViewsMouseSet, 2, false);

    Function_Add("screen_save", F_ScreenSave, 1, false);
    Function_Add("screen_save_part", F_ScreenSavePart, 5, false);
    Function_Add("draw_getpixel", F_DrawGetPixel, 2, false);
    Function_Add("draw_getpixel_ext", F_DrawGetPixelExt, 2, false);

    Function_Add("draw_set_color", F_DrawSetColor, 1, false);
    Function_Add("draw_set_colour", F_DrawSetColor, 1, false);
    Function_Add("draw_set_alpha", F_DrawSetAlpha, 1, false);
    Function_Add("draw_get_color", F_DrawGetColor, 0, false);
    Function_Add("draw_get_colour", F_DrawGetColor, 0, false);
    Function_Add("draw_get_alpha", F_DrawGetAlpha, 0, false);
    Function_Add("make_color", F_MakeColorRGB, 3, false);
    Function_Add("make_colour", F_MakeColorRGB, 3, false);
    Function_Add("make_color_rgb", F_MakeColorRGB, 3, false);
    Function_Add("make_colour_rgb", F_MakeColorRGB, 3, false);
    Function_Add("make_color_hsv", F_MakeColorHSV, 3, false);
    Function_Add("make_colour_hsv", F_MakeColorHSV, 3, false);
    Function_Add("color_get_red", F_ColorGetRed, 1, false);
    Function_Add("colour_get_red", F_ColorGetRed, 1, false);
    Function_Add("color_get_green", F_ColorGetGreen, 1, false);
    Function_Add("colour_get_green", F_ColorGetGreen, 1, false);
    Function_Add("color_get_blue", F_ColorGetBlue, 1, false);
    Function_Add("colour_get_blue", F_ColorGetBlue, 1, false);
    Function_Add("color_get_hue", F_ColorGetHue, 1, false);
    Function_Add("colour_get_hue", F_ColorGetHue, 1, false);
    Function_Add("color_get_saturation", F_ColorGetSaturation, 1, false);
    Function_Add("colour_get_saturation", F_ColorGetSaturation, 1, false);
    Function_Add("color_get_value", F_ColorGetValue, 1, false);
    Function_Add("colour_get_value", F_ColorGetValue, 1, false);
    Function_Add("merge_color", F_MergeColor, 3, false);
    Function_Add("merge_colour", F_MergeColor, 3, false);

    Function_Add("draw_set_blend_mode", F_DrawSetBlendMode, 1, true);
    Function_Add("draw_set_blend_mode_ext", F_DrawSetBlendModeExt, 2, true);
    Function_Add("draw_set_color_write_enable", F_DrawSetColorWriteEnable, 4, true);
    Function_Add("draw_set_colour_write_enable", F_DrawSetColorWriteEnable, 4, true);
    Function_Add("draw_set_alpha_test", F_DrawSetAlphaTest, 1, false);
    Function_Add("draw_set_alpha_test_ref_value", F_DrawSetAlphaTestRefValue, 1, false);
    Function_Add("draw_get_alpha_test", F_DrawGetAlphaTest, 0, false);
    Function_Add("draw_get_alpha_test_ref_value", F_DrawGetAlphaTestRefValue, 0, false);
    Function_Add("draw_clear", F_DrawClear, 1, false);
    Function_Add("draw_clear_alpha", F_DrawClearAlpha, 2, false);

    Function_Add("draw_point", F_DrawPoint, 2, false);
    Function_Add("draw_line", F_DrawLine, 4, false);
    Function_Add("draw_line_width", F_DrawLineWidth, 5, false);
    Function_Add("draw_rectangle", F_DrawRectangle, 5, false);
    Function_Add("draw_roundrect", F_DrawRoundRect, 5, false);
    Function_Add("draw_roundrect_ext", F_DrawRoundRect_EXT, 5, false);
    Function_Add("draw_triangle", F_DrawTriangle, 7, false);
    Function_Add("draw_circle", F_DrawCircle, 4, false);
    Function_Add("draw_ellipse", F_DrawEllipse, 5, false);
    Function_Add("draw_arrow", F_DrawArrow, 5, false);
    Function_Add("draw_button", F_DrawButton, 5, false);
    Function_Add("draw_healthbar", F_DrawHealthbar, 11, false);
    Function_Add("draw_path", F_DrawPath, 4, false);

    Function_Add("draw_point_color", F_DrawPointExt, 3, true);
    Function_Add("draw_point_colour", F_DrawPointExt, 3, true);
    Function_Add("draw_line_color", F_DrawLineExt, 6, true);
    Function_Add("draw_line_colour", F_DrawLineExt, 6, true);
    Function_Add("draw_line_width_color", F_DrawLineWidthExt, 7, true);
    Function_Add("draw_line_width_colour", F_DrawLineWidthExt, 7, true);
    Function_Add("draw_rectangle_color", F_DrawRectangleExt, 9, true);
    Function_Add("draw_rectangle_colour", F_DrawRectangleExt, 9, true);
    Function_Add("draw_roundrect_color", F_DrawRoundRectColour, 7, true);
    Function_Add("draw_roundrect_colour", F_DrawRoundRectColour, 7, true);
    Function_Add("draw_roundrect_color_ext", F_DrawRoundRectColour_EXT, 7, true);
    Function_Add("draw_roundrect_colour_ext", F_DrawRoundRectColour_EXT, 7, true);
    Function_Add("draw_triangle_color", F_DrawTriangleExt, 10, true);
    Function_Add("draw_triangle_colour", F_DrawTriangleExt, 10, true);
    Function_Add("draw_circle_color", F_DrawCircleExt, 6, true);
    Function_Add("draw_circle_colour", F_DrawCircleExt, 6, true);
    Function_Add("draw_ellipse_color", F_DrawEllipseExt, 7, true);
    Function_Add("draw_ellipse_colour", F_DrawEllipseExt, 7, true);
    Function_Add("draw_set_circle_precision", F_DrawSetCirclePrecision, 1, true);

    Function_Add("draw_primitive_begin", F_DrawPrimitiveBegin, 1, true);
    Function_Add("draw_primitive_begin_texture", F_DrawPrimitiveBeginTexture, 2, true);
    Function_Add("draw_primitive_end", F_DrawPrimitiveEnd, 0, true);
    Function_Add("draw_vertex", F_DrawVertex, 2, true);
    Function_Add("draw_vertex_color", F_DrawVertexColor, 4, true);
    Function_Add("draw_vertex_colour", F_DrawVertexColor, 4, true);
    Function_Add("draw_vertex_texture", F_DrawVertexTexture, 4, true);
    Function_Add("draw_vertex_texture_color", F_DrawVertexTextureColor, 6, true);
    Function_Add("draw_vertex_texture_colour", F_DrawVertexTextureColor, 6, true);

    Function_Add("sprite_get_uvs", F_SpriteGetBaseUV, 2, true);
    Function_Add("background_get_uvs", F_BackgroundGetBaseUV, 2, true);
    Function_Add("font_get_uvs", F_FontGetBaseUV, 2, true);
    Function_Add("sprite_get_texture", F_SpriteGetTexture, 2, true);
    Function_Add("background_get_texture", F_BackgroundGetTexture, 1, true);
    Function_Add("font_get_texture", F_FontGetTexture, 1, true);
    Function_Add("texture_exists", F_TextureExists, 1, true);
    Function_Add("texture_set_interpolation", F_TextureSetInterpolation, 1, true);
    Function_Add("texture_set_interpolation_ext", F_TextureSetInterpolationExt, 2, true);
    Function_Add("texture_set_blending", F_TextureSetBlending, 1, true);
    Function_Add("texture_set_repeat", F_TextureSetRepeat, 1, true);
    Function_Add("texture_set_repeat_ext", F_TextureSetRepeatExt, 2, true);
    Function_Add("texture_get_width", F_TextureGetWidth, 1, true);
    Function_Add("texture_get_height", F_TextureGetHeight, 1, true);
    Function_Add("texture_preload", F_TexturePreload, 1, true);
    Function_Add("texture_set_priority", F_TextureSetPriority, 2, true);
    Function_Add("texture_global_scale", F_TextureGlobalScale, 1, true);
    Function_Add("texture_get_uvs", F_TextureGetUVs, 1, true);

    Function_Add("draw_set_font", F_DrawSetFont, 1, false);
    Function_Add("draw_set_halign", F_DrawSetHAlign, 1, false);
    Function_Add("draw_set_valign", F_DrawSetVAlign, 1, false);
    Function_Add("string_width", F_StringWidth, 1, false);
    Function_Add("string_height", F_StringHeight, 1, false);
    Function_Add("string_width_ext", F_StringWidthExt, 3, false);
    Function_Add("string_height_ext", F_StringHeightExt, 3, false);
    Function_Add("draw_text", F_DrawText, 3, false);
    Function_Add("draw_text_ext", F_DrawTextExt, 5, false);
    Function_Add("draw_text_transformed", F_DrawTextTransformed, 6, true);
    Function_Add("draw_text_ext_transformed", F_DrawTextExtTransformed, 8, true);
    Function_Add("draw_text_color", F_DrawTextColor, 8, true);
    Function_Add("draw_text_colour", F_DrawTextColor, 8, true);
    Function_Add("draw_text_transformed_color", F_DrawTextTransformedColor, 11, true);
    Function_Add("draw_text_transformed_colour", F_DrawTextTransformedColor, 11, true);
    Function_Add("draw_text_ext_color", F_DrawTextExtColor, 10, true);
    Function_Add("draw_text_ext_colour", F_DrawTextExtColor, 10, true);
    Function_Add("draw_text_ext_transformed_color", F_DrawTextExtTransformedColor, 13, true);
    Function_Add("draw_text_ext_transformed_colour", F_DrawTextExtTransformedColor, 13, true);

    Function_Add("collision_shape", F_CollisionShape, 9, true);
    Function_Add("draw_self", F_DrawSelf, 0, false);
    Function_Add("draw_sprite", F_DrawSprite, 4, false);
    Function_Add("draw_shape", F_DrawShape, 11, true);
    Function_Add("draw_shape_string", F_DrawShapeString, 10, true);
    Function_Add("draw_sprite_ext", F_DrawSpriteExt, 9, true);
    Function_Add("draw_sprite_pos", F_DrawSpritePos, 11, false);
    Function_Add("draw_sprite_stretched", F_DrawSpriteStretched, 6, false);
    Function_Add("draw_sprite_stretched_ext", F_DrawSpriteStretchedExt, 8, true);
    Function_Add("draw_sprite_part", F_DrawSpritePart, 8, false);
    Function_Add("draw_sprite_part_ext", F_DrawSpritePartExt, 12, true);
    Function_Add("draw_sprite_general", F_DrawSpriteGeneral, 16, true);
    Function_Add("draw_sprite_tiled", F_DrawSpriteTiled, 4, false);
    Function_Add("draw_sprite_tiled_ext", F_DrawSpriteTiledExt, 8, true);

    Function_Add("draw_background", F_DrawBackground, 3, false);
    Function_Add("draw_background_ext", F_DrawBackgroundExt, 8, true);
    Function_Add("draw_background_stretched", F_DrawBackgroundStretched, 5, false);
    Function_Add("draw_background_stretched_ext", F_DrawBackgroundStretchedExt, 7, true);
    Function_Add("draw_background_part", F_DrawBackgroundPart, 7, false);
    Function_Add("draw_background_part_ext", F_DrawBackgroundPartExt, 11, true);
    Function_Add("draw_background_general", F_DrawBackgroundGeneral, 15, true);
    Function_Add("draw_background_tiled", F_DrawBackgroundTiled, 3, false);
    Function_Add("draw_background_tiled_ext", F_DrawBackgroundTiledExt, 7, true);

    Function_Add("shader_enable_corner_id", F_DrawEnableCornerID, 1, true);

    Function_Add("tile_get_x", F_TileGetX, 1, false);
    Function_Add("tile_get_y", F_TileGetY, 1, false);
    Function_Add("tile_get_left", F_TileGetLeft, 1, false);
    Function_Add("tile_get_top", F_TileGetTop, 1, false);
    Function_Add("tile_get_width", F_TileGetWidth, 1, false);
    Function_Add("tile_get_height", F_TileGetHeight, 1, false);
    Function_Add("tile_get_depth", F_TileGetDepth, 1, false);
    Function_Add("tile_get_visible", F_TileGetVisible, 1, false);
    Function_Add("tile_get_xscale", F_TileGetXscale, 1, false);
    Function_Add("tile_get_yscale", F_TileGetYscale, 1, false);
    Function_Add("tile_get_blend", F_TileGetBlend, 1, false);
    Function_Add("tile_get_alpha", F_TileGetAlpha, 1, false);
    Function_Add("tile_get_background", F_TileGetBackground, 1, false);
    Function_Add("tile_set_visible", F_TileSetVisible, 2, false);
    Function_Add("tile_set_background", F_TileSetBackground, 2, false);
    Function_Add("tile_set_region", F_TileSetRegion, 5, false);
    Function_Add("tile_set_position", F_TileSetPosition, 3, false);
    Function_Add("tile_set_depth", F_TileSetDepth, 2, false);
    Function_Add("tile_set_scale", F_TileSetScale, 3, false);
    Function_Add("tile_set_blend", F_TileSetBlend, 2, true);
    Function_Add("tile_set_alpha", F_TileSetAlpha, 2, false);
    Function_Add("tile_get_count", F_TileCount, 0, false);
    Function_Add("tile_get_id", F_TileGetID, 1, false);
    Function_Add("tile_get_ids", F_TileGetIDs, 0, false);
    Function_Add("tile_get_ids_at_depth", F_TileGetIDsAtDepth, 1, false);
    Function_Add("tile_add", F_TileAdd, 8, false);
    Function_Add("tile_exists", F_TileExists, 1, false);
    Function_Add("tile_delete", F_TileDelete, 1, false);
    Function_Add("tile_layer_hide", F_TileLayerHide, 1, false);
    Function_Add("tile_layer_show", F_TileLayerShow, 1, false);
    Function_Add("tile_layer_delete", F_TileLayerDelete, 1, false);
    Function_Add("tile_layer_shift", F_TileLayerShift, 3, false);
    Function_Add("tile_layer_find", F_TileLayerFind, 3, false);
    Function_Add("tile_layer_delete_at", F_TileLayerDeleteAt, 3, false);
    Function_Add("tile_layer_depth", F_TileLayerDepth, 2, false);

    Function_Add("surface_create", F_SurfaceCreate, 2, true);
    Function_Add("surface_create_ext", F_SurfaceCreateEmpty, 3, true);
    Function_Add("surface_create_special", F_SurfaceCreateSpecial, 3, true);
    Function_Add("surface_resize", F_SurfaceResize, 3, true);
    Function_Add("surface_free", F_SurfaceFree, 1, true);
    Function_Add("surface_exists", F_SurfaceExists, 1, true);
    Function_Add("surface_get_width", F_SurfaceGetWidth, 1, true);
    Function_Add("surface_get_height", F_SurfaceGetHeight, 1, true);
    Function_Add("surface_get_texture", F_SurfaceGetTexture, 1, true);
    Function_Add("surface_set_target", F_SurfaceSetTarget, 1, true);
    Function_Add("surface_set_target_ext", F_SurfaceSetTargetExt, 2, true);
    Function_Add("surface_reset_target", F_SurfaceResetTarget, 0, true);
    Function_Add("surface_depth_disable", F_SurfaceDepthDisable, 1, true);
    Function_Add("surface_get_depth_disable", F_SurfaceGetDepthDisable, 0, true);
    Function_Add("draw_surface", F_DrawSurface, 3, true);
    Function_Add("draw_surface_ext", F_DrawSurfaceExt, 8, true);
    Function_Add("draw_surface_stretched", F_DrawSurfaceStretched, 5, true);
    Function_Add("draw_surface_stretched_ext", F_DrawSurfaceStretchedExt, 7, true);
    Function_Add("draw_surface_part", F_DrawSurfacePart, 7, true);
    Function_Add("draw_surface_part_ext", F_DrawSurfacePartExt, 11, true);
    Function_Add("draw_surface_general", F_DrawSurfaceGeneral, 15, true);
    Function_Add("draw_surface_tiled", F_DrawSurfaceTiled, 3, true);
    Function_Add("draw_surface_tiled_ext", F_DrawSurfaceTiledExt, 7, true);
    Function_Add("surface_save", F_SurfaceSave, 2, true);
    Function_Add("surface_save_part", F_SurfaceSavePart, 6, true);
    Function_Add("surface_getpixel", F_SurfaceGetPixel, 3, true);
    Function_Add("surface_getpixel_ext", F_SurfaceGetPixelExt, 3, true);
    Function_Add("surface_copy", F_SurfaceCopy, 4, true);
    Function_Add("surface_copy_part", F_SurfaceCopyPart, 8, true);

    Function_Add("skeleton_animation_set", F_SkeletonSetAnimation, 1, true);
    Function_Add("skeleton_animation_get", F_SkeletonGetAnimation, 0, true);
    Function_Add("skeleton_animation_mix", F_SkeletonAnimationMix, 3, true);
    Function_Add("skeleton_animation_set_ext", F_SkeletonSetAnimationExt, 2, true);
    Function_Add("skeleton_animation_get_ext", F_SkeletonGetAnimation, 1, true);
    Function_Add("skeleton_animation_get_duration", F_SkeletonGetDuration, 1, true);
    Function_Add("skeleton_animation_get_frames", F_SkeletonGetFrames, 1, true);
    Function_Add("skeleton_animation_clear", F_SkeletonClearAnimation, 1, true);
    Function_Add("skeleton_skin_set", F_SkeletonSetSkin, 2, true);
    Function_Add("skeleton_skin_get", F_SkeletonGetSkin, 2, true);
    Function_Add("skeleton_attachment_set", F_SkeletonSetAttachment, 2, true);
    Function_Add("skeleton_attachment_get", F_SkeletonGetAttachment, 2, true);
    Function_Add("skeleton_attachment_create", F_SkeletonCreateAttachment, 1, true);
    Function_Add("skeleton_collision_draw_set", F_SkeletonSetDrawCollision, 1, true);
    Function_Add("skeleton_bone_data_get", F_SkeletonGetBoneData, 2, true);
    Function_Add("skeleton_bone_data_set", F_SkeletonSetBoneData, 2, true);
    Function_Add("skeleton_bone_state_get", F_SkeletonGetBoneState, 2, true);
    Function_Add("skeleton_bone_state_set", F_SkeletonSetBoneState, 2, true);
    Function_Add("draw_skeleton", F_SkeletonDraw, 11, true);
    Function_Add("draw_skeleton_time", F_SkeletonDrawTime, 11, true);
    Function_Add("draw_skeleton_instance", F_SkeletonDrawInstance, 4, true);
    Function_Add("draw_skeleton_collision", F_SkeletonDrawCollision, 9, true);
    Function_Add("skeleton_animation_list", F_SkeletonAnimationList, 2, true);
    Function_Add("skeleton_skin_list", F_SkeletonSkinList, 2, true);
    Function_Add("skeleton_slot_data", F_SkeletonSlotData, 2, true);
    Function_Add("skeleton_animation_get_frame", F_SkeletonAnimationGetFrame, 1, true);
    Function_Add("skeleton_animation_set_frame", F_SkeletonAnimationSetFrame, 2, true);
    Function_Add("skeleton_get_minmax", F_SkeletonGetMinmax, 0, true);
    Function_Add("skeleton_get_num_bounds", F_SkeletonGetNumBounds, 0, true);
    Function_Add("skeleton_get_bounds", F_SkeletonGetBounds, 1, true);

    Function_Add("draw_enable_swf_aa", F_DrawEnableSWFAA, 1, true);
    Function_Add("draw_set_swf_aa_level", F_DrawSetSWFAAlevel, 1, true);
    Function_Add("draw_get_swf_aa_level", F_DrawGetSWFAAlevel, 0, true);
}
