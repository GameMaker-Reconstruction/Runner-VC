// ============================================================================
// Files/Function/Function_Misc.cpp
// Miscellaneous GML built-in functions: event dispatch, external DLL calls,
// debug output/overlay/events, GIF recording helpers, dynamic global/instance
// variable reflection, date/time calculations, alarms, and game speed control.
// ============================================================================

#include <locale.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#if defined(_WIN32)
#define timegm _mkgmtime
#endif

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/Buffer_Manager.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Variable.h"
#include "Files/Code/VM.h"
#include "Files/Debug/Debug_NetworkInterface.h"
#include "Files/Event/Event_Main.h"
#include "Files/Graphics/Graphics_Surface.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Run/Run_Global.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Support/Support_DLL.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Variable/Variable_BuiltIn.h"
#include "Files/Variable/Variable_Main.h"

// ============================================================================
// giflib C++ ABI interface (giflib/lib/gif_lib.h)
// Compiled with C++ linkage in the original Linux i386 Runner binary.
// ============================================================================

#include <gif_lib.h>

// ============================================================================
// External declarations for platform-specific and VM misc built-in functions
// ============================================================================

extern void F_WindowHandle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_WindowD3DDevice(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_SetProgramPriority(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_SetApplicationTitle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_ClipboardHasText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_ClipboardSetText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_ClipboardGetText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_VMGetCallStack(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// ============================================================================
// File-scope globals
// ============================================================================

int                   g_GifCount   = 0;
static GifFileType**  g_Gifs       = NULL;
int                   giferror     = -1;
static bool           g_bLocalTime = true;

// ============================================================================
// Event dispatch functions
// ============================================================================

// ----------------------------------------------------------------------------
// YYGML_event_inherited (0x006f4740)
// ----------------------------------------------------------------------------
void YYGML_event_inherited(CInstance* selfInst, CInstance* otherInst)
{
    CObjectGM* pObj = Object_Data(Current_Object);
    Perform_Event_Object(selfInst, otherInst, pObj->GetParent(), Current_Event_Type, Current_Event_Number);
}

// ----------------------------------------------------------------------------
// F_EventInherited (0x006f47b0)
// ----------------------------------------------------------------------------
void F_EventInherited(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)argc;
    (void)arg;

    if (Object_Exists(Current_Object))
    {
        CObjectGM* pObj = Object_Data(Current_Object);
        int parent = pObj->GetParent();
        if (Object_Exists(parent))
        {
            Perform_Event_Object(selfinst, otherinst, parent, Current_Event_Type, Current_Event_Number);
        }
    }
}

// ----------------------------------------------------------------------------
// YYGML_event_perform (0x006f4840)
// ----------------------------------------------------------------------------
void YYGML_event_perform(CInstance* selfInst, CInstance* otherInst, int etype, int enumb)
{
    Perform_Event(selfInst, otherInst, etype, enumb);
}

// ----------------------------------------------------------------------------
// F_EventPerform (0x006f4850)
// ----------------------------------------------------------------------------
void F_EventPerform(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)argc;

    int etype = YYGetInt32(arg, 0);
    int enumb = YYGetInt32(arg, 1);
    Perform_Event(selfinst, otherinst, etype, enumb);
}

// ----------------------------------------------------------------------------
// YYGML_event_user (0x006f48b0)
// ----------------------------------------------------------------------------
void YYGML_event_user(CInstance* selfInst, CInstance* otherInst, int eventId)
{
    Perform_Event(selfInst, otherInst, EVENT_OTHER, eventId + 10);
}

// ----------------------------------------------------------------------------
// F_EventUser (0x006f48e0)
// ----------------------------------------------------------------------------
void F_EventUser(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)argc;

    int eventId = YYGetInt32(arg, 0);
    Perform_Event(selfinst, otherinst, EVENT_OTHER, eventId + 10);
}

// ----------------------------------------------------------------------------
// YYGML_event_object (0x006f4930)
// ----------------------------------------------------------------------------
void YYGML_event_object(CInstance* selfInst, CInstance* otherInst, int objId, int etype, int enumb)
{
    Perform_Event_Object(selfInst, otherInst, objId, etype, enumb);
}

// ----------------------------------------------------------------------------
// F_EventObject (0x006f4940)
// ----------------------------------------------------------------------------
void F_EventObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)argc;

    int objind = YYGetInt32(arg, 0);
    int etype  = YYGetInt32(arg, 1);
    int enumb  = YYGetInt32(arg, 2);
    Perform_Event_Object(selfinst, otherinst, objind, etype, enumb);
}

// ============================================================================
// External DLL / shared-library functions
// ============================================================================

