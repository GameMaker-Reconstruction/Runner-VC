// ============================================================================
// Files/Graphics_API/Graphics_Perf.cpp
// Implements the frame performance profiler, timing bar & memory bar display,
// debug overlay touch/mouse sequence input, version banner, and built-in
// bitmap font text rendering (Print, printf, cprintf, oprintf, coprintf,
// oprintf_wrap, oprintf_wrap_decode).
// ============================================================================

#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/IO/IO_Main.h"
#include "Files/Platform/RomDisk.h"
#include "Files/Room/Room_Class.h"
#include "Files/Runner/YYFile.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics_API/Graphics_Perf.h"

// ============================================================================
// Local Profiling Structures (DWARF: SBlock == 28 bytes)
// ============================================================================

struct SBlock
{
    /* +0x0000 */ int64       TimeStart;
    /* +0x0008 */ int64       TimeStop;
    /* +0x0010 */ TColor      colour;
    /* +0x0014 */ int         unused;
    /* +0x0018 */ const char* pName;
};
YY_LAYOUT_ASSERT(sizeof(SBlock) == 28, "SBlock size mismatch");
YY_LAYOUT_ASSERT(offsetof(SBlock, TimeStart) == 0x00, "SBlock::TimeStart offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SBlock, TimeStop)  == 0x08, "SBlock::TimeStop offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SBlock, colour)    == 0x10, "SBlock::colour offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SBlock, pName)     == 0x18, "SBlock::pName offset mismatch");

struct SPerfBlock;

// ============================================================================
// External Runtime, Window, Projection, and Audio Debug Dependencies
// ============================================================================

extern "C" int64 Timing_Time();

extern int       GR_Window_Get_Region_Width();
extern int       GR_Window_Get_Region_Height();
extern bool      IO_Button_Released(int _btn, int _device);
extern void      YYAudioDrawDebug();
extern void      OggAudioSyncDrawDebug();

extern CRoom*    Run_Room;
extern bool      Run_Paused;
extern int       g_DefaultTextureStage;
extern bool      g_ProjIsOrtho;
extern float     g_ProjNear;
extern float     g_ProjFar;
extern int       g_GameFileSize;
extern YYHeader* g_pYYHeader;
extern int       g_GameVersionMajor;
extern int       g_GameVersionMinor;

// ============================================================================
// Class Static Definitions (Graphics::m_DrawAll, Texture::ms_pFirst, GraphicsPerf)
// ============================================================================

bool     Graphics::m_DrawAll        = true;
Texture* Texture::ms_pFirst         = NULL;

int64 GraphicsPerf::ms_Time           = 0;
int64 GraphicsPerf::ms_TimingOverflow = 0;
float GraphicsPerf::ms_Resolution     = 0.0f;
bool  GraphicsPerf::ms_Enable         = false;
int   GraphicsPerf::ms_DisplayFlags   = 2;
int   GraphicsPerf::ms_minFPS         = 0x7FFFFFFF;
int   GraphicsPerf::ms_maxFPS         = (int)0x80000000u;
int   GraphicsPerf::ms_avgFPS         = 30;
int   GraphicsPerf::ms_frameCount     = 0;
float GraphicsPerf::ms_heightFont     = 14.0f;

// ============================================================================
// File-Scope Globals & Verbatim 420-Byte Built-In Debug Font Table
// ============================================================================

bool        g_traceGFXOn         = false;
int64       g_totalRenderTime    = 0;
int         g_numTextureSwaps    = 0;
int         g_numVertexBatches   = 0;
float       g_curRoomFPS         = 0.0f;
int         g_Called             = 0;

int         g_numAllocVerts      = 0;
int         g_numAVvertbuff      = 0;
int         g_numAVlastpt        = 0;
int         g_numAVlasttex       = 0;
int         g_numAVlastvertsize  = 0;
int         g_numAVtristrip      = 0;
int         g_numAVtrifan        = 0;
int         g_numAVlinestrip     = 0;
int         g_numAVoutofspace    = 0;
int         g_numAVchangeflags   = 0;
int         g_numAVsampflags     = 0;

yyMatrix    g_old_projection;
yyMatrix    g_old_view;

int         g_DeviceWidth        = 640;
int         g_DeviceHeight       = 480;
int         g_MaxMemory          = 0x01800000; // 24 MB
int         g_MemoryPrims        = 0;
float       g_LastBarEdge        = 0.0f;
int         g_CurrentLineVertex  = 0;

SBlock      TimingData[1024];
SBlock*     TimingStack[20];
SPerfBlock* g_pPerfBlocks        = NULL;
int64*      g_ppPerfBlocks[400];
int         g_anumPerfBlocks[400];
int         g_numPerfBlocks      = 0;
bool        g_fWritePerfFile     = false;
int         SP                   = 0;
int         g_PerfCurrentBlock   = 0;

