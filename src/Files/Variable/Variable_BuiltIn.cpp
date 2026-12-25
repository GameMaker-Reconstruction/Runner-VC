// ============================================================================
// Files/Variable/Variable_BuiltIn.cpp
// Implements all 340 built-in GML global and instance variable getters (GV_*),
// setters (SV_*), physics helpers, directory utilities, and the built-in
// variable registration routines (InitLocalVariables / InitGlobalVariables /
// INITIALIZE_Variable_BuiltIn).
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "Files/Variable/Variable_BuiltIn.h"
#include "Files/Variable/Variable_Main.h"
#include "Files/Base/Common.h"
#include "Files/Event/Event_Main.h"
#include "Platform/Hash.h"
#include "Platform/List.h"
#include "Platform/LinkedList.h"
#include "Platform/OLinkedList.h"
#include "Platform/SLinkedList.h"
#include "Platform/MemoryManager.h"

#include "Files/Runner/YYFile.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Background/Background_Class.h"
#include <Box2D/Box2D.h>
#include "Files/Physics/PhysicsObject_Class.h"
#include "Files/Physics/PhysicsWorld_Class.h"
#include "Files/Object/Object_Class.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Layers.h"

// ============================================================================
// External runtime globals and functions
// ============================================================================

extern RValue*          Argument;
extern bool             Argument_Relative;
extern int              g_ArgumentCount;
extern YYHeader*        g_pYYHeader;
extern CRoom*           Run_Room;
extern int              Current_Room;
extern int              Transition_Kind;
extern int              Score;
extern int              Lives;
extern double           Health;
extern const char*      g_pGameDisplayName;
extern const char*      g_pGameProjectName;
extern int              Game_Id;
extern char*            g_pWorkingDirectory;
extern bool             g_isZeus;
extern CTimingSource    g_GameTimer;
extern int              Current_View;
extern bool             Score_ShowCaption;
extern bool             Score_ShowCaptionSet;
extern bool             Lives_ShowCaption;
extern bool             Health_ShowCaption;
extern RefString*       Score_Caption;
extern RefString*       Lives_Caption;
extern RefString*       Health_Caption;
extern int              Cursor_Sprite;
extern int              g_nFontTextureSize;
extern int              Fps;
extern float            g_curRoomFPS;
extern int              Current_Event_Type;
extern int              Current_Event_Number;
extern int              Current_Object;
extern int              Current_Action_Index;
extern bool             Display_Error_Occurred;
extern RefString*       Display_Error_Message;
extern bool             Registered_Mode;
extern int              g_ApplicationSurface;
extern int64            g_GML_DeltaTime;
extern List<CInstance*> g_InstanceChangeDepth;

extern "C" const char* GetExeName();
extern "C" int64       Timing_Time();
extern "C" void        utf8_add_char(char** str, yywchar i);

void         YYCreateString(RValue* _pVal, RefString* _pRef);
int32        YYGetInt32(const RValue* _pBase, int _index);
bool         GET_RValue(RValue* _pDest, RValue* _pSource, int _array_index);
void         SET_RValue(RValue* _pDest, RValue* _pSource, int _array_index);
void         Error_Show_Action(String msg, bool fatal);
int          Room_First();
int          Room_Last();
void         Command_GotoRoom(int room, int kind);
void         DirtyRoomExtents();
String       ExtractFilePath(String fname);
const char*  GetSavePrePend();
const char*  File_TempDir();
bool         Background_Exists(int ind);
CBackground* Background_Data(int ind);
bool         Sprite_Exists(int ind);
CSprite*     Sprite_Data(int ind);
int          GR_Window_Views_Mouse_Get_X(int _device);
int          GR_Window_Views_Mouse_Get_Y(int _device);
int          IO_Button_Current_Get(int _device);
void         IO_Button_Current_Set(int _button, int _device);
int          IO_Button_Last_Get(int _device);
void         IO_Button_Last_Set(int _button, int _device);
int          IO_Key_Current_Get();
void         IO_Key_Current_Set(int _key);
int          IO_Key_Last_Get();
void         IO_Key_Last_Set(int _key);
yywchar      IO_Char_Last_Get();
void         IO_Char_Last_Set(char _ch);
const char*  IO_String_Get();
void         IO_String_Set(const char* _pStr);
tm*          CurrentTimeToTM();
void         InitYoYoBuiltInVariables();

// ============================================================================
// Globals owned by Variable_BuiltIn.cpp
// ============================================================================

int g_nStartGlobalVariables = 0;
int g_HTTP_AsyncLoad        = -1;
int g_Generic_EventData     = -1;
int g_IAP_EventData         = -1;

// ============================================================================
// Local helper for extracting nullable string from an RValue
// ============================================================================

static inline const char* GetNullableString(const RValue* _val)
{
    if (((_val->kind & MASK_KIND_RVALUE) == VALUE_STRING) && (_val->pRefString != NULL))
    {
        return _val->pRefString->get();
    }
    return NULL;
}

// ============================================================================
// Built-in global variable getters: arguments, constants, directories, room
// ============================================================================

bool GV_ArgumentRelative(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Argument_Relative;
    return true;
}

bool GV_Argument(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= g_ArgumentCount))
    {
        Error_Show_Action("illegal access of argument, argument is not provided to script", true);
    }
    FREE_RValue(val);
    COPY_RValue(val, &Argument[ind]);
    return true;
}

bool GV_ArgumentCount(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    FREE_RValue(val);
    val->kind = VALUE_REAL;
    val->val  = (double)g_ArgumentCount;
    return true;
}

bool GV_DebugMode(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    FREE_RValue(val);
    val->kind = VALUE_REAL;
    val->val  = (double)((g_pYYHeader->debug & 1) == 0);
    return true;
}

bool GV_PointerInvalid(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    FREE_RValue(val);
    val->kind = VALUE_PTR;
    val->ptr  = POINTER_INVALID;
    return true;
}

bool GV_PointerNull(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    FREE_RValue(val);
    val->kind = VALUE_PTR;
    val->ptr  = POINTER_NULL;
    return true;
}

bool GV_Undefined(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    FREE_RValue(val);
    val->kind = VALUE_UNDEFINED;
    val->v64  = 0;
    return true;
}

#define DEFINE_GV_ARGUMENT_N(N)                                            \
    bool GV_Argument##N(CInstance* inst, int ind, RValue* val)             \
    {                                                                      \
        (void)inst;                                                        \
        FREE_RValue(val);                                                  \
        if (g_ArgumentCount <= (N))                                        \
        {                                                                  \
            val->kind = VALUE_UNDEFINED;                                   \
            val->v64  = 0;                                                 \
        }                                                                  \
        else                                                               \
        {                                                                  \
            GET_RValue(val, &Argument[(N)], ind);                          \
        }                                                                  \
        return true;                                                       \
    }

DEFINE_GV_ARGUMENT_N(0)
DEFINE_GV_ARGUMENT_N(1)
DEFINE_GV_ARGUMENT_N(2)
DEFINE_GV_ARGUMENT_N(3)
DEFINE_GV_ARGUMENT_N(4)
DEFINE_GV_ARGUMENT_N(5)
DEFINE_GV_ARGUMENT_N(6)
DEFINE_GV_ARGUMENT_N(7)
DEFINE_GV_ARGUMENT_N(8)
DEFINE_GV_ARGUMENT_N(9)
DEFINE_GV_ARGUMENT_N(10)
DEFINE_GV_ARGUMENT_N(11)
DEFINE_GV_ARGUMENT_N(12)
DEFINE_GV_ARGUMENT_N(13)
DEFINE_GV_ARGUMENT_N(14)
DEFINE_GV_ARGUMENT_N(15)

#undef DEFINE_GV_ARGUMENT_N

bool GV_Room(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Current_Room;
    return true;
}

bool GV_RoomFirst(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Room_First();
    return true;
}

bool GV_RoomLast(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Room_Last();
    return true;
}

bool GV_TransitionKind(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Transition_Kind;
    return true;
}

bool GV_TransitionSteps(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = 0.0;
    return true;
}

bool GV_Score(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Score;
    return true;
}

bool GV_Lives(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Lives;
    return true;
}

bool GV_Health(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = Health;
    return true;
}

bool GV_GameDisplayName(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    YYCreateString(val, g_pGameDisplayName);
    return true;
}

bool GV_GameProjectName(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    YYCreateString(val, g_pGameProjectName);
    return true;
}

bool GV_GameId(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Game_Id;
    return true;
}

bool GV_GameGuId(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    YYCreateString(val, (const char*)NULL);
    return true;
}

bool GV_ProgramDirectory(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    String path = ExtractFilePath(GetExeName());
    CreateDirectoryWithTrailingSlash(val, path);
    MemoryManager::Free(path);
    return true;
}

