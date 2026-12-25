// ============================================================================
// Files/Graphics/Graphics_Window.cpp
// Cross-platform view table management, fullscreen letterbox offsets,
// screen-to-view and world-to-view coordinate conversion, mouse coordinate
// helpers, window bounds/color/caption state.
// ============================================================================

#include <math.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Files/IO/IO_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Run/Run_Global.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Graphics/Graphics_Window.h"

// ============================================================================
// External peer-module globals
// ============================================================================

extern int   g_ClientWidth;
extern int   g_ClientHeight;

extern int   g_DeviceWidth;
extern int   g_DeviceHeight;

extern int   g_DisplayOffsetX;
extern int   g_DisplayOffsetY;
extern float g_DisplayScaleX;
extern float g_DisplayScaleY;
extern int   g_GUI_Width;
extern int   g_GUI_Height;

extern char* g_pWindowCaption;

// ============================================================================
// File-scope globals (Files/Graphics/Graphics_Window.cpp:52-76)
// ============================================================================

int          g_Display_x1        = 0;
int          g_Display_x2        = 640;
int          g_Display_y1        = 0;
int          g_Display_y2        = 480;

bool         g_InterpolatePixels = true;
bool         g_KeepAspectRatio   = false;
bool         g_DontMoveWindow    = false;
unsigned int g_OutsideViewColour = 0xFF000000u;

int          g_WindowMinWidth    = -1;
int          g_WindowMaxWidth    = -1;
int          g_WindowMinHeight   = -1;
int          g_WindowMaxHeight   = -1;

RView        _views[MAXVIEW + 1];
int          _views_count        = 0;

int          wind_regionwidth    = 640;
int          wind_regionheight   = 480;

// ============================================================================
// Initialization & region / size limit accessors
// ============================================================================

void INITIALIZE_Graphics_Window()
{
    g_AppSurfaceEnabled = true;
    g_bUsingAppSurface  = true;
    GR_View_Undefine_All();
}

int GR_Window_Get_Region_Width()
{
    return wind_regionwidth;
}

int GR_Window_Get_Region_Height()
{
    return wind_regionheight;
}

void GR_Window_Set_Min_Width(int width)
{
    g_WindowMinWidth = width;
    GR_Window_Set_Min_WidthM(width);
}

void GR_Window_Set_Max_Width(int width)
{
    g_WindowMaxWidth = width;
    GR_Window_Set_Max_WidthM(width);
}

void GR_Window_Set_Min_Height(int height)
{
    g_WindowMinHeight = height;
    GR_Window_Set_Min_HeightM(height);
}

void GR_Window_Set_Max_Height(int height)
{
    g_WindowMaxHeight = height;
    GR_Window_Set_Max_HeightM(height);
}

// ============================================================================
// Aspect-ratio fullscreen offset & GUI coordinate conversion
// ============================================================================

void Get_FullScreenOffset(int& _left, int& _top, int& _right, int& _bottom)
{
    _left = 0;
    _top  = 0;

    if (g_KeepAspectRatio && g_bUsingAppSurface)
    {
        float appAspect = (float)g_ApplicationWidth / (float)g_ApplicationHeight;
        float devW      = (float)g_DeviceWidth;
        float devH      = (float)g_DeviceHeight;

        float rightF;
        float bottomF;
        if (devH <= devW / appAspect)
        {
            float scaledW = appAspect * devH;
            int   offX    = (int)((devW - scaledW) * 0.5f);
            _left   = offX;
            rightF  = (float)offX + scaledW;
            bottomF = devH;
        }
        else
        {
            float scaledH = devW * ((float)g_ApplicationHeight / (float)g_ApplicationWidth);
            int   offY    = (int)((devH - scaledH) * 0.5f);
            _top    = offY;
            rightF  = devW;
            bottomF = (float)offY + scaledH;
        }

        _right  = (int)rightF;
        _bottom = (int)bottomF;
    }
    else
    {
        _right  = g_DeviceWidth;
        _bottom = g_DeviceHeight;
    }
}