float unitmatrix[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};

float projection[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};

// Glyph entries for ASCII 32..136 (105 glyphs * 4 bytes: x, y, width, height)
uint8 GeneralFontTable[420] = {
    255,   2,   7,  13,   7,   2,   7,  13,  16,   2,   7,  13,  24,   2,  12,  13,
     37,   2,  10,  13,  48,   2,  15,  13,  64,   2,  11,  13,  76,   2,   9,  13,
     86,   2,   7,  13,  94,   2,   7,  13, 102,   2,  10,  13, 113,   2,  10,  13,
    124,   2,   7,  13, 132,   2,   5,  13, 138,   2,   6,  13, 145,   2,   9,  13,
      0,  17,  11,  13,  12,  17,  10,  13,  23,  17,  10,  13,  34,  17,   9,  13,
     45,  17,  11,  13,  57,  17,  10,  13,  68,  17,  10,  13,  79,  17,  10,  13,
     90,  17,  11,  13, 102,  17,  10,  13, 113,  17,   6,  13, 120,  17,   6,  13,
    127,  17,   9,  13, 137,  17,  10,  13, 148,  17,  10,  13, 159,  17,   9,  13,
      0,  32,  13,  13,  14,  32,  11,  13,  26,  32,  11,  13,  38,  32,  10,  13,
     49,  32,  11,  13,  61,  32,  10,  13,  72,  32,  10,  13,  83,  32,  10,  13,
     94,  32,  11,  13, 106,  32,   5,  13, 112,  32,   9,  13, 122,  32,  10,  13,
    133,  32,  10,  13, 144,  32,  12,  13, 157,  32,  12,  13, 170,  32,  11,  13,
      1,  48,  11,  15,  13,  48,  11,  15,  25,  48,  10,  15,  36,  48,  10,  15,
     47,  48,  10,  15,  58,  48,  11,  15,  70,  48,  10,  15,  81,  48,  15,  15,
     97,  48,  11,  15, 109,  48,  10,  15, 120,  48,  10,  15, 131,  48,   6,  15,
    138,  48,  11,  15, 150,  48,   6,  15, 157,  48,   9,  15, 167,  48,  10,  15,
      1,  65,   9,  14,  11,  65,   9,  14,  21,  65,  11,  14,  33,  65,   9,  14,
     43,  65,  10,  14,  54,  65,  11,  14,  66,  65,   8,  14,  75,  65,  10,  14,
     86,  65,  11,  14,  98,  65,   5,  14, 104,  65,   7,  14, 112,  65,   9,  14,
    123,  65,   5,  14, 129,  65,  15,  14, 145,  65,  10,  14, 156,  65,  10,  14,
      1,  81,  10,  15,  12,  81,  10,  15,  23,  81,   8,  15,  33,  81,   8,  15,
     42,  81,   8,  15,  52,  81,   8,  15,  62,  81,  11,  15,  74,  81,  13,  15,
     88,  81,  10,  15,  99,  81,  10,  15, 110,  81,   9,  15, 120,  81,   8,  15,
    129,  81,   4,  15, 134,  81,   8,  15, 143,  81,   8,  15, 152,  81,  14,  15,
     13, 104,  11,  13,  26, 104,  13,  13,  39, 104,  12,  13,  51, 104,  11,  13,
     66, 104,  18,  13,  86, 104,  12,  13, 100, 104,  16,  13, 118, 104,  14,  13,
    134, 103,  13,  13
};

void*  g_pDebugFont        = NULL;
int    g_BeginPerf         = 0;
bool   g_OldZEnable        = false;
bool   g_OldLightingEnable = false;
bool   g_OldFogState       = false;
uint32 g_OldCullMode       = 0;

int    g_PerfDebugSeq[7]  = { 0x00010000, 0x00020505, 0x00010009, 0x00020505, 0x00010909, 0x00020505, 0x00010900 };
int    g_PerfDebugSeq2[8] = { 0x00010000, 0x00010000, 0x00010009, 0x00010009, 0x00010909, 0x00010909, 0x00010900, 0x00010900 };
int    g_PerfDebugCount   = 0;
int    g_PerfPosX         = 0;
int    g_PerfPosY         = 0;

static const int kPerfCenterX = (int)0x81234567u; // -2128394905

// ============================================================================
// Free Helper Functions
// ============================================================================

