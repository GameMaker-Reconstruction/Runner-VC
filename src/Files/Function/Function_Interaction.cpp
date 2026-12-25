// ============================================================================
// Files/Function/Function_Interaction.cpp
// Splash screen, message/input dialogs, highscores, keyboard, mouse, and
// interaction GML runtime functions.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Base/Utils.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Debug/Debug_NetworkInterface.h"
#include "Files/Debug/InputQuery.h"
#include "Files/Graphics/Graphics_Text.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Handle_Interaction.h"
#include "Files/Run/Run_Score.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Runner/Runner_Splash.h"
#include "Files/Support/Support_Various.h"

// ============================================================================
// Platform-specific interaction functions (Linux/Function_InteractionM.cpp)
// ============================================================================

extern void  F_KeyboardGetNumlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_KeyboardSetNumlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_KeyboardKeyPress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_KeyboardKeyRelease(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_CheckKeyDirect(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_KeyboardVirtualShow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_KeyboardVirtualHide(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_KeyboardVirtualGetStatus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_KeyboardVirtualGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_CheckMouseButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_CheckMouseButtonPressed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_CheckMouseButtonReleased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickDirection(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickAxes(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickButtons(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickHasPov(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickCheckButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickXpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickYpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickZpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickRpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickUpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickVpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_JoystickPov(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_KeyboardWait(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void  F_MouseWait(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern char* YYGetOpenFileName(char* _filter, char* _filename, char* _directory, char* _title);
extern char* YYGetSaveFileName(char* _filter, char* _filename, char* _directory, char* _title);

// ============================================================================
// File-scope globals
// ============================================================================

char*  g_pWindowCaption    = NULL;
double g_UserInteractionID = 0.0;

// ============================================================================
// Splash Screen Functions
// ============================================================================

void F_SplashSetCaption(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (splash_opt_caption != NULL)
    {
        YYFree(splash_opt_caption);
    }
    splash_opt_caption = YYStrDup(YYGetString(arg, 0));
}

void F_SplashSetFullscreen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_fullscreen = YYGetBool(arg, 0);
}

void F_SplashSetSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_width  = YYGetInt32(arg, 0);
    splash_opt_height = YYGetInt32(arg, 1);
}

void F_SplashSetAdapt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_adapt = YYGetBool(arg, 0);
}

void F_SplashSetBorder(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_showborder = YYGetBool(arg, 0);
}

void F_SplashSetTop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_ontop = YYGetBool(arg, 0);
}

void F_SplashSetColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_backcol = (TColor)YYGetInt32(arg, 0);
}

void F_SplashSetMain(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_inmain = YYGetBool(arg, 0);
}

void F_SplashSetScale(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_scale = YYGetReal(arg, 0);
}

void F_SplashSetCursor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_showcursor = YYGetBool(arg, 0);
}

void F_SplashSetInterrupt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_modal = YYGetBool(arg, 0);
}

void F_SplashSetStopKey(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_stop_key = YYGetBool(arg, 0);
}

void F_SplashSetStopMouse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_stop_mouse = YYGetBool(arg, 0);
}

void F_SplashShowVideo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* fname = YYGetString(arg, 0);
    bool        loop  = YYGetBool(arg, 1);
    if (!Splash_Show_Movie(fname, loop))
    {
        Error_Show_Action("Video file not found (or name too long).", false);
    }
    IO_Clear();
}

void F_SplashShowImage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* fname = YYGetString(arg, 0);
    int         delay = YYGetInt32(arg, 1);
    if (!Splash_Show_Image(fname, delay))
    {
        Error_Show_Action("Image file not found.", false);
    }
    IO_Clear();
}

void F_SplashShowText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* fname = YYGetString(arg, 0);
    int         delay = YYGetInt32(arg, 1);
    if (!Splash_Show_Text(fname, delay))
    {
        Error_Show_Action("Text file not found.", false);
    }
    IO_Clear();
}

