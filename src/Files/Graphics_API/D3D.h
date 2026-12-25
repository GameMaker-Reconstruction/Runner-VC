#ifndef __D3D_H__
#define __D3D_H__

// ============================================================================
// Files/Graphics_API/D3D.h
// Win32 Direct3D 9 shared internal definitions: D3D9 SDK headers, adapter and
// resolution descriptors (sResolution, cAdapter), shared device/display
// globals, and Win32 graphics/display/WMI helper declarations.
// ============================================================================

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <stddef.h>
#include <windows.h>
#include <d3d9.h>
#include <d3dx9.h>

// Prevent Win32/GDI macro collisions with GameMaker Runner identifiers.
#ifdef DrawText
#undef DrawText
#endif
#ifdef CreateWindow
#undef CreateWindow
#endif
#ifdef LoadImage
#undef LoadImage
#endif
#ifdef PlaySound
#undef PlaySound
#endif
#ifdef Yield
#undef Yield
#endif
#ifdef CopyFile
#undef CopyFile
#endif
#ifdef DeleteFile
#undef DeleteFile
#endif
#ifdef MoveFile
#undef MoveFile
#endif
#ifdef GetMessage
#undef GetMessage
#endif
#ifdef FindResource
#undef FindResource
#endif
#ifdef CreateDirectory
#undef CreateDirectory
#endif
#ifdef RemoveDirectory
#undef RemoveDirectory
#endif
#ifdef GetCurrentDirectory
#undef GetCurrentDirectory
#endif
#ifdef SetCurrentDirectory
#undef SetCurrentDirectory
#endif
#ifdef GetTempPath
#undef GetTempPath
#endif
#ifdef GetObject
#undef GetObject
#endif
#ifdef Polygon
#undef Polygon
#endif
#ifdef Rectangle
#undef Rectangle
#endif
#ifdef Ellipse
#undef Ellipse
#endif
#ifdef PolyBezier
#undef PolyBezier
#endif
#ifdef RGB
#undef RGB
#endif
#ifdef MessageBox
#undef MessageBox
#endif
#ifdef SetPort
#undef SetPort
#endif
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#include "Platform/common.h"
#include "Files/Graphics_API/Graphics.h"

class Texture;
class Shader;

// ============================================================================
// Direct3D 9 Frame Fence Configuration
// ============================================================================

#define NUM_FRAME_FENCES 1

// ============================================================================
// Display Mode Resolution Descriptor (sizeof == 12)
// ============================================================================

struct sResolution
{
    /* +0x0000 */ short          width;
    /* +0x0002 */ short          height;
    /* +0x0004 */ unsigned char  bpp;
    /* +0x0005 */ unsigned char  freq;
    /* +0x0006 */ unsigned short modeIndex;
    /* +0x0008 */ unsigned int   adapterIndex;
};

YY_LAYOUT_ASSERT(sizeof(sResolution) == 12, "sResolution size mismatch");
YY_LAYOUT_ASSERT(offsetof(sResolution, width)        == 0x00, "sResolution::width offset mismatch");
YY_LAYOUT_ASSERT(offsetof(sResolution, height)       == 0x02, "sResolution::height offset mismatch");
YY_LAYOUT_ASSERT(offsetof(sResolution, bpp)          == 0x04, "sResolution::bpp offset mismatch");
YY_LAYOUT_ASSERT(offsetof(sResolution, freq)         == 0x05, "sResolution::freq offset mismatch");
YY_LAYOUT_ASSERT(offsetof(sResolution, modeIndex)    == 0x06, "sResolution::modeIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(sResolution, adapterIndex) == 0x08, "sResolution::adapterIndex offset mismatch");

// ============================================================================
// Adapter Flag Bits
// ============================================================================

enum eAdapterFlags
{
    eAdapterFlags_Portrait  = 0x00000001,
    eAdapterFlags_SlaveHead = 0x00000002,
};

// ============================================================================
// Direct3D 9 Display Adapter Descriptor (sizeof == 2412 / 0x96C)
// ============================================================================

struct cAdapter
{
    /* +0x0000 */ unsigned int m_Flags;
    /* +0x0004 */ unsigned int m_NumHeads;
    /* +0x0008 */ int          m_ResolutionCount;
    /* +0x000c */ D3DCAPS9     m_Caps;
    /* +0x013c */ char         m_Description[512];
    /* +0x033c */ char         m_DeviceName[512];
    /* +0x053c */ wchar_t      m_DeviceNameW[512];
    /* +0x093c */ sResolution* m_pResolutions;
    /* +0x0940 */ int          m_PosX;
    /* +0x0944 */ int          m_PosY;
    /* +0x0948 */ unsigned int m_Width;
    /* +0x094c */ unsigned int m_Height;
    /* +0x0950 */ unsigned int m_BPP;
    /* +0x0954 */ unsigned int m_Frequency;
    /* +0x0958 */ bool         m_bInterlaced;
    /* +0x095c */ HMONITOR     m_hMonitor;
    /* +0x0960 */ unsigned int m_AdapterIndex;
    /* +0x0964 */ union
    {
        cAdapter*    m_pMasterAdapter;
        unsigned int m_MasterOrdinal;
    };
    /* +0x0968 */ cAdapter*    m_pNextHead;

    cAdapter();
};

YY_LAYOUT_ASSERT(sizeof(cAdapter) == 2412, "cAdapter size mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_Flags)           == 0x000, "cAdapter::m_Flags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_NumHeads)        == 0x004, "cAdapter::m_NumHeads offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_ResolutionCount) == 0x008, "cAdapter::m_ResolutionCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_Caps)            == 0x00c, "cAdapter::m_Caps offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_Description)     == 0x13c, "cAdapter::m_Description offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_DeviceName)      == 0x33c, "cAdapter::m_DeviceName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_DeviceNameW)     == 0x53c, "cAdapter::m_DeviceNameW offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_pResolutions)    == 0x93c, "cAdapter::m_pResolutions offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_PosX)            == 0x940, "cAdapter::m_PosX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_PosY)            == 0x944, "cAdapter::m_PosY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_Width)           == 0x948, "cAdapter::m_Width offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_Height)          == 0x94c, "cAdapter::m_Height offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_BPP)             == 0x950, "cAdapter::m_BPP offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_Frequency)       == 0x954, "cAdapter::m_Frequency offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_bInterlaced)     == 0x958, "cAdapter::m_bInterlaced offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_hMonitor)        == 0x95c, "cAdapter::m_hMonitor offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_AdapterIndex)    == 0x960, "cAdapter::m_AdapterIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_pMasterAdapter)  == 0x964, "cAdapter::m_pMasterAdapter offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAdapter, m_pNextHead)       == 0x968, "cAdapter::m_pNextHead offset mismatch");

