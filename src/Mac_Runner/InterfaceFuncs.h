#ifndef __MAC_RUNNER_INTERFACEFUNCS_H__
#define __MAC_RUNNER_INTERFACEFUNCS_H__

// ============================================================================
// Mac_Runner/InterfaceFuncs.h
// C-linkage Cocoa window, mouse, display, filesystem, and OpenGL bridge
// functions called by the C++ GameMaker engine core.
// ============================================================================

#ifdef __cplusplus
extern "C" {
#endif

void DisplayMainWindow(void);
void HideMouseCursor(void);
int  Display_Get_Visible_Rects(double x1, double y1, double x2, double y2, double** res);
void ShowMouseCursor(void);
void iDeleteDirectory(const char* path);
void SetWindowSize(int w, int h);
void SetWindowPosition(int x, int y);
void Window_Center(void);
void RemoveBeginingAndEndQuotes(const char* Src, char* Dst);
void PropagateCopyright(const char* CRight);
void PropagateGameName(const char* GameName);
int  GetWindowX(void);
int  GetWindowY(void);
void SetMousePosition(int x, int y);
void MacExitFullScreen(void);
void GraphicsResetM(void);
void CreateOpenGLContext(void);
void CallExtensionFunction(
    char*   classname,
    char*   _methodname,
    int     id,
    int     anumb,
    char**  strargs,
    double* dblargs,
    int*    argtypes);

#ifdef __cplusplus
}
#endif

#endif // __MAC_RUNNER_INTERFACEFUNCS_H__