void CreateDirectoryWithTrailingSlash(RValue* _pVal, const char* _pDir)
{
    size_t len = strlen(_pDir);
    char last = _pDir[len - 1];
    if ((last == '/') || (last == '\\'))
    {
        YYCreateString(_pVal, _pDir);
    }
    else
    {
        char* pBuf = (char*)YYAlloc((int)(len + 2));
        strcpy(pBuf, _pDir);
        pBuf[len]     = '/';
        pBuf[len + 1] = '\0';
        YYCreateString(_pVal, pBuf);
        if (pBuf != _pDir)
        {
            YYFree(pBuf);
        }
    }
}

void SetWorkingDirectory()
{
    if (g_pWorkingDirectory == NULL)
    {
        g_pWorkingDirectory = (char*)YYStrDup("assets/");
    }
}

bool GV_WorkingDirectory(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    CreateDirectoryWithTrailingSlash(val, g_pWorkingDirectory);
    return true;
}

bool GV_SaveDirectory(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    CreateDirectoryWithTrailingSlash(val, GetSavePrePend());
    return true;
}

bool GV_TempDirectory(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    const char* pDir = File_TempDir();
    CreateDirectoryWithTrailingSlash(val, pDir);
    MemoryManager::Free(pDir);
    return true;
}

bool GV_InstanceCount(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetActiveList()->m_Count;
    return true;
}

bool GV_InstanceId(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    val->kind = VALUE_REAL;
    val->val  = -4.0;
    if ((ind < 0) || (ind >= Run_Room->GetActiveList()->m_Count))
    {
        return true;
    }

    CInstance* pInst = Run_Room->GetActiveList()->m_pFirst;
    int idx = ind;
    while (pInst != NULL)
    {
        if (idx == 0)
        {
            val->val = (double)pInst->GetID();
            return true;
        }
        --idx;
        pInst = pInst->GetNext();
    }
    return true;
}

bool GV_RoomWidth(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetWidth();
    return true;
}

bool GV_RoomHeight(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetHeight();
    return true;
}

bool GV_RoomCaption(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    YYCreateString(val, Run_Room->GetCaption());
    return true;
}

bool GV_RoomSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    if (g_isZeus)
    {
        val->val = g_GameTimer.GetFPS();
    }
    else
    {
        val->val = (double)Run_Room->GetSpeed();
    }
    return true;
}

bool GV_RoomPersistent(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetPersistent();
    return true;
}

// ============================================================================
// Built-in global variable getters: backgrounds
// ============================================================================

bool GV_BackgroundColor(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetColor();
    return true;
}

bool GV_BackgroundShowColor(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetShowColor();
    return true;
}

bool GV_BackgroundVisible(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->visible;
    return true;
}

bool GV_BackgroundForeground(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->foreground;
    return true;
}

bool GV_BackgroundIndex(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->index;
    return true;
}

bool GV_BackgroundX(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->x;
    return true;
}

bool GV_BackgroundY(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->y;
    return true;
}

bool GV_BackgroundWidth(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = 0.0;
    int bgInd = Run_Room->GetBackground(ind)->index;
    if (Background_Exists(bgInd))
    {
        val->val = (double)Background_Data(bgInd)->GetWidth();
    }
    return true;
}

bool GV_BackgroundHeight(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = 0.0;
    int bgInd = Run_Room->GetBackground(ind)->index;
    if (Background_Exists(bgInd))
    {
        val->val = (double)Background_Data(bgInd)->GetHeight();
    }
    return true;
}

bool GV_BackgroundHTiled(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->htiled;
    return true;
}

bool GV_BackgroundVTiled(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->vtiled;
    return true;
}

bool GV_BackgroundXScale(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->xscale;
    return true;
}

bool GV_BackgroundYScale(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->yscale;
    return true;
}

bool GV_BackgroundHSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->hspeed;
    return true;
}

bool GV_BackgroundVSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->vspeed;
    return true;
}

bool GV_BackgroundBlend(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->blend;
    return true;
}

bool GV_BackgroundAlpha(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetBackground(ind)->alpha;
    return true;
}

// ============================================================================
// Built-in global variable getters: views
// ============================================================================

bool GV_ViewEnabled(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetEnableViews();
    return true;
}

bool GV_ViewCurrent(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Current_View;
    return true;
}

bool GV_ViewVisible(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->visible;
    return true;
}

bool GV_ViewXview(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->xview;
    return true;
}

bool GV_ViewYview(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->yview;
    return true;
}

bool GV_ViewWview(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->wview;
    return true;
}

bool GV_ViewHview(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->hview;
    return true;
}

bool GV_ViewXport(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->xport;
    return true;
}

bool GV_ViewYport(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->yport;
    return true;
}

bool GV_ViewWport(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->wport;
    return true;
}

bool GV_ViewHport(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->hport;
    return true;
}

bool GV_ViewAngle(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->angle;
    return true;
}

bool GV_ViewHBorder(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->hborder;
    return true;
}

bool GV_ViewVBorder(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->vborder;
    return true;
}

bool GV_ViewHSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->hspeed;
    return true;
}

bool GV_ViewVspeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->vspeed;
    return true;
}

bool GV_ViewObject(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->index;
    return true;
}

// ============================================================================
// Built-in global variable getters: input, score/captions, timing, system
// ============================================================================

bool GV_MouseX(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)GR_Window_Views_Mouse_Get_X(0);
    return true;
}

bool GV_MouseY(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)GR_Window_Views_Mouse_Get_Y(0);
    return true;
}

bool GV_MouseButton(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)IO_Button_Current_Get(0);
    return true;
}

bool GV_MouseLastButton(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)IO_Button_Last_Get(0);
    return true;
}

bool GV_KeyboardKey(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)IO_Key_Current_Get();
    return true;
}

bool GV_KeyboardLastKey(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)IO_Key_Last_Get();
    return true;
}

bool GV_KeyboardLastChar(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    char  buf[16];
    char* p = buf;
    utf8_add_char(&p, IO_Char_Last_Get());
    utf8_add_char(&p, 0);
    YYCreateString(val, buf);
    return true;
}

bool GV_KeyboardString(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    YYCreateString(val, IO_String_Get());
    return true;
}

bool GV_ShowScore(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Score_ShowCaption;
    return true;
}

bool GV_ShowLives(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Lives_ShowCaption;
    return true;
}

bool GV_ShowHealth(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Health_ShowCaption;
    return true;
}

bool GV_CaptionScore(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    YYCreateString(val, Score_Caption);
    return true;
}

bool GV_CaptionLives(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    YYCreateString(val, Lives_Caption);
    return true;
}

bool GV_CaptionHealth(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    YYCreateString(val, Health_Caption);
    return true;
}

bool GV_CursorSprite(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Cursor_Sprite;
    return true;
}

bool GV_FontTexturePageSize(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    // Preserve authentic Runner quirk: sets VALUE_INT64 while writing val (double)
    val->kind = VALUE_INT64;
    val->val  = (double)g_nFontTextureSize;
    return true;
}

bool SV_FontTexturePageSize(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    g_nFontTextureSize = YYGetInt32(val, 0);
    return true;
}

bool GV_Fps(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Fps;
    return true;
}

bool GV_FpsReal(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)g_curRoomFPS;
    return true;
}

bool GV_CurrentTime(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    int64 t = Timing_Time();
    val->kind = VALUE_REAL;
    val->val  = (double)(t / 1000);
    return true;
}

bool GV_CurrentYear(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)(CurrentTimeToTM()->tm_year + 1900);
    return true;
}

bool GV_CurrentMonth(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)(CurrentTimeToTM()->tm_mon + 1);
    return true;
}

bool GV_CurrentDay(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)CurrentTimeToTM()->tm_mday;
    return true;
}

bool GV_CurrentWeekday(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)CurrentTimeToTM()->tm_wday;
    return true;
}

bool GV_CurrentHour(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)CurrentTimeToTM()->tm_hour;
    return true;
}

bool GV_CurrentMinute(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)CurrentTimeToTM()->tm_min;
    return true;
}

bool GV_CurrentSecond(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)CurrentTimeToTM()->tm_sec;
    return true;
}

// ============================================================================
// Built-in global variable setters: arguments, room, backgrounds, views, IO
// ============================================================================

bool SV_Argument(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= 16))
    {
        ind = 0;
    }
    SET_RValue(&Argument[ind], val, ARRAY_INDEX_NO_INDEX);
    return true;
}

#define DEFINE_SV_ARGUMENT_N(N)                                            \
    bool SV_Argument##N(CInstance* inst, int ind, RValue* val)             \
    {                                                                      \
        (void)inst;                                                        \
        SET_RValue(&Argument[(N)], val, ind);                              \
        return true;                                                       \
    }