bool CheckSequence(int* _pCount, int* _pSequence, int _max)
{
    int gx = (int)(((float)g_PerfPosX / (float)GR_Window_Get_Region_Width()) * 10.0f);
    int gy = (int)(((float)g_PerfPosY / (float)GR_Window_Get_Region_Height()) * 10.0f);
    if ((gx < 0) || (gy < 0) || (gx > 9) || (gy > 9))
    {
        return false;
    }

    int entry = _pSequence[g_PerfDebugCount];
    int tx  = entry & 0xFF;
    int ty  = (entry >> 8) & 0xFF;
    int tol = (entry >> 16) & 0xFF;

    int dx = gx - tx;
    if (dx < 0)
        dx = -dx;
    int dy = gy - ty;
    if (dy < 0)
        dy = -dy;

    if ((dx <= tol) && (dy <= tol))
    {
        int next = *_pCount + 1;
        if (next == _max)
        {
            *_pCount = 0;
            return true;
        }
        *_pCount = next;
        return false;
    }

    *_pCount = 0;
    return false;
}

bool CheckInRect(int _x, int _y, int _w, int _h)
{
    if ((g_PerfPosX > _x) && (g_PerfPosX < (_x + _w))
        && (g_PerfPosY > _y) && (g_PerfPosY < (_y + _h)))
    {
        return true;
    }
    return false;
}

void AddPerfBar(SVertex* pVert, float l, float r, unsigned int color)
{
    pVert[0].u = 0.0f; pVert[0].v = 0.0f; pVert[0].color = color; pVert[0].x = l; pVert[0].y = 10.0f; pVert[0].z = 0.5f;
    pVert[1].u = 0.0f; pVert[1].v = 0.0f; pVert[1].color = color; pVert[1].x = r; pVert[1].y = 10.0f; pVert[1].z = 0.5f;
    pVert[2].u = 0.0f; pVert[2].v = 0.0f; pVert[2].color = color; pVert[2].x = r; pVert[2].y = 20.0f; pVert[2].z = 0.5f;
    pVert[3].u = 0.0f; pVert[3].v = 0.0f; pVert[3].color = color; pVert[3].x = r; pVert[3].y = 20.0f; pVert[3].z = 0.5f;
    pVert[4].u = 0.0f; pVert[4].v = 0.0f; pVert[4].color = color; pVert[4].x = l; pVert[4].y = 20.0f; pVert[4].z = 0.5f;
    pVert[5].u = 0.0f; pVert[5].v = 0.0f; pVert[5].color = color; pVert[5].x = l; pVert[5].y = 10.0f; pVert[5].z = 0.5f;
}

// ============================================================================
// GraphicsPerf Lifecycle & Profiling Scope Stack
// ============================================================================

void GraphicsPerf::Init()
{
    ms_Resolution = 66666.664f;
    SP = 0;
    if (g_pDebugFont == NULL)
    {
        g_pDebugFont = RomDisk::LoadTexture(15);
    }
    g_BeginPerf = 0;
    ms_heightFont = (float)(GeneralFontTable[131] + 2);
}

void GraphicsPerf::Quit()
{
    dbg_csol.Output("---------------------------------------------------------------\n");
    dbg_csol.Output("minFPS, maxFPS, avgFPS\n");
    int minF = (ms_minFPS == 0x7FFFFFFF) ? ms_avgFPS : ms_minFPS;
    int maxF = (ms_maxFPS == (int)0x80000000u) ? ms_avgFPS : ms_maxFPS;
    dbg_csol.Output("%d, %d, %d\n", minF, maxF, ms_avgFPS);
    dbg_csol.Output("---------------------------------------------------------------\n");
}

void GraphicsPerf::BeginFrame()
{
    SP                  = 0;
    g_BeginPerf         = 1;
    ms_Time             = Timing_Time();
    g_PerfCurrentBlock  = 0;
    g_CurrentLineVertex = 0;
    g_numTextureSwaps   = 0;
    g_numVertexBatches  = 0;
    g_numAllocVerts     = 0;
    g_numAVvertbuff     = 0;
    g_numAVlastpt       = 0;
    g_numAVlasttex      = 0;
    g_numAVlastvertsize = 0;
    g_numAVtristrip     = 0;
    g_numAVtrifan       = 0;
    g_numAVlinestrip    = 0;
    g_numAVoutofspace   = 0;
    g_numAVchangeflags  = 0;
    g_numAVsampflags    = 0;

    Push(0xFF000080u, "Total");
}

void GraphicsPerf::Push(TColor _colour, const char* _pName)
{
    if (g_BeginPerf == 0)
    {
        BeginFrame();
    }
    if ((unsigned int)g_PerfCurrentBlock <= 0x3FFu)
    {
        SBlock* pBlk = &TimingData[g_PerfCurrentBlock++];
        TimingStack[SP] = pBlk;
        pBlk->TimeStart = Timing_Time();
        pBlk->colour    = _colour;
        pBlk->pName     = _pName;
        ++SP;
    }
}