void GR_Window_GUI_Convert(int x, int y, int& xx, int& yy)
{
    int guiW = g_GUI_Width;
    int guiH = g_GUI_Height;
    if (guiW < 0)
    {
        guiW = g_DeviceWidth;
    }
    if (guiH < 0)
    {
        guiH = g_DeviceHeight;
    }

    xx = guiW * (x - g_DisplayOffsetX) / g_DeviceWidth;
    yy = guiH * (y - g_DisplayOffsetY) / g_DeviceHeight;
}

// ============================================================================
// View definition management
// ============================================================================

void GR_Window_View_Define(
    int id,
    float portx, float porty, float portw, float porth,
    float worldx, float worldy, float worldw, float worldh,
    float angle,
    int _surfaceid,
    int _cameraID)
{
    if (id < 0 || id >= MAXVIEW)
    {
        return;
    }

    if (!_views[id].def)
    {
        _views_count++;
    }

    _views[id].def        = true;
    _views[id].portx      = portx;
    _views[id].porty      = porty;
    _views[id].portw      = portw;
    _views[id].porth      = porth;
    _views[id].worldx     = worldx;
    _views[id].worldy     = worldy;
    _views[id].worldw     = worldw;
    _views[id].worldh     = worldh;
    _views[id].worldangle = angle;
    _views[id].SurfaceID  = _surfaceid;
    _views[id].cameraID   = _cameraID;
}

void GR_Window_View_UnDefine(int id)
{
    if (id < 0 || id >= MAXVIEW)
    {
        return;
    }

    if (_views[id].def)
    {
        _views_count--;
    }
    _views[id].def = false;
}

void GR_View_Undefine_All()
{
    for (int i = 0; i < MAXVIEW; ++i)
    {
        _views[i].def = false;
    }
    _views_count = 0;
}

// ============================================================================
// View coordinate conversion (screen <-> world)
// ============================================================================

void GR_Window_View_Convert(int id, int x, int y, int& xx, int& yy)
{
    if (id < 0 || id >= MAXVIEW)
    {
        return;
    }
    if (!_views[id].def)
    {
        return;
    }

    float portw = _views[id].portw;
    if (portw == 0.0f)
    {
        return;
    }
    float porth = _views[id].porth;
    if (porth == 0.0f)
    {
        return;
    }

    int left = 0;
    int top  = 0;
    int right, bottom;
    Get_FullScreenOffset(left, top, right, bottom);

    float scaleX = ((float)g_ApplicationWidth / (float)(g_ClientWidth - 2 * left)) / g_DisplayScaleX;
    float scaleY = ((float)g_ApplicationHeight / (float)(g_ClientHeight - 2 * top)) / g_DisplayScaleY;

    xx = (int)(scaleX * (float)(x - left));
    yy = (int)(scaleY * (float)(y - top));

    xx -= (int)_views[id].portx;
    yy -= (int)_views[id].porty;

    if (g_isZeus)
    {
        CCamera* pCam = g_CM.GetCamera(_views[id].cameraID);
        if (pCam == NULL)
        {
            return;
        }

        float ndcX = ((float)xx / _views[id].portw) * 2.0f - 1.0f;
        float ndcY = ((float)yy / _views[id].porth) * 2.0f - 1.0f;

        yyMatrix invVP = pCam->GetInvViewProjMat();
        float wx = ndcX * invVP.m[0] + ndcY * invVP.m[4] + invVP.m[12];
        float wy = ndcX * invVP.m[1] + ndcY * invVP.m[5] + invVP.m[13];

        xx = (int)wx;
        yy = (int)wy;
    }
    else
    {
        float worldw = _views[id].worldw;
        float worldh = _views[id].worldh;
        float fx = ((float)xx * worldw) / portw;
        float fy = ((float)yy * worldh) / porth;

        float angle = _views[id].worldangle;
        if (fabs((double)angle) < 0.0001f)
        {
            xx = (int)lrint((double)(fx + _views[id].worldx));
            yy = (int)lrint((double)(fy + _views[id].worldy));
        }
        else
        {
            float halfW = worldw * 0.5f;
            float halfH = worldh * 0.5f;
            float dx = fx - halfW;
            float dy = fy - halfH;
            double rad = (double)((angle * -3.1415927f) / 180.0f);
            double c = cos(rad);
            double s = sin(rad);

            double outX = (double)(_views[id].worldx + halfW) + (double)dx * c + (double)dy * s;
            double outY = (double)(_views[id].worldy + halfH) - (double)dx * s + (double)dy * c;
            xx = (int)lrint(outX);
            yy = (int)lrint(outY);
        }
    }
}

