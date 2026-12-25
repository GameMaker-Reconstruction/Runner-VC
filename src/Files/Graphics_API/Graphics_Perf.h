#ifndef __GRAPHICS_PERF_H__
#define __GRAPHICS_PERF_H__

// ============================================================================
// Files/Graphics_API/Graphics_Perf.h
// Performance timing overlay, memory profiling bar renderer, and built-in
// debug bitmap font text output routines.
// ============================================================================

#include "Platform/common.h"

typedef unsigned int TColor;

// ============================================================================
// GraphicsPerf Static Utility Class (sizeof == 1)
// ============================================================================

class GraphicsPerf
{
public:
    static int64 ms_Time;
    static int64 ms_TimingOverflow;
    static float ms_Resolution;
    static bool  ms_Enable;
    static int   ms_DisplayFlags;

    static int   ms_minFPS;
    static int   ms_maxFPS;
    static int   ms_avgFPS;
    static int   ms_frameCount;
    static float ms_heightFont;

    static void Init();
    static void Quit();
    static void BeginFrame();
    static void EndFrame();
    static void Push(TColor _col, const char* _pName);
    static void Pop();
    static void BuildPerfDisplay();
    static void GenerateMemoryPerf();
    static void AddMemoryBar(int _count, uint32 _col, void* _pBase);
    static void DrawInstanceCount();
    static void HandleInput();

    static void BeginDebugDraw();
    static void EndDebugDraw();
    static void SetDebugFont();
    static void DisplayFPS(float _fps);
    static void DisplayVersionInfo();
    static void DisplayConsole();
    static void DisplayAudio();
    static void DisplayXBGameChat();
    static void DisplayAudioSync();
    static void RenderRectangle(float _x, float _y, float _w, float _h, uint32 _col);

    static int strwidth(const char* _pStr, int _len);

    static int Print(float _x, float _y, float _scaleX, float _scaleY, unsigned int _col, char* _pStr, int _len);
    static int printf(float _x, float _y, unsigned int _col, const char* _pFmt, ...);
    static int cprintf(float _y, float _width, unsigned int _col, const char* _pFmt, ...);
    static int oprintf(float _x, float _y, unsigned int _col, unsigned int _outlineCol, const char* _pFmt, ...);
    static int coprintf(float _y, unsigned int _col, unsigned int _outlineCol, const char* _pFmt, ...);
    static int oprintf_wrap(int _x, int _y, unsigned int _col, unsigned int _outlineCol, const char* _pFmt, ...);
    static int oprintf_wrap_decode(int _x, int _y, unsigned int _col, unsigned int _outlineCol, const char* _pFmt, ...);
};

YY_LAYOUT_ASSERT(sizeof(GraphicsPerf) == 1, "GraphicsPerf size mismatch");

// Performance counter globals defined in Graphics_Perf.cpp
extern int    g_DeviceWidth;
extern int    g_DeviceHeight;
extern int    g_MaxMemory;
extern bool   g_traceGFXOn;
extern int64  g_totalRenderTime;
extern int    g_numTextureSwaps;
extern int    g_numVertexBatches;
extern float  g_curRoomFPS;
extern int    g_Called;
extern int    g_numAllocVerts;
extern int    g_numAVvertbuff;
extern int    g_numAVlastpt;
extern int    g_numAVlasttex;
extern int    g_numAVlastvertsize;
extern int    g_numAVtristrip;
extern int    g_numAVtrifan;
extern int    g_numAVlinestrip;
extern int    g_numAVoutofspace;
extern int    g_numAVchangeflags;
extern int    g_numAVsampflags;

#endif // __GRAPHICS_PERF_H__