void GraphicsPerf::Pop()
{
    if (SP > 0)
    {
        --SP;
        TimingStack[SP]->TimeStop = Timing_Time();
    }
}

void GraphicsPerf::BeginDebugDraw()
{
    g_States.SaveStates();
    g_OldZEnable        = (g_States.GetRenderState(eRenderState_ZEnable) != 0);
    g_OldCullMode       = g_States.GetRenderState(eRenderState_CullMode);
    g_OldLightingEnable = (g_States.GetRenderState(eRenderState_Lighting) != 0);
    g_OldFogState       = (g_States.GetRenderState(eRenderState_FogEnable) != 0);

    int w = g_DeviceWidth;
    int h = g_DeviceHeight;

    Graphics::GetMatrix(eM_Projection, g_old_projection.m);
    Graphics::GetMatrix(eM_View, g_old_view.m);

    yyMatrix viewMat;
    viewMat.Unit();
    viewMat._41 = (float)(-(w / 2)) - (1.0f / (float)w);
    viewMat._42 = (float)(-(h / 2)) + (1.0f / (float)h);
    viewMat._43 = 16000.0f;

    g_ProjIsOrtho = true;
    g_ProjNear    = 1.0f;
    g_ProjFar     = 32000.0f;

    yyMatrix::OrthoLH((yyMatrix*)projection, (float)w, (float)(-h), 1.0f, 32000.0f);

    Graphics::SetMatrix(eM_World, unitmatrix);
    Graphics::SetMatrix(eM_View, viewMat.m);
    Graphics::SetMatrix(eM_Projection, projection);

    g_States.SetRenderState(eRenderState_CullMode, eCull_NoCulling);
    g_States.SetRenderState(eRenderState_ZEnable, 0);
    g_States.SetRenderState(eRenderState_Lighting, 0);
    g_States.SetRenderState(eRenderState_FogEnable, 0);
    g_States.SetRenderState(eRenderState_AlphaBlendEnable, 1);

    Graphics::SetTexture(g_DefaultTextureStage, g_pDebugFont);
}

void GraphicsPerf::SetDebugFont()
{
    Graphics::SetTexture(g_DefaultTextureStage, g_pDebugFont);
}

void GraphicsPerf::EndDebugDraw()
{
    Graphics::SetTexture(g_DefaultTextureStage, NULL);
    g_States.SetRenderState(eRenderState_CullMode, g_OldCullMode);
    g_States.SetRenderState(eRenderState_ZEnable, g_OldZEnable ? 1u : 0u);
    g_States.SetRenderState(eRenderState_Lighting, g_OldLightingEnable ? 1u : 0u);
    g_States.SetRenderState(eRenderState_FogEnable, g_OldFogState ? 1u : 0u);
    g_States.SetRenderState(eRenderState_AlphaBlendEnable, 1);
    Graphics::SetMatrix(eM_View, g_old_view.m);
    Graphics::SetMatrix(eM_Projection, g_old_projection.m);
    g_States.RestoreStates();
}

void GraphicsPerf::EndFrame()
{
    if (g_BeginPerf == 0)
    {
        BeginFrame();
    }

    Pop();
    SP = 0;

    float totalTime = (float)(TimingData[0].TimeStop - TimingData[0].TimeStart + ms_TimingOverflow);
    float rawTime   = (float)(TimingData[0].TimeStop - TimingData[0].TimeStart);
    int   fps       = (int)(1000000.0f / totalTime);

    if (ms_frameCount >= 101)
    {
        if (fps < ms_minFPS)
            ms_minFPS = fps;
        if (fps > ms_maxFPS)
            ms_maxFPS = fps;
        ms_avgFPS = (fps + ms_avgFPS) / 2;
    }
    ++ms_frameCount;

    HandleInput();
    BeginDebugDraw();

    g_curRoomFPS = 1000000.0f / rawTime;

    if ((ms_DisplayFlags & 2) != 0)
    {
        DisplayFPS((float)fps);
    }
    if ((ms_DisplayFlags & 1) != 0)
    {
        DisplayVersionInfo();
    }
    if ((ms_DisplayFlags & 0x10) != 0)
    {
        DisplayAudio();
    }
    if ((ms_DisplayFlags & 0x20) != 0)
    {
        DisplayAudioSync();
    }

    EndDebugDraw();
    g_BeginPerf = 0;
}

