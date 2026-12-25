// ============================================================================
// Files/Graphics/Graphics_Text.cpp
// Default debug font initialization, text block splitting & word wrapping,
// alignment state, width/height measurement, and text drawing routines.
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/TStringList.h"
#include "Files/Font/Font_Class.h"
#include "Files/Font/Font_Main.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Graphics/Graphics_Text.h"


#include "Files/Graphics_API/Graphics_Perf.h"

// External string & built-in debug font symbols
extern "C" yywchar utf8_extract_char(const char** _ppStr);
extern int         String_Replace_Hash(char* _pStr);
extern uint8       GeneralFontTable[420];
extern void*       g_pDebugFont;

// ============================================================================
// Globals (Files/Graphics/Graphics_Text.cpp)
// ============================================================================

namespace Graphics_Text
{
    CFontGM* deffont = NULL;
    CFontGM* thefont = NULL;
    int      fontid  = -1;
    int      halign  = 0;
    int      valign  = 0;
}

bool g_Switcher = false;

static yywchar s_SampleCharM[2] = { 'M', 0 };

// ============================================================================
// Font selection & default debug font creation
// ============================================================================

void MakeDefaultFont()
{
    if (Graphics_Text::deffont == NULL)
    {
        int nTexture = GR_Texture_Add(g_pDebugFont, 256, 128);
        Graphics_Text::deffont = new CFontGM(GeneralFontTable, 32, 136, nTexture);
    }
}

void SetFont()
{
    if (Font_Exists(Graphics_Text::fontid))
    {
        Graphics_Text::thefont = Font_Data(Graphics_Text::fontid);
    }
    else
    {
        MakeDefaultFont();
        Graphics_Text::thefont = Graphics_Text::deffont;
    }
}

// ============================================================================
// Text block splitting and word wrapping
// ============================================================================

void Split_TextBlock(String _pStr, int linewidth, TStringList* sl)
{
    if (_pStr == NULL)
    {
        return;
    }

    int maxWidth = (linewidth < 0) ? 10000000 : linewidth;

    sl->Clear();

    int len = String_Replace_Hash((char*)_pStr);
    yywchar* pBuf = (yywchar*)MemoryManager::Alloc(
        (size_t)(2 * len + 2), "Files/Graphics/Graphics_Text.cpp", 279, false);

    if (len <= 0)
    {
        pBuf[0] = 0;
        sl->pBaseString = pBuf;
        return;
    }

    const char* pCursor = _pStr;
    for (int k = 0; k < len; ++k)
    {
        pBuf[k] = utf8_extract_char(&pCursor);
    }
    pBuf[len] = 0;
    sl->pBaseString = pBuf;

    yywchar prevCh = pBuf[0];
    int pos = 0;
    while (pos < len)
    {
        if (maxWidth == 10000000)
        {
            int j = pos;
            while (true)
            {
                while (j < len && pBuf[j] != '\n' && pBuf[j] != '\r')
                {
                    j++;
                    prevCh = pBuf[j];
                }
                if ((prevCh == '\n' && pBuf[j] == '\r') ||
                    (prevCh == '\r' && pBuf[j] == '\n'))
                {
                    j++;
                }
                else
                {
                    break;
                }
            }
            prevCh = pBuf[j];
            pBuf[j] = 0;
            sl->Add(&pBuf[pos]);
            pos = j + 1;
            continue;
        }

        int j = pos;
        while (j < len && pBuf[j] == ' ')
        {
            j++;
        }

        if (j < len)
        {
            int w = 0;
            while (j < len && w < maxWidth)
            {
                if (pBuf[j] == '\r')
                {
                    break;
                }
                w += Graphics_Text::thefont->GetShift((int)pBuf[j]);
                j++;
            }
            if (w > maxWidth)
            {
                j--;
                w -= Graphics_Text::thefont->GetShift((int)pBuf[j]);
            }
        }

        if (pBuf[j] == '\r')
        {
            pBuf[j] = 0;
            sl->Add(&pBuf[pos]);
            pos = j + 1;
            continue;
        }

        if (j == pos)
        {
            break;
        }

        if (j != len)
        {
            while (j > pos && pBuf[j] != ' ')
            {
                j--;
            }
        }

        if (j > pos)
        {
            while (pBuf[j - 1] == ' ')
            {
                j--;
            }
        }
        else if (j == pos)
        {
            int k = pos;
            while (pBuf[k] != ' ' && pBuf[k] != 0)
            {
                k++;
            }
            j = k;
        }

        if (j != pos)
        {
            pBuf[j] = 0;
            sl->Add(&pBuf[pos]);
        }

        pos = j + 1;
    }
}