// ============================================================================
// Direct3D 9 Device, Present, Caps, and Timing Globals (Graphics_DisplayM.cpp)
// ============================================================================

extern IDirect3D9*           GR_D3D_Interface;
extern IDirect3D9Ex*         GR_D3D_InterfaceEx;
extern IDirect3DDevice9*     GR_D3D_Device;
extern D3DCAPS9              GR_D3D_Caps;
extern D3DPRESENT_PARAMETERS g_D3D_Present;
extern D3DPOOL               g_DefaultPool;
extern D3DMULTISAMPLE_TYPE   g_Multisample;
extern D3DSWAPEFFECT         g_SwapMethod;
extern HWND                  g_hWindow;
extern int                   g_SceneBegin;
extern int                   g_MaxSupportedRTs;
extern bool                  g_isXP;

extern IDirect3DQuery9*      g_FrameFences[NUM_FRAME_FENCES];
extern bool                  g_FrameFenceIssued[NUM_FRAME_FENCES];
extern int                   g_CurrFrameFence;
extern bool                  g_bUseFrameFences;

extern int64                 avgtime;
extern int64                 mintime;
extern int64                 maxtime;
extern bool                  firsttime;
extern int                   numtimes;
extern int64                 prepresenttime;
extern int64                 lastprepresenttime;
extern int64                 frametimeerror;

// ============================================================================
// Matrix & Core Graphics Globals (GraphicsM.cpp)
// ============================================================================

extern float                 m_CurrentMatrix[80];
extern bool                  g_bDoProjMatOffset;
extern bool                  g_GraphicsInitialised;

// ============================================================================
// Win32 Windowing Globals (Graphics_WindowM.cpp / TFormM.cpp)
// ============================================================================

extern bool                  wind_fullscreen;
extern bool                  wind_actuallyfullscreen;
extern bool                  wind_sizeable;
extern int                   g_LastWindowWidth;
extern int                   g_LastWindowHeight;

extern void*                 g_pMainWindow;
extern int                   g_ClientWidth;
extern int                   g_ClientHeight;
extern int                   g_DeviceWidth;
extern int                   g_DeviceHeight;
extern int                   g_ViewPortW;
extern int                   g_ViewPortH;
extern float                 g_CoordFixScaleX;
extern float                 g_CoordFixScaleY;
extern uint32                g_Style;
extern uint32                g_WindowedStyle;
extern HICON                 g_WindowIcon;
extern HICON                 g_WindowSmallIcon;
extern HCURSOR               g_ActualCursor;
extern HCURSOR               g_Cursors[16];
extern bool                  g_DisableWindowsKey;
extern bool                  g_bFocus;

// ============================================================================
// D3D9 Subsystem Shared Globals (TexturesM / VertexBuilderM / MaterialsM / LightM)
// ============================================================================

extern bool                  g_CreateTexturesOnDemand;
extern int                   targetSP;
extern void*                 g_pLastTexture;
extern ePrimType             g_LastPrimType;
extern bool                  g_LastPrimTypeNeedsFlushed;
extern eCull                 g_CullMode;
extern bool                  g_ZEnable;
extern bool                  g_LightingEnable;
extern bool                  g_FogState;
extern int                   g_LightEnabledFlags;

// ============================================================================
// Direct3D 9 Display, Texture, Recorder, and WMI Helpers
// ============================================================================

void                    GraphicsMessage(const char* msg);
int                     Graphics_DisplayWidth();
int                     Graphics_DisplayHeight();
int                     DisplayFrequency();
int                     DisplayColorDepth();
bool                    DisplayTest(int w, int h, int freq, int coldepth);
bool                    DisplaySet(int w, int h, int freq, int coldepth);
bool                    DisplaySetSize(int _w, int _h);
bool                    DisplaySetFrequency(int _freq);
bool                    DisplaySetColorDepth(int coldepth);
void                    DisplayReset();
int                     DisplayGetMouseX();
int                     DisplayGetMouseY();
void                    DisplaySetMouse(int _x, int _y);
void                    FINALIZE_Graphics_Display();
void                    InitFrameFences();
void                    FreeFrameFences();
void                    _HandleGraphicsCardSpecificFeatures();
void                    DoFrameTiming();
void                    ExitFullScreen();

void                    SetupD3DTexture(Texture* _pText);
void                    SetupD3DTextureIfInvalid(Texture* _pText);
IDirect3DVertexBuffer9* CreateVBuffer(void* pSrc, int count);

HRESULT                 GetDeviceIDFromHMonitor(HMONITOR hm, wchar_t* strDeviceID, int cchDeviceID);
HRESULT                 GetVideoMemoryViaWMI(HMONITOR hMonitor, DWORD* pdwAdapterRam);

#endif // _WIN32

#endif // __D3D_H__