void GraphicsPerf::HandleInput()
{
    int r_width  = g_DeviceWidth;
    int r_height = g_DeviceHeight;

    if (Run_Room != NULL)
    {
        r_width  = Run_Room->r_width;
        r_height = Run_Room->r_height;
        if (Run_Room->r_enableviews)
        {
            CViewGM* pView = Run_Room->r_view[0];
            if (pView->visible)
            {
                r_width  = pView->wport;
                r_height = pView->hport;
            }
        }
    }

    g_PerfPosX = (g_MouseX * r_width) / g_DeviceWidth;
    g_PerfPosY = (g_MouseY * r_height) / g_DeviceHeight;

    if ((ms_DisplayFlags & 1) != 0)
    {
        if (IO_Button_Released(1, 0))
        {
            int rw = GR_Window_Get_Region_Width();
            if (CheckInRect(rw - 80, 80, 64, 16))
            {
                ms_DisplayFlags &= ~9;
            }
        }

        if ((ms_DisplayFlags & 8) != 0)
        {
            if (IO_Button_Released(1, 0))
            {
                if (CheckInRect(10, 10, 64, 16))
                {
                    ms_DisplayFlags ^= 2;
                }
                else if (CheckInRect(10, 30, 64, 16))
                {
                    ms_DisplayFlags ^= 0x10;
                }
            }
        }
        else if (IO_Button_Released(1, 0) && CheckSequence(&g_PerfDebugCount, g_PerfDebugSeq2, 8))
        {
            ms_DisplayFlags |= 8;
        }
    }
    else if (IO_Button_Released(1, 0) && CheckSequence(&g_PerfDebugCount, g_PerfDebugSeq, 7))
    {
        ms_DisplayFlags |= 1;
    }
}

// ============================================================================
// Overlay Renderers
// ============================================================================

void GraphicsPerf::DisplayFPS(float _fps)
{
    BuildPerfDisplay();
    oprintf(0.0f, 0.0f, 0xFF000000u, 0xFFFFFFFFu, "%dfps\t\t(%d)(%d)", (int)_fps, g_numTextureSwaps, g_numVertexBatches);
}

void GraphicsPerf::DisplayVersionInfo()
{
    float regionW = (float)GR_Window_Get_Region_Width();
    RenderRectangle(0.0f, 0.0f, regionW, 100.0f, 0xC0000000u);

    cprintf(40.0f, regionW, 0xFFFFFFFFu, "YoYo Games Runner v%d.%d(%d)[%s]%c",
            1, 0, 999, "r32908", g_CrackDetected ? '*' : ' ');

    if (g_pYYHeader != NULL)
    {
        const char* pName = (g_pYYHeader->pName != 0)
            ? (const char*)(g_pWADBaseAddress + g_pYYHeader->pName)
            : NULL;
        cprintf(54.0f, regionW, 0xFFFFFFFFu, "Game : %s v%d.%d", pName, g_GameVersionMajor, g_GameVersionMinor);
    }

    printf((float)(GR_Window_Get_Region_Width() - 80), 80.0f, 0xFFFFFFFFu, "CLOSE");

    if ((ms_DisplayFlags & 8) != 0)
    {
        printf(10.0f, 10.0f, 0xFFFFFFFFu, ((ms_DisplayFlags & 2) != 0) ? "FPS : ON" : "FPS : OFF");
        printf(10.0f, 30.0f, 0xFFFFFFFFu, ((ms_DisplayFlags & 0x10) != 0) ? "AUDIO : ON" : "AUDIO : OFF");
    }
}

void GraphicsPerf::DisplayConsole()
{
}

void GraphicsPerf::DisplayAudio()
{
    YYAudioDrawDebug();
}

void GraphicsPerf::DisplayXBGameChat()
{
}

void GraphicsPerf::DisplayAudioSync()
{
    OggAudioSyncDrawDebug();
}

void GraphicsPerf::RenderRectangle(float _x, float _y, float _w, float _h, uint32 _color)
{
    SVertex* pVert = (SVertex*)Graphics::AllocVerts(ePrimType_TRISTRIP, NULL, sizeof(SVertex), 4);

    pVert[0].u = 0.0f; pVert[0].v = 0.0f; pVert[0].color = _color; pVert[0].x = _x;      pVert[0].y = _y + _h; pVert[0].z = 0.0f;
    pVert[1].u = 0.0f; pVert[1].v = 0.0f; pVert[1].color = _color; pVert[1].x = _x;      pVert[1].y = _y;      pVert[1].z = 0.0f;
    pVert[2].u = 0.0f; pVert[2].v = 0.0f; pVert[2].color = _color; pVert[2].x = _x + _w; pVert[2].y = _y + _h; pVert[2].z = 0.0f;
    pVert[3].u = 0.0f; pVert[3].v = 0.0f; pVert[3].color = _color; pVert[3].x = _x + _w; pVert[3].y = _y;      pVert[3].z = 0.0f;
}

