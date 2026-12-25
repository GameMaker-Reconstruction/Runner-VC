#ifndef __BASE_UTILS_H__
#define __BASE_UTILS_H__

#include "Platform/common.h"

// ============================================================================
// Assertion callback pointer and platform message dialog helper
// ============================================================================

typedef eAssertValue (*PFUNC_Assert)(const char* _pCondition, const char* _pFile, int _line);

extern PFUNC_Assert g_pAssertFunc;

void ShowMessage(String msg);

#endif // __BASE_UTILS_H__
