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

struct THSV
{
    Byte h;
    Byte s;
    Byte v;
};

int  Trunc(double x);
int  Pos(String substr, String S);
void Trim(String& Result, const String S);
void FINALIZE_All();

#endif // __VCL_H__
