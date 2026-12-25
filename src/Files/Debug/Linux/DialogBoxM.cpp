// ============================================================================
// Files/Debug/Linux/DialogBoxM.cpp
// ============================================================================

#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Debug/Linux/DialogBoxM.h"

// External Linux window/event symbols (owned by TFormM.cpp and GameMakerM.cpp)
extern Atom g_wmDelete;
extern void SleepLoop();

// ----------------------------------------------------------------------------
// DialogBox::SElement::Reset (0x006a0350)
// ----------------------------------------------------------------------------
void DialogBox::SElement::Reset(EElementType _type)
{
    type      = _type;
    offset    = 0;
    pszText   = NULL;
    bPassword = false;
    bFocus    = false;
    bPressed  = false;
    bDirty    = false;
    bCentre   = false;
}

// ----------------------------------------------------------------------------
// DialogBox::InitWindow (0x006a01d0)
// ----------------------------------------------------------------------------
void DialogBox::InitWindow(Display* display, Window window, int width, int height)
{
    mDisplay   = display;
    mDialogWin = window;
    mWidth     = width;
    mHeight    = height;

    XSizeHints hints;
    hints.flags      = PMinSize | PMaxSize;
    hints.min_width  = width;
    hints.max_width  = width;
    hints.min_height = height;
    hints.max_height = height;
    XSetWMNormalHints(display, window, &hints);

    mFontInfo = XLoadQueryFont(mDisplay, "9x15");
    if (mFontInfo == NULL)
    {
        mFontInfo = XLoadQueryFont(mDisplay, "fixed");
    }

    if (mFontInfo == NULL)
    {
        dbg_csol.Output("Failed to load debug font: dialogs disabled\n");
        mDisplay = NULL;
        return;
    }

    XSetWindowBackground(mDisplay, mDialogWin, 0xE0E0E0UL);

    XGCValues gcVals;
    mGC = XCreateGC(mDisplay, mDialogWin, 0, &gcVals);
    XSetFont(mDisplay, mGC, mFontInfo->fid);
    XSetForeground(mDisplay, mGC, BlackPixel(mDisplay, 0));
    XSetFillStyle(mDisplay, mGC, FillSolid);
    XClearWindow(mDisplay, mDialogWin);

    mbActive           = false;
    mpActiveInputField = NULL;
}

// ----------------------------------------------------------------------------
// DialogBox::AddButton (0x006a0380)
// ----------------------------------------------------------------------------
void DialogBox::AddButton(int x, int y, const char* pszText, int buttonID)
{
    SElement& e = mElements[mNumItems];
    e.Reset(eEL_Button);
    e.x       = x - 50;
    e.y       = y - 20;
    e.width   = 100;
    e.height  = 40;
    e.pszText = (char*)pszText;
    e.ID      = buttonID;
    ++mNumItems;
}

// ----------------------------------------------------------------------------
// DialogBox::AddInputField (0x006a0400)
// ----------------------------------------------------------------------------
DialogBox::SElement& DialogBox::AddInputField(int x, int y, char* pszInitialText)
{
    int idx     = mNumItems;
    SElement& e = mElements[idx];
    e.Reset(eEL_InputField);
    e.x       = x;
    e.y       = y;
    e.width   = (mWidth - 20) - x;
    e.height  = 30;
    e.pszText = pszInitialText;
    ++mNumItems;

    if (mpActiveInputField == NULL)
    {
        mpActiveInputField = &e;
        int len            = (int)strlen(pszInitialText);
        mCursorPos         = len;
        e.bFocus           = true;
        int maxVis         = (e.width - 8) / 9;
        e.offset           = (len <= maxVis) ? 0 : (len - maxVis);
    }

    return e;
}

// ----------------------------------------------------------------------------
// DialogBox::AddTextField (0x006a04d0)
// ----------------------------------------------------------------------------
void DialogBox::AddTextField(int x, int y, const char* pszText, bool bCentre)
{
    SElement& e = mElements[mNumItems];
    e.Reset(eEL_TextField);
    e.x       = x;
    e.y       = y;
    e.width   = XTextWidth(mFontInfo, pszText, (int)strlen(pszText));
    e.height  = mFontInfo->ascent;
    e.pszText = (char*)pszText;
    e.bCentre = bCentre;
    ++mNumItems;
}

