#include "Platform/common.h"

// ============================================================================
// Linux MemoryManager static initializer sentinel (Linux/MemoryManagerInitM.cpp)
// Referenced via `extern _Init g_init;` in Platform/MemoryManager.cpp (`g_pInit`).
// ============================================================================

class _Init
{
};

YY_LAYOUT_ASSERT(sizeof(_Init) == 1, "_Init size mismatch");

_Init g_init;