// ============================================================================
// Font & alignment setters
// ============================================================================

void GR_Text_Set_Font(int id)
{
    int chosen = id;
    if (!Font_Exists(id))
    {
        chosen = -1;
        MakeDefaultFont();
    }
    Graphics_Text::fontid = chosen;
}

void GR_Text_Set_HAlign(int val)
{
    if (val == 2)
    {
        Graphics_Text::halign = 2;
    }
    else
    {
        Graphics_Text::halign = (val == 1) ? 1 : 0;
    }
}

void GR_Text_Set_VAlign(int val)
{
    if (val == 2)
    {
        Graphics_Text::valign = 2;
    }
    else
    {
        Graphics_Text::valign = (val == 1) ? 1 : 0;
    }
}

// ============================================================================
// Text measurement
// ============================================================================

int GR_Text_Width(String str, int linesep, int linewidth)
{
    (void)linesep;

    TStringList sl;
    SetFont();
    Split_TextBlock(str, linewidth, &sl);

    int maxW = 0;
    for (int i = 0; i < sl.Count; ++i)
    {
        yywchar* pLine = sl.GetLine(i);
        int w = Graphics_Text::thefont->TextWidth(pLine);
        if (w >= maxW)
        {
            maxW = Graphics_Text::thefont->TextWidth(sl.GetLine(i));
        }
    }

    return maxW;
}

int GR_Text_Height(String str, int linesep, int linewidth)
{
    TStringList sl;
    SetFont();
    Split_TextBlock(str, linewidth, &sl);

    int sep = linesep;
    if (sep < 0)
    {
        sep = Graphics_Text::thefont->TextHeight(s_SampleCharM);
    }

    int height = 0;
    if (sl.Count > 0)
    {
        height = Graphics_Text::thefont->TextHeight(s_SampleCharM) + sep * (sl.Count - 1);
    }

    return height;
}

// ============================================================================
// Text drawing routines
// ============================================================================

void GR_Text_Draw(float x, float y, String str, int linesep, int linewidth)
{
    TStringList sl;
    GraphicsPerf::Push(0xFFFF00u, "Text");
    SetFont();
    Split_TextBlock(str, linewidth, &sl);

    int sep = linesep;
    if (sep < 0)
    {
        sep = Graphics_Text::thefont->TextHeight(s_SampleCharM);
    }

    float curY = y;
    if (Graphics_Text::valign == 2)
    {
        curY = y - (float)(sep * sl.Count);
    }
    else if (Graphics_Text::valign == 1)
    {
        curY = y - (float)(sep * sl.Count / 2);
    }

    for (int i = 0; i < sl.Count; ++i)
    {
        yywchar* pLine = sl.GetLine(i);
        if (pLine != NULL && pLine[0] != 0)
        {
            float xoff = 0.0f;
            if (Graphics_Text::halign == 1)
            {
                xoff = (float)(Graphics_Text::thefont->TextWidth(pLine) / -2);
            }
            if (Graphics_Text::halign == 2)
            {
                xoff = (float)(-Graphics_Text::thefont->TextWidth(pLine));
            }

            TColor col   = GR_Draw_Get_Color();
            float  alpha = GR_Draw_Get_Alpha();
            Graphics_Text::thefont->Draw_String(x + xoff, curY, pLine, col, alpha);
        }
        curY += (float)sep;
    }

    GraphicsPerf::Pop();
}

void GR_Text_Draw_Transformed(
    float x, float y, String str, int linesep, int linewidth,
    float xsc, float ysc, float angle)
{
    TStringList sl;
    GraphicsPerf::Push(0xFFFF00u, "Text");
    SetFont();
    Split_TextBlock(str, linewidth, &sl);

    float rad  = (3.1415927f * angle) / 180.0f;
    float sinA = sinf(rad);
    float cosA = cosf(rad);

    int sep = linesep;
    if (sep < 0)
    {
        sep = Graphics_Text::thefont->TextHeight(s_SampleCharM);
    }

    float stepX = (float)sep * ysc * sinA;
    float stepY = (float)sep * ysc * cosA;

    float curX = x;
    float curY = y;
    if (Graphics_Text::valign == 1)
    {
        curX -= (float)sl.Count * stepX * 0.5f;
        curY -= (float)sl.Count * stepY * 0.5f;
    }
    else if (Graphics_Text::valign == 2)
    {
        curX -= (float)sl.Count * stepX;
        curY -= (float)sl.Count * stepY;
    }

    for (int i = 0; i < sl.Count; ++i)
    {
        yywchar* pLine = sl.GetLine(i);
        if (pLine != NULL && pLine[0] != 0)
        {
            float xoff = 0.0f;
            if (Graphics_Text::halign == 1)
            {
                xoff = (float)Graphics_Text::thefont->TextWidth(pLine) * xsc * -0.5f;
            }
            if (Graphics_Text::halign == 2)
            {
                xoff = -((float)Graphics_Text::thefont->TextWidth(pLine) * xsc);
            }

            TColor col   = GR_Draw_Get_Color();
            float  alpha = GR_Draw_Get_Alpha();
            Graphics_Text::thefont->Draw_String_Transformed(
                curX + cosA * xoff,
                curY - sinA * xoff,
                pLine, xsc, ysc, angle, col, alpha);
        }
        curX += stepX;
        curY += stepY;
    }

    GraphicsPerf::Pop();
}