// ----------------------------------------------------------------------------
// DialogBox::Show (0x006a0560)
// ----------------------------------------------------------------------------
void DialogBox::Show(const char* pszTitle, bool bBlocking)
{
    if (mDisplay != NULL)
    {
        mbActive = true;
        XTextProperty prop;
        char* pTitle = (char*)pszTitle;
        XStringListToTextProperty(&pTitle, 1, &prop);
        XSetWMName(mDisplay, mDialogWin, &prop);
        XMapRaised(mDisplay, mDialogWin);
        if (bBlocking)
        {
            SleepLoop();
        }
    }
}

// ----------------------------------------------------------------------------
// DialogBox::Close (0x006a05e0)
// ----------------------------------------------------------------------------
void DialogBox::Close(int result)
{
    if (mDisplay != NULL)
    {
        mbActive = false;
        XUnmapWindow(mDisplay, mDialogWin);
        if (mpCallbackFn != NULL)
        {
            mpCallbackFn(result);
        }
    }
}

// ----------------------------------------------------------------------------
// DialogBox::Reset (0x006a0620)
// ----------------------------------------------------------------------------
void DialogBox::Reset(int width, int height)
{
    mNumItems          = 0;
    mCursorPos         = 0;
    mpActiveInputField = NULL;

    if ((mWidth != width) || (mHeight != height))
    {
        mWidth  = width;
        mHeight = height;

        XSizeHints hints;
        hints.flags      = PMinSize | PMaxSize;
        hints.min_width  = width;
        hints.max_width  = width;
        hints.min_height = height;
        hints.max_height = height;
        XSetWMNormalHints(mDisplay, mDialogWin, &hints);
        XResizeWindow(mDisplay, mDialogWin, (unsigned int)mWidth, (unsigned int)mHeight);
    }
}

// ----------------------------------------------------------------------------
// DialogBox::ShowErrorForm (0x006a06d0)
// ----------------------------------------------------------------------------
void DialogBox::ShowErrorForm(const char* pszMsg, DialogCallbackFn pCallbackFn, bool bShowIgnore)
{
    if (mDisplay == NULL)
    {
        return;
    }

    Reset(800, 640);
    AddTextField(20, 0, pszMsg, false);
    AddButton(80, mHeight - 30, "Abort", 1);
    if (bShowIgnore)
    {
        AddButton(200, mHeight - 30, "Ignore", 0);
    }
    mpCallbackFn = pCallbackFn;
    Show("Code Error...", true);
}

// ----------------------------------------------------------------------------
// DialogBox::ShowMessage (0x006a0970)
// ----------------------------------------------------------------------------
void DialogBox::ShowMessage(const char* pszCaption, const char* pszMsg, DialogCallbackFn pCallbackFn, bool bBlocking)
{
    if (mDisplay == NULL)
    {
        return;
    }

    Reset(480, 240);
    AddTextField(20, 40, pszMsg, false);
    AddButton(mWidth / 2, mHeight - 30, "OK", 1);
    mpCallbackFn = pCallbackFn;
    Show(pszCaption, bBlocking);
}

// ----------------------------------------------------------------------------
// DialogBox::ShowQuestion (0x006a0bb0)
// ----------------------------------------------------------------------------
void DialogBox::ShowQuestion(const char* _pCaption, const char* _pPrompt, DialogCallbackFn pCallbackFn, bool bBlocking)
{
    if (mDisplay == NULL)
    {
        return;
    }

    Reset(480, 240);
    AddTextField(mWidth / 2, 40, _pPrompt, true);
    AddButton((int)((double)mWidth * 0.25), mHeight - 40, "YES", 1);
    AddButton((int)((double)mWidth * 0.75), mHeight - 40, "NO", 0);
    mpCallbackFn = pCallbackFn;
    Show(_pCaption, bBlocking);
}

// ----------------------------------------------------------------------------
// DialogBox::ShowLogin (0x006a0e90)
// ----------------------------------------------------------------------------
void DialogBox::ShowLogin(char* _username, char* _password, DialogCallbackFn pCallbackFn)
{
    if (mDisplay == NULL)
    {
        return;
    }

    Reset(480, 240);
    AddTextField(20, 60, "Username", false);
    AddTextField(20, 100, "Password", false);
    AddInputField(110, 40, _username);
    SElement& passField = AddInputField(110, 80, _password);
    passField.bPassword = true;
    AddButton((int)((double)mWidth * 0.25), mHeight - 40, "OK", 1);
    AddButton((int)((double)mWidth * 0.75), mHeight - 40, "Cancel", 0);
    mpCallbackFn = pCallbackFn;
    Show("Login", false);
}