// ----------------------------------------------------------------------------
// F_ExternalDefine (0x006f49b0)
// ----------------------------------------------------------------------------
void F_ExternalDefine(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int atype[17];
    memset(atype, 0, sizeof(atype));

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int ctype = YYGetInt32(arg, 2);
    int rtype = YYGetInt32(arg, 3);
    int anumb = YYGetInt32(arg, 4);

    if (argc < 5 || anumb + 5 != argc)
    {
        Error_Show_Action("Wrong number of arguments to external_define()", false);
        return;
    }

    if (anumb > 16)
    {
        Error_Show_Action("DLL functions can have at most 16 arguments", false);
        return;
    }

    if (anumb > 4)
    {
        for (int i = 0; i < anumb; ++i)
        {
            if (YYGetInt32(arg, i + 5) != ty_real)
            {
                Error_Show_Action("DLL functions with more than 4 arguments cannot have string arguments", false);
                return;
            }
        }
    }

    for (int i = 0; i < anumb; ++i)
    {
        atype[i] = (YYGetInt32(arg, i + 5) == ty_string) ? ty_string : ty_real;
    }

    int res = DLL_Define(dname, fname, ctype, anumb, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.kind = VALUE_REAL;
    Result.val  = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall (0x006f4b80)
// ----------------------------------------------------------------------------
void F_ExternalCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    int id = YYGetInt32(arg, 0);
    if (id < 0)
    {
        Result.kind = VALUE_REAL;
        Result.val  = -1.0;
        return;
    }

    RValue args[17];
    memset(args, 0, sizeof(args));
    for (int i = 0; i < argc - 1; ++i)
    {
        args[i] = arg[i + 1];
    }

    RValue callRes;
    memset(&callRes, 0, sizeof(callRes));
    DLL_Call(id, argc - 1, args, &callRes);
    COPY_RValue(&Result, &callRes);
}

// ----------------------------------------------------------------------------
// F_ExternalFree (0x006f4d30)
// ----------------------------------------------------------------------------
void F_ExternalFree(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* dname = YYGetString(arg, 0);
    if (dname != NULL)
    {
        DLL_Free(dname);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalDefine0 (0x006f4d60)
// ----------------------------------------------------------------------------
void F_ExternalDefine0(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int atype[17];
    memset(atype, 0, sizeof(atype));

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int rtype = YYGetInt32(arg, 2);

    Result.kind = VALUE_REAL;
    int res = DLL_Define(dname, fname, dll_cdecl, 0, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.val = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall0 (0x006f4e30)
// ----------------------------------------------------------------------------
void F_ExternalCall0(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    DLL_Call(id, 0, arg, &Result);
}

// ----------------------------------------------------------------------------
// F_ExternalDefine1 (0x006f4e70)
// ----------------------------------------------------------------------------
void F_ExternalDefine1(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int atype[17];
    memset(atype, 0, sizeof(atype));

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int a0    = YYGetInt32(arg, 2);
    int rtype = YYGetInt32(arg, 3);

    atype[0] = (a0 == ty_string) ? ty_string : ty_real;

    Result.kind = VALUE_REAL;
    int res = DLL_Define(dname, fname, dll_cdecl, 1, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.val = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall1 (0x006f4f60)
// ----------------------------------------------------------------------------
void F_ExternalCall1(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    DLL_Call(id, 1, &arg[1], &Result);
}

// ----------------------------------------------------------------------------
// F_ExternalDefine2 (0x006f4fa0)
// ----------------------------------------------------------------------------
void F_ExternalDefine2(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int atype[17];
    memset(atype, 0, sizeof(atype));

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int a0    = YYGetInt32(arg, 2);
    int a1    = YYGetInt32(arg, 3);
    int rtype = YYGetInt32(arg, 4);

    atype[0] = (a0 == ty_string) ? ty_string : ty_real;
    atype[1] = (a1 == ty_string) ? ty_string : ty_real;

    Result.kind = VALUE_REAL;
    int res = DLL_Define(dname, fname, dll_cdecl, 2, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.val = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall2 (0x006f50b0)
// ----------------------------------------------------------------------------
void F_ExternalCall2(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    DLL_Call(id, 2, &arg[1], &Result);
}

// ----------------------------------------------------------------------------
// F_ExternalDefine3 (0x006f50f0)
// ----------------------------------------------------------------------------
void F_ExternalDefine3(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int atype[17];
    memset(atype, 0, sizeof(atype));

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int a0    = YYGetInt32(arg, 2);
    int a1    = YYGetInt32(arg, 3);
    int a2    = YYGetInt32(arg, 4);
    int rtype = YYGetInt32(arg, 5);

    atype[0] = (a0 == ty_string) ? ty_string : ty_real;
    atype[1] = (a1 == ty_string) ? ty_string : ty_real;
    atype[2] = (a2 == ty_string) ? ty_string : ty_real;

    Result.kind = VALUE_REAL;
    int res = DLL_Define(dname, fname, dll_cdecl, 3, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.val = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall3 (0x006f5230)
// ----------------------------------------------------------------------------
void F_ExternalCall3(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    DLL_Call(id, 3, &arg[1], &Result);
}

// ----------------------------------------------------------------------------
// F_ExternalDefine4 (0x006f5270)
// ----------------------------------------------------------------------------
void F_ExternalDefine4(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int atype[17];
    memset(atype, 0, sizeof(atype));

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int a0    = YYGetInt32(arg, 2);
    int a1    = YYGetInt32(arg, 3);
    int a2    = YYGetInt32(arg, 4);
    int a3    = YYGetInt32(arg, 5);
    int rtype = YYGetInt32(arg, 6);

    atype[0] = (a0 == ty_string) ? ty_string : ty_real;
    atype[1] = (a1 == ty_string) ? ty_string : ty_real;
    atype[2] = (a2 == ty_string) ? ty_string : ty_real;
    atype[3] = (a3 == ty_string) ? ty_string : ty_real;

    Result.kind = VALUE_REAL;
    int res = DLL_Define(dname, fname, dll_cdecl, 4, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.val = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall4 (0x006f53d0)
// ----------------------------------------------------------------------------
void F_ExternalCall4(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    DLL_Call(id, 4, &arg[1], &Result);
}

// ----------------------------------------------------------------------------
// F_ExternalDefine5 (0x006f5410)
// ----------------------------------------------------------------------------
void F_ExternalDefine5(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int rtype = YYGetInt32(arg, 2);

    int atype[17];
    memset(atype, 0, sizeof(atype));

    Result.kind = VALUE_REAL;
    int res = DLL_Define(dname, fname, dll_cdecl, 5, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.val = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall5 (0x006f54e0)
// ----------------------------------------------------------------------------
void F_ExternalCall5(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    DLL_Call(id, 5, &arg[1], &Result);
}

// ----------------------------------------------------------------------------
// F_ExternalDefine6 (0x006f5520)
// ----------------------------------------------------------------------------
void F_ExternalDefine6(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int rtype = YYGetInt32(arg, 2);

    int atype[17];
    memset(atype, 0, sizeof(atype));

    Result.kind = VALUE_REAL;
    int res = DLL_Define(dname, fname, dll_cdecl, 6, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.val = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall6 (0x006f5610)
// ----------------------------------------------------------------------------
void F_ExternalCall6(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    DLL_Call(id, 6, &arg[1], &Result);
}

// ----------------------------------------------------------------------------
// F_ExternalDefine7 (0x006f5650)
// ----------------------------------------------------------------------------
void F_ExternalDefine7(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int rtype = YYGetInt32(arg, 2);

    int atype[17];
    memset(atype, 0, sizeof(atype));

    Result.kind = VALUE_REAL;
    int res = DLL_Define(dname, fname, dll_cdecl, 7, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.val = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall7 (0x006f5740)
// ----------------------------------------------------------------------------
void F_ExternalCall7(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    DLL_Call(id, 7, &arg[1], &Result);
}

// ----------------------------------------------------------------------------
// F_ExternalDefine8 (0x006f5780)
// ----------------------------------------------------------------------------
void F_ExternalDefine8(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* dname = YYGetString(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int rtype = YYGetInt32(arg, 2);

    int atype[17];
    memset(atype, 0, sizeof(atype));

    Result.kind = VALUE_REAL;
    int res = DLL_Define(dname, fname, dll_cdecl, 8, atype, (rtype == ty_string) ? ty_string : ty_real);
    Result.val = (double)res;
    if (res == -1)
    {
        Error_Show_Action("Error defining an external function.", false);
    }
}

// ----------------------------------------------------------------------------
// F_ExternalCall8 (0x006f5870)
// ----------------------------------------------------------------------------
void F_ExternalCall8(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    DLL_Call(id, 8, &arg[1], &Result);
}

// ============================================================================
// Debug output, overlay, and event functions
// ============================================================================

// ----------------------------------------------------------------------------
// F_ShowDebugMessage (0x006f58b0)
// ----------------------------------------------------------------------------
void F_ShowDebugMessage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    YYGML_show_debug_message(*(const YYRValue*)&arg[0]);
}

// ----------------------------------------------------------------------------
// YYGML_show_debug_message (0x006f58d0)
// ----------------------------------------------------------------------------
void YYGML_show_debug_message(const YYRValue& _val)
{
    const char* pOrig = NULL;
    if ((_val.kind & MASK_KIND_RVALUE) == VALUE_STRING && _val.pRefString != NULL)
    {
        pOrig = _val.pRefString->get();
    }

    const char* pStr = pOrig;
    if (_val.kind != VALUE_STRING)
    {
        int maxLen = 256;
        char* pBase = (char*)MemoryManager::Alloc(256, "Files/Function/Function_Misc.cpp", 860, true);
        char* pCurrent = pBase;
        *pBase = '\0';
        STRING_RValue(&pCurrent, &pBase, &maxLen, &_val);
        pStr = pBase;
    }

    if (pStr == NULL)
    {
        pOrig = "";
        pStr  = "";
    }

    int len = (int)strlen(pStr);
    if (len > 1024)
    {
        char chunk[1024];
        const char* pCur = pStr;
        int rem = len;
        while (rem > 1023)
        {
            strncpy(chunk, pCur, 1023);
            chunk[1023] = '\0';
            dbg_csol.Output("%s", chunk);
            pCur += 1023;
            rem  -= 1023;
        }
        dbg_csol.Output("%s\n", pCur);
    }
    else
    {
        dbg_csol.Output("%s\n", pStr);
    }

    if (pStr != pOrig)
    {
        MemoryManager::Free(pStr);
    }

    if (g_isZeus && g_DebugBuild == 0)
    {
        Debug_AddTag(eTagUserEvent, pStr);
    }
}

// ----------------------------------------------------------------------------
// F_ShowDebugOverlay (0x006f5aa0)
// ----------------------------------------------------------------------------
void F_ShowDebugOverlay(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    bool show = YYGetBool(arg, 0);
    if (show)
    {
        GraphicsPerf::ms_DisplayFlags |= 2;
    }
    else
    {
        GraphicsPerf::ms_DisplayFlags &= ~2;
    }
}

// ============================================================================
// GIF recording helpers (built into Runner, unregistered in InitMiscFunctions)
// ============================================================================

// ----------------------------------------------------------------------------
// WriteGif (0x006f5ae0)
// ----------------------------------------------------------------------------
int WriteGif(GifFileType* filetype, const GifByteType* bytetype, int numbytes)
{
    int buffer_index = (int)(intptr_t)filetype->UserData;
    YYRValue val;
    val.kind = VALUE_INT32;
    val.v32  = 0;

    for (int i = 0; i < numbytes; ++i)
    {
        val.v32 = bytetype[i];
        YYGML_BUFFER_Write(buffer_index, 1, val);
    }
    return numbytes;
}

// ----------------------------------------------------------------------------
// AllocGif (0x006f5b50)
// ----------------------------------------------------------------------------
int AllocGif()
{
    for (int i = 0; i < g_GifCount; ++i)
    {
        if (g_Gifs[i] == NULL)
        {
            return i;
        }
    }

    int idx = g_GifCount;
    g_GifCount = (g_GifCount != 0) ? (2 * g_GifCount) : 1;
    g_Gifs = (GifFileType**)MemoryManager::ReAlloc(g_Gifs, sizeof(GifFileType*) * g_GifCount);
    return idx;
}

// ----------------------------------------------------------------------------
// F_GifOpen (0x006f5bd0)
// ----------------------------------------------------------------------------
void F_GifOpen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int height = YYGetInt32(arg, 0);
    int width  = YYGetInt32(arg, 1);

    int idx = AllocGif();
    int bufIndex = CreateBuffer(16384, eBuffer_Format_Grow, 1);
    GifFileType* pGif = EGifOpen((void*)(intptr_t)bufIndex, WriteGif, &giferror);
    if (pGif != NULL)
    {
        g_Gifs[idx] = pGif;
        pGif->SHeight             = height;
        pGif->SWidth              = width;
        pGif->SColorResolution    = 8;
        pGif->ExtensionBlocks     = NULL;
        pGif->ExtensionBlockCount = 0;

        ColorMapObject* pMap = GifMakeMapObject(256, NULL);
        pGif->SColorMap    = pMap;
        pMap->ColorCount   = 256;
        pMap->BitsPerPixel = 8;

        int colorIdx = 0;
        for (int r = 0; r < 8; ++r)
        {
            GifByteType red = (GifByteType)(int)floor(((double)r + 0.5) * 255.0 / 8.0);
            for (int g = 0; g < 8; ++g)
            {
                GifByteType green = (GifByteType)(int)floor(((double)g + 0.5) * 255.0 / 8.0);
                for (int b = 0; b < 4; ++b)
                {
                    GifByteType blue = (GifByteType)(int)floor(((double)b + 0.5) * 255.0 / 4.0);
                    pMap->Colors[colorIdx].Red   = red;
                    pMap->Colors[colorIdx].Green = green;
                    pMap->Colors[colorIdx].Blue  = blue;
                    ++colorIdx;
                }
            }
        }

        Result.kind = VALUE_REAL;
        Result.val  = (double)idx;
    }
}

// ----------------------------------------------------------------------------
// F_GifAddSurface (0x006f5e40)
// ----------------------------------------------------------------------------
void F_GifAddSurface(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int gifId   = YYGetInt32(arg, 0);
    int surfId  = YYGetInt32(arg, 1);
    int delay   = YYGetInt32(arg, 2);

    if (gifId < 0 || gifId >= g_GifCount || g_Gifs[gifId] == NULL || !GR_Surface_Exists(surfId))
    {
        return;
    }

    GifFileType* pGif = g_Gifs[gifId];
    SavedImage* pImg = (SavedImage*)malloc(sizeof(SavedImage));
    if (pImg == NULL)
    {
        return;
    }

    pImg->ImageDesc.Left      = 0;
    pImg->ImageDesc.Top       = 0;
    pImg->ImageDesc.Width     = pGif->SWidth;
    pImg->ImageDesc.Height    = pGif->SHeight;
    pImg->ImageDesc.Interlace = false;
    pImg->ImageDesc.ColorMap  = pGif->SColorMap;

    int extCount = 0;
    ExtensionBlock* pExt = NULL;
    unsigned char extData[3];
    extData[0] = 1;
    extData[1] = 0;
    extData[2] = 0;

    GifAddExtensionBlock(&extCount, &pExt, APPLICATION_EXT_FUNC_CODE, 11, (unsigned char*)"NETSCAPE2.0");
    extData[1] = 0;
    extData[2] = 0;
    GifAddExtensionBlock(&extCount, &pExt, CONTINUE_EXT_FUNC_CODE, 3, extData);

    GraphicsControlBlock gcb;
    gcb.DisposalMode     = 0;
    gcb.UserInputFlag    = false;
    gcb.DelayTime        = delay;
    gcb.TransparentColor = -1;

    unsigned char gcbBuf[16];
    size_t gcbLen = EGifGCBToExtension(&gcb, gcbBuf);
    GifAddExtensionBlock(&extCount, &pExt, GRAPHICS_EXT_FUNC_CODE, (unsigned int)gcbLen, gcbBuf);

    pImg->ExtensionBlocks     = pExt;
    pImg->ExtensionBlockCount = extCount;

    int numPixels = pGif->SWidth * pGif->SHeight;
    pImg->RasterBits = (GifByteType*)malloc(numPixels);
    if (pImg->RasterBits == NULL)
    {
        free(pImg);
        return;
    }

    int surfW = GR_Surface_Get_Width(surfId);
    int surfH = GR_Surface_Get_Height(surfId);
    int texId = (int)GR_Surface_Get_Texture(surfId);
    void* pTexSurf = GR_Texture_Get_Surface(texId);
    unsigned char* pPixels = Graphics::Surface_GrabRect(pTexSurf, 0, 0, surfW, surfH);
    if (pPixels != NULL)
    {
        uint32* pRGBA = (uint32*)pPixels;
        for (int i = 0; i < pImg->ImageDesc.Width * pImg->ImageDesc.Height; ++i)
        {
            uint32 px = pRGBA[i];
            float b = floorf(((float)((px >> 16) & 0xFF) * 4.0f) / 256.0f);
            float g = floorf(((float)((px >> 8) & 0xFF) * 8.0f) / 256.0f);
            float r = floorf(((float)(px & 0xFF) * 8.0f) / 256.0f);
            pImg->RasterBits[i] = (GifByteType)(32 * (int)r + 4 * (int)g + (int)b);
        }
        MemoryManager::Free(pPixels);
        Result.val = 0.0;
        GifMakeSavedImage(pGif, pImg);
    }

    free(pExt);
    free(pImg->RasterBits);
    free(pImg);
    Result.val = 0.0;
}

// ----------------------------------------------------------------------------
// F_GifSave (0x006f6200)
// ----------------------------------------------------------------------------
void F_GifSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int gifId = YYGetInt32(arg, 0);
    const char* filename = YYGetString(arg, 1);

    if (gifId >= 0 && gifId < g_GifCount && g_Gifs[gifId] != NULL)
    {
        GifFileType* pGif = g_Gifs[gifId];
        double bufId = (double)(int)(intptr_t)pGif->UserData;

        EGifSpew(pGif);

        RValue saveArgs[2];
        saveArgs[0].kind = VALUE_REAL;
        saveArgs[0].val  = bufId;
        YYSetString(&saveArgs[1], filename);

        RValue delArg;
        delArg.kind = VALUE_REAL;
        delArg.val  = bufId;

        RValue tmpRes;
        F_BUFFER_Save(tmpRes, NULL, NULL, 1, saveArgs);
        F_BUFFER_Delete(tmpRes, NULL, NULL, 1, &delArg);

        Result.val = 0.0;
    }
}

// ----------------------------------------------------------------------------
// F_DebugEvent (0x006f6320)
// ----------------------------------------------------------------------------
void F_DebugEvent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* pEvent = YYGetString(arg, 0);
    memLogEvent(pEvent);

    if (strncmp(pEvent, "DumpMemory", 6) == 0)
    {
        MemoryManager::DumpMemory(NULL);
    }
    else if (strncmp(pEvent, "VMTraceOn", 9) == 0)
    {
        g_fVMDebug = true;
    }
    else if (strncmp(pEvent, "VMTraceOff", 10) == 0)
    {
        g_fVMDebug = false;
    }
    else if (strncmp(pEvent, "VMBadRefsIgnore", 15) == 0)
    {
        g_fJSIgnoreBadRefs = true;
    }
    else if (strncmp(pEvent, "VMBadRefsCrash", 14) == 0)
    {
        g_fJSIgnoreBadRefs = false;
    }
    else if (strncmp(pEvent, "MultithreadGCOn", 15) == 0)
    {
        g_TargetMultithreadedGC = true;
    }
    else if (strncmp(pEvent, "MultithreadGCOff", 15) == 0)
    {
        g_TargetMultithreadedGC = false;
    }

    if (g_isZeus && g_DebugBuild == 0)
    {
        Debug_AddTag(eTagUserEvent, pEvent);
    }
}

// ============================================================================
// Dynamic variable reflection functions
// ============================================================================

// ----------------------------------------------------------------------------
// F_VariableGlobalExists (0x006f6480)
// ----------------------------------------------------------------------------
void F_VariableGlobalExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* name = YYGetString(arg, 0);
    YYObjectBase* pGlobal = g_pGlobal;

    Result.kind = VALUE_BOOL;
    Result.val  = 0.0;

    int varInd = Variable_BuiltIn_Find(name);
    if (varInd < 0)
    {
        int slot = Code_Variable_Find_Slot_From_Name(pGlobal, name);
        varInd = (slot >= 0) ? (slot + 100000) : slot;
    }

    if (varInd >= 0)
    {
        RValue res;
        memset(&res, 0, sizeof(res));
        Variable_GetValue_Direct(pGlobal, varInd, ARRAY_INDEX_NO_INDEX, &res);
        Result.val = ((res.kind & MASK_KIND_RVALUE) != VALUE_UNSET) ? 1.0 : 0.0;
        FREE_RValue(&res);
    }
}

// ----------------------------------------------------------------------------
// F_VariableGlobalGet (0x006f6560)
// ----------------------------------------------------------------------------
void F_VariableGlobalGet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* name = YYGetString(arg, 0);
    YYObjectBase* pGlobal = g_pGlobal;

    int varInd = Variable_BuiltIn_Find(name);
    if (varInd < 0)
    {
        int slot = Code_Variable_Find_Slot_From_Name(pGlobal, name);
        int ind = (slot >= 0) ? (slot + 100000) : slot;
        Variable_Global_GetVar(ind, ARRAY_INDEX_NO_INDEX, &Result);
    }
    else if (varInd >= g_nStartGlobalVariables)
    {
        Variable_GetValue_Direct(pGlobal, varInd, ARRAY_INDEX_NO_INDEX, &Result);
    }
    else
    {
        Result.kind  = VALUE_UNDEFINED;
        Result.flags = 0;
        Result.ptr   = NULL;
    }
}

// ----------------------------------------------------------------------------
// F_VariableGlobalSet (0x006f6600)
// ----------------------------------------------------------------------------
void F_VariableGlobalSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* name = YYGetString(arg, 0);
    YYObjectBase* pGlobal = g_pGlobal;

    int varInd = Variable_BuiltIn_Find(name);
    if (varInd < 0)
    {
        int slot = Code_Variable_FindAlloc_Slot_From_Name(pGlobal, name);
        int ind = (slot >= 0) ? (slot + 100000) : slot;
        Variable_Global_SetVar(ind, ARRAY_INDEX_NO_INDEX, &arg[1]);
    }
    else if (varInd >= g_nStartGlobalVariables)
    {
        Variable_SetValue_Direct(pGlobal, varInd, ARRAY_INDEX_NO_INDEX, &arg[1]);
    }
}

// ----------------------------------------------------------------------------
// DoVariableInstanceExists (0x006f6690)
// ----------------------------------------------------------------------------
bool DoVariableInstanceExists(CInstance* pInst, const char* pName)
{
    int varInd = Variable_BuiltIn_Find(pName);
    if (varInd < 0)
    {
        int slot = Code_Variable_Find_Slot_From_Name(pInst, pName);
        varInd = (slot >= 0) ? (slot + 100000) : slot;
    }

    if (varInd < 0)
    {
        return false;
    }

    RValue res;
    memset(&res, 0, sizeof(res));
    Variable_GetValue_Direct(pInst, varInd, ARRAY_INDEX_NO_INDEX, &res);
    return (res.kind & MASK_KIND_RVALUE) != VALUE_UNSET;
}

// ----------------------------------------------------------------------------
// F_VariableInstanceExists (0x006f6710)
// ----------------------------------------------------------------------------
void F_VariableInstanceExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;

    int objId = YYGetInt32(arg, 0);
    const char* name = YYGetString(arg, 1);

    Result.kind = VALUE_BOOL;
    Result.val  = 0.0;

    WithObjIterator iter(objId, selfinst, otherinst, false);
    for (CInstance* pInst = *iter; pInst != NULL; iter.Next(), pInst = *iter)
    {
        if (!pInst->i_marked && !pInst->i_deactivated)
        {
            if (DoVariableInstanceExists(pInst, name))
            {
                Result.val = 1.0;
                return;
            }
        }
    }
}

// ----------------------------------------------------------------------------
// F_VariableInstanceGet (0x006f6850)
// ----------------------------------------------------------------------------
void F_VariableInstanceGet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int instId = YYGetInt32(arg, 0);
    const char* name = YYGetString(arg, 1);

    CInstance* pInst = (instId >= 0) ? CInstance::Find(instId) : NULL;

    Result.kind  = VALUE_UNSET;
    Result.flags = 0;
    Result.ptr   = NULL;

    if (pInst != NULL)
    {
        int varInd = Variable_BuiltIn_Find(name);
        if (varInd < 0)
        {
            int slot = Code_Variable_Find_Slot_From_Name(pInst, name);
            varInd = (slot >= 0) ? (slot + 100000) : slot;
        }
        if (varInd >= 0)
        {
            Variable_GetValue_Direct(pInst, varInd, ARRAY_INDEX_NO_INDEX, &Result);
        }
    }

    if (Result.kind == VALUE_UNSET)
    {
        Result.kind = VALUE_UNDEFINED;
    }
}

// ----------------------------------------------------------------------------
// F_VariableInstanceSet (0x006f6940)
// ----------------------------------------------------------------------------
void F_VariableInstanceSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int instId = YYGetInt32(arg, 0);
    const char* name = YYGetString(arg, 1);

    CInstance* pInst = (instId >= 0) ? CInstance::Find(instId) : NULL;
    if (pInst != NULL)
    {
        int varInd = Variable_BuiltIn_Find(name);
        if (varInd < 0)
        {
            int slot = Code_Variable_FindAlloc_Slot_From_Name(pInst, name);
            varInd = (slot >= 0) ? (slot + 100000) : slot;
        }
        Variable_SetValue_Direct(pInst, varInd, ARRAY_INDEX_NO_INDEX, &arg[2]);
    }
}

// ----------------------------------------------------------------------------
// F_VariableInstanceGetNames (0x006f69f0)
// ----------------------------------------------------------------------------
void F_VariableInstanceGetNames(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int instId = YYGetInt32(arg, 0);
    CInstance* pInst = (instId >= 0) ? CInstance::Find(instId) : NULL;

    Result.kind      = VALUE_ARRAY;
    Result.pRefArray = ARRAY_RefAlloc(&Result);

    if (pInst != NULL && pInst->m_yyvarsMap != NULL)
    {
        int index = 0;
        CHashMap<int, RValue*, 3>::CHashMapElementIterator iter = pInst->m_yyvarsMap->get_iterator();
        int key = 0;
        RValue** ppVal = NULL;
        while ((ppVal = pInst->m_yyvarsMap->iteratorGetNext(iter, &key)) != NULL)
        {
            if (((*ppVal)->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
            {
                const char* pName = Code_Variable_Find_Name(NULL, -1, key + 100000);
                RValue val;
                val.flags = 0;
                val.kind  = VALUE_UNDEFINED;
                val.ptr   = NULL;
                YYCreateString(&val, pName);
                SET_RValue_Array(&Result, &val, index);
                FREE_RValue(&val);
                ++index;
            }
        }
    }
}

// ============================================================================
// Date & time helper routines
// ============================================================================

static inline time_t GMDateToTimeT(double dt)
{
    double delta = dt - 25569.0;
    double days  = (fabs(delta) <= 0.0001) ? dt : delta;
    return (time_t)(int)(days * 86400.0);
}

static inline double TimeTToGMDate(time_t t)
{
    return ((double)(int)t + 0.5) / 86400.0 + 25569.0;
}

static inline struct tm* TimeTToTM(const time_t* pTimer)
{
    return g_bLocalTime ? localtime(pTimer) : gmtime(pTimer);
}

// ----------------------------------------------------------------------------
// CurrentTimeToTM (0x006f6b60)
// ----------------------------------------------------------------------------
tm* CurrentTimeToTM()
{
    time_t timer = time(NULL);
    return g_bLocalTime ? localtime(&timer) : gmtime(&timer);
}

// ----------------------------------------------------------------------------
// is_leap_year (0x006f6ba0)
// ----------------------------------------------------------------------------
bool is_leap_year(int _year)
{
    if ((_year % 4) != 0)
    {
        return false;
    }
    if ((_year % 400) == 0)
    {
        return true;
    }
    return (_year % 100) != 0;
}

// ----------------------------------------------------------------------------
// _yytimegm (0x006f6bf0)
// ----------------------------------------------------------------------------
time_t _yytimegm(tm* _tm)
{
    static const int s_daysInMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    int days = 0;
    for (int y = 1970; y < _tm->tm_year + 1900; ++y)
    {
        days += is_leap_year(y) ? 366 : 365;
    }

    for (int m = 0; m < _tm->tm_mon; ++m)
    {
        days += s_daysInMonth[m];
        if (m == 1 && is_leap_year(_tm->tm_year + 1900))
        {
            ++days;
        }
    }

    days += _tm->tm_mday - 1;
    return ((days * 24 + _tm->tm_hour) * 60 + _tm->tm_min) * 60 + _tm->tm_sec;
}

// ----------------------------------------------------------------------------
// F_DateCurrentDateTime (0x006f6d20)
// ----------------------------------------------------------------------------
void F_DateCurrentDateTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = TimeTToGMDate(time(NULL));
}

// ----------------------------------------------------------------------------
// F_DateCurrentDate (0x006f6d60)
// ----------------------------------------------------------------------------
void F_DateCurrentDate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = TimeTToGMDate(time(NULL));
}

// ----------------------------------------------------------------------------
// F_DateCurrentTime (0x006f6da0)
// ----------------------------------------------------------------------------
void F_DateCurrentTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = TimeTToGMDate(time(NULL));
}

// ----------------------------------------------------------------------------
// F_DateCreateDateTime (0x006f6de0)
// ----------------------------------------------------------------------------
void F_DateCreateDateTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;

    struct tm tp;
    memset(&tp, 0, sizeof(tp));

    int yr = YYGetInt32(arg, 0) - 1900;
    if (yr < 0)
    {
        yr = 0;
    }
    tp.tm_year  = yr;
    tp.tm_mon   = YYGetInt32(arg, 1) - 1;
    tp.tm_mday  = YYGetInt32(arg, 2);
    tp.tm_hour  = YYGetInt32(arg, 3);
    tp.tm_min   = YYGetInt32(arg, 4);
    tp.tm_sec   = YYGetInt32(arg, 5);
    tp.tm_isdst = -1;

    time_t t = g_bLocalTime ? mktime(&tp) : timegm(&tp);
    if (t == (time_t)-1)
    {
        YYError("invalid date conversion - dates earlier than 1 Jan 1970 will be incorrect");
    }
    Result.val = TimeTToGMDate(t);
}

// ----------------------------------------------------------------------------
// F_DateCreateDate (0x006f6f00)
// ----------------------------------------------------------------------------
void F_DateCreateDate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;

    struct tm tp;
    memset(&tp, 0, sizeof(tp));
    tp.tm_year  = YYGetInt32(arg, 0) - 1900;
    tp.tm_mon   = YYGetInt32(arg, 1) - 1;
    tp.tm_mday  = YYGetInt32(arg, 2);
    tp.tm_isdst = -1;

    time_t t = g_bLocalTime ? mktime(&tp) : timegm(&tp);
    if (t == (time_t)-1)
    {
        YYError("invalid date conversion - dates earlier than 1 Jan 1970 will be incorrect");
    }
    Result.val = TimeTToGMDate(t);
}

// ----------------------------------------------------------------------------
// F_DateCreateTime (0x006f6fe0)
// ----------------------------------------------------------------------------
void F_DateCreateTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;

    struct tm tp;
    memset(&tp, 0, sizeof(tp));
    tp.tm_hour  = YYGetInt32(arg, 0);
    tp.tm_min   = YYGetInt32(arg, 1);
    tp.tm_sec   = YYGetInt32(arg, 2);
    tp.tm_isdst = -1;

    time_t t = g_bLocalTime ? mktime(&tp) : timegm(&tp);
    if (t == (time_t)-1)
    {
        YYError("invalid date conversion - dates earlier than 1 Jan 1970 will be incorrect");
    }
    Result.val = TimeTToGMDate(t);
}

// ----------------------------------------------------------------------------
// date_is_valid (0x006f70c0)
// ----------------------------------------------------------------------------
int date_is_valid(int day, int month, int year)
{
    int month_length[13] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (year < 0)
    {
        return 0;
    }

    if (is_leap_year(year))
    {
        month_length[2] = 29;
    }

    if (month < 1 || month > 12)
    {
        return 0;
    }

    if (day < 1 || day > month_length[month])
    {
        return 0;
    }

    return (year >= 1970) ? 1 : 0;
}

// ----------------------------------------------------------------------------
// F_DateValidDateTime (0x006f71a0)
// ----------------------------------------------------------------------------
void F_DateValidDateTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int year  = YYGetInt32(arg, 0);
    int month = YYGetInt32(arg, 1);
    int day   = YYGetInt32(arg, 2);
    int hour  = YYGetInt32(arg, 3);
    int min   = YYGetInt32(arg, 4);
    int sec   = YYGetInt32(arg, 5);

    if (date_is_valid(day, month, year) &&
        hour >= 0 && hour < 24 &&
        min >= 0 && min < 60 &&
        sec >= 0 && sec < 60)
    {
        Result.val = 1.0;
    }
}

// ----------------------------------------------------------------------------
// F_DateValidDate (0x006f7330)
// ----------------------------------------------------------------------------
void F_DateValidDate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int year  = YYGetInt32(arg, 0);
    int month = YYGetInt32(arg, 1);
    int day   = YYGetInt32(arg, 2);

    if (date_is_valid(day, month, year))
    {
        Result.val = 1.0;
    }
}

// ----------------------------------------------------------------------------
// F_DateValidTime (0x006f7460)
// ----------------------------------------------------------------------------
void F_DateValidTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int hour = YYGetInt32(arg, 0);
    int min  = YYGetInt32(arg, 1);
    int sec  = YYGetInt32(arg, 2);

    if (hour >= 0 && hour < 24 &&
        min >= 0 && min < 60 &&
        sec >= 0 && sec < 60)
    {
        Result.val = 1.0;
    }
}

// ----------------------------------------------------------------------------
// F_DateIncYear (0x006f74e0)
// ----------------------------------------------------------------------------
void F_DateIncYear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = gmtime(&timer);
    if (pTm != NULL)
    {
        pTm->tm_year += YYGetInt32(arg, 1);
        Result.val = TimeTToGMDate(timegm(pTm));
    }
    else
    {
        Result.val = -1.0;
    }
}

// ----------------------------------------------------------------------------
// F_DateIncMonth (0x006f75c0)
// ----------------------------------------------------------------------------
void F_DateIncMonth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = gmtime(&timer);
    if (pTm != NULL)
    {
        pTm->tm_mon += YYGetInt32(arg, 1);
        Result.val = TimeTToGMDate(timegm(pTm));
    }
}

// ----------------------------------------------------------------------------
// F_DateIncWeek (0x006f76a0)
// ----------------------------------------------------------------------------
void F_DateIncWeek(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = gmtime(&timer);
    if (pTm != NULL)
    {
        pTm->tm_mday += 7 * YYGetInt32(arg, 1);
        Result.val = TimeTToGMDate(timegm(pTm));
    }
}

// ----------------------------------------------------------------------------
// F_DateIncDay (0x006f7780)
// ----------------------------------------------------------------------------
void F_DateIncDay(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = gmtime(&timer);
    if (pTm != NULL)
    {
        pTm->tm_mday += YYGetInt32(arg, 1);
        Result.val = TimeTToGMDate(timegm(pTm));
    }
}

// ----------------------------------------------------------------------------
// F_DateIncHour (0x006f7860)
// ----------------------------------------------------------------------------
void F_DateIncHour(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = gmtime(&timer);
    if (pTm != NULL)
    {
        pTm->tm_hour += YYGetInt32(arg, 1);
        Result.val = TimeTToGMDate(timegm(pTm));
    }
}

// ----------------------------------------------------------------------------
// F_DateIncMinute (0x006f7940)
// ----------------------------------------------------------------------------
void F_DateIncMinute(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = gmtime(&timer);
    if (pTm != NULL)
    {
        pTm->tm_min += YYGetInt32(arg, 1);
        Result.val = TimeTToGMDate(timegm(pTm));
    }
}

// ----------------------------------------------------------------------------
// F_DateIncSecond (0x006f7a20)
// ----------------------------------------------------------------------------
void F_DateIncSecond(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = gmtime(&timer);
    if (pTm != NULL)
    {
        pTm->tm_sec += YYGetInt32(arg, 1);
        Result.val = TimeTToGMDate(timegm(pTm));
    }
}

// ----------------------------------------------------------------------------
// GetSecondOfYear (0x006f7ee0)
// ----------------------------------------------------------------------------
int GetSecondOfYear(int year, int month, int day, int hour, int min, int second)
{
    int month_length[13] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (year < 0)
    {
        return 0;
    }

    if (is_leap_year(year))
    {
        month_length[2] = 29;
    }

    int days = 0;
    for (int m = 1; m < month; ++m)
    {
        days += month_length[m];
    }

    return 86400 * (days + day - 1) + 3600 * hour + 60 * min + second;
}

// ----------------------------------------------------------------------------
// F_DateGetYear (0x006f7b00)
// ----------------------------------------------------------------------------
void F_DateGetYear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)(pTm->tm_year + 1900);
    }
}