DEFINE_SV_ARGUMENT_N(0)
DEFINE_SV_ARGUMENT_N(1)
DEFINE_SV_ARGUMENT_N(2)
DEFINE_SV_ARGUMENT_N(3)
DEFINE_SV_ARGUMENT_N(4)
DEFINE_SV_ARGUMENT_N(5)
DEFINE_SV_ARGUMENT_N(6)
DEFINE_SV_ARGUMENT_N(7)
DEFINE_SV_ARGUMENT_N(8)
DEFINE_SV_ARGUMENT_N(9)
DEFINE_SV_ARGUMENT_N(10)
DEFINE_SV_ARGUMENT_N(11)
DEFINE_SV_ARGUMENT_N(12)
DEFINE_SV_ARGUMENT_N(13)
DEFINE_SV_ARGUMENT_N(14)
DEFINE_SV_ARGUMENT_N(15)

#undef DEFINE_SV_ARGUMENT_N

bool SV_Room(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    int room = (int)lrint(val->val);
    Command_GotoRoom(room, Transition_Kind);
    return true;
}

bool SV_TransitionKind(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Transition_Kind = (int)lrint(val->val);
    dbg_csol.Output("BUG: Room transitions don't function well - setting to 0 - look at Variable_BuiltIn.cpp SV_TransitionKind() .\n");
    Transition_Kind = 0;
    return true;
}

bool SV_TransitionSteps(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    (void)val;
    return true;
}

bool SV_Score(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Score = (int)lrint(REAL_RValue(val));
    return true;
}

bool SV_Lives(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    int prev = Lives;
    int next = (int)lrint(REAL_RValue(val));
    Lives = next;
    if ((prev > 0) && (next <= 0))
    {
        Perform_Event_All(EVENT_OTHER, EVENT_OTHER_NOLIVES);
    }
    return true;
}

bool SV_Health(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    double prev = Health;
    double next = REAL_RValue(val);
    Health = next;
    if ((prev > 0.0) && (next <= 0.0))
    {
        Perform_Event_All(EVENT_OTHER, EVENT_OTHER_NOHEALTH);
    }
    return true;
}

bool SV_RoomHeight(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Run_Room->SetHeight((int)lrint(REAL_RValue(val)));
    return true;
}

bool SV_RoomWidth(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Run_Room->SetWidth((int)lrint(REAL_RValue(val)));
    return true;
}

bool SV_RoomCaption(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Run_Room->SetCaption(GetNullableString(val));
    return true;
}

bool SV_RoomSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    double speed = REAL_RValue(val);
    int    iSpeed = (int)lrint(speed);
    if (iSpeed <= 0)
    {
        Error_Show_Action("Trying to set the room speed to a value <= 0.", false);
        return false;
    }
    if (g_isZeus)
    {
        g_GameTimer.SetFrameRate(speed);
    }
    else
    {
        Run_Room->SetSpeed((int)speed);
    }
    return true;
}