// ----------------------------------------------------------------------------
// DialogBox::ShowInput (0x006a1330)
// ----------------------------------------------------------------------------
void DialogBox::ShowInput(const char* _pCaption, const char* _pPrompt, char* _pInitialValue, DialogCallbackFn pCallbackFn, bool bBlocking)
{
    if (mDisplay == NULL)
    {
        return;
    }

    Reset(480, 240);
    AddTextField(20, (int)((double)mHeight * 0.25), _pPrompt, false);
    AddInputField(20, (int)((double)mHeight * 0.35), _pInitialValue);
    AddButton((int)((double)mWidth * 0.25), mHeight - 40, "OK", 1);
    AddButton((int)((double)mWidth * 0.75), mHeight - 40, "Cancel", 0);
    mpCallbackFn = pCallbackFn;
    Show(_pCaption, bBlocking);
}

// ----------------------------------------------------------------------------
// DialogBox::Refresh (0x006a16d0)
// ----------------------------------------------------------------------------
void DialogBox::Refresh(bool bFullDraw)
{
    if (bFullDraw)
    {
        XClearWindow(mDisplay, mDialogWin);
    }

    for (int i = 0; i < mNumItems; ++i)
    {
        SElement& e = mElements[i];
        if (bFullDraw || e.bDirty)
        {
            if (e.type == eEL_Button)
            {
                DrawButton(e);
            }
            else if (e.type == eEL_InputField)
            {
                DrawInputField(e);
            }
            else
            {
                DrawTextField(e);
            }
            e.bDirty = false;
        }
    }
}

// ----------------------------------------------------------------------------
// DialogBox::DrawButton (0x006a17e0)
// ----------------------------------------------------------------------------
void DialogBox::DrawButton(SElement& e)
{
    unsigned long fillCol   = e.bPressed ? 0xDD4814UL : 0xC0C0C0UL;
    unsigned long borderCol = e.bFocus   ? 0x000040UL : 0x000000UL;

    XSetForeground(mDisplay, mGC, fillCol);
    XFillRectangle(mDisplay, mDialogWin, mGC, e.x, e.y, (unsigned int)e.width, (unsigned int)e.height);

    XSetForeground(mDisplay, mGC, borderCol);
    XDrawRectangle(mDisplay, mDialogWin, mGC, e.x, e.y, (unsigned int)e.width, (unsigned int)e.height);

    if (e.pszText != NULL)
    {
        int len       = (int)strlen(e.pszText);
        int textWidth = XTextWidth(mFontInfo, e.pszText, len);
        XDrawString(
            mDisplay,
            mDialogWin,
            mGC,
            e.x + (e.width - textWidth) / 2,
            e.y + (e.height + mFontInfo->ascent) / 2,
            e.pszText,
            len);
    }
}

// ----------------------------------------------------------------------------
// DialogBox::DrawInputField (0x006a1950)
// ----------------------------------------------------------------------------
void DialogBox::DrawInputField(SElement& e)
{
    unsigned long borderCol = e.bFocus ? 0x000080UL : 0x000000UL;

    XSetForeground(mDisplay, mGC, 0xFFFFFFUL);
    XFillRectangle(mDisplay, mDialogWin, mGC, e.x, e.y, (unsigned int)e.width, (unsigned int)e.height);

    XSetForeground(mDisplay, mGC, borderCol);
    XDrawRectangle(mDisplay, mDialogWin, mGC, e.x, e.y, (unsigned int)e.width, (unsigned int)e.height);

    const char* pszText = e.pszText;
    int len             = (int)strlen(pszText);
    int baselineY       = e.y + (e.height + mFontInfo->ascent) / 2;
    int maxChars        = (e.width - 8) / 9;
    int offset          = e.offset;
    int drawLen         = len - offset;
    if (drawLen > maxChars)
    {
        drawLen = maxChars;
    }

    XSetForeground(mDisplay, mGC, 0x000000UL);

    char maskedBuf[512];
    const char* pszDraw = NULL;
    if (e.bPassword)
    {
        int maskCount = drawLen;
        if (maskCount < 0)
        {
            maskCount = 0;
        }
        if (maskCount > 511)
        {
            maskCount = 511;
        }
        if (maskCount > 0)
        {
            memset(maskedBuf, '*', (size_t)maskCount);
        }
        maskedBuf[maskCount] = '\0';
        pszDraw = maskedBuf;
    }
    else
    {
        pszDraw = &pszText[offset];
    }

    XDrawString(mDisplay, mDialogWin, mGC, e.x + 4, baselineY, pszDraw, drawLen);
}