// ----------------------------------------------------------------------------
// F_DateGetMonth (0x006f7bc0)
// ----------------------------------------------------------------------------
void F_DateGetMonth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)(pTm->tm_mon + 1);
    }
}

// ----------------------------------------------------------------------------
// F_DateGetWeek (0x006f7c80)
// ----------------------------------------------------------------------------
void F_DateGetWeek(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        int dayOfYear = GetSecondOfYear(pTm->tm_year + 1900, pTm->tm_mon + 1, pTm->tm_mday + 1, pTm->tm_hour, pTm->tm_min, pTm->tm_sec) / 86400;
        Result.val = (double)(int)floor((double)dayOfYear / 7.0);
    }
}

// ----------------------------------------------------------------------------
// F_DateGetDay (0x006f8040)
// ----------------------------------------------------------------------------
void F_DateGetDay(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)pTm->tm_mday;
    }
}

// ----------------------------------------------------------------------------
// F_DateGetHour (0x006f80f0)
// ----------------------------------------------------------------------------
void F_DateGetHour(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)pTm->tm_hour;
    }
}

// ----------------------------------------------------------------------------
// F_DateGetMinute (0x006f81a0)
// ----------------------------------------------------------------------------
void F_DateGetMinute(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)pTm->tm_min;
    }
}

