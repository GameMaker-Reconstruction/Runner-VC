#ifndef __OBJECT_LISTS_H__
#define __OBJECT_LISTS_H__

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Object/Object_Class.h"

// ============================================================================
// Per-event object dispatch lists and collision pair table
// ============================================================================

const int OBJL_MAXITEM = 255;

// ----------------------------------------------------------------------------
// TColPair (Files/Object/Object_Lists.h:44, sizeof == 20)
// ----------------------------------------------------------------------------
struct TColPair
{
    /* +0x0000 */ int        obj1;
    /* +0x0004 */ int        obj2;
    /* +0x0008 */ CObjectGM* pObj1;
    /* +0x000c */ CObjectGM* pObj2;
    /* +0x0010 */ bool       active;
};

YY_LAYOUT_ASSERT(sizeof(TColPair) == 20, "TColPair size mismatch");
YY_LAYOUT_ASSERT(offsetof(TColPair, obj1) == 0x00, "TColPair::obj1 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TColPair, obj2) == 0x04, "TColPair::obj2 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TColPair, pObj1) == 0x08, "TColPair::pObj1 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TColPair, pObj2) == 0x0c, "TColPair::pObj2 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TColPair, active) == 0x10, "TColPair::active offset mismatch");

// ----------------------------------------------------------------------------
// DynamicArrayOfTColPair (Files/Object/Object_Lists.h:53, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfTColPair
{
    /* +0x0000 */ int       length;
    /* +0x0004 */ TColPair* arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfTColPair) == 8, "DynamicArrayOfTColPair size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfTColPair, length) == 0x00, "DynamicArrayOfTColPair::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfTColPair, arr) == 0x04, "DynamicArrayOfTColPair::arr offset mismatch");

// ----------------------------------------------------------------------------
// Global object event & collision pair tables (Files/Object/Object_Lists.cpp:23-26)
// ----------------------------------------------------------------------------
extern DynamicArrayOfInteger  obj_has_event[MAX_EVENT_TYPE + 1][OBJL_MAXITEM + 1];
extern int                    obj_numb_event[MAX_EVENT_TYPE + 1][OBJL_MAXITEM + 1];
extern DynamicArrayOfTColPair obj_col_pairs;
extern int                    obj_col_numb;

// ----------------------------------------------------------------------------
// Object list construction & cleanup API
// ----------------------------------------------------------------------------
void CreateColPairs();
void CreateList(int etype, int maxev);
void Create_Object_Lists();
void FINALIZE_Object_Lists();

#endif // __OBJECT_LISTS_H__