void F_ShowImage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_fullscreen = YYGetBool(arg, 1);
    splash_opt_inmain     = !splash_opt_fullscreen;
    const char* fname     = YYGetString(arg, 0);
    int         delay     = YYGetInt32(arg, 2);
    if (!Splash_Show_Image(fname, delay))
    {
        Error_Show_Action("Image file not found.", false);
    }
    IO_Clear();
}

void F_ShowVideo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_fullscreen = YYGetBool(arg, 1);
    splash_opt_inmain     = !splash_opt_fullscreen;
    const char* fname     = YYGetString(arg, 0);
    bool        loop      = YYGetBool(arg, 2);
    if (!Splash_Show_Movie(fname, loop))
    {
        Error_Show_Action("Video file not found (or name too long).", false);
    }
    IO_Clear();
}

void F_ShowText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_fullscreen = YYGetBool(arg, 1);
    splash_opt_inmain     = !splash_opt_fullscreen;
    splash_opt_backcol    = (TColor)YYGetInt32(arg, 2);
    const char* fname     = YYGetString(arg, 0);
    int         delay     = YYGetInt32(arg, 3);
    if (!Splash_Show_Text(fname, delay))
    {
        Error_Show_Action("Text file not found.", false);
    }
    IO_Clear();
}

// ============================================================================
// Dialog, Prompt, and Error Functions
// ============================================================================

void F_GetLoginAsync(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* user = YYGetString(arg, 0);
    const char* pass = YYGetString(arg, 1);
    int         id   = InputQuery::LoginASync(user, pass);
    Result.kind      = VALUE_REAL;
    Result.val       = (double)id;
}

void F_ShowQuestion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int   maxLen = 16;
    char* pBase  = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* pCurr  = pBase;
    *pBase       = '\0';
    STRING_RValue(&pCurr, &pBase, &maxLen, &arg[0]);
    String_Replace_Hash(pBase);

    int res;
    if (DebuggerIsConnected())
    {
        if (g_isZeus && g_DebugBuild == 0)
        {
            Debug_AddTag(eTagUserEvent, "Show modal dialog");
        }
        DebuggerRunBackgroundMessageLoop();
        res = InputQuery::Question(g_pWindowCaption, pBase);
        DebuggerStopBackgroundMessageLoop();
    }
    else
    {
        res = InputQuery::Question(g_pWindowCaption, pBase);
    }

    Result.kind = VALUE_REAL;
    Result.val  = (double)res;
    IO_Clear();
    MemoryManager::Free(pBase);
}

void F_ShowQuestionASync(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int   maxLen = 16;
    char* pBase  = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* pCurr  = pBase;
    *pBase       = '\0';
    STRING_RValue(&pCurr, &pBase, &maxLen, &arg[0]);
    String_Replace_Hash(pBase);

    Result.kind = VALUE_REAL;
    Result.val  = (double)InputQuery::QuestionAsync(g_pWindowCaption, pBase);
    IO_Clear();
    MemoryManager::Free(pBase);
}

void F_ShowError(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* errstr  = YYGetString(arg, 0);
    bool        serious = YYGetBool(arg, 1);
    Error_Show_Action(errstr, serious);
    if (g_isZeus && g_DebugBuild == 0)
    {
        Debug_AddTag(eTagUserEvent, "Show error");
    }
}

void F_ShowInfo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("show_info(str) not supported\n");
    IO_Clear();
}

void F_LoadInfo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("load_info(str) not supported\n");
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

// ============================================================================
// Highscore Functions
// ============================================================================

void F_HighscoreShow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int score = YYGetInt32(arg, 0);
    HighScore_Show(score);
    IO_Clear();
}

void F_HighscoreSetStrings(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (HighScore_Caption != NULL) { delete HighScore_Caption; }
    if (HighScore_Nobody != NULL)  { delete HighScore_Nobody; }
    if (HighScore_Esc != NULL)     { delete HighScore_Esc; }

    const char* s0 = YYGetString(arg, 0);
    HighScore_Caption = new RefString(s0);

    const char* s1 = YYGetString(arg, 1);
    HighScore_Nobody = new RefString(s1);

    const char* s2 = YYGetString(arg, 2);
    HighScore_Esc = new RefString(s2);
}