// ----------------------------------------------------------------------------
// F_DateGetSecond (0x006f8250)
// ----------------------------------------------------------------------------
void F_DateGetSecond(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)pTm->tm_sec;
    }
}

// ----------------------------------------------------------------------------
// F_DateGetWeekday (0x006f8300)
// ----------------------------------------------------------------------------
void F_DateGetWeekday(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)pTm->tm_wday;
    }
}

// ----------------------------------------------------------------------------
// F_DateGetDayOfYear (0x006f83b0)
// ----------------------------------------------------------------------------
void F_DateGetDayOfYear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)(GetSecondOfYear(pTm->tm_year + 1900, pTm->tm_mon + 1, pTm->tm_mday + 1, pTm->tm_hour, pTm->tm_min, pTm->tm_sec) / 86400);
    }
}

// ----------------------------------------------------------------------------
// F_DateGetHourOfYear (0x006f85e0)
// ----------------------------------------------------------------------------
void F_DateGetHourOfYear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)(GetSecondOfYear(pTm->tm_year + 1900, pTm->tm_mon + 1, pTm->tm_mday, pTm->tm_hour, pTm->tm_min, pTm->tm_sec) / 3600);
    }
}

// ----------------------------------------------------------------------------
// F_DateGetMinuteOfYear (0x006f8810)
// ----------------------------------------------------------------------------
void F_DateGetMinuteOfYear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)(GetSecondOfYear(pTm->tm_year + 1900, pTm->tm_mon + 1, pTm->tm_mday, pTm->tm_hour, pTm->tm_min, pTm->tm_sec) / 60);
    }
}