bool SV_RoomPersistent(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Run_Room->SetPersistent(lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_BackgroundColor(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Run_Room->SetColor((TColor)lrint(REAL_RValue(val)));
    return true;
}

bool SV_BackgroundShowColor(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Run_Room->SetShowColor(lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_BackgroundVisible(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->visible = (lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_BackgroundForeground(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->foreground = (lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_BackgroundIndex(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->index = (int)lrint(REAL_RValue(val));
    return true;
}

bool SV_BackgroundX(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->x = (float)REAL_RValue(val);
    return true;
}

bool SV_BackgroundY(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->y = (float)REAL_RValue(val);
    return true;
}

bool SV_BackgroundHTiled(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->htiled = (lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_BackgroundVTiled(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->vtiled = (lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_BackgroundXScale(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->xscale = (float)REAL_RValue(val);
    return true;
}

bool SV_BackgroundYScale(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->yscale = (float)REAL_RValue(val);
    return true;
}

bool SV_BackgroundHSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->hspeed = (float)REAL_RValue(val);
    return true;
}

bool SV_BackgroundVSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->vspeed = (float)REAL_RValue(val);
    return true;
}

bool SV_BackgroundBlend(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->blend = (int)lrint(REAL_RValue(val));
    return true;
}

bool SV_BackgroundAlpha(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_BACKGROUND)) ind = 0;
    Run_Room->GetBackground(ind)->alpha = (float)REAL_RValue(val);
    return true;
}

bool SV_ViewEnabled(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Run_Room->SetEnableViews(lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_ViewVisible(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->visible = (lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_ViewXview(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->xview = (float)REAL_RValue(val);
    DirtyRoomExtents();
    return true;
}

bool SV_ViewYview(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->yview = (float)REAL_RValue(val);
    DirtyRoomExtents();
    return true;
}

bool SV_ViewWview(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->wview = (float)REAL_RValue(val);
    DirtyRoomExtents();
    return true;
}

bool SV_ViewHview(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->hview = (float)REAL_RValue(val);
    DirtyRoomExtents();
    return true;
}

bool SV_ViewXport(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->xport = (int)lrint(REAL_RValue(val));
    DirtyRoomExtents();
    return true;
}

bool SV_ViewYport(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->yport = (int)lrint(REAL_RValue(val));
    DirtyRoomExtents();
    return true;
}

bool SV_ViewWport(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->wport = (int)lrint(REAL_RValue(val));
    DirtyRoomExtents();
    return true;
}

bool SV_ViewHport(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->hport = (int)lrint(REAL_RValue(val));
    DirtyRoomExtents();
    return true;
}

bool SV_ViewAngle(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->angle = (float)REAL_RValue(val);
    DirtyRoomExtents();
    return true;
}

bool SV_ViewHBorder(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->hborder = (int)lrint(REAL_RValue(val));
    return true;
}

bool SV_ViewVBorder(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->vborder = (int)lrint(REAL_RValue(val));
    return true;
}

bool SV_ViewHSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->hspeed = (int)lrint(REAL_RValue(val));
    return true;
}

bool SV_ViewVSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->vspeed = (int)lrint(REAL_RValue(val));
    return true;
}

bool SV_ViewObject(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->index = (int)lrint(REAL_RValue(val));
    return true;
}

bool SV_MouseLastButton(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    IO_Button_Last_Set((int)lrint(REAL_RValue(val)), 0);
    return true;
}

bool SV_MouseButton(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    IO_Button_Current_Set((int)lrint(REAL_RValue(val)), 0);
    return true;
}

bool SV_KeyboardLastKey(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    IO_Key_Last_Set((int)lrint(REAL_RValue(val)));
    return true;
}

bool SV_KeyboardKey(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    IO_Key_Current_Set((int)lrint(REAL_RValue(val)));
    return true;
}

bool SV_KeyboardLastChar(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    const char* pStr = GetNullableString(val);
    if (pStr != NULL)
    {
        IO_Char_Last_Set(*pStr);
    }
    return true;
}

bool SV_KeyboardString(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    IO_String_Set(GetNullableString(val));
    return true;
}

bool SV_ShowScore(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Score_ShowCaption    = (lrint(REAL_RValue(val)) > 0);
    Score_ShowCaptionSet = true;
    return true;
}

bool SV_ShowLives(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Lives_ShowCaption = (lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_ShowHealth(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Health_ShowCaption = (lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_CaptionScore(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Score_Caption = RefString::assign(val->pRefString);
    return true;
}

bool SV_CaptionLives(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Lives_Caption = RefString::assign(val->pRefString);
    return true;
}

bool SV_CaptionHealth(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Health_Caption = RefString::assign(val->pRefString);
    return true;
}

bool SV_CursorSprite(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Cursor_Sprite = (int)lrint(REAL_RValue(val));
    return true;
}

bool GV_EventType(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Current_Event_Type;
    return true;
}

bool GV_EventNumber(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Current_Event_Number;
    return true;
}

bool GV_EventObject(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Current_Object;
    return true;
}

bool GV_EventAction(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Current_Action_Index;
    return true;
}

bool GV_SecureMode(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = 0.0;
    return true;
}

bool GV_ErrorOccurred(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Display_Error_Occurred;
    return true;
}

bool SV_ErrorOccurred(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Display_Error_Occurred = (val->val >= 0.5);
    return true;
}

bool GV_ErrorLast(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    YYCreateString(val, Display_Error_Message);
    return true;
}

bool SV_ErrorLast(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    Display_Error_Message = RefString::assign(val->pRefString);
    return true;
}

bool GV_GamemakerRegistered(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Registered_Mode;
    return true;
}

bool GV_ApplicationSurface(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)g_ApplicationSurface;
    return true;
}

bool GV_ViewSurfaceID(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->SurfaceID;
    return true;
}

bool SV_ViewSurfaceID(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->SurfaceID = (int)lrint(REAL_RValue(val));
    return true;
}

bool GV_ViewCamera(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)Run_Room->GetView(ind)->cameraID;
    return true;
}

bool SV_ViewCamera(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    if ((ind < 0) || (ind >= MAX_VIEW)) ind = 0;
    Run_Room->GetView(ind)->cameraID = (int)lrint(REAL_RValue(val));
    return true;
}

// ============================================================================
// Global built-in variable registration table (120 variables + YoYo extras)
// ============================================================================

void InitGlobalVariables()
{
    g_nStartGlobalVariables = builtin_numb;

    Variable_BuiltIn_Add("argument_relative", GV_ArgumentRelative, NULL, false);
    Variable_BuiltIn_Add("argument", GV_Argument, SV_Argument, true);
    Variable_BuiltIn_Add("argument0", GV_Argument0, SV_Argument0, true);
    Variable_BuiltIn_Add("argument1", GV_Argument1, SV_Argument1, true);
    Variable_BuiltIn_Add("argument2", GV_Argument2, SV_Argument2, true);
    Variable_BuiltIn_Add("argument3", GV_Argument3, SV_Argument3, true);
    Variable_BuiltIn_Add("argument4", GV_Argument4, SV_Argument4, true);
    Variable_BuiltIn_Add("argument5", GV_Argument5, SV_Argument5, true);
    Variable_BuiltIn_Add("argument6", GV_Argument6, SV_Argument6, true);
    Variable_BuiltIn_Add("argument7", GV_Argument7, SV_Argument7, true);
    Variable_BuiltIn_Add("argument8", GV_Argument8, SV_Argument8, true);
    Variable_BuiltIn_Add("argument9", GV_Argument9, SV_Argument9, true);
    Variable_BuiltIn_Add("argument10", GV_Argument10, SV_Argument10, true);
    Variable_BuiltIn_Add("argument11", GV_Argument11, SV_Argument11, true);
    Variable_BuiltIn_Add("argument12", GV_Argument12, SV_Argument12, true);
    Variable_BuiltIn_Add("argument13", GV_Argument13, SV_Argument13, true);
    Variable_BuiltIn_Add("argument14", GV_Argument14, SV_Argument14, true);
    Variable_BuiltIn_Add("argument15", GV_Argument15, SV_Argument15, true);
    Variable_BuiltIn_Add("argument_count", GV_ArgumentCount, NULL, true);
    Variable_BuiltIn_Add("debug_mode", GV_DebugMode, NULL, true);
    Variable_BuiltIn_Add("pointer_invalid", GV_PointerInvalid, NULL, false);
    Variable_BuiltIn_Add("pointer_null", GV_PointerNull, NULL, false);
    Variable_BuiltIn_Add("undefined", GV_Undefined, NULL, false);
    Variable_BuiltIn_Add("room", GV_Room, SV_Room, true);
    Variable_BuiltIn_Add("room_first", GV_RoomFirst, NULL, false);
    Variable_BuiltIn_Add("room_last", GV_RoomLast, NULL, false);
    Variable_BuiltIn_Add("transition_kind", GV_TransitionKind, SV_TransitionKind, true);
    Variable_BuiltIn_Add("transition_steps", GV_TransitionSteps, SV_TransitionSteps, true);
    Variable_BuiltIn_Add("score", GV_Score, SV_Score, true);
    Variable_BuiltIn_Add("lives", GV_Lives, SV_Lives, true);
    Variable_BuiltIn_Add("health", GV_Health, SV_Health, true);
    Variable_BuiltIn_Add("game_id", GV_GameId, NULL, false);
    Variable_BuiltIn_Add("game_guid", GV_GameGuId, NULL, false);
    Variable_BuiltIn_Add("game_display_name", GV_GameDisplayName, NULL, false);
    Variable_BuiltIn_Add("game_project_name", GV_GameProjectName, NULL, false);
    Variable_BuiltIn_Add("game_save_id", GV_SaveDirectory, NULL, false);
    Variable_BuiltIn_Add("working_directory", GV_WorkingDirectory, NULL, false);
    Variable_BuiltIn_Add("temp_directory", GV_TempDirectory, NULL, false);
    Variable_BuiltIn_Add("program_directory", GV_ProgramDirectory, NULL, false);
    Variable_BuiltIn_Add("instance_count", GV_InstanceCount, NULL, false);
    Variable_BuiltIn_Add("instance_id", GV_InstanceId, NULL, false);
    Variable_BuiltIn_Add("room_width", GV_RoomWidth, SV_RoomWidth, false);
    Variable_BuiltIn_Add("room_height", GV_RoomHeight, SV_RoomHeight, false);
    Variable_BuiltIn_Add("room_caption", GV_RoomCaption, SV_RoomCaption, true);
    Variable_BuiltIn_Add("room_speed", GV_RoomSpeed, SV_RoomSpeed, true);
    Variable_BuiltIn_Add("room_persistent", GV_RoomPersistent, SV_RoomPersistent, true);
    Variable_BuiltIn_Add("background_color", GV_BackgroundColor, SV_BackgroundColor, true);
    Variable_BuiltIn_Add("background_showcolor", GV_BackgroundShowColor, SV_BackgroundShowColor, true);
    Variable_BuiltIn_Add("background_colour", GV_BackgroundColor, SV_BackgroundColor, true);
    Variable_BuiltIn_Add("background_showcolour", GV_BackgroundShowColor, SV_BackgroundShowColor, true);
    Variable_BuiltIn_Add("background_visible", GV_BackgroundVisible, SV_BackgroundVisible, true);
    Variable_BuiltIn_Add("background_foreground", GV_BackgroundForeground, SV_BackgroundForeground, true);
    Variable_BuiltIn_Add("background_index", GV_BackgroundIndex, SV_BackgroundIndex, true);
    Variable_BuiltIn_Add("background_x", GV_BackgroundX, SV_BackgroundX, true);
    Variable_BuiltIn_Add("background_y", GV_BackgroundY, SV_BackgroundY, true);
    Variable_BuiltIn_Add("background_width", GV_BackgroundWidth, NULL, false);
    Variable_BuiltIn_Add("background_height", GV_BackgroundHeight, NULL, false);
    Variable_BuiltIn_Add("background_htiled", GV_BackgroundHTiled, SV_BackgroundHTiled, true);
    Variable_BuiltIn_Add("background_vtiled", GV_BackgroundVTiled, SV_BackgroundVTiled, true);
    Variable_BuiltIn_Add("background_xscale", GV_BackgroundXScale, SV_BackgroundXScale, true);
    Variable_BuiltIn_Add("background_yscale", GV_BackgroundYScale, SV_BackgroundYScale, true);
    Variable_BuiltIn_Add("background_hspeed", GV_BackgroundHSpeed, SV_BackgroundHSpeed, true);
    Variable_BuiltIn_Add("background_vspeed", GV_BackgroundVSpeed, SV_BackgroundVSpeed, true);
    Variable_BuiltIn_Add("background_blend", GV_BackgroundBlend, SV_BackgroundBlend, true);
    Variable_BuiltIn_Add("background_alpha", GV_BackgroundAlpha, SV_BackgroundAlpha, true);
    Variable_BuiltIn_Add("view_enabled", GV_ViewEnabled, SV_ViewEnabled, true);
    Variable_BuiltIn_Add("view_current", GV_ViewCurrent, NULL, false);
    Variable_BuiltIn_Add("view_visible", GV_ViewVisible, SV_ViewVisible, true);
    Variable_BuiltIn_Add("view_xview", GV_ViewXview, SV_ViewXview, true);
    Variable_BuiltIn_Add("view_yview", GV_ViewYview, SV_ViewYview, true);
    Variable_BuiltIn_Add("view_wview", GV_ViewWview, SV_ViewWview, true);
    Variable_BuiltIn_Add("view_hview", GV_ViewHview, SV_ViewHview, true);
    Variable_BuiltIn_Add("view_xport", GV_ViewXport, SV_ViewXport, true);
    Variable_BuiltIn_Add("view_yport", GV_ViewYport, SV_ViewYport, true);
    Variable_BuiltIn_Add("view_wport", GV_ViewWport, SV_ViewWport, true);
    Variable_BuiltIn_Add("view_hport", GV_ViewHport, SV_ViewHport, true);
    Variable_BuiltIn_Add("view_angle", GV_ViewAngle, SV_ViewAngle, true);
    Variable_BuiltIn_Add("view_hborder", GV_ViewHBorder, SV_ViewHBorder, true);
    Variable_BuiltIn_Add("view_vborder", GV_ViewVBorder, SV_ViewVBorder, true);
    Variable_BuiltIn_Add("view_hspeed", GV_ViewHSpeed, SV_ViewHSpeed, true);
    Variable_BuiltIn_Add("view_vspeed", GV_ViewVspeed, SV_ViewVSpeed, true);
    Variable_BuiltIn_Add("view_object", GV_ViewObject, SV_ViewObject, true);
    Variable_BuiltIn_Add("view_surface_id", GV_ViewSurfaceID, SV_ViewSurfaceID, true);
    Variable_BuiltIn_Add("view_camera", GV_ViewCamera, SV_ViewCamera, true);
    Variable_BuiltIn_Add("mouse_x", GV_MouseX, NULL, false);
    Variable_BuiltIn_Add("mouse_y", GV_MouseY, NULL, false);
    Variable_BuiltIn_Add("mouse_button", GV_MouseButton, SV_MouseButton, true);
    Variable_BuiltIn_Add("mouse_lastbutton", GV_MouseLastButton, SV_MouseLastButton, true);
    Variable_BuiltIn_Add("keyboard_key", GV_KeyboardKey, SV_KeyboardKey, true);
    Variable_BuiltIn_Add("keyboard_lastkey", GV_KeyboardLastKey, SV_KeyboardLastKey, true);
    Variable_BuiltIn_Add("keyboard_lastchar", GV_KeyboardLastChar, SV_KeyboardLastChar, true);
    Variable_BuiltIn_Add("keyboard_string", GV_KeyboardString, SV_KeyboardString, true);
    Variable_BuiltIn_Add("cursor_sprite", GV_CursorSprite, SV_CursorSprite, true);
    Variable_BuiltIn_Add("show_score", GV_ShowScore, SV_ShowScore, true);
    Variable_BuiltIn_Add("show_lives", GV_ShowLives, SV_ShowLives, true);
    Variable_BuiltIn_Add("show_health", GV_ShowHealth, SV_ShowHealth, true);
    Variable_BuiltIn_Add("caption_score", GV_CaptionScore, SV_CaptionScore, true);
    Variable_BuiltIn_Add("caption_lives", GV_CaptionLives, SV_CaptionLives, true);
    Variable_BuiltIn_Add("caption_health", GV_CaptionHealth, SV_CaptionHealth, true);
    Variable_BuiltIn_Add("fps", GV_Fps, NULL, false);
    Variable_BuiltIn_Add("fps_real", GV_FpsReal, NULL, false);
    Variable_BuiltIn_Add("current_time", GV_CurrentTime, NULL, false);
    Variable_BuiltIn_Add("current_year", GV_CurrentYear, NULL, false);
    Variable_BuiltIn_Add("current_month", GV_CurrentMonth, NULL, false);
    Variable_BuiltIn_Add("current_day", GV_CurrentDay, NULL, false);
    Variable_BuiltIn_Add("current_weekday", GV_CurrentWeekday, NULL, false);
    Variable_BuiltIn_Add("current_hour", GV_CurrentHour, NULL, false);
    Variable_BuiltIn_Add("current_minute", GV_CurrentMinute, NULL, false);
    Variable_BuiltIn_Add("current_second", GV_CurrentSecond, NULL, false);
    Variable_BuiltIn_Add("event_type", GV_EventType, NULL, false);
    Variable_BuiltIn_Add("event_number", GV_EventNumber, NULL, false);
    Variable_BuiltIn_Add("event_object", GV_EventObject, NULL, false);
    Variable_BuiltIn_Add("event_action", GV_EventAction, NULL, false);
    Variable_BuiltIn_Add("secure_mode", GV_SecureMode, NULL, false);
    Variable_BuiltIn_Add("error_occurred", GV_ErrorOccurred, SV_ErrorOccurred, true);
    Variable_BuiltIn_Add("error_last", GV_ErrorLast, SV_ErrorLast, true);
    Variable_BuiltIn_Add("gamemaker_registered", GV_GamemakerRegistered, NULL, false);
    Variable_BuiltIn_Add("gamemaker_pro", GV_GamemakerRegistered, NULL, false);
    Variable_BuiltIn_Add("application_surface", GV_ApplicationSurface, NULL, false);
    Variable_BuiltIn_Add("font_texture_page_size", GV_FontTexturePageSize, SV_FontTexturePageSize, false);

    InitYoYoBuiltInVariables();
}

// ============================================================================
// Built-in instance variable getters: transform, sprite, path, timeline, async
// ============================================================================

bool GV_X(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetX();
    return true;
}

bool GV_Y(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetY();
    return true;
}

bool GV_XPrevious(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetXprevious();
    return true;
}

bool GV_YPrevious(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetYprevious();
    return true;
}

bool GV_XStart(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetXstart();
    return true;
}

bool GV_YStart(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetYstart();
    return true;
}

bool GV_Hspeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetHspeed();
    return true;
}

bool GV_Vspeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetVspeed();
    return true;
}

bool GV_Direction(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetDirection();
    return true;
}

bool GV_Speed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetSpeed();
    return true;
}

bool GV_Friction(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetFriction();
    return true;
}

bool GV_Gravity(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetGravity();
    return true;
}

bool GV_GravityDir(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetGravityDir();
    return true;
}

bool GV_Id(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetID();
    return true;
}

bool GV_Alarm(CInstance* inst, int ind, RValue* val)
{
    if ((ind < 0) || (ind >= MAXTIMER)) ind = 0;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetTimer(ind);
    return true;
}

bool GV_Solid(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetSolid();
    return true;
}

bool GV_Visible(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetVisible();
    return true;
}

bool GV_Persistent(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetPersistent();
    return true;
}

bool GV_ObjectIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetObjectIndex();
    return true;
}

bool GV_Depth(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetDepth();
    return true;
}

bool GV_Bbl(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetBBox()->left;
    return true;
}

bool GV_Bbr(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetBBox()->right;
    return true;
}

bool GV_Bbb(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetBBox()->bottom;
    return true;
}

bool GV_Bbt(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetBBox()->top;
    return true;
}

bool GV_SpriteIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetSpriteIndex();
    return true;
}

bool GV_ImageIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetImageIndex();
    return true;
}

bool GV_ImageSingle(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    if (inst->GetImageSpeed() == 0.0f)
    {
        val->val = (double)inst->GetImageIndex();
    }
    else
    {
        val->val = -1.0;
    }
    return true;
}

bool GV_ImageNumber(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetImageNumber();
    return true;
}

bool GV_SpriteWidth(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    int spr = inst->GetSpriteIndex();
    if (Sprite_Exists(spr))
    {
        val->val = (double)((float)Sprite_Data(spr)->GetWidth() * inst->GetImageScaleX());
    }
    else
    {
        val->val = 0.0;
    }
    return true;
}

bool GV_SpriteHeight(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    int spr = inst->GetSpriteIndex();
    if (Sprite_Exists(spr))
    {
        val->val = (double)((float)Sprite_Data(spr)->GetHeight() * inst->GetImageScaleY());
    }
    else
    {
        val->val = 0.0;
    }
    return true;
}

bool GV_SpriteXOffset(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    int spr = inst->GetSpriteIndex();
    if (Sprite_Exists(spr))
    {
        val->val = (double)((float)Sprite_Data(spr)->GetXOrigin() * inst->GetImageScaleX());
    }
    else
    {
        val->val = 0.0;
    }
    return true;
}

bool GV_SpriteYOffset(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    int spr = inst->GetSpriteIndex();
    if (Sprite_Exists(spr))
    {
        val->val = (double)((float)Sprite_Data(spr)->GetYOrigin() * inst->GetImageScaleY());
    }
    else
    {
        val->val = 0.0;
    }
    return true;
}

bool GV_ImageXScale(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetImageScaleX();
    return true;
}

bool GV_ImageYScale(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetImageScaleY();
    return true;
}

bool GV_ImageAngle(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetImageAngle();
    return true;
}

bool GV_ImageAlpha(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetImageAlpha();
    return true;
}

bool GV_ImageBlend(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetImageBlend();
    return true;
}

bool GV_ImageSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetImageSpeed();
    return true;
}

bool GV_MaskIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetMaskIndex();
    return true;
}

bool GV_PathIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetPathIndex();
    return true;
}

bool GV_PathPosition(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetPathPosition();
    return true;
}

bool GV_PathPositionPrevious(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetPathPositionPrevious();
    return true;
}

bool GV_PathSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetPathSpeed();
    return true;
}

bool GV_PathScale(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetPathScale();
    return true;
}

bool GV_PathOrientation(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetPathOrientation();
    return true;
}

bool GV_PathEndAction(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetPathEnd();
    return true;
}

bool GV_TimelineIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetTimelineIndex();
    return true;
}

bool GV_TimelinePosition(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetTimelinePosition();
    return true;
}

bool GV_TimelineSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetTimelineSpeed();
    return true;
}