void F_HighscoreSetColors(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    HighScore_BackColor = (TColor)YYGetInt32(arg, 0);
    HighScore_Color1    = (TColor)YYGetInt32(arg, 1);
    HighScore_Color2    = (TColor)YYGetInt32(arg, 2);
}

void F_HighscoreSetFont(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* name = YYGetString(arg, 0);
    int         size = YYGetInt32(arg, 1);
    if (name != NULL)
    {
        HighScore_Fontname = new RefString(name);
        HighScore_Fontsize = size;
    }
}

void F_HighscoreSetBorder(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    HighScore_Border = YYGetBool(arg, 0);
}

void F_HighscoreSetBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    HighScore_Background = YYGetInt32(arg, 0);
}

void F_HighscoreShowExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    HighScore_Background = YYGetInt32(arg, 1);
    HighScore_Border     = YYGetBool(arg, 2);
    HighScore_Color1     = (TColor)YYGetInt32(arg, 3);
    HighScore_Color2     = (TColor)YYGetInt32(arg, 4);
    HighScore_Fontname   = NULL;

    const char* name = YYGetString(arg, 5);
    HighScore_Fontname = new RefString(name);
    HighScore_Fontsize = YYGetInt32(arg, 6);

    int score = YYGetInt32(arg, 0);
    HighScore_Show(score);
    IO_Clear();
}

void F_HighscoreClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    HighScore_Clear();
}

void F_HighscoreAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* name  = YYGetString(arg, 0);
    int         score = YYGetInt32(arg, 1);
    HighScore_Add(name, score);
}

void F_HighscoreValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int ind     = YYGetInt32(arg, 0);
    Result.val  = (double)HighScore_Value(ind);
}

void F_HighscoreName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int    ind  = YYGetInt32(arg, 0);
    String name = NULL;
    HighScore_Name(name, ind);
    YYCreateString(&Result, name);
}

void F_HighscoreAddCurrent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    HighScore_Add("DEFAULT", Score);
    IO_Clear();
}

void F_DrawHighscore(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    char buf[256];
    memset(buf, 0, sizeof(buf));

    int x1 = YYGetInt32(arg, 0);
    int y1 = YYGetInt32(arg, 1);
    int x2 = YYGetInt32(arg, 2);
    int y2 = YYGetInt32(arg, 3);
    int dy = (y2 - y1) / 10;

    for (int i = 1; i <= 10; ++i)
    {
        String name = NULL;
        HighScore_Name(name, i);
        GR_Text_Draw((float)x1, (float)y1, name, -1, -1);

        int val = HighScore_Value(i);
        snprintf(buf, sizeof(buf), "%d", val);
        float sx = (float)(x2 - GR_Text_Width(buf, -1, -1));
        GR_Text_Draw(sx, (float)y1, buf, -1, -1);
        y1 += dy;
    }
}

// ============================================================================
// Legacy Message / Menu / Color / File Dialog Stubs & Wrappers
// ============================================================================

void F_ShowMessageExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("show_message_ext(str,but1,but2,but3) not impleneted\n");
    Result.kind = VALUE_REAL;
    Result.val  = 1.0;
    IO_Clear();
}

void F_MessageBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_background(back) not impleneted\n");
}

void F_MessageButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_button(spr) not impleneted\n");
}

void F_MessageTextFont(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_text_font(name,size,color,style) not impleneted\n");
}

void F_MessageButtonFont(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_button_font(name,size,color,style) not impleneted\n");
}

void F_MessageInputFont(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_input_font(name,size,color,style) not impleneted\n");
}

void F_MessageAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_alpha(alpha) not impleneted\n");
}

void F_MessageMouseColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_mouse_color(col) not impleneted\n");
}

void F_MessageInputColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_input_color(col) not impleneted\n");
}

void F_MessagePosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_position(x,y) not impleneted\n");
}

void F_MessageSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_size(w,h)not impleneted\n");
}

void F_MessageCaption(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("message_caption(show,str) not impleneted\n");
}

void F_ShowMenu(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("show_menu(str,default) not implemented.\n");
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    IO_Clear();
}

