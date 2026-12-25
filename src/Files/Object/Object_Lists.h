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
    int        obj1;
    int        obj2;
    CObjectGM* pObj1;
    CObjectGM* pObj2;
    bool       active;
};

// ----------------------------------------------------------------------------
// DynamicArrayOfTColPair (Files/Object/Object_Lists.h:53, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfTColPair
{
    int       length;
    TColPair* arr;
};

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