void GR_Text_Draw_Color(
    float x, float y, String str, int linesep, int linewidth,
    TColor c1, TColor c2, TColor c3, TColor c4, float alpha)
{
    TStringList sl;
    SetFont();
    Split_TextBlock(str, linewidth, &sl);

    int sep = linesep;
    if (sep < 0)
    {
        sep = Graphics_Text::thefont->TextHeight(s_SampleCharM);
    }

    float curY = y;
    if (Graphics_Text::valign == 2)
    {
        curY = y - (float)(sep * sl.Count);
    }
    else if (Graphics_Text::valign == 1)
    {
        curY = y - (float)(sep * sl.Count / 2);
    }

    for (int i = 0; i < sl.Count; ++i)
    {
        yywchar* pLine = sl.GetLine(i);
        if (pLine != NULL && pLine[0] != 0)
        {
            float xoff = 0.0f;
            if (Graphics_Text::halign == 1)
            {
                xoff = (float)(Graphics_Text::thefont->TextWidth(pLine) / -2);
            }
            if (Graphics_Text::halign == 2)
            {
                xoff = (float)(-Graphics_Text::thefont->TextWidth(pLine));
            }

            Graphics_Text::thefont->Draw_String_Color(
                x + xoff, curY, pLine, c1, c2, c3, c4, alpha);
        }
        curY += (float)sep;
    }
}

void GR_Text_Draw_Transformed_Color(
    float x, float y, String str, int linesep, int linewidth,
    float xsc, float ysc, float angle,
    TColor c1, TColor c2, TColor c3, TColor c4, float alpha)
{
    SetFont();

    TStringList sl;
    Split_TextBlock(str, linewidth, &sl);

    float rad  = (3.1415927f * angle) / 180.0f;
    float sinA = sinf(rad);
    float cosA = cosf(rad);

    int sep = linesep;
    if (sep < 0)
    {
        sep = Graphics_Text::thefont->TextHeight(s_SampleCharM);
    }

    float stepX = (float)sep * ysc * sinA;
    float stepY = (float)sep * ysc * cosA;

    float curX = x;
    float curY = y;
    if (Graphics_Text::valign == 1)
    {
        curX -= (float)sl.Count * stepX * 0.5f;
        curY -= (float)sl.Count * stepY * 0.5f;
    }
    else if (Graphics_Text::valign == 2)
    {
        curX -= (float)sl.Count * stepX;
        curY -= (float)sl.Count * stepY;
    }

    for (int i = 0; i < sl.Count; ++i)
    {
        yywchar* pLine = sl.GetLine(i);
        if (pLine != NULL && pLine[0] != 0)
        {
            float xoff = 0.0f;
            if (Graphics_Text::halign == 1)
            {
                xoff = (float)Graphics_Text::thefont->TextWidth(pLine) * xsc * -0.5f;
            }
            if (Graphics_Text::halign == 2)
            {
                xoff = -((float)Graphics_Text::thefont->TextWidth(pLine) * xsc);
            }

            Graphics_Text::thefont->Draw_String_Transformed_Color(
                curX + cosA * xoff,
                curY - sinA * xoff,
                pLine, xsc, ysc, angle, c1, c2, c3, c4, alpha);
        }
        curX += stepX;
        curY += stepY;
    }
}

// ============================================================================
// Reset & Shutdown
// ============================================================================

void GR_Text_ResetToDefault()
{
    Graphics_Text::fontid = -1;
    Graphics_Text::halign = 0;
    Graphics_Text::valign = 0;
    Draw_Color = 0xFF000000u;
    Draw_Alpha = 255;
}

void FINALIZE_Graphics_Text()
{
    g_pDebugFont = NULL;
    if (Graphics_Text::deffont != NULL)
    {
        delete Graphics_Text::deffont;
        Graphics_Text::deffont = NULL;
    }
    GR_Text_ResetToDefault();
}
