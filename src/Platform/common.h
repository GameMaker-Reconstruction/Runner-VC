#ifndef __PLATFORM_COMMON_H__
#define __PLATFORM_COMMON_H__

#include "yoyo_types.h"

#if defined(_WIN32)
#include <malloc.h>
#include <string.h>
#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strncasecmp
#define strncasecmp _strnicmp
#endif
#ifndef alloca
#define alloca _alloca
#endif
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#if defined(_MSC_VER) && !defined(__DEFINED_SSIZE_T__)
#define __DEFINED_SSIZE_T__
#include <BaseTsd.h>
typedef SSIZE_T ssize_t;
#endif
#endif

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
#if defined(__i386__) && !defined(_MSC_VER)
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