void F_ShowMenuPos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("show_menu_pos(X,Y,str,default) not implemented.\n");
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    IO_Clear();
}

void F_GetColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("get_color(def) is not implemented\n");
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    IO_Clear();
}

void F_GetOpenFileName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    char* filter   = (char*)YYGetString(arg, 0);
    char* filename = (char*)YYGetString(arg, 1);
    char* res      = YYGetOpenFileName(filter, filename, NULL, NULL);
    if (res != NULL)
    {
        YYWhitelistFilename* pEntry = new YYWhitelistFilename();
        pEntry->pFilename = strdup(res);
        pEntry->isDir     = false;
        pEntry->pNext     = g_pLoadWhitelist;
        g_pLoadWhitelist  = pEntry;
    }
    YYCreateString(&Result, res);
    IO_Clear();
}

void F_GetSaveFileName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    char* filter   = (char*)YYGetString(arg, 0);
    char* filename = (char*)YYGetString(arg, 1);
    char* res      = YYGetSaveFileName(filter, filename, NULL, NULL);
    if (res != NULL)
    {
        YYWhitelistFilename* pEntry = new YYWhitelistFilename();
        pEntry->pFilename = strdup(res);
        pEntry->isDir     = false;
        pEntry->pNext     = g_pSaveWhitelist;
        g_pSaveWhitelist  = pEntry;
    }
    YYCreateString(&Result, res);
    IO_Clear();
}

void F_GetOpenFileNameExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    char* filter    = (char*)YYGetString(arg, 0);
    char* filename  = (char*)YYGetString(arg, 1);
    char* directory = (char*)YYGetString(arg, 2);
    char* title     = (char*)YYGetString(arg, 3);
    char* res       = YYGetOpenFileName(filter, filename, directory, title);
    if (res != NULL)
    {
        YYWhitelistFilename* pEntry = new YYWhitelistFilename();
        pEntry->pFilename = strdup(res);
        pEntry->isDir     = false;
        pEntry->pNext     = g_pLoadWhitelist;
        g_pLoadWhitelist  = pEntry;
    }
    YYCreateString(&Result, res);
    IO_Clear();
}

void F_GetSaveFileNameExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    char* filter    = (char*)YYGetString(arg, 0);
    char* filename  = (char*)YYGetString(arg, 1);
    char* directory = (char*)YYGetString(arg, 2);
    char* title     = (char*)YYGetString(arg, 3);
    char* res       = YYGetSaveFileName(filter, filename, directory, title);
    if (res != NULL)
    {
        YYWhitelistFilename* pEntry = new YYWhitelistFilename();
        pEntry->pFilename = strdup(res);
        pEntry->isDir     = false;
        pEntry->pNext     = g_pSaveWhitelist;
        g_pSaveWhitelist  = pEntry;
    }
    YYCreateString(&Result, res);
    IO_Clear();
}

void F_GetDirectory(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("get_directory(dname) not implemented.\n");
    YYCreateString(&Result, "");
    IO_Clear();
}

void F_GetDirectoryAlt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("get_directory_alt(capt,root) not implemented.\n");
    YYCreateString(&Result, "");
    IO_Clear();
}

void F_MouseWheelUp(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = IO_Wheel_Up(0) ? 1.0 : 0.0;
}

void F_MouseWheelDown(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = IO_Wheel_Down(0) ? 1.0 : 0.0;
}

void F_ShowMessage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int   maxLen = 16;
    char* pBase  = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* pCurr  = pBase;
    *pBase       = '\0';
    STRING_RValue(&pCurr, &pBase, &maxLen, &arg[0]);
    String_Replace_Hash(pBase);

    if (DebuggerIsConnected())
    {
        if (g_isZeus && g_DebugBuild == 0)
        {
            Debug_AddTag(eTagUserEvent, "Show modal dialog");
        }
        DebuggerRunBackgroundMessageLoop();
        ShowMessage(pBase);
        DebuggerStopBackgroundMessageLoop();
    }
    else
    {
        ShowMessage(pBase);
    }

    IO_Clear();
    MemoryManager::Free(pBase);
}