void GR_Window_View_Convert_World(int id, float x, float y, int& xx, int& yy)
{
    xx = (int)lrint((double)x);
    yy = (int)lrint((double)y);

    // Note: original binary checks (_views[id].def) inverted here (0x007677ad).
    if (id < 0 || id >= MAXVIEW || _views[id].def)
    {
        return;
    }

    float worldw = _views[id].worldw;
    if (worldw == 0.0f)
    {
        return;
    }
    float worldh = _views[id].worldh;
    if (worldh == 0.0f)
    {
        return;
    }

    if (g_isZeus)
    {
        CCamera* pCam = g_CM.GetCamera(_views[id].cameraID);
        if (pCam == NULL)
        {
            return;
        }

        yyMatrix vp = pCam->GetViewProjMat();
        float w = x * vp.m[3] + y * vp.m[7] + vp.m[15];
        float px = ((((x * vp.m[0] + y * vp.m[4] + vp.m[12]) / w) * 0.5f) + 0.5f) * _views[id].portw + _views[id].portx;
        float py = ((((x * vp.m[1] + y * vp.m[5] + vp.m[13]) / w) * 0.5f) + 0.5f) * _views[id].porth + _views[id].porty;

        xx = (int)px;
        yy = (int)py;
    }
    else
    {
        float portw = _views[id].portw;
        float porth = _views[id].porth;
        float fx = ((x - _views[id].worldx) * portw) / worldw;
        float fy = ((y - _views[id].worldy) * porth) / worldh;

        float angle = _views[id].worldangle;
        if (fabs((double)angle) < 0.01)
        {
            xx = (int)lrint((double)(fx + _views[id].portx));
            yy = (int)lrint((double)(fy + _views[id].porty));
        }
        else
        {
            float halfW = portw * 0.5f;
            float halfH = porth * 0.5f;
            float dx = fx - halfW;
            float dy = fy - halfH;
            double rad = (double)((angle * 3.1415927f) / 180.0f);
            double c = cos(rad);
            double s = sin(rad);

            double outX = (double)(_views[id].portx + halfW) + (double)dx * c + (double)dy * s;
            double outY = (double)(_views[id].porty + halfH) - (double)dx * s + (double)dy * c;
            xx = (int)lrint(outX);
            yy = (int)lrint(outY);
        }
    }
}

int GR_Window_Views_Get_ID(int x, int y)
{
    if (Run_Room == NULL)
    {
        return -1;
    }

    int visibleCount = 0;
    for (int i = MAXVIEW - 1; i >= 0; --i)
    {
        if (_views[i].def)
        {
            CViewGM* pView = Run_Room->GetView(i);
            if (pView->visible && pView->SurfaceID == -1)
            {
                visibleCount++;
            }
        }
    }

    if (visibleCount != 0)
    {
        int vx, vy;
        for (int i = MAXVIEW - 1; i >= 0; --i)
        {
            if (_views[i].def)
            {
                CViewGM* pView = Run_Room->GetView(i);
                if (pView->visible && pView->SurfaceID == -1)
                {
                    GR_Window_View_Convert(i, x, y, vx, vy);
                    if (g_isZeus)
                    {
                        int left = 0;
                        int top  = 0;
                        int right, bottom;
                        Get_FullScreenOffset(left, top, right, bottom);

                        float px = (float)(int)((((float)g_ApplicationWidth / (float)(g_ClientWidth - 2 * left)) / g_DisplayScaleX) * (float)x);
                        if (px >= _views[i].portx && px < _views[i].portx + _views[i].portw)
                        {
                            float py = (float)(int)((((float)g_ApplicationHeight / (float)(g_ClientHeight - 2 * top)) / g_DisplayScaleY) * (float)y);
                            if (py >= _views[i].porty && py < _views[i].porty + _views[i].porth)
                            {
                                return i;
                            }
                        }
                    }
                    else
                    {
                        if ((float)vx >= _views[i].worldx && (float)vx < _views[i].worldx + _views[i].worldw)
                        {
                            if ((float)vy >= _views[i].worldy && (float)vy < _views[i].worldy + _views[i].worldh)
                            {
                                return i;
                            }
                        }
                    }
                }
            }
        }
    }

    return -1;
}

