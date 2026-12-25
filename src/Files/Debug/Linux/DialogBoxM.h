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
        /* +0x0000 */ int          x;
        /* +0x0004 */ int          y;
        /* +0x0008 */ int          width;
        /* +0x000c */ int          height;
        /* +0x0010 */ EElementType type;
        /* +0x0014 */ int          ID;
        /* +0x0018 */ char*        pszText;
        /* +0x001c */ int          offset;
        /* +0x0020 */ bool         bFocus;
        /* +0x0021 */ bool         bPressed;
        /* +0x0022 */ bool         bDirty;
        /* +0x0023 */ bool         bCentre;
        /* +0x0024 */ bool         bPassword;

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

    /* +0x0000 */ Display*         mDisplay;
    /* +0x0004 */ Window           mDialogWin;
    /* +0x0008 */ GC               mGC;
    /* +0x000c */ XFontStruct*     mFontInfo;

    /* +0x0010 */ SElement         mElements[10];
    /* +0x01a0 */ int              mNumItems;
    /* +0x01a4 */ DialogCallbackFn mpCallbackFn;

    /* +0x01a8 */ SElement*        mpActiveInputField;
    /* +0x01ac */ int              mCursorPos;
    /* +0x01b0 */ bool             mbCursorOn;
    /* +0x01b4 */ int              mFlashTimer;
    /* +0x01b8 */ bool             mbHasFocus;

    /* +0x01b9 */ bool             mbActive;
    /* +0x01bc */ int              mWidth;
    /* +0x01c0 */ int              mHeight;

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

YY_LAYOUT_ASSERT(sizeof(DialogBox::EElementType) == 4,                           "DialogBox::EElementType size mismatch");
YY_LAYOUT_ASSERT(sizeof(DialogBox::SElement) == 40,                              "DialogBox::SElement size mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, x)         == 0x00,               "DialogBox::SElement::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, y)         == 0x04,               "DialogBox::SElement::y offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, width)     == 0x08,               "DialogBox::SElement::width offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, height)    == 0x0c,               "DialogBox::SElement::height offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, type)      == 0x10,               "DialogBox::SElement::type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, ID)        == 0x14,               "DialogBox::SElement::ID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, pszText)   == 0x18,               "DialogBox::SElement::pszText offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, offset)    == 0x1c,               "DialogBox::SElement::offset offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, bFocus)    == 0x20,               "DialogBox::SElement::bFocus offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, bPressed)  == 0x21,               "DialogBox::SElement::bPressed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, bDirty)    == 0x22,               "DialogBox::SElement::bDirty offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, bCentre)   == 0x23,               "DialogBox::SElement::bCentre offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox::SElement, bPassword) == 0x24,               "DialogBox::SElement::bPassword offset mismatch");

YY_LAYOUT_ASSERT(sizeof(DialogBox) == 452,                                       "DialogBox size mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mDisplay)           == 0x000,               "DialogBox::mDisplay offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mDialogWin)         == 0x004,               "DialogBox::mDialogWin offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mGC)                == 0x008,               "DialogBox::mGC offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mFontInfo)          == 0x00c,               "DialogBox::mFontInfo offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mElements)          == 0x010,               "DialogBox::mElements offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mNumItems)          == 0x1a0,               "DialogBox::mNumItems offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mpCallbackFn)       == 0x1a4,               "DialogBox::mpCallbackFn offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mpActiveInputField) == 0x1a8,               "DialogBox::mpActiveInputField offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mCursorPos)         == 0x1ac,               "DialogBox::mCursorPos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mbCursorOn)         == 0x1b0,               "DialogBox::mbCursorOn offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mFlashTimer)        == 0x1b4,               "DialogBox::mFlashTimer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mbHasFocus)         == 0x1b8,               "DialogBox::mbHasFocus offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mbActive)           == 0x1b9,               "DialogBox::mbActive offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mWidth)             == 0x1bc,               "DialogBox::mWidth offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DialogBox, mHeight)            == 0x1c0,               "DialogBox::mHeight offset mismatch");

// Global Linux dialog box instance (owned by Files/Platform/Linux/TFormM.cpp)
extern DialogBox* g_pDialogBox;

#endif // __DIALOGBOXM_H__