// ----------------------------------------------------------------------------
// F_DateGetSecondOfYear (0x006f8a40)
// ----------------------------------------------------------------------------
void F_DateGetSecondOfYear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        Result.val = (double)GetSecondOfYear(pTm->tm_year + 1900, pTm->tm_mon + 1, pTm->tm_mday, pTm->tm_hour, pTm->tm_min, pTm->tm_sec);
    }
}

// ----------------------------------------------------------------------------
// F_DateYearSpan (0x006f8c50)
// ----------------------------------------------------------------------------
void F_DateYearSpan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    double d1 = YYGetReal(arg, 0);
    double d2 = YYGetReal(arg, 1);
    Result.val = fabs((d1 - d2) / 365.25);
}

// ----------------------------------------------------------------------------
// F_DateMonthSpan (0x006f8cd0)
// ----------------------------------------------------------------------------
void F_DateMonthSpan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    double d1 = YYGetReal(arg, 0);
    double d2 = YYGetReal(arg, 1);
    Result.val = fabs((d1 - d2) * (12.0 / 365.25));
}

// ----------------------------------------------------------------------------
// F_DateWeekSpan (0x006f8d50)
// ----------------------------------------------------------------------------
void F_DateWeekSpan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    double d1 = YYGetReal(arg, 0);
    double d2 = YYGetReal(arg, 1);
    Result.val = fabs((d1 - d2) / 7.0);
}