void GraphicsPerf::BuildPerfDisplay()
{
    if (Run_Paused)
    {
        return;
    }

    SVertex* pVert = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, NULL, sizeof(SVertex), (g_PerfCurrentBlock + 1) * 6);
    float regionW = (float)GR_Window_Get_Region_Width();

    float totalW = ((float)g_totalRenderTime / ms_Resolution) * regionW;
    AddPerfBar(pVert, 0.0f, totalW, 0xFFFFFFFFu);
    pVert += 6;

    for (int i = 0; i < g_PerfCurrentBlock; ++i)
    {
        float l = ((float)(TimingData[i].TimeStart - ms_Time) / ms_Resolution) * regionW;
        float r = ((float)(TimingData[i].TimeStop  - ms_Time) / ms_Resolution) * regionW;
        AddPerfBar(pVert, l, r, TimingData[i].colour);
        pVert += 6;
    }

    SVertex* pLines = (SVertex*)Graphics::AllocVerts(ePrimType_LINELIST, NULL, sizeof(SVertex), 10);
    int step = (int)regionW / 4;
    for (int i = 0; i < 5; ++i)
    {
        float x = (float)(i * step);
        pLines[0].u = 0.0f; pLines[0].v = 0.0f; pLines[0].color = 0xFFFFFFFFu; pLines[0].x = x; pLines[0].y = 8.0f;  pLines[0].z = 0.4f;
        pLines[1].u = 0.0f; pLines[1].v = 0.0f; pLines[1].color = 0xFFFFFFFFu; pLines[1].x = x; pLines[1].y = 20.0f; pLines[1].z = 0.4f;
        pLines += 2;
    }
}

void GraphicsPerf::AddMemoryBar(int _size, uint32 _colour, void* _pVert)
{
    SVertex* pVert = (SVertex*)_pVert;
    float frac = (1.0f / (float)g_MaxMemory) * (float)_size;
    float right = ((float)GR_Window_Get_Region_Width() * frac) + g_LastBarEdge;
    float left  = g_LastBarEdge;

    pVert[0].u = 0.0f; pVert[0].v = 0.0f; pVert[0].color = _colour; pVert[0].x = left;  pVert[0].y = 30.0f; pVert[0].z = 0.5f;
    pVert[1].u = 0.0f; pVert[1].v = 0.0f; pVert[1].color = _colour; pVert[1].x = right; pVert[1].y = 30.0f; pVert[1].z = 0.5f;
    pVert[2].u = 0.0f; pVert[2].v = 0.0f; pVert[2].color = _colour; pVert[2].x = right; pVert[2].y = 40.0f; pVert[2].z = 0.5f;
    pVert[3].u = 0.0f; pVert[3].v = 0.0f; pVert[3].color = _colour; pVert[3].x = right; pVert[3].y = 40.0f; pVert[3].z = 0.5f;
    pVert[4].u = 0.0f; pVert[4].v = 0.0f; pVert[4].color = _colour; pVert[4].x = left;  pVert[4].y = 40.0f; pVert[4].z = 0.5f;
    pVert[5].u = 0.0f; pVert[5].v = 0.0f; pVert[5].color = _colour; pVert[5].x = left;  pVert[5].y = 30.0f; pVert[5].z = 0.5f;

    g_MemoryPrims += 2;
    g_LastBarEdge = right;
}

void GraphicsPerf::GenerateMemoryPerf()
{
    while ((size_t)g_MaxMemory < MemoryManager::m_Total)
    {
        g_MaxMemory *= 3;
    }

    g_MemoryPrims = 0;
    g_LastBarEdge = 0.0f;

    SVertex* pVert = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, NULL, sizeof(SVertex), 24);
    AddMemoryBar(g_GameFileSize, 0xFFFF0000u, pVert);
    AddMemoryBar((int)MemoryManager::m_StandardSize - g_GameFileSize, 0xFF00FF00u, pVert + 6);
    AddMemoryBar((int)(MemoryManager::m_InUse - MemoryManager::m_StandardSize), 0xFFFFFF00u, pVert + 12);
    AddMemoryBar((int)(MemoryManager::m_Total - MemoryManager::m_InUse), 0xFF808080u, pVert + 18);
}

// ============================================================================
// Built-In Bitmap Font Measurement & Rendering
// ============================================================================

static inline int GlyphWidth(unsigned char ch)
{
    int idx = (int)ch - 32;
    if ((idx < 0) || (idx >= 105))
    {
        return 0;
    }
    return (int)GeneralFontTable[4 * idx + 2];
}

int GraphicsPerf::strwidth(const char* pStr, int _length)
{
    int w = 0;
    int i = 0;
    while ((pStr[i] != '\0') && (i < _length))
    {
        w += GlyphWidth((unsigned char)pStr[i]);
        ++i;
    }
    return w;
}

