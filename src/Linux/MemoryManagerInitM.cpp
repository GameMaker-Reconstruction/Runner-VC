#include "Platform/common.h"

// ============================================================================
// Linux MemoryManager static initializer sentinel (Linux/MemoryManagerInitM.cpp)
// Referenced via `extern _Init g_init;` in Platform/MemoryManager.cpp (`g_pInit`).
// ============================================================================

class _Init
{
};

_Init g_init;