// ----------------------------------------------------------------------------
// F_DateDaySpan (0x006f8dd0)
// ----------------------------------------------------------------------------
void F_DateDaySpan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    double d1 = YYGetReal(arg, 0);
    double d2 = YYGetReal(arg, 1);
    Result.val = fabs(fmax(d2, d1) - fmin(d1, d2));
}

// ----------------------------------------------------------------------------
// F_DateHourSpan (0x006f8e60)
// ----------------------------------------------------------------------------
void F_DateHourSpan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    double d1 = YYGetReal(arg, 0);
    double d2 = YYGetReal(arg, 1);
    Result.val = fabs((d1 - d2) * 24.0);
}

// ----------------------------------------------------------------------------
// F_DateMinuteSpan (0x006f8ee0)
// ----------------------------------------------------------------------------
void F_DateMinuteSpan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    double d1 = YYGetReal(arg, 0);
    double d2 = YYGetReal(arg, 1);
    Result.val = fabs((d1 - d2) * 1440.0);
}

// ----------------------------------------------------------------------------
// F_DateSecondSpan (0x006f8f60)
// ----------------------------------------------------------------------------
void F_DateSecondSpan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    double d1 = YYGetReal(arg, 0);
    double d2 = YYGetReal(arg, 1);
    Result.val = fabs((d1 - d2) * 86400.0);
}