// ----------------------------------------------------------------------------
// DialogBox::DrawTextField (0x006a1b50)
// ----------------------------------------------------------------------------
void DialogBox::DrawTextField(SElement& e)
{
    int totalLen = (int)strlen(e.pszText);
    XSetForeground(mDisplay, mGC, 0x000000UL);

    int drawX = 0;
    int availWidth = 0;
    if (e.bCentre)
    {
        int centeredX = (int)((double)mWidth * 0.5 - (double)(e.width / 2));
        drawX      = (centeredX < 20) ? 20 : centeredX;
        availWidth = mWidth - 40;
    }
    else
    {
        drawX      = e.x;
        availWidth = (mWidth - 20) - e.x;
    }

    int maxCharsPerLine = availWidth / 9;
    if (totalLen <= maxCharsPerLine)
    {
        XDrawString(mDisplay, mDialogWin, mGC, drawX, e.y, e.pszText, totalLen);
        return;
    }

    char lineBuf[512];
    int curY = e.y;
    int pos  = 0;

    while (pos < totalLen)
    {
        int remaining = totalLen - pos;
        int chunkLen  = (remaining > maxCharsPerLine) ? maxCharsPerLine : remaining;
        int copyLen   = chunkLen;
        bool bNewline = false;

        // Check for explicit newline/carriage return within this line slice
        for (int i = 0; i < chunkLen; ++i)
        {
            char c = e.pszText[pos + i];
            if ((c == '\n') || (c == '\r'))
            {
                copyLen  = i;
                bNewline = true;
                break;
            }
        }

        // If no newline was found and the remaining text exceeds a line, wrap on ' ', ',', or '.'
        if (!bNewline && (remaining >= maxCharsPerLine))
        {
            for (int i = chunkLen; i > 0; --i)
            {
                char c = e.pszText[pos + i - 1];
                if ((c == ' ') || (c == ',') || (c == '.'))
                {
                    copyLen = i;
                    break;
                }
            }
        }

        strncpy(lineBuf, &e.pszText[pos], (size_t)copyLen);
        if (e.bCentre)
        {
            drawX = (int)((double)(mWidth - 9 * copyLen) * 0.5);
        }
        XDrawString(mDisplay, mDialogWin, mGC, drawX, curY, lineBuf, copyLen);

        pos += copyLen;
        if (bNewline)
        {
            while ((e.pszText[pos] == '\n') || (e.pszText[pos] == '\r'))
            {
                ++pos;
            }
        }

        curY += mFontInfo->ascent + mFontInfo->descent;
    }
}

// ----------------------------------------------------------------------------
// DialogBox::HandleEvent (0x006a1de0)
// ----------------------------------------------------------------------------
void DialogBox::HandleEvent(XEvent event)
{
    switch (event.type)
    {
        case KeyPress:
            HandleKeyEvent(event);
            break;

        case ButtonPress:
            HandleButtonEvent(event.xbutton, true);
            break;

        case ButtonRelease:
            HandleButtonEvent(event.xbutton, false);
            break;

        case MotionNotify:
            HandleMotionEvent(event.xmotion.x, event.xmotion.y);
            break;

        case FocusIn:
            HandleFocusEvent(true);
            break;

        case FocusOut:
            HandleFocusEvent(false);
            break;

        case Expose:
            if (event.xexpose.count == 0)
            {
                Refresh(true);
            }
            break;

        case MapNotify:
            XSetInputFocus(mDisplay, mDialogWin, RevertToParent, CurrentTime);
            break;

        case ClientMessage:
            if ((Atom)event.xclient.data.l[0] == g_wmDelete)
            {
                dbg_csol.Output("Dialog Window closed\n");
                Close(0);
            }
            break;

        default:
            break;
    }
}

// ----------------------------------------------------------------------------
// DialogBox::HandleButtonEvent (0x006a2130)
// ----------------------------------------------------------------------------
void DialogBox::HandleButtonEvent(XButtonEvent event, bool bPress)
{
    for (int i = 0; i < mNumItems; ++i)
    {
        SElement& e = mElements[i];
        if (!BoundsTest(e, event.x, event.y))
        {
            continue;
        }

        if (bPress)
        {
            if (e.type == eEL_Button)
            {
                e.SetPressed(true);
            }
            else if (e.type == eEL_InputField)
            {
                if (mpActiveInputField != &e)
                {
                    if (mpActiveInputField != NULL)
                    {
                        mpActiveInputField->SetFocus(false);
                        DrawCursor(false);
                    }
                    mpActiveInputField = &e;
                    e.SetFocus(true);
                    mCursorPos = (int)strlen(e.pszText);
                }
            }
        }
        else
        {
            if ((e.type == eEL_Button) && e.bPressed)
            {
                e.SetPressed(false);
                Close(e.ID);
            }
        }
        return;
    }
}