bool GV_TimelineRunning(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetTimelineRunning();
    return true;
}

bool GV_TimelineLoop(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)inst->GetTimelineLoop();
    return true;
}

bool GV_AsyncLoad(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)g_HTTP_AsyncLoad;
    return true;
}

bool GV_EventData(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)g_Generic_EventData;
    return true;
}

bool GV_IAPEventData(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)g_IAP_EventData;
    return true;
}

// ============================================================================
// Built-in instance variable setters: transform, sprite, path, timeline
// ============================================================================

bool SV_X(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetPosition((float)REAL_RValue(val), inst->GetY());
    return true;
}

bool SV_Y(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetPosition(inst->GetX(), (float)REAL_RValue(val));
    return true;
}

bool SV_XPrevious(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetXprevious((float)REAL_RValue(val));
    return true;
}

bool SV_YPrevious(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetYprevious((float)REAL_RValue(val));
    return true;
}

bool SV_XStart(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetXstart((float)REAL_RValue(val));
    return true;
}

bool SV_YStart(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetYstart((float)REAL_RValue(val));
    return true;
}

bool SV_HSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetHspeed((float)REAL_RValue(val));
    return true;
}

bool SV_VSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetVspeed((float)REAL_RValue(val));
    return true;
}

bool SV_Direction(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetDirection((float)REAL_RValue(val));
    return true;
}

