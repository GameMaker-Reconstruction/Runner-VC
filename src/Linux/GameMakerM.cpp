// ============================================================================
// Linux/GameMakerM.cpp
// Linux X11 / GLX process entry point (main), executable/save path helpers,
// splash screen rendering, X11 event dispatch, and restart loop.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <GL/gl.h>
#include <GL/glx.h>

#include "GameMaker.h"
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Platform/Linux/TFormM.h"
#include "Files/Runner/Runner_Form.h"

#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Debug/Linux/DialogBoxM.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Main.h"
#include "Files/Support/Support_File.h"


// Cross-module graphics & runtime externs verified against ELF symtab
extern int   g_DeviceWidth;
extern int   g_DeviceHeight;
extern int   g_RealDeviceWidth;
extern int   g_RealDeviceHeight;
extern bool  wind_busychanging;
extern bool  aborterror;
extern bool  g_OSPauseEventRaised;
extern char* g_pExecuteGame;

extern void GR_D3D_Start_Frame();
extern void GR_D3D_Finish_Frame(bool _flip);
extern void GR_Draw_Clear(TColor _col);
extern void GR_D3D_Set_View_Port(int _x, int _y, int _w, int _h);
extern void GR_D3D_Set_View_Area(float _x, float _y, float _w, float _h, float _angle);
extern bool GR_Window_Get_FullScreen();
extern void GR_Window_Set_FullScreen(bool _full);

// 24-byte splash quad vertex layout matching Graphics::AllocVerts(..., 24, 6)
struct SSplashVertex
{
    /* +0x0000 */ float  u;
    /* +0x0004 */ float  v;
    /* +0x0008 */ uint32 col;
    /* +0x000c */ float  x;
    /* +0x0010 */ float  y;
    /* +0x0014 */ float  z;
};
YY_LAYOUT_ASSERT(sizeof(SSplashVertex) == 24, "SSplashVertex size mismatch");

// ============================================================================
// Platform globals (Linux/GameMakerM.cpp:54-188)
// ============================================================================

float splash_projection[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};

GLuint      g_SplashTextureID     = 0;
GLuint      g_defaultFramebuffer  = 0;

const char* g_pSavePrePend        = NULL;
const char* g_pExeName            = NULL;
char        g_requestedExecutableFile[8192];
bool        g_bDoFlip             = true;

void*       g_pSplashTexture      = NULL;
int         g_Splash_SleepCounter = 0;
uint8*      g_pSplashMem          = NULL;
int         g_SplashSize          = 0;

static bool s_sleepLoopForce      = false;

// ============================================================================
// GetExeName (Linux/GameMakerM.cpp:96) — unmangled extern "C" in ELF
// ============================================================================
extern "C" const char* GetExeName()
{
    if (g_pExeName == NULL)
    {
        char buf[4096];
        ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
        if (len > 0)
        {
            buf[len] = '\0';
        }
        else
        {
            buf[0] = '\0';
        }
        dbg_csol.Output("ExeName= %s\n", buf);
        if (len <= 0)
        {
            g_pExeName = "";
        }
        else
        {
            size_t allocSize = (size_t)len + 1;
            char* pCopy = (char*)MemoryManager::Alloc(allocSize, __FILE__, __LINE__, true);
            strncpy(pCopy, buf, allocSize);
            g_pExeName = pCopy;
        }
    }
    return g_pExeName;
}

// ============================================================================
// GetFilePrePend / GetSavePrePend (Linux/GameMakerM.cpp:130-184)
// ============================================================================
const char* GetFilePrePend()
{
    return "assets/";
}

const char* GetSavePrePend()
{
    if (g_pSavePrePend == NULL)
    {
        char* pHome = getenv("HOME");
        if (pHome != NULL && g_pGameProjectName != NULL)
        {
            size_t projLen = strlen(g_pGameProjectName);
            if (projLen != 0)
            {
                size_t homeLen = strlen(pHome);
                char* pBuf = (char*)MemoryManager::Alloc(projLen + homeLen + 35, __FILE__, __LINE__, true);
                sprintf(pBuf, "%s/.config/%s//", pHome, g_pGameProjectName);
                g_pSavePrePend = pBuf;
                ForceDirectories(g_pSavePrePend);
                dbg_csol.Output("SavePrePend %s \n", g_pSavePrePend);
            }
        }
    }

    return (g_pSavePrePend != NULL) ? g_pSavePrePend : "";
}