void GR_Window_Views_Convert(int x, int y, int& xx, int& yy)
{
    int left = 0;
    int top  = 0;
    int right, bottom;
    Get_FullScreenOffset(left, top, right, bottom);

    if (Run_Room != NULL)
    {
        int visibleCount = 0;
        for (int i = MAXVIEW - 1; i >= 0; --i)
        {
            if (_views[i].def)
            {
                CViewGM* pView = Run_Room->GetView(i);
                if (pView->visible && pView->SurfaceID == -1)
                {
                    visibleCount++;
                }
            }
        }

        if (visibleCount != 0)
        {
            for (int i = MAXVIEW - 1; i >= 0; --i)
            {
                if (_views[i].def)
                {
                    CViewGM* pView = Run_Room->GetView(i);
                    if (pView->visible && pView->SurfaceID == -1)
                    {
                        GR_Window_View_Convert(i, x, y, xx, yy);
                        if (g_isZeus)
                        {
                            int fsLeft = 0;
                            int fsTop  = 0;
                            int fsRight, fsBottom;
                            Get_FullScreenOffset(fsLeft, fsTop, fsRight, fsBottom);

                            float px = (float)(int)((((float)g_ApplicationWidth / (float)(g_ClientWidth - 2 * fsLeft)) / g_DisplayScaleX) * (float)x);
                            if (px >= _views[i].portx && px < _views[i].portx + _views[i].portw)
                            {
                                float py = (float)(int)((((float)g_ApplicationHeight / (float)(g_ClientHeight - 2 * fsTop)) / g_DisplayScaleY) * (float)y);
                                if (py >= _views[i].porty && py < _views[i].porty + _views[i].porth)
                                {
                                    return;
                                }
                            }
                        }
                        else
                        {
                            if ((float)xx >= _views[i].worldx && (float)xx < _views[i].worldx + _views[i].worldw)
                            {
                                if ((float)yy >= _views[i].worldy && (float)yy < _views[i].worldy + _views[i].worldh)
                                {
                                    return;
                                }
                            }
                        }
                    }
                }
            }
            return;
        }

        float scaleX = (float)Run_Room->r_width / (float)(g_ClientWidth - 2 * left);
        float scaleY = (float)Run_Room->r_height / (float)(g_ClientHeight - 2 * top);
        xx = (int)((float)(x - left) * scaleX);
        yy = (int)((float)(y - top) * scaleY);
    }
    else
    {
        xx = x - left;
        yy = y - top;
    }
}

// ============================================================================
// Mouse coordinate accessors & warping
// ============================================================================

int GR_Window_View_Mouse_Get_X(int id)
{
    int xx = 0;
    int yy = 0;
    GR_Window_View_Convert(id, g_MousePosX[0], g_MousePosY[0], xx, yy);
    return xx;
}

int GR_Window_View_Mouse_Get_Y(int id)
{
    int xx = 0;
    int yy = 0;
    GR_Window_View_Convert(id, g_MousePosX[0], g_MousePosY[0], xx, yy);
    return yy;
}

int GR_Window_Mouse_Get_X()
{
    return g_MousePosX[0];
}

int GR_Window_Mouse_Get_Y()
{
    return g_MousePosY[0];
}