void F_ShowMessageASync(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int   maxLen = 16;
    char* pBase  = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* pCurr  = pBase;
    *pBase       = '\0';
    STRING_RValue(&pCurr, &pBase, &maxLen, &arg[0]);
    String_Replace_Hash(pBase);

    Result.kind = VALUE_REAL;
    Result.val  = (double)InputQuery::ShowMessageASync(g_pWindowCaption, pBase);
    IO_Clear();
    MemoryManager::Free(pBase);
}

void F_GetString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int   maxLen = 16;
    char* pBase  = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* pCurr  = pBase;
    *pBase       = '\0';
    STRING_RValue(&pCurr, &pBase, &maxLen, &arg[1]);
    String_Replace_Hash(pBase);

    const char* prompt = YYGetString(arg, 0);
    char*       pVal   = NULL;
    if (DebuggerIsConnected())
    {
        DebuggerRunBackgroundMessageLoop();
        InputQuery::Input(g_pWindowCaption, prompt, pBase, pVal);
        DebuggerStopBackgroundMessageLoop();
    }
    else
    {
        InputQuery::Input(g_pWindowCaption, prompt, pBase, pVal);
    }

    IO_Clear();
    YYCreateString(&Result, pVal);
}

void F_GetStringAsync(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int   maxLen = 16;
    char* pBase  = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* pCurr  = pBase;
    *pBase       = '\0';
    STRING_RValue(&pCurr, &pBase, &maxLen, &arg[1]);
    String_Replace_Hash(pBase);

    const char* prompt = YYGetString(arg, 0);
    Result.kind        = VALUE_REAL;
    Result.val         = (double)InputQuery::InputAsync(g_pWindowCaption, prompt, pBase);
    MemoryManager::Free(pBase);
}

void F_GetInteger(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int   maxLen = 16;
    char* pBase  = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* pCurr  = pBase;
    *pBase       = '\0';
    STRING_RValue(&pCurr, &pBase, &maxLen, &arg[1]);
    String_Replace_Hash(pBase);

    const char* prompt = YYGetString(arg, 0);
    char*       pVal   = NULL;
    if (DebuggerIsConnected())
    {
        DebuggerRunBackgroundMessageLoop();
        InputQuery::Input(g_pWindowCaption, prompt, pBase, pVal);
        DebuggerStopBackgroundMessageLoop();
    }
    else
    {
        InputQuery::Input(g_pWindowCaption, prompt, pBase, pVal);
    }

    if (pVal != NULL)
    {
        Result.kind = VALUE_REAL;
        Result.val  = strtod(pVal, NULL);
    }

    MemoryManager::Free(pVal);
    MemoryManager::Free(pBase);
    IO_Clear();
}

void F_GetIntegerAsync(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int   maxLen = 16;
    char* pBase  = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* pCurr  = pBase;
    *pBase       = '\0';
    STRING_RValue(&pCurr, &pBase, &maxLen, &arg[1]);
    String_Replace_Hash(pBase);

    const char* prompt = YYGetString(arg, 0);
    Result.kind        = VALUE_REAL;
    Result.val         = (double)InputQuery::InputAsync(g_pWindowCaption, prompt, pBase);
    MemoryManager::Free(pBase);
}

// ============================================================================
// Keyboard & Mouse Input Checking Functions
// ============================================================================

void F_KeyboardSetMap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int oldkey = YYGetInt32(arg, 0);
    int newkey = YYGetInt32(arg, 1);
    IO_Keymap_Set(oldkey, newkey);
}

void F_KeyboardGetMap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int key     = YYGetInt32(arg, 0);
    Result.val  = (double)IO_Keymap_Get(key);
}

void F_KeyboardUnsetMap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    IO_Keymap_Clear();
}

void F_IoEnableDbClickAsMbRight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_fDoubleClickAsMbRight = YYGetBool(arg, 0);
}

bool YYGML_keyboard_check(int _key)
{
    if (_key == 1)
    {
        for (int i = 0; i < 256; ++i)
        {
            if (IO_Key_Down(i))
            {
                return true;
            }
        }
        return false;
    }
    else if (_key == 0)
    {
        for (int i = 0; i < 256; ++i)
        {
            if (IO_Key_Down(i))
            {
                return false;
            }
        }
        return true;
    }
    else if ((unsigned int)_key <= 255u)
    {
        return IO_Key_Down(_key);
    }
    return false;
}

