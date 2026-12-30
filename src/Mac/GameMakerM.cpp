// ============================================================================
// Mac/GameMakerM.cpp
// macOS top-level engine lifecycle bridge (Mac_Startup, Mac_Process, Mac_End),
// splash screen resource helpers, and platform path/compression wrappers.
// ============================================================================

#include <stdlib.h>
#include <string.h>
#include <OpenGL/gl.h>

#include "GameMaker.h"
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/IO/LoadSave.h"
#include "Files/Platform/RomDisk.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Main.h"
#include "Mac/misc.h"

extern "C" {
extern int    g_argc;
extern char** g_argv;
}

extern bool g_PackageBuild;

// ============================================================================
// Platform globals
// ============================================================================

float splash_projection[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};

GLuint g_SplashTextureID = 0;
char   g_requestedExecutableFile[8192];
bool   g_bGetResolution  = true;

// ============================================================================
// Splash / Path / Platform Hooks
// ============================================================================

extern "C" void FreeSplash(void)
{
    glDeleteTextures(1, &g_SplashTextureID);
}

void* LoadHobbySplash(int& _splashSize)
{
    _splashSize = RomDisk::Size(17);
    return RomDisk::Load(17);
}

const char* GetFilePrePend()
{
    return sysGetFilePrePend();
}

const char* GetSavePrePend()
{
    return sysGetSavePrePend();
}

void DrawLogo(int _n)
{
    (void)_n;
}

bool ShouldDisplaySplash()
{
    return false;
}

void Terminate()
{
}

void ProcessMessages()
{
}

void FINALIZE_PlatformSpecific()
{
}

void INITIALIZE_PlatformSpecific()
{
}

// ============================================================================
// Cocoa AppDelegate C Lifecycle Bridge
// ============================================================================

extern "C" void Mac_End(void)
{
    if (!Run_Running)
    {
        Run_EndGame();
    }
    EndOfGame();
    Quit();
    RunGame();
    FINALIZE_Run_Global();
    g_InitFilePathBuffer = false;
}

extern "C" void Mac_Startup(void)
{
    dbg_csol.Output(
        "\n"
        "***************************************\n"
        "*     YoYo Games Mac Runner V0.1      *\n"
        "***************************************\t \n");

    if (!g_bLaunchedFromPlayer && g_pCommandLine == NULL)
    {
        int argc = g_argc;
        char** argv = g_argv;

        g_pCommandLine = (char*)malloc(8192);
        g_pCommandLine[0] = '\0';

        for (int n = 1; n < argc; ++n)
        {
            strcat(g_pCommandLine, argv[n]);
            strcat(g_pCommandLine, " ");
        }

        if (g_PackageBuild)
        {
            if (g_pGameName != NULL)
            {
                strcat(g_pCommandLine, "-game \"");
                strcat(g_pCommandLine, g_pGameName);
                strcat(g_pCommandLine, "\" ");
            }
            else
            {
                strcat(g_pCommandLine, "-game \"");
                strcat(g_pCommandLine, g_requestedExecutableFile);
                strcat(g_pCommandLine, "\" ");
            }

            if (g_DebugConsoleOutputFileName != NULL)
            {
                strcat(g_pCommandLine, "-debugoutput \"");
                strcat(g_pCommandLine, g_DebugConsoleOutputFileName);
                strcat(g_pCommandLine, "\" ");
            }

            if (g_ConsoleOutputFileName != NULL)
            {
                strcat(g_pCommandLine, "-output \"");
                strcat(g_pCommandLine, g_ConsoleOutputFileName);
                strcat(g_pCommandLine, "\" ");
            }

            dbg_csol.Output("CommandLine: %s\n", g_pCommandLine);
        }
    }

    MemoryManager::Init();
    dbg_csol.Output("MemoryManager allocated: %d\n", (int)MemoryManager::m_Total);
    dbg_csol.Output("Processing command line %s\n", g_pCommandLine);
    ProcessCommandLine(g_pCommandLine);

    if (Init())
    {
        BeginToEnd();
    }
}

extern "C" void Mac_Process(void)
{
    MainLoop_Process();
}

extern "C" int OSX_ExpandCompressedFile(
    char* _destLocalPath,
    char* _compressedFileName,
    char* _fileNamesExtracted,
    int   _fileNameStrLen,
    int   _maxFileNamesExtracted)
{
    return LoadSave::_ExpandCompressedFile(
        _destLocalPath,
        _compressedFileName,
        _fileNamesExtracted,
        _fileNameStrLen,
        _maxFileNamesExtracted);
}

extern "C" void OSX_GetSaveFileName(char* _name, int _size, const char* _pszFileName)
{
    LoadSave::_GetSaveFileName(_name, _size, _pszFileName);
}
