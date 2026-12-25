#ifndef __VCL_H__
#define __VCL_H__

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// VCL compatibility types & string/math helpers
// ============================================================================

struct TRGB
{
    Byte b;
    Byte g;
    Byte r;
};
YY_LAYOUT_ASSERT(sizeof(TRGB) == 3, "TRGB size mismatch");
YY_LAYOUT_ASSERT(offsetof(TRGB, b) == 0, "TRGB::b offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TRGB, g) == 1, "TRGB::g offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TRGB, r) == 2, "TRGB::r offset mismatch");

struct THSV
{
    Byte h;
    Byte s;
    Byte v;
};
YY_LAYOUT_ASSERT(sizeof(THSV) == 3, "THSV size mismatch");
YY_LAYOUT_ASSERT(offsetof(THSV, h) == 0, "THSV::h offset mismatch");
YY_LAYOUT_ASSERT(offsetof(THSV, s) == 1, "THSV::s offset mismatch");
YY_LAYOUT_ASSERT(offsetof(THSV, v) == 2, "THSV::v offset mismatch");

int  Trunc(double x);
int  Pos(String substr, String S);
void Trim(String& Result, const String S);
void FINALIZE_All();

#endif // __VCL_H__