void GR_Window_View_Mouse_Set(int id, int x, int y)
{
    if (id < 0 || id >= MAXVIEW)
    {
        return;
    }
    if (!_views[id].def)
    {
        return;
    }
    if (_views[id].worldw == 0.0f || _views[id].worldh == 0.0f)
    {
        return;
    }

    int xx = 0;
    int yy = 0;
    if (g_isZeus)
    {
        GR_Window_View_Convert_World(id, (float)x, (float)y, xx, yy);
    }
    else
    {
        float fx = ((float)x - _views[id].worldx) * _views[id].portw / _views[id].worldw;
        float fy = ((float)y - _views[id].worldy) * _views[id].porth / _views[id].worldh;

        if (fabs((double)_views[id].worldangle) < 0.01)
        {
            fx += _views[id].portx;
            fy += _views[id].porty;
        }
        else
        {
            float halfW = _views[id].portw * 0.5f;
            float halfH = _views[id].porth * 0.5f;
            float dx = fx - halfW;
            float dy = fy - halfH;
            float rad = (_views[id].worldangle * 3.1415927f) / 180.0f;
            float c = cosf(rad);
            float s = sinf(rad);

            fx = _views[id].portx + halfW + dx * c + dy * s;
            fy = _views[id].porty + halfH - dx * s + dy * c;
        }

        xx = (int)fx;
        yy = (int)fy;
    }

    GR_Window_Mouse_Set(xx, yy);
}

void GR_Window_Views_Mouse_Set(int x, int y)
{
    if (_views_count == 0)
    {
        return;
    }

    for (int i = 0; i < MAXVIEW; ++i)
    {
        if (_views[i].def)
        {
            GR_Window_View_Mouse_Set(i, x, y);
            return;
        }
    }
}

void GR_Window_Views_Mouse_Get_XY(int& _x, int& _y, int mouseDevice)
{
    if ((unsigned int)mouseDevice >= 10u)
    {
        _x = 0;
        _y = 0;
        return;
    }

    if (Run_Room != NULL)
    {
        GR_Window_Views_Convert(g_MousePosX[mouseDevice], g_MousePosY[mouseDevice], _x, _y);
    }
    else
    {
        _x = g_MousePosX[mouseDevice];
        _y = g_MousePosY[mouseDevice];
    }
}

int GR_Window_Views_Mouse_Get_X(int mouseDevice)
{
    int x = 0;
    int y = 0;
    GR_Window_Views_Mouse_Get_XY(x, y, mouseDevice);
    return x;
}

int GR_Window_Views_Mouse_Get_Y(int mouseDevice)
{
    int x = 0;
    int y = 0;
    GR_Window_Views_Mouse_Get_XY(x, y, mouseDevice);
    return y;
}

// ============================================================================
// Window geometry, color, and caption
// ============================================================================

void GR_Window_Set_Rectangle(int x, int y, int w, int h)
{
    GR_Window_Set_Position(x, y);
    GR_Window_Set_Size(w, h);
    g_DontMoveWindow = true;
}

void GR_Window_Set_Color(TColor col)
{
    g_OutsideViewColour = col | 0xFF000000u;
}

TColor GR_Window_Get_Color()
{
    return g_OutsideViewColour & 0x00FFFFFFu;
}

void GR_Window_Set_Caption(String cap, bool _force)
{
    if (((g_IDE_Version & 0xFFFFFFFE) == 2) || _force)
    {
        char emptyBuf[2] = { 0, 0 };
        const char* pStr = cap;
        if (pStr == NULL || pStr[0] == '\0')
        {
            pStr = emptyBuf;
        }

        if (g_pWindowCaption != NULL)
        {
            MemoryManager::Free(g_pWindowCaption);
        }
        g_pWindowCaption = NULL;

        size_t len = strlen(pStr) + 1;
        g_pWindowCaption = (char*)MemoryManager::Alloc(len, "Files/Graphics/Graphics_Window.cpp", 935, true);
        memcpy(g_pWindowCaption, pStr, len);

        GR_Window_Set_CaptionM(pStr, _force);
    }
}

String GR_Window_Get_Caption()
{
    return g_pWindowCaption;
}
