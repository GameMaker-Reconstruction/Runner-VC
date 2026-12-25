#ifndef __GRAPHICS_TEXT_H__
#define __GRAPHICS_TEXT_H__

// ============================================================================
// Files/Graphics/Graphics_Text.h
// Text font/alignment state (namespace Graphics_Text), text wrapping & block
// splitting, text measurement, and 2D / transformed / colored text rendering.
// ============================================================================

#include "Platform/common.h"

typedef unsigned int TColor;

class CFontGM;
class TStringList;

namespace Graphics_Text
{
    extern CFontGM* deffont;
    extern CFontGM* thefont;
    extern int      fontid;
    extern int      halign;
    extern int      valign;
}

extern bool g_Switcher;

// ============================================================================
// Text rendering, alignment, and measurement API
// ============================================================================

void MakeDefaultFont();
void SetFont();
void Split_TextBlock(String _pStr, int linewidth, TStringList* sl);

void GR_Text_Set_Font(int id);
void GR_Text_Set_HAlign(int val);
void GR_Text_Set_VAlign(int val);

int  GR_Text_Width(String str, int linesep, int linewidth);
int  GR_Text_Height(String str, int linesep, int linewidth);

void GR_Text_Draw(float x, float y, String str, int linesep, int linewidth);
void GR_Text_Draw_Transformed(float x, float y, String str, int linesep, int linewidth, float xsc, float ysc, float angle);
void GR_Text_Draw_Color(float x, float y, String str, int linesep, int linewidth, TColor c1, TColor c2, TColor c3, TColor c4, float alpha);
void GR_Text_Draw_Transformed_Color(float x, float y, String str, int linesep, int linewidth, float xsc, float ysc, float angle, TColor c1, TColor c2, TColor c3, TColor c4, float alpha);

void GR_Text_ResetToDefault();
void FINALIZE_Graphics_Text();

#endif // __GRAPHICS_TEXT_H__