// ----------------------------------------------------------------------------
// F_DateCompareDateTime (0x006f8fe0)
// ----------------------------------------------------------------------------
void F_DateCompareDateTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    double d1 = YYGetReal(arg, 0);
    double d2 = YYGetReal(arg, 1);
    Result.kind = VALUE_REAL;
    if (d1 < d2)
    {
        Result.val = -1.0;
    }
    else if (d1 > d2)
    {
        Result.val = 1.0;
    }
    else
    {
        Result.val = 0.0;
    }
}

// ----------------------------------------------------------------------------
// F_DateCompareDate (0x006f9060)
// ----------------------------------------------------------------------------
void F_DateCompareDate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int d1 = YYGetInt32(arg, 0);
    int d2 = YYGetInt32(arg, 1);
    if (d1 < d2)
    {
        Result.val = -1.0;
    }
    else if (d1 > d2)
    {
        Result.val = 1.0;
    }
    else
    {
        Result.val = 0.0;
    }
}

// ----------------------------------------------------------------------------
// F_DateCompareTime (0x006f90c0)
// ----------------------------------------------------------------------------
void F_DateCompareTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    double iptr = 0.0;
    double t1 = modf(YYGetReal(arg, 0), &iptr);
    double t2 = modf(YYGetReal(arg, 1), &iptr);
    if (t1 < t2)
    {
        Result.val = -1.0;
    }
    else if (t1 > t2)
    {
        Result.val = 1.0;
    }
    else
    {
        Result.val = 0.0;
    }
}

// ----------------------------------------------------------------------------
// F_DateDateOf (0x006f9160)
// ----------------------------------------------------------------------------
void F_DateDateOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = (double)YYGetInt32(arg, 0);
}

// ----------------------------------------------------------------------------
// F_DateTimeOf (0x006f9190)
// ----------------------------------------------------------------------------
void F_DateTimeOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    double iptr = 0.0;
    Result.kind = VALUE_REAL;
    Result.val  = modf(YYGetReal(arg, 0), &iptr);
}

// ----------------------------------------------------------------------------
// F_DateDateTimeString (0x006f91d0)
// ----------------------------------------------------------------------------
void F_DateDateTimeString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_STRING;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    const struct tm* pTm = TimeTToTM(&timer);

    char buf[1024];
    if (pTm != NULL)
    {
        setlocale(LC_ALL, "");
        strftime(buf, sizeof(buf), "%c", pTm);
        setlocale(LC_ALL, "C");
    }
    else
    {
        snprintf(buf, sizeof(buf), "invalid time");
    }
    YYCreateString(&Result, buf);
}

// ----------------------------------------------------------------------------
// F_DateDateString (0x006f9300)
// ----------------------------------------------------------------------------
void F_DateDateString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_STRING;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    const struct tm* pTm = TimeTToTM(&timer);

    char buf[1024];
    if (pTm != NULL)
    {
        setlocale(LC_ALL, "");
        strftime(buf, sizeof(buf), "%x", pTm);
        setlocale(LC_ALL, "C");
    }
    else
    {
        snprintf(buf, sizeof(buf), "invalid time");
    }
    YYCreateString(&Result, buf);
}

// ----------------------------------------------------------------------------
// F_DateTimeString (0x006f9430)
// ----------------------------------------------------------------------------
void F_DateTimeString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_STRING;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    const struct tm* pTm = TimeTToTM(&timer);

    char buf[1024];
    if (pTm != NULL)
    {
        setlocale(LC_ALL, "");
        strftime(buf, sizeof(buf), "%X", pTm);
        setlocale(LC_ALL, "C");
    }
    else
    {
        snprintf(buf, sizeof(buf), "invalid time");
    }
    YYCreateString(&Result, buf);
}

// ----------------------------------------------------------------------------
// F_DateDaysInMonth (0x006f9560)
// ----------------------------------------------------------------------------
void F_DateDaysInMonth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int month_length[13] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        if (is_leap_year(pTm->tm_year + 1900))
        {
            month_length[2] = 29;
        }
        Result.val = (double)month_length[pTm->tm_mon + 1];
    }
}

// ----------------------------------------------------------------------------
// F_DateDaysInYear (0x006f96c0)
// ----------------------------------------------------------------------------
void F_DateDaysInYear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 365.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        if (is_leap_year(pTm->tm_year + 1900))
        {
            Result.val = 366.0;
        }
    }
}

// ----------------------------------------------------------------------------
// F_DateLeapYear (0x006f97b0)
// ----------------------------------------------------------------------------
void F_DateLeapYear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        if (is_leap_year(pTm->tm_year + 1900))
        {
            Result.val = 1.0;
        }
    }
}

// ----------------------------------------------------------------------------
// F_DateIsToday (0x006f98a0)
// ----------------------------------------------------------------------------
void F_DateIsToday(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    time_t timer = GMDateToTimeT(YYGetReal(arg, 0));
    struct tm* pTm = TimeTToTM(&timer);
    if (pTm != NULL)
    {
        int year = pTm->tm_year;
        int mon  = pTm->tm_mon;
        int yday = pTm->tm_yday;

        struct tm* pNow = CurrentTimeToTM();
        if (year == pNow->tm_year && mon == pNow->tm_mon && yday == pNow->tm_yday)
        {
            Result.val = 1.0;
        }
    }
}

// ----------------------------------------------------------------------------
// F_DateSetTimezone (0x006f99b0)
// ----------------------------------------------------------------------------
void F_DateSetTimezone(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind  = VALUE_REAL;
    Result.val   = 0.0;
    g_bLocalTime = (YYGetInt32(arg, 0) == 0);
}

// ----------------------------------------------------------------------------
// F_DateGetTimezone (0x006f99f0)
// ----------------------------------------------------------------------------
void F_DateGetTimezone(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = g_bLocalTime ? 0.0 : 1.0;
}

// ============================================================================
// Alarm & game speed functions
// ============================================================================

// ----------------------------------------------------------------------------
// F_AlarmSet (0x006f9a10)
// ----------------------------------------------------------------------------
void F_AlarmSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    int val = YYGetInt32(arg, 1);
    selfinst->SetTimer(ind, val);
}

// ----------------------------------------------------------------------------
// F_AlarmGet (0x006f9a60)
// ----------------------------------------------------------------------------
void F_AlarmGet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int ind = YYGetInt32(arg, 0);
    Result.val = (double)selfinst->GetTimer(ind);
}

// ----------------------------------------------------------------------------
// F_GameSetSpeed (0x006f9ab0)
// ----------------------------------------------------------------------------
void F_GameSetSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    double speed = YYGetReal(arg, 0);
    int type     = YYGetInt32(arg, 1);

    if (speed < 0.0)
    {
        Error_Show("game_set_speed() - game time can't run backwards", false);
        return;
    }

    if (speed == 0.0)
    {
        g_GameTimer.SetFrameRate(0.0);
    }
    else if (type == 1)
    {
        g_GameTimer.SetFrameRate(1000000.0 / speed);
    }
    else if (type == 0)
    {
        g_GameTimer.SetFrameRate(speed);
    }
}

// ----------------------------------------------------------------------------
// F_GameGetSpeed (0x006f9b60)
// ----------------------------------------------------------------------------
void F_GameGetSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    if (g_GameTimer.m_fps <= 0.0)
    {
        Result.val = 0.0;
        return;
    }

    int type   = YYGetInt32(arg, 0);
    double fps = g_GameTimer.GetFPS();
    if (type != 0)
    {
        Result.val = 1000000.0 / fps;
    }
    else
    {
        Result.val = fps;
    }
}