// ============================================================================
// DrawLogo (Linux/GameMakerM.cpp:190)
// ============================================================================
void DrawLogo(int _n)
{
    if (g_pSplashMem != NULL)
    {
        if (_n < 0)
        {
            YYFree(g_pSplashMem);
            g_pSplashMem = NULL;
            return;
        }
    }
    else
    {
        int size = 0;
        g_pSplashMem = (uint8*)LoadSave::ReadBundleFile("splash.png", &size);
        if (g_pSplashMem == NULL)
        {
            fprintf(stderr, "Unable to load the splash file\n");
            exit(1);
        }

        ImageInfo info;
        g_pSplashTexture = Graphics::CreateTextureFromFile(
            g_pSplashMem, (uint32)size, &info, eTextureFormat_UnknownFormat, true);
    }

    float w = (float)g_DeviceWidth;
    float h = (float)g_DeviceHeight;

    GR_Draw_Clear(0xFF000000u);
    GR_D3D_Set_View_Port(0, 0, g_DeviceWidth, g_DeviceHeight);
    GR_D3D_Set_View_Area(0.0f, 0.0f, (float)g_DeviceWidth, (float)g_DeviceHeight, 0.0f);

    SSplashVertex* pV = (SSplashVertex*)Graphics::AllocVerts(ePrimType_TRILIST, g_pSplashTexture, sizeof(SSplashVertex), 6);

    // Triangle 1: TL -> TR -> BR
    pV[0].x = 0.0f; pV[0].y = 0.0f; pV[0].z = 1.0f; pV[0].col = 0xFFFFFFFFu; pV[0].u = 0.0f; pV[0].v = 0.0f;
    pV[1].x = w;    pV[1].y = 0.0f; pV[1].z = 1.0f; pV[1].col = 0xFFFFFFFFu; pV[1].u = 1.0f; pV[1].v = 0.0f;
    pV[2].x = w;    pV[2].y = h;    pV[2].z = 1.0f; pV[2].col = 0xFFFFFFFFu; pV[2].u = 1.0f; pV[2].v = 1.0f;

    // Triangle 2: BR -> BL -> TL
    pV[3].x = w;    pV[3].y = h;    pV[3].z = 1.0f; pV[3].col = 0xFFFFFFFFu; pV[3].u = 1.0f; pV[3].v = 1.0f;
    pV[4].x = 0.0f; pV[4].y = h;    pV[4].z = 1.0f; pV[4].col = 0xFFFFFFFFu; pV[4].u = 0.0f; pV[4].v = 1.0f;
    pV[5].x = 0.0f; pV[5].y = 0.0f; pV[5].z = 1.0f; pV[5].col = 0xFFFFFFFFu; pV[5].u = 0.0f; pV[5].v = 0.0f;
}

// ============================================================================
// Platform hooks (Linux/GameMakerM.cpp:257-313)
// ============================================================================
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
    FinalizeCurl();
}

void INITIALIZE_PlatformSpecific()
{
}

// ============================================================================
// SleepLoop (Linux/GameMakerM.cpp:314)
// Pumps X11 events and updates active modal dialogs while waiting.
// ============================================================================
void SleepLoop()
{
    bool done = false;
    while ((Run_Running || s_sleepLoopForce) && !done && !aborterror)
    {
        XEvent ev;
        while (XPending(GLWin.dpy) > 0)
        {
            XNextEvent(GLWin.dpy, &ev);
            if (ev.xany.window == g_DialogWin)
            {
                g_pDialogBox->HandleEvent(ev);
            }
            else if (ev.type == ClientMessage)
            {
                if ((Atom)ev.xclient.data.l[0] == g_wmDelete)
                {
                    dbg_csol.Output("Window closed\n");
                    Run_Running = false;
                }
            }
            else if (ev.type == Expose)
            {
                if (ev.xexpose.count == 0)
                {
                    Window rootRet = 0;
                    int winX = 0, winY = 0;
                    unsigned int mask = 0;
                    XQueryPointer(g_Display, g_Window, &rootRet, &rootRet,
                                  &g_IO_MouseX, &g_IO_MouseY, &winX, &winY, &mask);
                    if (GLWin.doubleBuffered)
                    {
                        glXSwapBuffers(GLWin.dpy, GLWin.win);
                    }
                }
            }
        }

        if (g_pDialogBox->mbActive)
        {
            g_pDialogBox->Update();
        }
        else
        {
            done = true;
        }

        if (GLWin.doubleBuffered)
        {
            glXSwapBuffers(GLWin.dpy, GLWin.win);
        }
    }
}

