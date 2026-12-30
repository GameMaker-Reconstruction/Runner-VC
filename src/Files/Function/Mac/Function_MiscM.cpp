// ============================================================================
// Files/Function/Mac/Function_MiscM.cpp
// macOS platform implementations of window handle, OpenGL context, clipboard,
// and priority miscellaneous GML functions.
// ============================================================================

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"

extern "C" {
void* GetWindow();
void* GetOglContext();
}

void F_SetProgramPriority(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_SetApplicationTitle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_ClipboardHasText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_ClipboardGetText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_ClipboardSetText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_WindowHandle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    Result.kind = VALUE_PTR;
    Result.ptr  = GetWindow();
}

void F_WindowD3DDevice(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    Result.kind = VALUE_PTR;
    Result.ptr  = GetOglContext();
}