bool SV_Speed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetSpeed((float)REAL_RValue(val));
    return true;
}

bool SV_Friction(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetFriction((float)REAL_RValue(val));
    return true;
}

bool SV_Gravity(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetGravity((float)REAL_RValue(val));
    return true;
}

bool SV_GravityDir(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetGravityDir((float)REAL_RValue(val));
    return true;
}

bool SV_Alarm(CInstance* inst, int ind, RValue* val)
{
    if ((ind < 0) || (ind >= MAXTIMER)) ind = 0;
    float v = (float)REAL_RValue(val);
    inst->SetTimer(ind, (int)lrint(v));
    return true;
}

bool SV_Solid(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    float v = (float)REAL_RValue(val);
    inst->SetSolid(lrint(v) != 0);
    return true;
}

bool SV_Visible(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    float v = (float)REAL_RValue(val);
    inst->SetVisible(lrint(v) != 0);
    return true;
}

bool SV_Persistent(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    float v = (float)REAL_RValue(val);
    inst->SetPersistent(lrint(v) != 0);
    return true;
}

bool SV_Depth(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    float newDepth = (float)REAL_RValue(val);
    if (inst->GetDepth() != newDepth)
    {
        inst->SetDepth(newDepth);
        CLayerManager::ChangeInstanceDepth(Run_Room, inst);
        g_InstanceChangeDepth.AddDupCheck(inst);
    }
    return true;
}

bool SV_SpriteIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetSpriteIndex(INT32_RValue(val));
    return true;
}

bool SV_ImageIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetImageIndex((float)REAL_RValue(val));
    return true;
}

bool SV_ImageSingle(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (REAL_RValue(val) >= 0.0)
    {
        inst->SetImageIndex((float)REAL_RValue(val));
        inst->SetImageSpeed(0.0f);
    }
    else
    {
        inst->SetImageSpeed(1.0f);
    }
    return true;
}

bool SV_ImageXScale(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetImageScaleX((float)REAL_RValue(val));
    return true;
}

bool SV_ImageYScale(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetImageScaleY((float)REAL_RValue(val));
    return true;
}

bool SV_ImageAngle(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetImageAngle((float)REAL_RValue(val));
    return true;
}

bool SV_ImageAlpha(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetImageAlpha((float)REAL_RValue(val));
    return true;
}

bool SV_ImageBlend(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetImageBlend((unsigned int)REAL_RValue(val));
    return true;
}

bool SV_ImageSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetImageSpeed((float)REAL_RValue(val));
    return true;
}

bool SV_MaskIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    float v = (float)REAL_RValue(val);
    inst->Set_MaskIndex((int)lrint(v));
    return true;
}

bool SV_PathPosition(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetPathPosition((float)REAL_RValue(val));
    return true;
}

bool SV_PathPositionPrevious(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetPathPositionPrevious((float)REAL_RValue(val));
    return true;
}

bool SV_PathSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetPathSpeed((float)REAL_RValue(val));
    return true;
}

bool SV_PathScale(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetPathScale((float)REAL_RValue(val));
    return true;
}

bool SV_PathOrientation(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetPathOrientation((float)REAL_RValue(val));
    return true;
}

bool SV_PathEndAction(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    float v = (float)REAL_RValue(val);
    inst->SetPathEnd((int)lrint(v));
    return true;
}

bool SV_TimelineIndex(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    float v = (float)REAL_RValue(val);
    inst->SetTimelineIndex((int)lrint(v));
    return true;
}

bool SV_TimelinePosition(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetTimelinePosition((float)REAL_RValue(val));
    return true;
}

bool SV_TimelineSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetTimelineSpeed((float)REAL_RValue(val));
    return true;
}

bool SV_TimelineRunning(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetTimelineRunning(lrint(REAL_RValue(val)) > 0);
    return true;
}

bool SV_TimelineLoop(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    inst->SetTimelineLoop(lrint(REAL_RValue(val)) > 0);
    return true;
}

// ============================================================================
// Built-in instance variable getters: physics, display, delta_time, layer
// ============================================================================

