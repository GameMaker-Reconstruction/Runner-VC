// ============================================================================
// Files/Support/Support_Color.cpp
// RGB / HSV / packed TColor (0x00BBGGRR) conversion and linear interpolation.
// ============================================================================

#include <math.h>
#include "Files/Support/Support_Color.h"

static inline Byte ClampByteFloat(float val)
{
    int iv = (int)(val + 0.5f);
    if (iv < 0)
        return 0;
    if (iv > 255)
        return 255;
    return (Byte)iv;
}

// ============================================================================
// Color_RGB (Files/Support/Support_Color.cpp:32, 0x0066dd60)
// ============================================================================

TRGB Color_RGB(int r, int g, int b)
{
    TRGB res;
    res.r = (Byte)r;
    res.g = (Byte)g;
    res.b = (Byte)b;
    return res;
}

// ============================================================================
// Color_HSV (Files/Support/Support_Color.cpp:54, 0x0066dd80)
// ============================================================================

THSV Color_HSV(int h, int s, int v)
{
    THSV res;
    res.h = (Byte)h;
    res.s = (Byte)s;
    res.v = (Byte)v;
    return res;
}

// ============================================================================
// Color_ColorToRGB (Files/Support/Support_Color.cpp:74, 0x0066dda0)
// ============================================================================

TRGB Color_ColorToRGB(TColor& col)
{
    TRGB res;
    res.r = (Byte)(col & 0xFFu);
    res.g = (Byte)((col >> 8) & 0xFFu);
    res.b = (Byte)((col >> 16) & 0xFFu);
    return res;
}

// ============================================================================
// Color_RGBToColor (Files/Support/Support_Color.cpp:94, 0x0066ddc0)
// ============================================================================

TColor Color_RGBToColor(TRGB& col)
{
    return ((TColor)col.b << 16) | ((TColor)col.g << 8) | (TColor)col.r;
}

// ============================================================================
// Color_ColorToHSV (Files/Support/Support_Color.cpp:110, 0x0066dde0)
// ============================================================================

THSV Color_ColorToHSV(TColor col)
{
    TRGB rgb;
    rgb.r = (Byte)(col & 0xFFu);
    rgb.g = (Byte)((col >> 8) & 0xFFu);
    rgb.b = (Byte)((col >> 16) & 0xFFu);
    return Color_RGBtoHSV(rgb);
}

// ============================================================================
// Color_HSVToColor (Files/Support/Support_Color.cpp:126, 0x0066df90)
// ============================================================================

TColor Color_HSVToColor(THSV& col)
{
    TRGB rgb = Color_HSVToRGB(col);
    return Color_RGBToColor(rgb);
}

// ============================================================================
// Color_RGBtoHSV (Files/Support/Support_Color.cpp:144, 0x0066de20)
// ============================================================================

THSV Color_RGBtoHSV(TRGB col)
{
    float r = (float)col.r / 255.0f;
    float g = (float)col.g / 255.0f;
    float b = (float)col.b / 255.0f;

    float maxv = fmaxf(fmaxf(r, g), b);
    float s = 0.0f;
    float h = 0.0f;

    if (maxv != 0.0f)
    {
        float delta = maxv - fminf(fminf(r, g), b);
        s = delta / maxv;
        if (s != 0.0f || isnan(s))
        {
            if (r == maxv)
            {
                h = ((g - b) * 60.0f) / delta;
            }
            else if (g == maxv)
            {
                h = (((b - r) * 60.0f) / delta) + 120.0f;
            }
            else
            {
                h = (((r - g) * 60.0f) / delta) + 240.0f;
            }

            if (h < 0.0f)
            {
                h += 360.0f;
            }
        }
    }

    THSV res;
    res.v = ClampByteFloat(maxv * 255.0f);
    res.s = ClampByteFloat(s * 255.0f);
    res.h = ClampByteFloat((h * 255.0f) / 360.0f);
    return res;
}

// ============================================================================
// Color_HSVToRGB (Files/Support/Support_Color.cpp:187, 0x0066e120)
// ============================================================================

TRGB Color_HSVToRGB(THSV& col)
{
    float s = (float)col.s / 255.0f;
    float v = (float)col.v / 255.0f;
    float r, g, b;

    if (s == 0.0f)
    {
        r = v;
        g = v;
        b = v;
    }
    else
    {
        float h = ((float)col.h * 360.0f) / 255.0f;
        if (h == 360.0f)
        {
            h = 0.0f;
        }
        else
        {
            h /= 60.0f;
        }

        int   i = (int)h;
        float f = h - (float)i;
        float p = (1.0f - s) * v;
        float q = (1.0f - (s * f)) * v;
        float t = (1.0f - (s * (1.0f - f))) * v;

        switch (i)
        {
        case 0:
            r = v;
            g = t;
            b = p;
            break;
        case 1:
            r = q;
            g = v;
            b = p;
            break;
        case 2:
            r = p;
            g = v;
            b = t;
            break;
        case 3:
            r = p;
            g = q;
            b = v;
            break;
        case 4:
            r = t;
            g = p;
            b = v;
            break;
        default:
            r = v;
            g = p;
            b = q;
            break;
        }
    }

    TRGB res;
    res.r = ClampByteFloat(r * 255.0f);
    res.g = ClampByteFloat(g * 255.0f);
    res.b = ClampByteFloat(b * 255.0f);
    return res;
}

// ============================================================================
// Color_Merge (Files/Support/Support_Color.cpp:250, 0x0066e2a0)
// ============================================================================

TColor Color_Merge(TColor col1, TColor col2, float value)
{
    float inv = 1.0f - value;
    Byte  r   = (Byte)lrint((double)(((float)(col2 & 0xFFu) * value) + ((float)(col1 & 0xFFu) * inv)));
    Byte  g   = (Byte)lrint((double)(((float)((col2 >> 8) & 0xFFu) * value) + ((float)((col1 >> 8) & 0xFFu) * inv)));
    Byte  b   = (Byte)lrint((double)(((float)((col2 >> 16) & 0xFFu) * value) + ((float)((col1 >> 16) & 0xFFu) * inv)));
    return ((TColor)b << 16) | ((TColor)g << 8) | (TColor)r;
}

// ============================================================================
// Color_MergeRGB (Files/Support/Support_Color.cpp:271, 0x0066e3a0)
// ============================================================================

TRGB Color_MergeRGB(TRGB _col1, TRGB _col2, float _value)
{
    float inv = 1.0f - _value;
    TRGB  res;
    res.r = (Byte)lrint((double)(((float)_col2.r * _value) + ((float)_col1.r * inv)));
    res.g = (Byte)lrint((double)(((float)_col2.g * _value) + ((float)_col1.g * inv)));
    res.b = (Byte)lrint((double)(((float)_col2.b * _value) + ((float)_col1.b * inv)));
    return res;
}