int GraphicsPerf::Print(float x, float y, float _xscale, float _yscale, unsigned int ARGB, char* pStr, int length)
{
    int slen = (int)strlen(pStr);
    if (slen > length)
    {
        slen = length;
    }

    SVertex* pVert = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, g_pDebugFont, sizeof(SVertex), slen * 6);

    float curX  = (float)(int)x;
    float baseY = (float)(int)y;
    int freed   = 0;
    int idx     = 0;

    while ((pStr[idx] != '\0') && (idx < length))
    {
        unsigned char ch = (unsigned char)pStr[idx++];
        if (ch == '\t')
        {
            int tabCol = (int)((curX + 63.0f) * (1.0f / 64.0f));
            curX = (float)tabCol * 64.0f;
            freed += 6;
            continue;
        }

        int gIdx = (int)ch - 32;
        if ((ch == ' ') || (gIdx < 0) || (gIdx >= 105))
        {
            float gw = (gIdx >= 0 && gIdx < 105) ? (float)GeneralFontTable[4 * gIdx + 2] : 0.0f;
            curX += gw * _xscale;
            freed += 6;
            continue;
        }

        float gx = (float)GeneralFontTable[4 * gIdx + 0];
        float gy = (float)GeneralFontTable[4 * gIdx + 1];
        float gw = (float)GeneralFontTable[4 * gIdx + 2];
        float gh = (float)GeneralFontTable[4 * gIdx + 3];

        float u1 = gx * (1.0f / 256.0f);
        float v1 = gy * (1.0f / 128.0f);
        float u2 = u1 + (gw * (1.0f / 256.0f));
        float v2 = v1 + (gh * (1.0f / 128.0f));

        float x1 = curX;
        float x2 = curX + gw * _xscale;
        float y1 = baseY;
        float y2 = baseY + gh * _yscale;

        pVert[0].u = u1; pVert[0].v = v1; pVert[0].color = ARGB; pVert[0].x = x1; pVert[0].y = y1; pVert[0].z = 0.7f;
        pVert[1].u = u2; pVert[1].v = v1; pVert[1].color = ARGB; pVert[1].x = x2; pVert[1].y = y1; pVert[1].z = 0.7f;
        pVert[2].u = u2; pVert[2].v = v2; pVert[2].color = ARGB; pVert[2].x = x2; pVert[2].y = y2; pVert[2].z = 0.7f;
        pVert[3].u = u2; pVert[3].v = v2; pVert[3].color = ARGB; pVert[3].x = x2; pVert[3].y = y2; pVert[3].z = 0.7f;
        pVert[4].u = u1; pVert[4].v = v2; pVert[4].color = ARGB; pVert[4].x = x1; pVert[4].y = y2; pVert[4].z = 0.7f;
        pVert[5].u = u1; pVert[5].v = v1; pVert[5].color = ARGB; pVert[5].x = x1; pVert[5].y = y1; pVert[5].z = 0.7f;

        pVert += 6;
        curX = x2;
    }

    if (freed != 0)
    {
        Graphics::FreeVerts(freed);
    }

    return (int)(curX - x);
}

int GraphicsPerf::printf(float x, float y, unsigned int ARGB, const char* pString, ...)
{
    char buf[2048];
    va_list args;
    va_start(args, pString);
    vsprintf(buf, pString, args);
    va_end(args);
    return Print(x, y, 1.0f, 1.0f, ARGB, buf, INT_MAX);
}

int GraphicsPerf::cprintf(float y, float w, unsigned int ARGB, const char* pString, ...)
{
    char buf[2048];
    va_list args;
    va_start(args, pString);
    vsprintf(buf, pString, args);
    va_end(args);

    int sw = strwidth(buf, INT_MAX);
    float x = ((w + 1.0f) - (float)sw) * 0.5f;
    return Print(x, y, 1.0f, 1.0f, ARGB, buf, INT_MAX);
}

int GraphicsPerf::oprintf(float x, float y, unsigned int _oARGB, unsigned int _cARGB, const char* pString, ...)
{
    if (pString == NULL)
    {
        return 0;
    }

    char buf[2048];
    va_list args;
    va_start(args, pString);
    vsprintf(buf, pString, args);
    va_end(args);

    Print(x - 1.0f, y - 1.0f, 1.0f, 1.0f, _oARGB, buf, INT_MAX);
    Print(x + 1.0f, y - 1.0f, 1.0f, 1.0f, _oARGB, buf, INT_MAX);
    Print(x - 1.0f, y + 1.0f, 1.0f, 1.0f, _oARGB, buf, INT_MAX);
    Print(x + 1.0f, y + 1.0f, 1.0f, 1.0f, _oARGB, buf, INT_MAX);
    return Print(x, y, 1.0f, 1.0f, _cARGB, buf, INT_MAX) + 2;
}