// ----------------------------------------------------------------------------
// DialogBox::HandleKeyEvent (0x006a22d0)
// ----------------------------------------------------------------------------
void DialogBox::HandleKeyEvent(XEvent event)
{
    if (mpActiveInputField == NULL)
    {
        return;
    }

    char* pszDest = mpActiveInputField->pszText;
    int curLen    = (int)strlen(pszDest);

    char keyBuf[10];
    KeySym keySym = 0;
    XComposeStatus compose;
    XLookupString(&event.xkey, keyBuf, sizeof(keyBuf), &keySym, &compose);

    if (((keySym >= XK_space) && (keySym <= XK_asciitilde)) ||
        ((keySym >= XK_KP_Space) && (keySym <= XK_KP_9)))
    {
        int addLen = (int)strlen(keyBuf);
        if (curLen + addLen <= 1022)
        {
            strcat(pszDest, keyBuf);
            mCursorPos += addLen;
        }
    }
    else if (((keySym == XK_BackSpace) || (keySym == XK_Delete)) && (curLen > 0))
    {
        pszDest[curLen - 1] = '\0';
        --mCursorPos;
    }

    SElement* pActive = mpActiveInputField;
    int maxVis        = (pActive->width - 8) / 9;
    pActive->offset   = (mCursorPos <= maxVis) ? 0 : (mCursorPos - maxVis);
    pActive->bDirty   = true;
}

// ----------------------------------------------------------------------------
// DialogBox::HandleMotionEvent (0x006a23d0)
// ----------------------------------------------------------------------------
void DialogBox::HandleMotionEvent(int mx, int my)
{
    for (int i = 0; i < mNumItems; ++i)
    {
        SElement& e = mElements[i];
        if (e.type == eEL_Button)
        {
            bool bOver = BoundsTest(e, mx, my);
            e.SetFocus(bOver);
            if (!bOver)
            {
                e.SetPressed(false);
            }
        }
    }
}

// ----------------------------------------------------------------------------
// DialogBox::HandleFocusEvent (0x006a2470)
// ----------------------------------------------------------------------------
void DialogBox::HandleFocusEvent(bool bHasFocus)
{
    mbHasFocus = bHasFocus;
    if (mpActiveInputField != NULL)
    {
        mpActiveInputField->SetFocus(bHasFocus);
    }
    Update();
}

// ----------------------------------------------------------------------------
// DialogBox::DrawCursor (0x006a24b0)
// ----------------------------------------------------------------------------
void DialogBox::DrawCursor(bool bOn)
{
    if (mpActiveInputField != NULL)
    {
        mbCursorOn = bOn;
        XSetForeground(mDisplay, mGC, bOn ? 0x000000UL : 0xFFFFFFUL);
        int cursorX = mpActiveInputField->x + 4 + (9 * (mCursorPos - mpActiveInputField->offset));
        XDrawLine(
            mDisplay,
            mDialogWin,
            mGC,
            cursorX,
            mpActiveInputField->y + 2,
            cursorX,
            mpActiveInputField->y + 27);
    }
}

// ----------------------------------------------------------------------------
// DialogBox::Update (0x006a2540)
// ----------------------------------------------------------------------------
void DialogBox::Update()
{
    bool bWasOn = mbCursorOn;
    bool bNowOn = bWasOn;

    if (mbHasFocus)
    {
        if (mpActiveInputField != NULL)
        {
            --mFlashTimer;
            if (mFlashTimer <= 0)
            {
                mFlashTimer = 15;
                bNowOn      = !bWasOn;
                mbCursorOn  = bNowOn;
            }
        }
    }
    else
    {
        mbCursorOn = false;
        bNowOn     = false;
    }

    if (bWasOn != bNowOn)
    {
        DrawCursor(bNowOn);
    }

    Refresh(false);
}

// ----------------------------------------------------------------------------
// DialogBox::BoundsTest (0x006a2690)
// ----------------------------------------------------------------------------
bool DialogBox::BoundsTest(SElement& e, int x, int y)
{
    return (x >= e.x) && (y >= e.y) && (x <= e.x + e.width) && (y <= e.y + e.height);
}