// ============================================================================
// remapMouseButton (Linux/GameMakerM.cpp:390)
// Maps X11 button numbers (1=left, 2=middle, 3=right, 4=wheel up, 5=wheel down)
// to GameMaker mouse button indices (1=left, 2=right, 3=middle, 4=wheel up, 5=wheel down).
// ============================================================================
int remapMouseButton(unsigned int button)
{
    static const int s_buttonMap[5] = { 1, 3, 2, 4, 5 };
    if (button >= 1 && button <= 5)
    {
        return s_buttonMap[button - 1];
    }
    return 0;
}

// ============================================================================
// main (Linux/GameMakerM.cpp:409)
// ============================================================================
int main(int argc, char** argv)
{
    dbg_csol.Output(
        "\n"
        "***************************************\n"
        "*     YoYo Games Linux Runner V1.3    *\n"
        "***************************************\t \n");

    g_pCommandLine = (char*)malloc(8192);
    g_pCommandLine[0] = '\0';

    for (int i = 1; i < argc; ++i)
    {
        strcat(g_pCommandLine, argv[i]);
        strcat(g_pCommandLine, " ");
    }

    if (strstr(g_pCommandLine, "-game") == NULL)
    {
        strcpy(g_requestedExecutableFile, "-game game.unx");
        strcat(g_pCommandLine, g_requestedExecutableFile);
    }
    dbg_csol.Output("CommandLine: %s\n", g_pCommandLine);

    const char* pExePath = ExtractFilePath(GetExeName());
    if (chdir(pExePath) != 0)
    {
        // Ignore directory change failure to match original runner behavior
    }

    g_ReStart = true;
    do
    {
        MemoryManager::Init();
        dbg_csol.Output("MemoryManager allocated: %d\n", MemoryManager::m_Total);

        ProcessCommandLine(g_pCommandLine);
        g_ReStart = false;

        if (!Init())
        {
            break;
        }

        BeginToEnd();

        if (g_IDE_Version == 1 || g_IDE_Version == 4 || LoadSave::BundleFileExists("splash.png"))
        {
            s_sleepLoopForce = true;
            for (int i = 0; i < 180; ++i)
            {
                GR_D3D_Start_Frame();
                DrawLogo(1);
                GR_D3D_Finish_Frame(true);
                SleepLoop();
            }
            DrawLogo(-1);
            s_sleepLoopForce = false;
        }

        while (Run_Running)
        {
            XEvent ev;
            while (XPending(GLWin.dpy) > 0)
            {
                XNextEvent(GLWin.dpy, &ev);
                if (ev.xany.window == g_DialogWin)
                {
                    g_pDialogBox->HandleEvent(ev);
                }
                else
                {
                    switch (ev.type)
                    {
                    case KeyPress:
                    {
                        KeySym key = 0;
                        XComposeStatus compose;
                        char chBuf[2] = { 0, 0 };
                        XLookupString(&ev.xkey, chBuf, 1, &key, &compose);
                        TCallback_FormKeyDown((uint32)key, 0, chBuf[0]);
                        TCallback_FormKeyPress((uint32)key, chBuf[0]);
                        if (key == XK_F11 && (g_InitialScreenFlags & 0x80) != 0)
                        {
                            GR_Window_Set_FullScreen(!GR_Window_Get_FullScreen());
                        }
                        break;
                    }

                    case KeyRelease:
                    {
                        bool isAutoRepeat = false;
                        if (XEventsQueued(g_Display, QueuedAfterReading) != 0)
                        {
                            XEvent nev;
                            XPeekEvent(g_Display, &nev);
                            if (nev.type == KeyPress &&
                                nev.xkey.time == ev.xkey.time &&
                                nev.xkey.keycode == ev.xkey.keycode)
                            {
                                XNextEvent(g_Display, &ev);
                                isAutoRepeat = true;
                            }
                        }
                        if (!isAutoRepeat)
                        {
                            KeySym key = 0;
                            XComposeStatus compose;
                            char chBuf[2] = { 0, 0 };
                            XLookupString(&ev.xkey, chBuf, 1, &key, &compose);
                            TCallback_FormKeyUp((uint32)key, 0, chBuf[0]);
                        }
                        break;
                    }

                    case ButtonPress:
                    {
                        g_IO_MouseX = ev.xbutton.x;
                        g_IO_MouseY = ev.xbutton.y;
                        int btn = remapMouseButton(ev.xbutton.button);
                        if (btn != 0)
                        {
                            TCallback_FormMouseDown(btn, ev.xbutton.x, ev.xbutton.y);
                        }
                        break;
                    }

                    case ButtonRelease:
                    {
                        g_IO_MouseX = ev.xbutton.x;
                        g_IO_MouseY = ev.xbutton.y;
                        int btn = remapMouseButton(ev.xbutton.button);
                        if (btn != 0)
                        {
                            TCallback_FormMouseUp(btn, ev.xbutton.x, ev.xbutton.y);
                        }
                        break;
                    }

                    case MotionNotify:
                    {
                        g_IO_MouseX = ev.xmotion.x;
                        g_IO_MouseY = ev.xmotion.y;
                        break;
                    }

                    case FocusIn:
                    {
                        g_bFocus = true;
                        break;
                    }

                    case FocusOut:
                    {
                        g_bFocus = false;
                        Window focusWin = 0;
                        int revertTo = 0;
                        XGetInputFocus(g_Display, &focusWin, &revertTo);
                        if (focusWin != g_Window)
                        {
                            g_OSPauseEventRaised = true;
                        }
                        break;
                    }

                    case Expose:
                    {
                        if (ev.xexpose.count == 0)
                        {
                            Window rootRet = 0;
                            int winX = 0, winY = 0;
                            unsigned int mask = 0;
                            XQueryPointer(g_Display, g_Window, &rootRet, &rootRet,
                                          &g_IO_MouseX, &g_IO_MouseY, &winX, &winY, &mask);
                            MainLoop_Process();
                            if (GLWin.doubleBuffered)
                            {
                                glXSwapBuffers(GLWin.dpy, GLWin.win);
                            }
                        }
                        break;
                    }

                    case ConfigureNotify:
                    {
                        if (((unsigned int)ev.xconfigure.width != GLWin.width ||
                             (unsigned int)ev.xconfigure.height != GLWin.height) &&
                            ev.xconfigure.window == g_Window)
                        {
                            GLWin.width        = (unsigned int)ev.xconfigure.width;
                            GLWin.height       = (unsigned int)ev.xconfigure.height;
                            g_DeviceWidth      = ev.xconfigure.width;
                            g_DeviceHeight     = ev.xconfigure.height;
                            g_ClientWidth      = ev.xconfigure.width;
                            g_ClientHeight     = ev.xconfigure.height;
                            g_RealDeviceWidth  = ev.xconfigure.width;
                            g_RealDeviceHeight = ev.xconfigure.height;
                            resizeGLScene((unsigned int)ev.xconfigure.width, (unsigned int)ev.xconfigure.height);
                            dbg_csol.Output("Window Size w=%d h=%d\n", g_RealDeviceWidth, g_RealDeviceHeight);
                            wind_busychanging  = false;
                        }
                        break;
                    }

                    case ClientMessage:
                    {
                        if ((Atom)ev.xclient.data.l[0] == g_wmDelete)
                        {
                            dbg_csol.Output("Window closed\n");
                            Run_Running = false;
                        }
                        break;
                    }

                    default:
                        break;
                    }
                }
            }

            if (g_pDialogBox->mbActive)
            {
                g_pDialogBox->Update();
            }

            MainLoop_Process();

            if (GLWin.doubleBuffered && g_bDoFlip)
            {
                glXSwapBuffers(GLWin.dpy, GLWin.win);
            }
        }

        Run_EndGame();
        EndOfGame();
        Quit();
        killGLWindow();
        g_Display = NULL;

        if (g_pExitGame_CMD != NULL)
        {
            g_pExecuteGame  = g_pExitGame_CMD;
            g_pExitGame_CMD = NULL;
        }

        RunGame();
        FINALIZE_Run_Global();
        g_FirstRun = false;
    }
    while (g_ReStart);

    return 0;
}