int GraphicsPerf::coprintf(float y, unsigned int _oARGB, unsigned int _cARGB, const char* pString, ...)
{
    int sw = strwidth(pString, INT_MAX);
    float x = (float)((g_DeviceWidth + 1 - sw) / 2);
    return oprintf(x, y, _oARGB, _cARGB, pString);
}

static int _oprintf_wrap_impl(int x, int y, unsigned int _oARGB, unsigned int _cARGB, char* s, bool countCalls)
{
    if (s[0] == '\0')
    {
        return 0;
    }

    int maxW = g_DeviceWidth - 4;
    int pos = 0;
    int lastNonSpace = -1;
    int lastSpace    = -1;
    int lastWidth    = 0;

    while (true)
    {
        while ((s[pos] == '\n') || (s[pos] == ' '))
        {
            ++pos;
        }

        if ((s[pos] == '\0') || (maxW < 0))
        {
            return 0;
        }

        int lineStart = pos;
        int curWidth  = 0;
        int spaceWidth = -1;
        int prevIdx   = -1;
        int curIdx    = pos;
        bool overflow = false;

        while (true)
        {
            unsigned char ch = (unsigned char)s[curIdx];
            if (ch == '\n')
            {
                lastNonSpace = -1;
                lastSpace    = curIdx;
                spaceWidth   = curWidth;
                overflow     = false;
                break;
            }

            bool isBreakSpace = (ch == ' ') && (lastNonSpace > 0);
            if (isBreakSpace)
            {
                lastSpace    = curIdx;
                lastNonSpace = -1;
                spaceWidth   = curWidth;
            }
            if (ch != ' ')
            {
                lastNonSpace = curIdx;
            }

            curWidth += GlyphWidth(ch);
            int nextIdx = curIdx + 1;
            overflow = (curWidth > maxW);

            if ((s[nextIdx] != '\0') && !overflow)
            {
                prevIdx = curIdx;
                curIdx  = nextIdx;
                continue;
            }
            prevIdx = curIdx;
            curIdx  = nextIdx;
            break;
        }

        int endIdx = overflow ? prevIdx : curIdx;
        if (curWidth == 0)
        {
            return 0;
        }

        int cutIdx = endIdx;
        int cutW   = curWidth;
        char endCh = s[endIdx];
        if ((endCh != '\0') && (endCh != '\n') && (endCh != ' '))
        {
            cutIdx = lastSpace;
            cutW   = spaceWidth;
        }

        int drawX = (x == kPerfCenterX) ? ((maxW - cutW) / 2) : x;
        int len   = cutIdx - lineStart;
        char* pLine = &s[lineStart];

        if (_oARGB != 0)
        {
            GraphicsPerf::Print((float)(drawX - 1), (float)y,        1.0f, 1.0f, _oARGB, pLine, len);
            GraphicsPerf::Print((float)(drawX + 1), (float)y,        1.0f, 1.0f, _oARGB, pLine, len);
            GraphicsPerf::Print((float)drawX,       (float)y - 1.0f, 1.0f, 1.0f, _oARGB, pLine, len);
            GraphicsPerf::Print((float)drawX,       (float)y + 2.0f, 1.0f, 1.0f, _oARGB, pLine, len);
        }
        GraphicsPerf::Print((float)drawX, (float)y, 1.0f, 1.0f, _cARGB, pLine, len);

        if (countCalls)
        {
            ++g_Called;
        }

        y += GeneralFontTable[131] + 2;
        pos = cutIdx;
        lastWidth = cutW;

        if (s[pos] == '\0')
        {
            return lastWidth;
        }
    }
}

int GraphicsPerf::oprintf_wrap(int x, int y, unsigned int _oARGB, unsigned int _cARGB, const char* pString, ...)
{
    if (pString == NULL)
    {
        return 0;
    }

    char buf[2048];
    va_list args;
    va_start(args, pString);
    vsprintf(buf, pString, args);
    va_end(args);

    return _oprintf_wrap_impl(x, y, _oARGB, _cARGB, buf, false);
}

int GraphicsPerf::oprintf_wrap_decode(int x, int y, unsigned int _oARGB, unsigned int _cARGB, const char* pString, ...)
{
    if (pString == NULL)
    {
        return 0;
    }

    char decodedFmt[2048];
    int i = 0;
    while (pString[i] != '\0')
    {
        decodedFmt[i] = (char)(pString[i] ^ 0x1A);
        ++i;
    }
    decodedFmt[i] = '\0';

    char buf[2048];
    va_list args;
    va_start(args, pString);
    vsprintf(buf, decodedFmt, args);
    va_end(args);

    return _oprintf_wrap_impl(x, y, _oARGB, _cARGB, buf, true);
}
