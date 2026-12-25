// ============================================================================
// Files/Function/Linux/Function_MiscM.cpp
// Linux platform implementations of window handle, clipboard, and priority
// miscellaneous GML functions.
// ============================================================================

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Platform/Linux/TFormM.h"

// ----------------------------------------------------------------------------
// F_SetProgramPriority (0x0073b930)
// ----------------------------------------------------------------------------
void F_SetProgramPriority(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

// ----------------------------------------------------------------------------
// F_SetApplicationTitle (0x0073b940)
// ----------------------------------------------------------------------------
void F_SetApplicationTitle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

// ----------------------------------------------------------------------------
// F_ClipboardHasText (0x0073b950)
// ----------------------------------------------------------------------------
void F_ClipboardHasText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

// ----------------------------------------------------------------------------
// F_ClipboardGetText (0x0073b960)
// ----------------------------------------------------------------------------
void F_ClipboardGetText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

// ----------------------------------------------------------------------------
// F_ClipboardSetText (0x0073b970)
// ----------------------------------------------------------------------------
void F_ClipboardSetText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

// ----------------------------------------------------------------------------
// F_WindowHandle (0x0073b980)
// ----------------------------------------------------------------------------
void F_WindowHandle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_PTR;
    Result.ptr  = (void*)g_Window;
    dbg_csol.Output("Window is %lu\n", g_Window);
}

// ----------------------------------------------------------------------------
// F_WindowD3DDevice (0x0073b9c0)
// ----------------------------------------------------------------------------
void F_WindowD3DDevice(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}