void F_CheckKey(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int key     = YYGetInt32(arg, 0);
    Result.val  = YYGML_keyboard_check(key) ? 1.0 : 0.0;
}

void F_CheckKeyPressed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int key = YYGetInt32(arg, 0);
    if (key == 1)
    {
        Result.val = 0.0;
        for (int i = 0; i < 256; ++i)
        {
            if (IO_Key_Pressed(i))
            {
                Result.val = 1.0;
            }
        }
    }
    else if (key == 0)
    {
        Result.val = 1.0;
        for (int i = 0; i < 256; ++i)
        {
            if (IO_Key_Pressed(i))
            {
                Result.val = 0.0;
            }
        }
    }
    else if (key >= 2 && key <= 255)
    {
        Result.val = IO_Key_Pressed(key) ? 1.0 : 0.0;
    }
}

void F_CheckKeyReleased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int key = YYGetInt32(arg, 0);
    if (key == 1)
    {
        Result.val = 0.0;
        for (int i = 0; i < 256; ++i)
        {
            if (IO_Key_Released(i))
            {
                Result.val = 1.0;
            }
        }
    }
    else if (key == 0)
    {
        Result.val = 1.0;
        for (int i = 0; i < 256; ++i)
        {
            if (IO_Key_Released(i))
            {
                Result.val = 0.0;
            }
        }
    }
    else if ((unsigned int)key <= 255u)
    {
        Result.val = IO_Key_Released(key) ? 1.0 : 0.0;
    }
}

void F_KeyboardClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    ProcessMessages();
    int key = YYGetInt32(arg, 0);
    IO_Key_Clear(key);
}

void F_MouseClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    ProcessMessages();
    int btn = YYGetInt32(arg, 0);
    if (btn == -1)
    {
        IO_Button_Clear(1, 0);
        IO_Button_Clear(2, 0);
        IO_Button_Clear(3, 0);
    }
    else
    {
        IO_Button_Clear(btn, 0);
    }
}

void F_IoClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    ProcessMessages();
    IO_Clear();
}

void F_IoHandle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    ProcessMessages();
}

bool YYGML_keyboard_check_direct(int _key)
{
    return YYGML_keyboard_check(_key);
}

