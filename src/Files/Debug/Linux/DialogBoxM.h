#ifndef __DIALOGBOXM_H__
#define __DIALOGBOXM_H__

// ============================================================================
// Files/Debug/Linux/DialogBoxM.h
// Native X11 modal / asynchronous dialog box renderer for messages, questions,
// text input, login prompts, and code error dialogs on Linux.
// ============================================================================

#include <stddef.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "Platform/common.h"

typedef void (*DialogCallbackFn)(int);

// ============================================================================
// DialogBox (Files/Debug/Linux/DialogBoxM.h:15, sizeof == 452 / 0x1c4)
// ============================================================================

class DialogBox
{
public:
    enum EElementType
    {
        eEL_Button       = 0,
        eEL_InputField   = 1,
        eEL_TextField    = 2,
        eNumElementTypes = 3,
    };

    struct SElement
    {
        int          x;
        int          y;
        int          width;
        int          height;
        EElementType type;
        int          ID;
        char*        pszText;
        int          offset;
        bool         bFocus;
        bool         bPressed;
        bool         bDirty;
        bool         bCentre;
        bool         bPassword;

        void SetPressed(bool _bPressed)
        {
            if (bPressed != _bPressed)
            {
                bPressed = _bPressed;
                bDirty   = true;
            }
        }

        void SetFocus(bool _bFocus)
        {
            if (bFocus != _bFocus)
            {
                bFocus = _bFocus;
                bDirty = true;
            }
        }

        void Reset(EElementType _type);
    };

    Display*         mDisplay;
    Window           mDialogWin;
    GC               mGC;
    XFontStruct*     mFontInfo;

    SElement         mElements[10];
    int              mNumItems;
    DialogCallbackFn mpCallbackFn;

    SElement*        mpActiveInputField;
    int              mCursorPos;
    bool             mbCursorOn;
    int              mFlashTimer;
    bool             mbHasFocus;

    bool             mbActive;
    int              mWidth;
    int              mHeight;

    void InitWindow(Display* display, Window window, int width, int height);
    void Show(const char* pszTitle, bool bBlocking);
    void Close(int result);
    void Update();
    void HandleEvent(XEvent event);

    void ShowErrorForm(const char* pszMsg, DialogCallbackFn pCallbackFn, bool bShowIgnore);
    void ShowMessage(const char* pszCaption, const char* pszMsg, DialogCallbackFn pCallbackFn, bool bBlocking);
    void ShowQuestion(const char* _pCaption, const char* _pPrompt, DialogCallbackFn pCallbackFn, bool bBlocking);
    void ShowLogin(char* _username, char* _password, DialogCallbackFn pCallbackFn);
    void ShowInput(const char* _pCaption, const char* _pPrompt, char* _pInitialValue, DialogCallbackFn pCallbackFn, bool bBlocking);

private:
    void      Reset(int width, int height);
    void      AddButton(int x, int y, const char* pszText, int buttonID);
    SElement& AddInputField(int x, int y, char* pszInitialText);
    void      AddTextField(int x, int y, const char* pszText, bool bCentre);
    void      Refresh(bool bFullDraw);
    void      DrawButton(SElement& e);
    void      DrawInputField(SElement& e);
    void      DrawTextField(SElement& e);
    void      DrawCursor(bool bOn);

    void      HandleMotionEvent(int mx, int my);
    void      HandleButtonEvent(XButtonEvent event, bool bPress);
    bool      BoundsTest(SElement& e, int x, int y);
    void      HandleKeyEvent(XEvent event);
    void      HandleFocusEvent(bool bHasFocus);
};

// Global Linux dialog box instance (owned by Files/Platform/Linux/TFormM.cpp)
extern DialogBox* g_pDialogBox;

#endif // __DIALOGBOXM_H__
