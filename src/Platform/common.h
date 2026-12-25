#ifndef __PLATFORM_COMMON_H__
#define __PLATFORM_COMMON_H__

#include "yoyo_types.h"

// ============================================================================
// Container element deletion policy (Platform/common.h:26)
// ============================================================================

enum eDeleteType
{
    eDelete_none            = 0,
    eDelete_delete          = 1,
    eDelete_free            = 2,
    eDelete_placementdelete = 3,
};

#ifndef YY_LAYOUT_ASSERT
#if defined(__i386__) || defined(_M_IX86)
#define YY_LAYOUT_ASSERT(cond, msg) static_assert(cond, msg)
#else
#define YY_LAYOUT_ASSERT(cond, msg)
#endif
#endif

#ifndef SAFE_DELETE
#define SAFE_DELETE(p) do { if (p) { delete (p); (p) = NULL; } } while (0)
#endif

#ifndef SAFE_DELETE_ARRAY
#define SAFE_DELETE_ARRAY(p) do { if (p) { delete[] (p); (p) = NULL; } } while (0)
#endif

#endif // __PLATFORM_COMMON_H__