void F_BrowserInputCapture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_GPIO_Set(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_GPIO_Clear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_GPIO_Get(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_GPIO_Set_Mode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_GPIO_Set_Function(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

// ----------------------------------------------------------------------------
// InitInteractionFunctions (0x006ef350)
// ----------------------------------------------------------------------------
void InitInteractionFunctions()
{
    size_t n         = strlen(g_pGameDisplayName) + 1;
    g_pWindowCaption = (char*)MemoryManager::Alloc((int)n, __FILE__, __LINE__, true);
    memcpy(g_pWindowCaption, g_pGameDisplayName, n);

    Function_Add("splash_set_caption",           F_SplashSetCaption,         1, true);
    Function_Add("splash_set_fullscreen",        F_SplashSetFullscreen,      1, true);
    Function_Add("splash_set_border",            F_SplashSetBorder,          1, true);
    Function_Add("splash_set_size",              F_SplashSetSize,            2, true);
    Function_Add("splash_set_adapt",             F_SplashSetAdapt,           1, true);
    Function_Add("splash_set_top",               F_SplashSetTop,             1, true);
    Function_Add("splash_set_color",             F_SplashSetColor,           1, true);
    Function_Add("splash_set_main",              F_SplashSetMain,            1, true);
    Function_Add("splash_set_scale",             F_SplashSetScale,           1, true);
    Function_Add("splash_set_cursor",            F_SplashSetCursor,          1, true);
    Function_Add("splash_set_interrupt",         F_SplashSetInterrupt,       1, true);
    Function_Add("splash_set_stop_key",          F_SplashSetStopKey,         1, true);
    Function_Add("splash_set_stop_mouse",        F_SplashSetStopMouse,       1, true);
    Function_Add("splash_show_video",            F_SplashShowVideo,          2, true);
    Function_Add("splash_show_image",            F_SplashShowImage,          2, true);
    Function_Add("splash_show_text",             F_SplashShowText,           2, true);
    Function_Add("show_image",                   F_ShowImage,                3, true);
    Function_Add("show_video",                   F_ShowVideo,                3, true);
    Function_Add("show_text",                    F_ShowText,                 4, true);

    Function_Add("show_message",                 F_ShowMessage,              1, false);
    Function_Add("show_question",                F_ShowQuestion,             1, false);
    Function_Add("show_message_async",           F_ShowMessageASync,         1, false);
    Function_Add("show_question_async",          F_ShowQuestionASync,        1, false);
    Function_Add("show_error",                   F_ShowError,                2, false);
    Function_Add("show_info",                    F_ShowInfo,                 0, false);
    Function_Add("load_info",                    F_LoadInfo,                 1, false);

    Function_Add("highscore_show",               F_HighscoreShow,            1, false);
    Function_Add("highscore_set_background",     F_HighscoreSetBackground,   1, false);
    Function_Add("highscore_set_border",         F_HighscoreSetBorder,       1, false);
    Function_Add("highscore_set_font",           F_HighscoreSetFont,         3, false);
    Function_Add("highscore_set_strings",        F_HighscoreSetStrings,      3, false);
    Function_Add("highscore_set_colors",         F_HighscoreSetColors,       3, false);
    Function_Add("highscore_show_ext",           F_HighscoreShowExt,         7, false);
    Function_Add("highscore_clear",              F_HighscoreClear,           0, false);
    Function_Add("highscore_add",                F_HighscoreAdd,             2, false);
    Function_Add("highscore_add_current",        F_HighscoreAddCurrent,      0, false);
    Function_Add("highscore_value",              F_HighscoreValue,           1, false);
    Function_Add("highscore_name",               F_HighscoreName,            1, false);
    Function_Add("draw_highscore",               F_DrawHighscore,            4, false);

    Function_Add("show_message_ext",             F_ShowMessageExt,           4, false);
    Function_Add("message_background",           F_MessageBackground,        1, false);
    Function_Add("message_button",               F_MessageButton,            1, false);
    Function_Add("message_alpha",                F_MessageAlpha,             1, false);
    Function_Add("message_text_font",            F_MessageTextFont,          4, false);
    Function_Add("message_button_font",          F_MessageButtonFont,        4, false);
    Function_Add("message_input_font",           F_MessageInputFont,         4, false);
    Function_Add("message_mouse_color",          F_MessageMouseColor,        1, false);
    Function_Add("message_input_color",          F_MessageInputColor,        1, false);
    Function_Add("message_position",             F_MessagePosition,          2, false);
    Function_Add("message_size",                 F_MessageSize,              2, false);
    Function_Add("message_caption",              F_MessageCaption,           2, false);
    Function_Add("show_menu",                    F_ShowMenu,                 2, false);
    Function_Add("show_menu_pos",                F_ShowMenuPos,              4, false);
    Function_Add("get_integer",                  F_GetInteger,               2, false);
    Function_Add("get_integer_async",            F_GetIntegerAsync,          2, false);
    Function_Add("get_string",                   F_GetString,                2, false);
    Function_Add("get_string_async",             F_GetStringAsync,           2, false);
    Function_Add("get_login_async",              F_GetLoginAsync,            2, false);
    Function_Add("get_color",                    F_GetColor,                 1, false);
    Function_Add("get_open_filename",            F_GetOpenFileName,          2, false);
    Function_Add("get_save_filename",            F_GetSaveFileName,          2, false);
    Function_Add("get_open_filename_ext",        F_GetOpenFileNameExt,       4, false);
    Function_Add("get_save_filename_ext",        F_GetSaveFileNameExt,       4, false);
    Function_Add("get_directory",                F_GetDirectory,             1, false);
    Function_Add("get_directory_alt",            F_GetDirectoryAlt,          2, false);

    Function_Add("keyboard_get_numlock",         F_KeyboardGetNumlock,       0, false);
    Function_Add("keyboard_set_numlock",         F_KeyboardSetNumlock,       1, false);
    Function_Add("keyboard_key_press",           F_KeyboardKeyPress,         1, false);
    Function_Add("keyboard_key_release",         F_KeyboardKeyRelease,       1, false);
    Function_Add("keyboard_set_map",             F_KeyboardSetMap,           2, false);
    Function_Add("keyboard_get_map",             F_KeyboardGetMap,           1, false);
    Function_Add("keyboard_unset_map",           F_KeyboardUnsetMap,         0, false);
    Function_Add("keyboard_check",               F_CheckKey,                 1, false);
    Function_Add("keyboard_check_pressed",       F_CheckKeyPressed,          1, false);
    Function_Add("keyboard_check_released",      F_CheckKeyReleased,         1, false);
    Function_Add("keyboard_check_direct",        F_CheckKeyDirect,           1, false);
    Function_Add("mouse_check_button",           F_CheckMouseButton,         1, false);
    Function_Add("mouse_check_button_pressed",   F_CheckMouseButtonPressed,  1, false);
    Function_Add("mouse_check_button_released",  F_CheckMouseButtonReleased, 1, false);
    Function_Add("mouse_wheel_up",               F_MouseWheelUp,             0, false);
    Function_Add("mouse_wheel_down",             F_MouseWheelDown,           0, false);

    if (g_isZeus)
    {
        Function_Add("keyboard_virtual_show",    F_KeyboardVirtualShow,      4, false);
        Function_Add("keyboard_virtual_hide",    F_KeyboardVirtualHide,      0, false);
        Function_Add("keyboard_virtual_status",  F_KeyboardVirtualGetStatus, 0, false);
        Function_Add("keyboard_virtual_height",  F_KeyboardVirtualGetHeight, 0, false);
    }
    else
    {
        Function_Add("joystick_exists",          F_JoystickExists,           1, false);
        Function_Add("joystick_direction",       F_JoystickDirection,        1, false);
        Function_Add("joystick_name",            F_JoystickName,             1, false);
        Function_Add("joystick_axes",            F_JoystickAxes,             1, false);
        Function_Add("joystick_buttons",         F_JoystickButtons,          1, false);
        Function_Add("joystick_has_pov",         F_JoystickHasPov,           1, false);
        Function_Add("joystick_check_button",    F_JoystickCheckButton,      2, false);
        Function_Add("joystick_xpos",            F_JoystickXpos,             1, false);
        Function_Add("joystick_ypos",            F_JoystickYpos,             1, false);
        Function_Add("joystick_zpos",            F_JoystickZpos,             1, false);
        Function_Add("joystick_rpos",            F_JoystickRpos,             1, false);
        Function_Add("joystick_upos",            F_JoystickUpos,             1, false);
        Function_Add("joystick_vpos",            F_JoystickVpos,             1, false);
        Function_Add("joystick_pov",             F_JoystickPov,              1, false);
    }

    Function_Add("keyboard_clear",               F_KeyboardClear,            1, false);
    Function_Add("mouse_clear",                  F_MouseClear,               1, false);
    Function_Add("io_clear",                     F_IoClear,                  0, false);
    Function_Add("io_handle",                    F_IoHandle,                 0, false);
    Function_Add("device_mouse_dbclick_enable",  F_IoEnableDbClickAsMbRight, 0, false);
    Function_Add("keyboard_wait",                F_KeyboardWait,             0, false);
    Function_Add("mouse_wait",                   F_MouseWait,                0, false);
    Function_Add("browser_input_capture",        F_BrowserInputCapture,      1, false);
    Function_Add("gpio_set",                     F_GPIO_Set,                 2, false);
    Function_Add("gpio_clear",                   F_GPIO_Clear,               1, false);
    Function_Add("gpio_get",                     F_GPIO_Get,                 1, false);
    Function_Add("gpio_set_mode",                F_GPIO_Set_Mode,            2, false);
    Function_Add("F_GPIO_Set_Function",          F_GPIO_Set_Function,        2, false);

    if (g_isZeus)
    {
        AddGestureFunctions();
    }
}
