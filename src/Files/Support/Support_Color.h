#ifndef __SUPPORT_COLOR_H__
#define __SUPPORT_COLOR_H__

// ============================================================================
// Files/Support/Support_Color.h
// RGB / HSV / packed TColor (0x00BBGGRR) conversion and blending helpers.
// ============================================================================

#include "Platform/common.h"
#include "Files/Base/VCL.h"

typedef unsigned int TColor;

TRGB   Color_RGB(int r, int g, int b);
THSV   Color_HSV(int h, int s, int v);
TRGB   Color_ColorToRGB(TColor& col);
TColor Color_RGBToColor(TRGB& col);
THSV   Color_ColorToHSV(TColor col);
TColor Color_HSVToColor(THSV& col);
THSV   Color_RGBtoHSV(TRGB col);
TRGB   Color_HSVToRGB(THSV& col);
TColor Color_Merge(TColor col1, TColor col2, float value);
TRGB   Color_MergeRGB(TRGB _col1, TRGB _col2, float _value);

#endif // __SUPPORT_COLOR_H__