// ============================================================================
// InitMiscFunctions (0x006f9be0)
// ============================================================================
void InitMiscFunctions()
{
    Function_Add("event_inherited",             F_EventInherited,           0,  false);
    Function_Add("event_perform",               F_EventPerform,             2,  false);
    Function_Add("event_user",                  F_EventUser,                1,  false);
    Function_Add("event_perform_object",        F_EventObject,              3,  false);

    if (!g_SteamWorkshop)
    {
        Function_Add("external_define",         F_ExternalDefine,          -1,  true);
        Function_Add("external_call",           F_ExternalCall,            -1,  true);
        Function_Add("external_free",           F_ExternalFree,             1,  true);
        Function_Add("external_define0",        F_ExternalDefine0,          3,  true);
        Function_Add("external_call0",          F_ExternalCall0,            1,  true);
        Function_Add("external_define1",        F_ExternalDefine1,          4,  true);
        Function_Add("external_call1",          F_ExternalCall1,            2,  true);
        Function_Add("external_define2",        F_ExternalDefine2,          5,  true);
        Function_Add("external_call2",          F_ExternalCall2,            3,  true);
        Function_Add("external_define3",        F_ExternalDefine3,          6,  true);
        Function_Add("external_call3",          F_ExternalCall3,            4,  true);
        Function_Add("external_define4",        F_ExternalDefine4,          7,  true);
        Function_Add("external_call4",          F_ExternalCall4,            5,  true);
        Function_Add("external_define5",        F_ExternalDefine5,          3,  true);
        Function_Add("external_call5",          F_ExternalCall5,            6,  true);
        Function_Add("external_define6",        F_ExternalDefine6,          3,  true);
        Function_Add("external_call6",          F_ExternalCall6,            7,  true);
        Function_Add("external_define7",        F_ExternalDefine7,          3,  true);
        Function_Add("external_call7",          F_ExternalCall7,            8,  true);
        Function_Add("external_define8",        F_ExternalDefine8,          3,  true);
        Function_Add("external_call8",          F_ExternalCall8,            9,  true);
    }

    Function_Add("window_handle",               F_WindowHandle,             0,  false);
    Function_Add("window_device",               F_WindowD3DDevice,          0,  false);
    Function_Add("show_debug_message",          F_ShowDebugMessage,         1,  false);
    Function_Add("show_debug_overlay",          F_ShowDebugOverlay,         1,  false);
    Function_Add("debug_event",                 F_DebugEvent,               1,  false);
    Function_Add("debug_get_callstack",         F_VMGetCallStack,           0,  false);
    Function_Add("set_program_priority",        F_SetProgramPriority,       1,  false);
    Function_Add("set_application_title",       F_SetApplicationTitle,      1,  false);

    Function_Add("alarm_set",                   F_AlarmSet,                 2,  false);
    Function_Add("alarm_get",                   F_AlarmGet,                 1,  false);

    Function_Add("variable_global_exists",      F_VariableGlobalExists,     1,  false);
    Function_Add("variable_global_get",         F_VariableGlobalGet,        1,  false);
    Function_Add("variable_global_set",         F_VariableGlobalSet,        2,  false);
    Function_Add("variable_instance_exists",    F_VariableInstanceExists,   2,  false);
    Function_Add("variable_instance_get",       F_VariableInstanceGet,      2,  false);
    Function_Add("variable_instance_set",       F_VariableInstanceSet,      3,  false);
    Function_Add("variable_instance_get_names", F_VariableInstanceGetNames, 1,  false);

    Function_Add("clipboard_has_text",          F_ClipboardHasText,         0,  false);
    Function_Add("clipboard_set_text",          F_ClipboardSetText,         1,  false);
    Function_Add("clipboard_get_text",          F_ClipboardGetText,         0,  false);

    Function_Add("date_current_datetime",       F_DateCurrentDateTime,      0,  false);
    Function_Add("date_current_date",           F_DateCurrentDate,          0,  false);
    Function_Add("date_current_time",           F_DateCurrentTime,          0,  false);
    Function_Add("date_create_datetime",        F_DateCreateDateTime,       6,  false);
    Function_Add("date_create_date",            F_DateCreateDate,           3,  false);
    Function_Add("date_create_time",            F_DateCreateTime,           3,  false);
    Function_Add("date_valid_datetime",         F_DateValidDateTime,        6,  false);
    Function_Add("date_valid_date",             F_DateValidDate,            3,  false);
    Function_Add("date_valid_time",             F_DateValidTime,            3,  false);

    Function_Add("date_inc_year",               F_DateIncYear,              2,  false);
    Function_Add("date_inc_month",              F_DateIncMonth,             2,  false);
    Function_Add("date_inc_week",               F_DateIncWeek,              2,  false);
    Function_Add("date_inc_day",                F_DateIncDay,               2,  false);
    Function_Add("date_inc_hour",               F_DateIncHour,              2,  false);
    Function_Add("date_inc_minute",             F_DateIncMinute,            2,  false);
    Function_Add("date_inc_second",             F_DateIncSecond,            2,  false);

    Function_Add("date_get_year",               F_DateGetYear,              1,  false);
    Function_Add("date_get_month",              F_DateGetMonth,             1,  false);
    Function_Add("date_get_week",               F_DateGetWeek,              1,  false);
    Function_Add("date_get_day",                F_DateGetDay,               1,  false);
    Function_Add("date_get_hour",               F_DateGetHour,              1,  false);
    Function_Add("date_get_minute",             F_DateGetMinute,            1,  false);
    Function_Add("date_get_second",             F_DateGetSecond,            1,  false);
    Function_Add("date_get_weekday",            F_DateGetWeekday,           1,  false);
    Function_Add("date_get_day_of_year",        F_DateGetDayOfYear,         1,  false);
    Function_Add("date_get_hour_of_year",       F_DateGetHourOfYear,        1,  false);
    Function_Add("date_get_minute_of_year",     F_DateGetMinuteOfYear,      1,  false);
    Function_Add("date_get_second_of_year",     F_DateGetSecondOfYear,      1,  false);

    Function_Add("date_year_span",              F_DateYearSpan,             2,  false);
    Function_Add("date_month_span",             F_DateMonthSpan,            2,  false);
    Function_Add("date_week_span",              F_DateWeekSpan,             2,  false);
    Function_Add("date_day_span",               F_DateDaySpan,              2,  false);
    Function_Add("date_hour_span",              F_DateHourSpan,             2,  false);
    Function_Add("date_minute_span",            F_DateMinuteSpan,           2,  false);
    Function_Add("date_second_span",            F_DateSecondSpan,           2,  false);

    Function_Add("date_compare_datetime",       F_DateCompareDateTime,      2,  false);
    Function_Add("date_compare_date",           F_DateCompareDate,          2,  false);
    Function_Add("date_compare_time",           F_DateCompareTime,          2,  false);

    Function_Add("date_date_of",                F_DateDateOf,               1,  false);
    Function_Add("date_time_of",                F_DateTimeOf,               1,  false);

    Function_Add("date_datetime_string",        F_DateDateTimeString,       1,  false);
    Function_Add("date_date_string",            F_DateDateString,           1,  false);
    Function_Add("date_time_string",            F_DateTimeString,           1,  false);

    Function_Add("date_days_in_month",          F_DateDaysInMonth,          1,  false);
    Function_Add("date_days_in_year",           F_DateDaysInYear,           1,  false);
    Function_Add("date_leap_year",              F_DateLeapYear,             1,  false);
    Function_Add("date_is_today",               F_DateIsToday,              1,  false);

    Function_Add("date_set_timezone",           F_DateSetTimezone,          1,  false);
    Function_Add("date_get_timezone",           F_DateGetTimezone,          0,  false);

    Function_Add("game_set_speed",              F_GameSetSpeed,             2,  true);
    Function_Add("game_get_speed",              F_GameGetSpeed,             2,  true);
}