bool GV_PhysicsMass(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->GetMass();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsInertia(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->GetInertia();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsAngularVelocity(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->GetAngularVelocity();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsAngle(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->GetRotation();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsPositionX(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        val->val  = (double)(pObj->GetPositionX() / pWorld->GetPixelToMetreScale());
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsPositionY(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        val->val  = (double)(pObj->GetPositionY() / pWorld->GetPixelToMetreScale());
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsLinearVelocityX(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        val->val  = (double)(pObj->GetLinearVelocityX() / pWorld->GetPixelToMetreScale());
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsLinearVelocityY(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        val->val  = (double)(pObj->GetLinearVelocityY() / pWorld->GetPixelToMetreScale());
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsSpeedX(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        float vx = pObj->GetLinearVelocityX() / pWorld->GetPixelToMetreScale();
        if (g_isZeus)
        {
            val->val = (double)vx / g_GameTimer.GetFPS();
        }
        else
        {
            val->val = (double)(vx / (float)Run_Room->GetSpeed());
        }
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsSpeedY(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        float vy = pObj->GetLinearVelocityY() / pWorld->GetPixelToMetreScale();
        if (g_isZeus)
        {
            val->val = (double)vy / g_GameTimer.GetFPS();
        }
        else
        {
            val->val = (double)(vy / (float)Run_Room->GetSpeed());
        }
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsSpeed(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        float vx;
        float vy;
        if (g_isZeus)
        {
            vx = (pObj->GetLinearVelocityX() / pWorld->GetPixelToMetreScale()) / (float)g_GameTimer.GetFPS();
            vy = (pObj->GetLinearVelocityY() / pWorld->GetPixelToMetreScale()) / (float)g_GameTimer.GetFPS();
        }
        else
        {
            float fps = (float)Run_Room->GetSpeed();
            vx = (pObj->GetLinearVelocityX() / pWorld->GetPixelToMetreScale()) / fps;
            vy = (pObj->GetLinearVelocityY() / pWorld->GetPixelToMetreScale()) / fps;
        }
        val->val = (double)sqrtf((vx * vx) + (vy * vy));
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsAngularDamping(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->GetAngularDamping();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsLinearDamping(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->GetLinearDamping();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsCOM_X(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        val->val  = (double)(pObj->GetCentreOfMassX() / pWorld->GetPixelToMetreScale());
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsCOM_Y(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        val->val  = (double)(pObj->GetCentreOfMassY() / pWorld->GetPixelToMetreScale());
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsBodyDynamic(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->IsDynamic();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsBodyKinematic(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->IsKinematic();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsBullet(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->IsBullet();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsBodySleeping(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->IsSleeping();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsPositionXPrevious(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        val->val  = (double)(pObj->GetPositionXPrevious() / pWorld->GetPixelToMetreScale());
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsPositionYPrevious(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    if ((pObj != NULL) && (pWorld != NULL))
    {
        val->kind = VALUE_REAL;
        val->val  = (double)(pObj->GetPositionYPrevious() / pWorld->GetPixelToMetreScale());
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsCollisionPointCount(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsWorld* pWorld = Run_Room->GetPhysicsWorld();
    if (pWorld != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pWorld->GetCurrentContactPointCount(inst);
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsCollisionPositionX(CInstance* inst, int ind, RValue* val)
{
    CPhysicsWorld* pWorld = Run_Room->GetPhysicsWorld();
    if (pWorld != NULL)
    {
        float outX = 0.0f;
        float outY = 0.0f;
        if (pWorld->GetCurrentContactPosition(inst, ind, outX, outY))
        {
            val->kind = VALUE_REAL;
            val->val  = (double)outX;
        }
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsCollisionPositionY(CInstance* inst, int ind, RValue* val)
{
    CPhysicsWorld* pWorld = Run_Room->GetPhysicsWorld();
    if (pWorld != NULL)
    {
        float outX = 0.0f;
        float outY = 0.0f;
        if (pWorld->GetCurrentContactPosition(inst, ind, outX, outY))
        {
            val->kind = VALUE_REAL;
            val->val  = (double)outY;
        }
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsCollisionNormalX(CInstance* inst, int ind, RValue* val)
{
    CPhysicsWorld* pWorld = Run_Room->GetPhysicsWorld();
    if (pWorld != NULL)
    {
        float outX = 0.0f;
        float outY = 0.0f;
        if (pWorld->GetCurrentContactNormal(inst, ind, outX, outY))
        {
            val->kind = VALUE_REAL;
            val->val  = (double)outX;
        }
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsCollisionNormalY(CInstance* inst, int ind, RValue* val)
{
    CPhysicsWorld* pWorld = Run_Room->GetPhysicsWorld();
    if (pWorld != NULL)
    {
        float outX = 0.0f;
        float outY = 0.0f;
        if (pWorld->GetCurrentContactNormal(inst, ind, outX, outY))
        {
            val->kind = VALUE_REAL;
            val->val  = (double)outY;
        }
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_GetDisplayAA(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)Graphics::m_MultisampleAvail;
    return true;
}

bool GV_GetDeltaTime(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = (double)g_GML_DeltaTime;
    return true;
}

bool GV_GetWebGLEnabled(CInstance* inst, int ind, RValue* val)
{
    (void)inst;
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = 1.0;
    return true;
}

bool GV_PhysicsFixedRotation(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->IsFixedRotation();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

bool GV_PhysicsActive(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CPhysicsObject* pObj = inst->GetPhysicsObject();
    if (pObj != NULL)
    {
        val->kind = VALUE_REAL;
        val->val  = (double)pObj->IsActive();
    }
    else
    {
        val->kind = VALUE_UNDEFINED;
    }
    return true;
}

// ============================================================================
// Physics validation helper & built-in physics setters
// ============================================================================

bool CheckPhysicsError(CInstance* _inst, bool _checkobj, bool _checkworld)
{
    if (_checkworld && (Run_Room->GetPhysicsWorld() == NULL))
    {
        YYError("Can not set any physics properties as physics has not been in this room.", true);
        return false;
    }
    if (_checkobj && (_inst->GetPhysicsObject() == NULL))
    {
        YYError("Can not set the physics property for object \"%s\", as physics have not been enabled for this object.",
                _inst->GetObj()->GetName(), true);
        return false;
    }
    return true;
}

bool SV_PhysicsAngularVelocity(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, false))
    {
        return false;
    }
    inst->GetPhysicsObject()->SetAngularVelocity((float)REAL_RValue(val));
    return true;
}

bool SV_PhysicsAngle(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, false))
    {
        return false;
    }
    inst->GetPhysicsObject()->SetRotation((float)REAL_RValue(val));
    return true;
}

bool SV_PhysicsPositionX(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, true))
    {
        return false;
    }
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    float xMetres = (float)REAL_RValue(val) * pWorld->GetPixelToMetreScale();
    pObj->SetPosition(xMetres, pObj->GetPositionY());
    return true;
}

bool SV_PhysicsPositionY(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, true))
    {
        return false;
    }
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    float yMetres = (float)REAL_RValue(val) * pWorld->GetPixelToMetreScale();
    pObj->SetPosition(pObj->GetPositionX(), yMetres);
    return true;
}

bool SV_PhysicsLinearVelocityX(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, true))
    {
        return false;
    }
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    float vx = (float)REAL_RValue(val) * pWorld->GetPixelToMetreScale();
    pObj->SetLinearVelocity(vx, pObj->GetLinearVelocityY());
    return true;
}

bool SV_PhysicsLinearVelocityY(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, true))
    {
        return false;
    }
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    float vy = (float)REAL_RValue(val) * pWorld->GetPixelToMetreScale();
    pObj->SetLinearVelocity(pObj->GetLinearVelocityX(), vy);
    return true;
}

bool SV_PhysicsSpeedX(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, true))
    {
        return false;
    }
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    float vx = (float)REAL_RValue(val) * pWorld->GetPixelToMetreScale();
    float fps = g_isZeus ? (float)g_GameTimer.GetFPS() : (float)Run_Room->GetSpeed();
    pObj->SetLinearVelocity(vx * fps, pObj->GetLinearVelocityY());
    return true;
}

bool SV_PhysicsSpeedY(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, true))
    {
        return false;
    }
    CPhysicsWorld*  pWorld = Run_Room->GetPhysicsWorld();
    CPhysicsObject* pObj   = inst->GetPhysicsObject();
    float vy = (float)REAL_RValue(val) * pWorld->GetPixelToMetreScale();
    float fps = g_isZeus ? (float)g_GameTimer.GetFPS() : (float)Run_Room->GetSpeed();
    pObj->SetLinearVelocity(pObj->GetLinearVelocityX(), vy * fps);
    return true;
}

bool SV_PhysicsAngularDamping(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, false))
    {
        return false;
    }
    inst->GetPhysicsObject()->SetAngularDamping((float)REAL_RValue(val));
    return true;
}

bool SV_PhysicsLinearDamping(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, false))
    {
        return false;
    }
    inst->GetPhysicsObject()->SetLinearDamping((float)REAL_RValue(val));
    return true;
}

bool SV_PhysicsBullet(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, false))
    {
        return false;
    }
    inst->GetPhysicsObject()->SetBullet(REAL_RValue(val) > 0.5);
    return true;
}

bool SV_PhysicsFixedRotation(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, false))
    {
        return false;
    }
    inst->GetPhysicsObject()->SetFixedRotation(REAL_RValue(val) > 0.5);
    return true;
}

bool SV_PhysicsActive(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    if (!CheckPhysicsError(inst, true, false))
    {
        return false;
    }
    inst->GetPhysicsObject()->SetActive(REAL_RValue(val) > 0.5);
    return true;
}

bool GV_Layer(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    val->kind = VALUE_REAL;
    val->val  = -1.0;
    if (inst->GetOnActiveLayer())
    {
        CLayer* pLayer = CLayerManager::GetLayerFromID(Run_Room, inst->GetLayerID());
        if ((pLayer != NULL) && !pLayer->m_dynamic)
        {
            val->val = (double)pLayer->m_id;
        }
    }
    return true;
}

bool SV_Layer(CInstance* inst, int ind, RValue* val)
{
    (void)ind;
    CLayerManager::RemoveInstance(Run_Room, inst);
    int layerID = (int)REAL_RValue(val);
    inst->SetLayerID(layerID);
    CLayer* pLayer = CLayerManager::GetLayerFromID(Run_Room, layerID);
    if (pLayer != NULL)
    {
        CLayerManager::AddInstanceToLayer(Run_Room, pLayer, inst);
    }
    return true;
}

// ============================================================================
// Local (instance-scope) built-in variable registration table (86 variables)
// ============================================================================

void InitLocalVariables()
{
    Variable_BuiltIn_Add("x", GV_X, SV_X, true);
    Variable_BuiltIn_Add("y", GV_Y, SV_Y, true);
    Variable_BuiltIn_Add("xprevious", GV_XPrevious, SV_XPrevious, true);
    Variable_BuiltIn_Add("yprevious", GV_YPrevious, SV_YPrevious, true);
    Variable_BuiltIn_Add("xstart", GV_XStart, SV_XStart, true);
    Variable_BuiltIn_Add("ystart", GV_YStart, SV_YStart, true);
    Variable_BuiltIn_Add("hspeed", GV_Hspeed, SV_HSpeed, true);
    Variable_BuiltIn_Add("vspeed", GV_Vspeed, SV_VSpeed, true);
    Variable_BuiltIn_Add("direction", GV_Direction, SV_Direction, true);
    Variable_BuiltIn_Add("speed", GV_Speed, SV_Speed, true);
    Variable_BuiltIn_Add("friction", GV_Friction, SV_Friction, true);
    Variable_BuiltIn_Add("gravity", GV_Gravity, SV_Gravity, true);
    Variable_BuiltIn_Add("gravity_direction", GV_GravityDir, SV_GravityDir, true);
    Variable_BuiltIn_Add("object_index", GV_ObjectIndex, NULL, false);
    Variable_BuiltIn_Add("id", GV_Id, NULL, false);
    Variable_BuiltIn_Add("alarm", GV_Alarm, SV_Alarm, true);
    Variable_BuiltIn_Add("solid", GV_Solid, SV_Solid, true);
    Variable_BuiltIn_Add("visible", GV_Visible, SV_Visible, true);
    Variable_BuiltIn_Add("persistent", GV_Persistent, SV_Persistent, true);
    Variable_BuiltIn_Add("depth", GV_Depth, SV_Depth, true);
    Variable_BuiltIn_Add("bbox_left", GV_Bbl, NULL, false);
    Variable_BuiltIn_Add("bbox_right", GV_Bbr, NULL, false);
    Variable_BuiltIn_Add("bbox_top", GV_Bbt, NULL, false);
    Variable_BuiltIn_Add("bbox_bottom", GV_Bbb, NULL, false);
    Variable_BuiltIn_Add("sprite_index", GV_SpriteIndex, SV_SpriteIndex, true);
    Variable_BuiltIn_Add("image_index", GV_ImageIndex, SV_ImageIndex, true);
    Variable_BuiltIn_Add("image_single", GV_ImageSingle, SV_ImageSingle, true);
    Variable_BuiltIn_Add("image_number", GV_ImageNumber, NULL, false);
    Variable_BuiltIn_Add("sprite_width", GV_SpriteWidth, NULL, false);
    Variable_BuiltIn_Add("sprite_height", GV_SpriteHeight, NULL, false);
    Variable_BuiltIn_Add("sprite_xoffset", GV_SpriteXOffset, NULL, false);
    Variable_BuiltIn_Add("sprite_yoffset", GV_SpriteYOffset, NULL, false);
    Variable_BuiltIn_Add("image_xscale", GV_ImageXScale, SV_ImageXScale, true);
    Variable_BuiltIn_Add("image_yscale", GV_ImageYScale, SV_ImageYScale, true);
    Variable_BuiltIn_Add("image_angle", GV_ImageAngle, SV_ImageAngle, true);
    Variable_BuiltIn_Add("image_alpha", GV_ImageAlpha, SV_ImageAlpha, true);
    Variable_BuiltIn_Add("image_blend", GV_ImageBlend, SV_ImageBlend, true);
    Variable_BuiltIn_Add("image_speed", GV_ImageSpeed, SV_ImageSpeed, true);
    Variable_BuiltIn_Add("mask_index", GV_MaskIndex, SV_MaskIndex, true);
    Variable_BuiltIn_Add("path_index", GV_PathIndex, NULL, false);
    Variable_BuiltIn_Add("path_position", GV_PathPosition, SV_PathPosition, true);
    Variable_BuiltIn_Add("path_positionprevious", GV_PathPositionPrevious, SV_PathPositionPrevious, true);
    Variable_BuiltIn_Add("path_speed", GV_PathSpeed, SV_PathSpeed, true);
    Variable_BuiltIn_Add("path_scale", GV_PathScale, SV_PathScale, true);
    Variable_BuiltIn_Add("path_orientation", GV_PathOrientation, SV_PathOrientation, true);
    Variable_BuiltIn_Add("path_endaction", GV_PathEndAction, SV_PathEndAction, true);
    Variable_BuiltIn_Add("timeline_index", GV_TimelineIndex, SV_TimelineIndex, true);
    Variable_BuiltIn_Add("timeline_position", GV_TimelinePosition, SV_TimelinePosition, true);
    Variable_BuiltIn_Add("timeline_speed", GV_TimelineSpeed, SV_TimelineSpeed, true);
    Variable_BuiltIn_Add("timeline_running", GV_TimelineRunning, SV_TimelineRunning, true);
    Variable_BuiltIn_Add("timeline_loop", GV_TimelineLoop, SV_TimelineLoop, true);
    Variable_BuiltIn_Add("async_load", GV_AsyncLoad, NULL, true);
    Variable_BuiltIn_Add("event_data", GV_EventData, NULL, true);
    Variable_BuiltIn_Add("iap_data", GV_IAPEventData, NULL, false);
    Variable_BuiltIn_Add("phy_rotation", GV_PhysicsAngle, SV_PhysicsAngle, true);
    Variable_BuiltIn_Add("phy_position_x", GV_PhysicsPositionX, SV_PhysicsPositionX, true);
    Variable_BuiltIn_Add("phy_position_y", GV_PhysicsPositionY, SV_PhysicsPositionY, true);
    Variable_BuiltIn_Add("phy_angular_velocity", GV_PhysicsAngularVelocity, SV_PhysicsAngularVelocity, true);
    Variable_BuiltIn_Add("phy_linear_velocity_x", GV_PhysicsLinearVelocityX, SV_PhysicsLinearVelocityX, true);
    Variable_BuiltIn_Add("phy_linear_velocity_y", GV_PhysicsLinearVelocityY, SV_PhysicsLinearVelocityY, true);
    Variable_BuiltIn_Add("phy_speed_x", GV_PhysicsSpeedX, SV_PhysicsSpeedX, true);
    Variable_BuiltIn_Add("phy_speed_y", GV_PhysicsSpeedY, SV_PhysicsSpeedY, true);
    Variable_BuiltIn_Add("phy_angular_damping", GV_PhysicsAngularDamping, SV_PhysicsAngularDamping, true);
    Variable_BuiltIn_Add("phy_linear_damping", GV_PhysicsLinearDamping, SV_PhysicsLinearDamping, true);
    Variable_BuiltIn_Add("phy_bullet", GV_PhysicsBullet, SV_PhysicsBullet, true);
    Variable_BuiltIn_Add("phy_fixed_rotation", GV_PhysicsFixedRotation, SV_PhysicsFixedRotation, true);
    Variable_BuiltIn_Add("phy_active", GV_PhysicsActive, SV_PhysicsActive, true);
    Variable_BuiltIn_Add("phy_mass", GV_PhysicsMass, NULL, false);
    Variable_BuiltIn_Add("phy_inertia", GV_PhysicsInertia, NULL, false);
    Variable_BuiltIn_Add("phy_com_x", GV_PhysicsCOM_X, NULL, false);
    Variable_BuiltIn_Add("phy_com_y", GV_PhysicsCOM_Y, NULL, false);
    Variable_BuiltIn_Add("phy_speed", GV_PhysicsSpeed, NULL, false);
    Variable_BuiltIn_Add("phy_dynamic", GV_PhysicsBodyDynamic, NULL, false);
    Variable_BuiltIn_Add("phy_kinematic", GV_PhysicsBodyKinematic, NULL, false);
    Variable_BuiltIn_Add("phy_sleeping", GV_PhysicsBodySleeping, NULL, false);
    Variable_BuiltIn_Add("phy_position_xprevious", GV_PhysicsPositionXPrevious, NULL, false);
    Variable_BuiltIn_Add("phy_position_yprevious", GV_PhysicsPositionYPrevious, NULL, false);
    Variable_BuiltIn_Add("phy_collision_points", GV_PhysicsCollisionPointCount, NULL, false);
    Variable_BuiltIn_Add("phy_collision_x", GV_PhysicsCollisionPositionX, NULL, false);
    Variable_BuiltIn_Add("phy_collision_y", GV_PhysicsCollisionPositionY, NULL, false);
    Variable_BuiltIn_Add("phy_col_normal_x", GV_PhysicsCollisionNormalX, NULL, false);
    Variable_BuiltIn_Add("phy_col_normal_y", GV_PhysicsCollisionNormalY, NULL, false);
    Variable_BuiltIn_Add("display_aa", GV_GetDisplayAA, NULL, false);
    Variable_BuiltIn_Add("delta_time", GV_GetDeltaTime, NULL, false);
    Variable_BuiltIn_Add("webgl_enabled", GV_GetWebGLEnabled, NULL, false);
    Variable_BuiltIn_Add("layer", GV_Layer, SV_Layer, true);
}

// ============================================================================
// Diagnostic variable list dump & subsystem initialization
// ============================================================================

void CreateNameFile()
{
    FILE* fp = fopen("vnames.txt", "wt");
    if (fp != NULL)
    {
        for (int i = 0; i < builtin_numb; ++i)
        {
            if (builtin_variables[i].f_canset)
            {
                fprintf(fp, "%s\n", builtin_variables[i].f_name);
            }
            else
            {
                fprintf(fp, "%s*\n", builtin_variables[i].f_name);
            }
        }
    }
}

void INITIALIZE_Variable_BuiltIn()
{
    g_builtinVarLookup = new CHashMap<const char*, int, 7>();
    memset(builtin_variables, 0, sizeof(builtin_variables));
    InitLocalVariables();
    InitGlobalVariables();
}
