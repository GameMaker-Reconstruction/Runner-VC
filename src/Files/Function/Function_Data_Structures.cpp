// ============================================================================
// Files/Function/Function_Data_Structures.cpp
// GML runtime functions for data structures (ds_stack, ds_queue, ds_list,
// ds_map, ds_priority, ds_grid, ds_exists, ds_set_precision), YYGML fast-path
// entry points, DS_AutoMutex implementation, and extern "C" extension DS API.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "Platform/common.h"
#include "Platform/mutex.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/LLVM/Ref.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Error.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/IO/LoadSave.h"
#include "Files/Run/Run_Main.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_SHA1.h"
#include "GameMaker.h"

// ============================================================================
// External runtime helpers implemented in platform / JSON modules
// ============================================================================

extern void YYUDID(char** _ppUDID);
extern void DSMapToJSON(int _dsmap, char** _ppOut);
extern int  JSONToDSMap(char* _pJson, int _dsmap);

// ============================================================================
// Global DS mutex & DS_AutoMutex guard
// ============================================================================

Mutex* g_DsMutex = NULL;

DS_AutoMutex::DS_AutoMutex()
{
    if (g_DsMutex == NULL)
    {
        g_DsMutex = (Mutex*)malloc(sizeof(Mutex));
        g_DsMutex->Init("DsMutex");
    }
    g_DsMutex->Lock();
}

DS_AutoMutex::~DS_AutoMutex()
{
    g_DsMutex->Unlock();
}

// ============================================================================
// Global & namespace-scoped DS handle tables
// ============================================================================

namespace Function_Data_Structures
{

struct DynamicArrayOfCDS_Stack
{
    int         length;
    CDS_Stack** arr;
};

struct DynamicArrayOfCDS_Queue
{
    int         length;
    CDS_Queue** arr;
};

struct DynamicArrayOfCDS_Priority
{
    int            length;
    CDS_Priority** arr;
};

struct DynamicArrayOfCDS_Grid
{
    int        length;
    CDS_Grid** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCDS_Stack)    == 8, "DynamicArrayOfCDS_Stack size mismatch");
YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCDS_Queue)    == 8, "DynamicArrayOfCDS_Queue size mismatch");
YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCDS_Priority) == 8, "DynamicArrayOfCDS_Priority size mismatch");
YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCDS_Grid)     == 8, "DynamicArrayOfCDS_Grid size mismatch");

DynamicArrayOfCDS_Stack    thestacks = { 0, NULL };
int                        stacknumb = 0;
DynamicArrayOfCDS_Queue    thequeues = { 0, NULL };
int                        queuenumb = 0;
DynamicArrayOfCDS_Priority theprio   = { 0, NULL };
int                        prionumb  = 0;
DynamicArrayOfCDS_Grid     thegrids  = { 0, NULL };
int                        gridnumb  = 0;

} // namespace Function_Data_Structures

DynamicArrayOfCDS_List thelists = { 0, NULL };
int                    listnumb = 0;
DynamicArrayOfCDS_Map  themaps  = { 0, NULL };
int                    mapnumb  = 0;

static const char* const kDsNotExistError = "Data structure with index does not exist.";

// ============================================================================
// Precision control
// ============================================================================

void F_DsSetPrecision(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_SetPrecision(YYGetReal(arg, 0));
}

// ============================================================================
// Stack functions (ds_stack_*)
// ============================================================================

CDS_Stack** GetTheStacks(int& _numb)
{
    _numb = Function_Data_Structures::stacknumb;
    return Function_Data_Structures::thestacks.arr;
}

void F_DsStackCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)YYGML_ds_stack_create();
}

int YYGML_ds_stack_create()
{
    using namespace Function_Data_Structures;
    int ind = stacknumb;
    for (int i = 0; i < stacknumb; ++i)
    {
        if (thestacks.arr[i] == NULL)
        {
            ind = i;
            break;
        }
    }
    if (ind == stacknumb)
    {
        if (stacknumb >= thestacks.length)
        {
            MemoryManager::SetLength((void**)&thestacks.arr, (size_t)(stacknumb + 16) * sizeof(CDS_Stack*));
            thestacks.length = stacknumb + 16;
        }
        ++stacknumb;
    }
    thestacks.arr[ind] = new CDS_Stack();
    return ind;
}

void F_DsStackDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    delete thestacks.arr[ind];
    thestacks.arr[ind] = NULL;
}

void F_DsStackClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thestacks.arr[ind]->Clear();
}

void F_DsStackCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int src = YYGetInt32(arg, 1);
    if ((src < 0) || (src >= stacknumb) || (thestacks.arr[src] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thestacks.arr[ind]->Assign(thestacks.arr[src]);
}

void F_DsStackSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)thestacks.arr[ind]->Size();
}

void F_DsStackEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)thestacks.arr[ind]->Empty();
}

void F_DsStackPush(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (argc < 2) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    for (int i = 1; i < argc; ++i)
    {
        thestacks.arr[ind]->Push(&arg[i]);
    }
}

void YYGML_ds_stack_push(int _count, YYRValue** _args)
{
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(_args[0], 0);
    if ((ind < 0) || (_count < 2) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    for (int i = 1; i < _count; ++i)
    {
        thestacks.arr[ind]->Push(_args[i]);
    }
}

void F_DsStackPop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    RValue* pVal = thestacks.arr[ind]->Pop();
    if (pVal != NULL)
    {
        COPY_RValue(&Result, pVal);
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

YYRValue& YYGML_ds_stack_pop(int _index)
{
    using namespace Function_Data_Structures;
    if ((_index >= 0) && (_index < stacknumb) && (thestacks.arr[_index] != NULL))
    {
        return *(YYRValue*)thestacks.arr[_index]->Pop();
    }
    Error_Show_Action(kDsNotExistError, false);
    YYRValue* pNull = NULL;
    return *pNull;
}

void F_DsStackTop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    RValue* pVal = thestacks.arr[ind]->Top();
    if (pVal != NULL)
    {
        COPY_RValue(&Result, pVal);
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsStackWrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    String res = NULL;
    thestacks.arr[ind]->WriteToString(res);
    YYCreateString(&Result, res);
    YYFree(res);
}

void F_DsStackRead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    String str = YYGetString(arg, 1);
    bool fLegacy = (argc == 3) && (YYGetInt32(arg, 2) > 0);
    if ((ind < 0) || (ind >= stacknumb) || (thestacks.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thestacks.arr[ind]->ReadFromString(str, fLegacy);
}

// ============================================================================
// Queue functions (ds_queue_*)
// ============================================================================

CDS_Queue** GetTheQueues(int& _numb)
{
    _numb = Function_Data_Structures::queuenumb;
    return Function_Data_Structures::thequeues.arr;
}

void F_DsQueueCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    using namespace Function_Data_Structures;
    int ind = queuenumb;
    for (int i = 0; i < queuenumb; ++i)
    {
        if (thequeues.arr[i] == NULL)
        {
            ind = i;
            break;
        }
    }
    if (ind == queuenumb)
    {
        if (queuenumb >= thequeues.length)
        {
            MemoryManager::SetLength((void**)&thequeues.arr, (size_t)(queuenumb + 16) * sizeof(CDS_Queue*));
            thequeues.length = queuenumb + 16;
        }
        ++queuenumb;
    }
    thequeues.arr[ind] = new CDS_Queue();
    Result.kind = VALUE_REAL;
    Result.val  = (double)ind;
}

void F_DsQueueDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    delete thequeues.arr[ind];
    thequeues.arr[ind] = NULL;
}

void F_DsQueueClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thequeues.arr[ind]->Clear();
}

void F_DsQueueCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int src = YYGetInt32(arg, 1);
    if ((src < 0) || (src >= queuenumb) || (thequeues.arr[src] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thequeues.arr[ind]->Assign(thequeues.arr[src]);
}

void F_DsQueueSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)thequeues.arr[ind]->Size();
}

void F_DsQueueEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)thequeues.arr[ind]->Empty();
}

void F_DsQueueEnqueue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    for (int i = 1; i < argc; ++i)
    {
        thequeues.arr[ind]->Enqueue(&arg[i]);
    }
}

void F_DsQueueDequeue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    RValue* pVal = thequeues.arr[ind]->Dequeue();
    if (pVal != NULL)
    {
        COPY_RValue(&Result, pVal);
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsQueueHead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    RValue* pVal = thequeues.arr[ind]->Head();
    if (pVal != NULL)
    {
        COPY_RValue(&Result, pVal);
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsQueueTail(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    RValue* pVal = thequeues.arr[ind]->Tail();
    if (pVal != NULL)
    {
        COPY_RValue(&Result, pVal);
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsQueueWrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    String res = NULL;
    thequeues.arr[ind]->WriteToString(res);
    YYCreateString(&Result, res);
    YYFree(res);
}

void F_DsQueueRead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    String str = YYGetString(arg, 1);
    bool fLegacy = (argc == 3) && (YYGetInt32(arg, 2) > 0);
    if ((ind < 0) || (ind >= queuenumb) || (thequeues.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thequeues.arr[ind]->ReadFromString(str, fLegacy);
}

// ============================================================================
// List functions (ds_list_*)
// ============================================================================

int FindFreeDsListIndex()
{
    int ind = listnumb;
    for (int i = 0; i < listnumb; ++i)
    {
        if (thelists.arr[i] == NULL)
        {
            ind = i;
            break;
        }
    }
    if (ind == listnumb)
    {
        if (listnumb >= thelists.length)
        {
            MemoryManager::SetLength((void**)&thelists.arr, (size_t)(listnumb + 16) * sizeof(CDS_List*));
            thelists.length = listnumb + 16;
        }
        ++listnumb;
    }
    return ind;
}

CDS_List* F_DsListGetCDS(int ind)
{
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return NULL;
    }
    return thelists.arr[ind];
}

void F_DsListCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    int ind = FindFreeDsListIndex();
    thelists.arr[ind] = new CDS_List();
    Result.kind = VALUE_REAL;
    Result.val  = (double)ind;
}

void F_DsListDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    if (thelists.arr[ind] != NULL)
    {
        delete thelists.arr[ind];
        thelists.arr[ind] = NULL;
    }
}

void F_DsListClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thelists.arr[ind]->Clear();
}

void F_DsListCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int src = YYGetInt32(arg, 1);
    if ((src < 0) || (src >= listnumb) || (thelists.arr[src] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thelists.arr[ind]->Assign(thelists.arr[src]);
}

void F_DsListSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)thelists.arr[ind]->Size();
}

void F_DsListEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)thelists.arr[ind]->Empty();
}

void F_DsListAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (argc < 2) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    for (int i = 1; i < argc; ++i)
    {
        thelists.arr[ind]->Add(&arg[i]);
    }
}

void F_DsListInsert(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int pos = YYGetInt32(arg, 1);
    thelists.arr[ind]->Insert(pos, &arg[2]);
}

void F_DsListSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int pos = YYGetInt32(arg, 1);
    thelists.arr[ind]->Set(pos, &arg[2], NULL);
}

void F_DsListSetPre(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int pos = YYGetInt32(arg, 1);
    thelists.arr[ind]->Set(pos, &arg[2], NULL);
    COPY_RValue(&Result, &arg[2]);
}

void F_DsListSetPost(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int pos = YYGetInt32(arg, 1);
    thelists.arr[ind]->Set(pos, &arg[2], &Result);
}

void F_DsListReplace(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int pos = YYGetInt32(arg, 1);
    thelists.arr[ind]->Replace(pos, &arg[2]);
}

void F_DsListDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int pos = YYGetInt32(arg, 1);
    thelists.arr[ind]->Delete(pos);
}

void F_DsListFindIndex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)thelists.arr[ind]->Find(&arg[1]);
}

void F_DsListFindValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int pos = YYGetInt32(arg, 1);
    RValue* pVal = thelists.arr[ind]->GetValue(pos);
    if (pVal != NULL)
    {
        COPY_RValue(&Result, pVal);
        Result.kind &= MASK_KIND_RVALUE;
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsListMarkAsList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int pos = YYGetInt32(arg, 1);
    RValue* pVal = thelists.arr[ind]->GetValue(pos);
    if (pVal != NULL)
    {
        pVal->kind |= (int)kDS_ListFlag;
        COPY_RValue(&Result, pVal);
        Result.kind &= MASK_KIND_RVALUE;
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsListMarkAsMap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int pos = YYGetInt32(arg, 1);
    RValue* pVal = thelists.arr[ind]->GetValue(pos);
    if (pVal != NULL)
    {
        pVal->kind |= (int)kDS_MapFlag;
        COPY_RValue(&Result, pVal);
        Result.kind &= MASK_KIND_RVALUE;
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsListSort(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    bool ascend = YYGetBool(arg, 1);
    thelists.arr[ind]->Sort(ascend);
}

void F_DsListShuffle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thelists.arr[ind]->Shuffle();
}

void F_DsListWrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    String res = NULL;
    thelists.arr[ind]->WriteToString(res);
    YYCreateString(&Result, res);
    YYFree(res);
}

void F_DsListRead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    int ind = YYGetInt32(arg, 0);
    String str = YYGetString(arg, 1);
    bool fLegacy = (argc == 3) && (YYGetInt32(arg, 2) > 0);
    if ((ind < 0) || (ind >= listnumb) || (thelists.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    if (str != NULL)
    {
        thelists.arr[ind]->ReadFromString(str, fLegacy);
    }
}

// ============================================================================
// Map functions (ds_map_*)
// ============================================================================

int FindFreeDsMapIndex()
{
    DS_AutoMutex lock;
    int ind = mapnumb;
    for (int i = 0; i < mapnumb; ++i)
    {
        if (themaps.arr[i] == NULL)
        {
            ind = i;
            break;
        }
    }
    if (ind == mapnumb)
    {
        if (mapnumb >= themaps.length)
        {
            MemoryManager::SetLength((void**)&themaps.arr, (size_t)(mapnumb + 16) * sizeof(CDS_Map*));
            themaps.length = mapnumb + 16;
        }
        ++mapnumb;
    }
    return ind;
}

void F_DsMapCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    DS_AutoMutex lock;
    int ind = FindFreeDsMapIndex();
    if (argc == 1)
    {
        themaps.arr[ind] = new CDS_Map(YYGetInt32(arg, 0));
    }
    else
    {
        themaps.arr[ind] = new CDS_Map();
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)ind;
}

void F_DsMapDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    if (themaps.arr[ind] != NULL)
    {
        delete themaps.arr[ind];
        themaps.arr[ind] = NULL;
    }
}

void F_DsMapClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    themaps.arr[ind]->Clear();
}

void F_DsMapCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int src = YYGetInt32(arg, 1);
    if ((src < 0) || (src >= mapnumb) || (themaps.arr[src] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    themaps.arr[ind]->Assign(themaps.arr[src]);
}

void F_DsMapSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)themaps.arr[ind]->Size();
}

void F_DsMapEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)themaps.arr[ind]->Empty();
}

void F_DsMapAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    if (themaps.arr[ind]->Add(&arg[1], &arg[2]))
    {
        Result.val = 1.0;
    }
}

int YYGML_ds_map_add(int _index, const YYRValue& _key, const YYRValue& _value)
{
    DS_AutoMutex lock;
    if ((_index < 0) || (_index >= mapnumb) || (themaps.arr[_index] == NULL))
    {
        YYError("Data structure with index %d, does not exist", _index);
        return 0;
    }
    return themaps.arr[_index]->Add(const_cast<YYRValue*>(&_key), const_cast<YYRValue*>(&_value)) ? 1 : 0;
}

void F_DsMapSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    themaps.arr[ind]->Set(&arg[1], &arg[2], NULL);
}

void F_DsMapSetPost(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    themaps.arr[ind]->Set(&arg[1], &arg[2], &Result);
}

void F_DsMapSetPre(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    COPY_RValue(&Result, &arg[2]);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    themaps.arr[ind]->Set(&arg[1], &arg[2], NULL);
}

void F_DsMapAddList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    if ((arg[2].kind != VALUE_REAL) || ((int)arg[2].val < 0) || ((int)arg[2].val >= listnumb) || (thelists.arr[(int)arg[2].val] == NULL))
    {
        Error_Show_Action("Invalid list index for value", false);
        return;
    }
    arg[2].kind = (int)kDS_ListFlag;
    if (themaps.arr[ind]->Add(&arg[1], &arg[2]))
    {
        Result.val = 1.0;
    }
}

void F_DsMapAddMap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    if ((arg[2].kind != VALUE_REAL) || ((int)arg[2].val < 0) || ((int)arg[2].val >= mapnumb) || (themaps.arr[(int)arg[2].val] == NULL))
    {
        Error_Show_Action("Invalid map index for value", false);
        return;
    }
    arg[2].kind = (int)kDS_MapFlag;
    if (themaps.arr[ind]->Add(&arg[1], &arg[2]))
    {
        Result.val = 1.0;
    }
}

bool F_DsMapAdd_Internal(int _index, char* _pKey, double _value)
{
    DS_AutoMutex lock;
    RValue key;
    RValue val;
    memset(&key, 0, sizeof(key));
    memset(&val, 0, sizeof(val));
    YYSetString(&key, _pKey);
    val.kind = VALUE_REAL;
    val.val  = _value;
    bool res = themaps.arr[_index]->Add(&key, &val);
    FREE_RValue(&val);
    FREE_RValue(&key);
    return res;
}

bool F_DsMapAdd_Internal(int _index, char* _pKey, int64 _value, bool fForce64)
{
    (void)fForce64;
    DS_AutoMutex lock;
    RValue key;
    RValue val;
    memset(&key, 0, sizeof(key));
    memset(&val, 0, sizeof(val));
    YYSetString(&key, _pKey);
    val.kind = VALUE_INT64;
    val.v64  = _value;
    bool res = themaps.arr[_index]->Add(&key, &val);
    FREE_RValue(&val);
    FREE_RValue(&key);
    return res;
}

bool F_DsMapAdd_Internal(int _index, char* _pKey, RValue* _item)
{
    DS_AutoMutex lock;
    RValue key;
    memset(&key, 0, sizeof(key));
    YYSetString(&key, _pKey);
    bool res = themaps.arr[_index]->Add(&key, _item);
    FREE_RValue(&key);
    return res;
}

bool F_DsMapAdd_Internal(int _index, char* _pKey, char* _pValue)
{
    DS_AutoMutex lock;
    RValue key;
    RValue val;
    memset(&key, 0, sizeof(key));
    memset(&val, 0, sizeof(val));
    YYSetString(&key, _pKey);
    YYSetString(&val, _pValue);
    bool res = themaps.arr[_index]->Add(&key, &val);
    FREE_RValue(&val);
    FREE_RValue(&key);
    return res;
}

bool F_DsMapAdd_Internal(int _index, double _key, double _value)
{
    DS_AutoMutex lock;
    RValue key;
    RValue val;
    memset(&key, 0, sizeof(key));
    memset(&val, 0, sizeof(val));
    key.kind = VALUE_REAL;
    key.val  = _key;
    val.kind = VALUE_REAL;
    val.val  = _value;
    bool res = themaps.arr[_index]->Add(&key, &val);
    FREE_RValue(&val);
    FREE_RValue(&key);
    return res;
}

bool F_DsMapAdd_Internal(int _index, double _key, char* _pValue)
{
    DS_AutoMutex lock;
    RValue key;
    RValue val;
    memset(&key, 0, sizeof(key));
    memset(&val, 0, sizeof(val));
    key.kind = VALUE_REAL;
    key.val  = _key;
    YYSetString(&val, _pValue);
    bool res = themaps.arr[_index]->Add(&key, &val);
    FREE_RValue(&val);
    FREE_RValue(&key);
    return res;
}

void F_DsMapReplace(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    if (themaps.arr[ind]->Replace(&arg[1], &arg[2]))
    {
        Result.val = 1.0;
    }
}

void F_DsMapReplaceList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int listInd = YYGetInt32(arg, 2);
    if ((listInd < 0) || (listInd >= listnumb) || (thelists.arr[listInd] == NULL))
    {
        Error_Show_Action("Invalid list index for value", false);
        return;
    }
    arg[2].kind = (arg[2].kind & 0x0FFFFFFF) | (int)kDS_ListFlag;
    if (themaps.arr[ind]->Replace(&arg[1], &arg[2]))
    {
        Result.val = 1.0;
    }
}

void F_DsMapReplaceMap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int mapInd = YYGetInt32(arg, 2);
    if (mapInd == ind)
    {
        Error_Show_Action("Unable to use same map for replace", false);
        return;
    }
    if ((mapInd < 0) || (mapInd >= mapnumb) || (themaps.arr[mapInd] == NULL))
    {
        Error_Show_Action("Invalid map index for value", false);
        return;
    }
    arg[2].kind = (arg[2].kind & 0x0FFFFFFF) | (int)kDS_MapFlag;
    if (themaps.arr[ind]->Replace(&arg[1], &arg[2]))
    {
        Result.val = 1.0;
    }
}

void F_DsMapDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    themaps.arr[ind]->Delete(&arg[1]);
}

void F_DsMapExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)themaps.arr[ind]->Exists(&arg[1]);
}

void F_DsMapFindValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    MapStore* pStore = themaps.arr[ind]->Find(&arg[1]);
    if (pStore != NULL)
    {
        RValue tmp = pStore->value;
        tmp.kind &= MASK_KIND_RVALUE;
        COPY_RValue(&Result, &tmp);
        Result.kind &= MASK_KIND_RVALUE;
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsMapFindPrevious(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    MapStore* pStore = themaps.arr[ind]->FindPrevious(&arg[1]);
    if (pStore != NULL)
    {
        RValue tmp = pStore->key;
        tmp.kind &= MASK_KIND_RVALUE;
        COPY_RValue(&Result, &tmp);
        Result.kind &= MASK_KIND_RVALUE;
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsMapFindNext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    MapStore* pStore = themaps.arr[ind]->FindNext(&arg[1]);
    if (pStore != NULL)
    {
        RValue tmp = pStore->key;
        tmp.kind &= MASK_KIND_RVALUE;
        COPY_RValue(&Result, &tmp);
        Result.kind &= MASK_KIND_RVALUE;
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsMapFindFirst(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    MapStore* pStore = themaps.arr[ind]->FindFirst();
    if (pStore != NULL)
    {
        RValue tmp = pStore->key;
        tmp.kind &= MASK_KIND_RVALUE;
        COPY_RValue(&Result, &tmp);
        Result.kind &= MASK_KIND_RVALUE;
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsMapFindLast(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    MapStore* pStore = themaps.arr[ind]->FindLast();
    if (pStore != NULL)
    {
        RValue tmp = pStore->key;
        tmp.kind &= MASK_KIND_RVALUE;
        COPY_RValue(&Result, &tmp);
        Result.kind &= MASK_KIND_RVALUE;
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsMapWrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    String res = NULL;
    themaps.arr[ind]->WriteToString(res);
    YYCreateString(&Result, res);
    YYFree(res);
}

void F_DsMapRead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    DS_AutoMutex lock;
    int ind = YYGetInt32(arg, 0);
    String str = YYGetString(arg, 1);
    bool fLegacy = (argc == 3) && (YYGetInt32(arg, 2) > 0);
    if ((ind < 0) || (ind >= mapnumb) || (themaps.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    themaps.arr[ind]->ReadFromString(str, fLegacy);
}

// ============================================================================
// Secure map persistence (SHA-1 salted UDID header + Base64 JSON payload)
// ============================================================================

static char* EncryptUDID()
{
    char* UDID = NULL;
    YYUDID(&UDID);
    int len = (int)strlen(UDID);
    int saltIndex = UDID[2 % len] % len;
    int saltXor = (saltIndex & 1) ? 0x9a : 0x29;
    char saltStr[16];
    sprintf(saltStr, "%03d", ((int)(unsigned char)UDID[saltIndex]) ^ saltXor);

    char* saltedUDID = (char*)alloca((size_t)(len + 4));
    memcpy(saltedUDID, UDID, (size_t)saltIndex);
    size_t saltLen = strlen(saltStr);
    memcpy(saltedUDID + saltIndex, saltStr, saltLen);
    memcpy(saltedUDID + saltIndex + saltLen, UDID + saltIndex, (size_t)(len + 1 - saltIndex));

    SHA1Context udidContext;
    SHA1Reset(&udidContext);
    SHA1Input(&udidContext, (const unsigned char*)saltedUDID, (unsigned int)strlen(saltedUDID) + 1);
    SHA1Result(&udidContext);

    char saltIndexStr[7];
    sprintf(saltIndexStr, "%06d", saltIndex);

    SHA1Context saltContext;
    SHA1Reset(&saltContext);
    SHA1Input(&saltContext, (const unsigned char*)saltStr, (unsigned int)strlen(saltStr) + 1);
    SHA1Result(&saltContext);

    char* pOut = (char*)MemoryManager::Alloc(81, "Files/Function/Function_Data_Structures.cpp", 1694, true);
    sprintf(pOut,      "%08x", udidContext.Message_Digest[0]);
    sprintf(pOut + 8,  "%08x", saltContext.Message_Digest[0]);
    sprintf(pOut + 16, "%08x", udidContext.Message_Digest[1]);
    sprintf(pOut + 24, "%08x", saltContext.Message_Digest[1]);
    sprintf(pOut + 32, "%08x", udidContext.Message_Digest[2]);
    sprintf(pOut + 40, "%08x", saltContext.Message_Digest[2]);
    sprintf(pOut + 48, "%08x", udidContext.Message_Digest[3]);
    sprintf(pOut + 56, "%08x", saltContext.Message_Digest[3]);
    sprintf(pOut + 64, "%08x", udidContext.Message_Digest[4]);
    sprintf(pOut + 72, "%08x", saltContext.Message_Digest[4]);
    return pOut;
}

void F_DsMapSecureSaveBuffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    int mapIndex    = YYGetInt32(arg, 0);
    int bufferIndex = YYGetInt32(arg, 1);

    char* pHeader = EncryptUDID();
    char* pJsonAlloc = NULL;
    DSMapToJSON(mapIndex, &pJsonAlloc);
    const char* pJson = (pJsonAlloc != NULL) ? pJsonAlloc : "{ }";

    size_t jsonLen = strlen(pJson);
    char* pEncoded = (char*)MemoryManager::Alloc((4 * jsonLen + 4) / 3 + 4, "Files/Function/Function_Data_Structures.cpp", 1764, true);
    base64_encode(pJson, (unsigned int)jsonLen + 1, pEncoded);

    size_t headerLen  = strlen(pHeader);
    size_t encodedLen = strlen(pEncoded);
    char* pCombined = (char*)MemoryManager::Alloc(headerLen + encodedLen + 1, "Files/Function/Function_Data_Structures.cpp", 1769, true);
    memcpy(pCombined, pHeader, headerLen);
    memcpy(pCombined + headerLen, pEncoded, encodedLen);

    RValue val;
    memset(&val, 0, sizeof(val));
    val.kind = VALUE_STRING;
    YYSetString(&val, pCombined);
    Result.val = (double)YYGML_BUFFER_Write(bufferIndex, eBuffer_Text, (const YYRValue&)val);

    MemoryManager::Free(pHeader);
    if (pJsonAlloc != NULL)
    {
        MemoryManager::Free(pJsonAlloc);
    }
    MemoryManager::Free(pEncoded);
    MemoryManager::Free(pCombined);
}

void F_DsMapSecureSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    int mapIndex         = YYGetInt32(arg, 0);
    const char* filename = YYGetString(arg, 1);

    char* pHeader = EncryptUDID();
    char* pJsonAlloc = NULL;
    DSMapToJSON(mapIndex, &pJsonAlloc);
    const char* pJson = (pJsonAlloc != NULL) ? pJsonAlloc : "{ }";

    size_t jsonLen = strlen(pJson);
    char* pEncoded = (char*)MemoryManager::Alloc((4 * jsonLen + 4) / 3 + 4, "Files/Function/Function_Data_Structures.cpp", 1827, true);
    base64_encode(pJson, (unsigned int)jsonLen + 1, pEncoded);

    size_t headerLen  = strlen(pHeader);
    size_t encodedLen = strlen(pEncoded);
    size_t totalLen   = headerLen + encodedLen;
    char* pCombined = (char*)MemoryManager::Alloc(totalLen, "Files/Function/Function_Data_Structures.cpp", 1832, true);
    memcpy(pCombined, pHeader, headerLen);
    memcpy(pCombined + headerLen, pEncoded, encodedLen);

    LoadSave::WriteFile(filename, pCombined, (int)totalLen);

    MemoryManager::Free(pHeader);
    if (pJsonAlloc != NULL)
    {
        MemoryManager::Free(pJsonAlloc);
    }
    MemoryManager::Free(pEncoded);
    MemoryManager::Free(pCombined);
}

void F_DsMapSecureLoad(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    const char* filename = YYGetString(arg, 0);
    char savePath[1024];
    LoadSave::_GetSaveFileName(savePath, 1024, filename);
    HYYFILE hFile = LoadSave::fopen(savePath, "rb");
    if (hFile != NULL)
    {
        LoadSave::fseek(hFile, 0, SEEK_END);
        int fileSize = LoadSave::ftell(hFile);
        LoadSave::fseek(hFile, 0, SEEK_SET);

        char* pFileHeader = (char*)MemoryManager::Alloc(81, "Files/Function/Function_Data_Structures.cpp", 1881, true);
        LoadSave::fread(pFileHeader, 1, 80, hFile);
        pFileHeader[80] = '\0';

        char* pExpected = EncryptUDID();
        bool valid = true;
        for (int i = 0; i < 5; ++i)
        {
            int off = i * 16;
            if ((strncmp(pExpected + off, pFileHeader + off, 8) != 0) ||
                (strncmp(pExpected + off + 8, pFileHeader + off + 8, 8) != 0))
            {
                valid = false;
                break;
            }
        }
        MemoryManager::Free(pExpected);

        if (valid)
        {
            char* pEncoded = (char*)MemoryManager::Alloc((size_t)(fileSize - 78), "Files/Function/Function_Data_Structures.cpp", 1889, true);
            LoadSave::fread(pEncoded, 1, (size_t)(fileSize - 79), hFile);
            pEncoded[fileSize - 79] = '\0';

            size_t decodedSize = (size_t)(3 * (fileSize - 79) / 4 + 4);
            char* pDecoded = (char*)MemoryManager::Alloc(decodedSize, "Files/Function/Function_Data_Structures.cpp", 1894, true);
            base64_decode(pEncoded, decodedSize, pDecoded, true);
            Result.val = (double)JSONToDSMap(pDecoded, -1);

            MemoryManager::Free(pDecoded);
            MemoryManager::Free(pEncoded);
        }

        MemoryManager::Free(pFileHeader);
        LoadSave::fclose(hFile);
    }
}

void F_DsMapSecureLoadBuffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int bufferIndex = YYGetInt32(arg, 0);
    IBuffer* pBuf = GetIBuffer(bufferIndex);
    if (pBuf != NULL)
    {
        int bufSize = pBuf->m_Size;
        char* pFileHeader = (char*)MemoryManager::Alloc(81, "Files/Function/Function_Data_Structures.cpp", 1932, true);
        pBuf->Read(pFileHeader, 1, 80);
        pFileHeader[80] = '\0';

        char* pExpected = EncryptUDID();
        bool valid = true;
        for (int i = 0; i < 5; ++i)
        {
            int off = i * 16;
            if ((strncmp(pExpected + off, pFileHeader + off, 8) != 0) ||
                (strncmp(pExpected + off + 8, pFileHeader + off + 8, 8) != 0))
            {
                valid = false;
                break;
            }
        }
        MemoryManager::Free(pExpected);

        if (valid)
        {
            char* pEncoded = (char*)MemoryManager::Alloc((size_t)(bufSize - 78), "Files/Function/Function_Data_Structures.cpp", 1941, true);
            pBuf->Read(pEncoded, 1, (size_t)(bufSize - 79));
            pEncoded[bufSize - 79] = '\0';

            size_t decodedSize = (size_t)(3 * (bufSize - 79) / 4 + 4);
            char* pDecoded = (char*)MemoryManager::Alloc(decodedSize, "Files/Function/Function_Data_Structures.cpp", 1946, true);
            base64_decode(pEncoded, decodedSize, pDecoded, true);
            Result.val = (double)JSONToDSMap(pDecoded, -1);

            MemoryManager::Free(pDecoded);
            MemoryManager::Free(pEncoded);
        }

        MemoryManager::Free(pFileHeader);
    }
}

// ============================================================================
// Priority queue functions (ds_priority_*)
// ============================================================================

CDS_Priority** GetThePriorityQueues(int& _numb)
{
    _numb = Function_Data_Structures::prionumb;
    return Function_Data_Structures::theprio.arr;
}

void F_DsPriorityCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    using namespace Function_Data_Structures;
    int ind = prionumb;
    for (int i = 0; i < prionumb; ++i)
    {
        if (theprio.arr[i] == NULL)
        {
            ind = i;
            break;
        }
    }
    if (ind == prionumb)
    {
        if (prionumb >= theprio.length)
        {
            MemoryManager::SetLength((void**)&theprio.arr, (size_t)(prionumb + 16) * sizeof(CDS_Priority*));
            theprio.length = prionumb + 16;
        }
        ++prionumb;
    }
    theprio.arr[ind] = new CDS_Priority();
    Result.kind = VALUE_REAL;
    Result.val  = (double)ind;
}

void F_DsPriorityDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    delete theprio.arr[ind];
    theprio.arr[ind] = NULL;
}

void F_DsPriorityClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    theprio.arr[ind]->Clear();
}

void F_DsPriorityCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    int src = YYGetInt32(arg, 1);
    if ((src < 0) || (src >= prionumb) || (theprio.arr[src] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    theprio.arr[ind]->Assign(theprio.arr[src]);
}

void F_DsPrioritySize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)theprio.arr[ind]->Size();
}

void F_DsPriorityEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.kind = VALUE_REAL;
    Result.val  = (double)theprio.arr[ind]->Empty();
}

void F_DsPriorityAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    theprio.arr[ind]->Add(&arg[1], &arg[2]);
}

void F_DsPriorityChangePriority(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    theprio.arr[ind]->Change(&arg[1], &arg[2]);
}

void F_DsPriorityFindPriority(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    RValue* pVal = theprio.arr[ind]->Find(&arg[1]);
    if (pVal != NULL)
    {
        COPY_RValue(&Result, pVal);
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsPriorityDeleteValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    theprio.arr[ind]->Delete(&arg[1]);
}

void F_DsPriorityDeleteMin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    theprio.arr[ind]->DeleteMin(&Result);
}

void F_DsPriorityFindMin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    RValue* pVal = theprio.arr[ind]->FindMin();
    if (pVal != NULL)
    {
        COPY_RValue(&Result, pVal);
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsPriorityDeleteMax(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    theprio.arr[ind]->DeleteMax(&Result);
}

void F_DsPriorityFindMax(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    RValue* pVal = theprio.arr[ind]->FindMax();
    if (pVal != NULL)
    {
        COPY_RValue(&Result, pVal);
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_DsPriorityWrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    String res = NULL;
    theprio.arr[ind]->WriteToString(res);
    YYCreateString(&Result, res);
    YYFree(res);
}

void F_DsPriorityRead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    String str = YYGetString(arg, 1);
    bool fLegacy = (argc == 3) && YYGetBool(arg, 2);
    if ((ind < 0) || (ind >= prionumb) || (theprio.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    theprio.arr[ind]->ReadFromString(str, fLegacy);
}

// ============================================================================
// Grid functions (ds_grid_*)
// ============================================================================

CDS_Grid** GetTheGrids(int& _numb)
{
    _numb = Function_Data_Structures::gridnumb;
    return Function_Data_Structures::thegrids.arr;
}

void F_DsGridCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    Result.kind = VALUE_REAL;
    int w = YYGetInt32(arg, 0);
    int h = YYGetInt32(arg, 1);
    Result.val = (double)YYGML_ds_grid_create(w, h);
}

int YYGML_ds_grid_create(int _width, int _height)
{
    using namespace Function_Data_Structures;
    int ind = gridnumb;
    for (int i = 0; i < gridnumb; ++i)
    {
        if (thegrids.arr[i] == NULL)
        {
            ind = i;
            break;
        }
    }
    if (ind == gridnumb)
    {
        if (gridnumb >= thegrids.length)
        {
            MemoryManager::SetLength((void**)&thegrids.arr, (size_t)(gridnumb + 16) * sizeof(CDS_Grid*));
            thegrids.length = gridnumb + 16;
        }
        ++gridnumb;
    }
    thegrids.arr[ind] = new CDS_Grid(_width, _height);
    return ind;
}

void F_DsGridDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    delete thegrids.arr[ind];
    thegrids.arr[ind] = NULL;
}

void F_DsGridResize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int w   = YYGetInt32(arg, 1);
    int h   = YYGetInt32(arg, 2);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Resize(w, h);
}

void F_DsGridCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int src = YYGetInt32(arg, 1);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL) ||
        (src < 0) || (src >= gridnumb) || (thegrids.arr[src] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Assign(thegrids.arr[src]);
}

void F_DsGridWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.val = (double)thegrids.arr[ind]->Width();
}

void F_DsGridHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    Result.val = (double)thegrids.arr[ind]->Height();
}

void F_DsGridClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Clear(&arg[1]);
}

void F_DsGridSet_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x   = YYGetInt32(arg, 1);
    int y   = YYGetInt32(arg, 2);
    CDS_Grid* pGrid = thegrids.arr[ind];
    COPY_RValue(&pGrid->m_pGrid[x + y * pGrid->i_w], &arg[3]);
}

void F_DsGridSet_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x   = YYGetInt32(arg, 1);
    int y   = YYGetInt32(arg, 2);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    CDS_Grid* pGrid = thegrids.arr[ind];
    if ((x < 0) || (x >= pGrid->i_w) || (y < 0) || (y >= pGrid->i_h))
    {
        dbg_csol.Output("Grid %d, index out of bounds writing [%d,%d] - size is [%d,%d]\n", ind, x, y, pGrid->i_w, pGrid->i_h);
        return;
    }
    COPY_RValue(&pGrid->m_pGrid[x + y * pGrid->i_w], &arg[3]);
}

void F_DsGridSetPre(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x   = YYGetInt32(arg, 1);
    int y   = YYGetInt32(arg, 2);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    CDS_Grid* pGrid = thegrids.arr[ind];
    if ((x < 0) || (x >= pGrid->i_w) || (y < 0) || (y >= pGrid->i_h))
    {
        dbg_csol.Output("Grid %d, index out of bounds writing [%d,%d] - size is [%d,%d]\n", ind, x, y, pGrid->i_w, pGrid->i_h);
        return;
    }
    COPY_RValue(&pGrid->m_pGrid[x + y * pGrid->i_w], &arg[3]);
    COPY_RValue(&Result, &arg[3]);
}

void F_DsGridSetPost(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x   = YYGetInt32(arg, 1);
    int y   = YYGetInt32(arg, 2);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    CDS_Grid* pGrid = thegrids.arr[ind];
    if ((x < 0) || (x >= pGrid->i_w) || (y < 0) || (y >= pGrid->i_h))
    {
        dbg_csol.Output("Grid %d, index out of bounds writing [%d,%d] - size is [%d,%d]\n", ind, x, y, pGrid->i_w, pGrid->i_h);
        return;
    }
    RValue* pCell = &pGrid->m_pGrid[x + y * pGrid->i_w];
    COPY_RValue(&Result, pCell);
    COPY_RValue(pCell, &arg[3]);
}

void F_DsGridAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x   = YYGetInt32(arg, 1);
    int y   = YYGetInt32(arg, 2);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Cell_Operation(ind, CDS_GRID_ADD, x, y, &arg[3]);
}

void F_DsGridMultiply(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x   = YYGetInt32(arg, 1);
    int y   = YYGetInt32(arg, 2);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Cell_Operation(ind, CDS_GRID_MULT, x, y, &arg[3]);
}

void F_DsGridSetRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Region_Operation(CDS_GRID_SET, x1, y1, x2, y2, &arg[5]);
}

void F_DsGridAddRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Region_Operation(CDS_GRID_ADD, x1, y1, x2, y2, &arg[5]);
}

void F_DsGridMultiplyRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Region_Operation(CDS_GRID_MULT, x1, y1, x2, y2, &arg[5]);
}

void F_DsGridSetDisk(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Disk_Operation(CDS_GRID_SET, x, y, r, &arg[4]);
}

void F_DsGridAddDisk(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Disk_Operation(CDS_GRID_ADD, x, y, r, &arg[4]);
}

void F_DsGridMultiplyDisk(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Disk_Operation(CDS_GRID_MULT, x, y, r, &arg[4]);
}

void F_DsGridSetGridRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind  = YYGetInt32(arg, 0);
    int src  = YYGetInt32(arg, 1);
    int x1   = YYGetInt32(arg, 2);
    int y1   = YYGetInt32(arg, 3);
    int x2   = YYGetInt32(arg, 4);
    int y2   = YYGetInt32(arg, 5);
    int xpos = YYGetInt32(arg, 6);
    int ypos = YYGetInt32(arg, 7);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL) ||
        (src < 0) || (src >= gridnumb) || (thegrids.arr[src] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Grid_Operation(CDS_GRID_SET, thegrids.arr[src], x1, y1, x2, y2, xpos, ypos);
}

void F_DsGridAddGridRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind  = YYGetInt32(arg, 0);
    int src  = YYGetInt32(arg, 1);
    int x1   = YYGetInt32(arg, 2);
    int y1   = YYGetInt32(arg, 3);
    int x2   = YYGetInt32(arg, 4);
    int y2   = YYGetInt32(arg, 5);
    int xpos = YYGetInt32(arg, 6);
    int ypos = YYGetInt32(arg, 7);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL) ||
        (src < 0) || (src >= gridnumb) || (thegrids.arr[src] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Grid_Operation(CDS_GRID_ADD, thegrids.arr[src], x1, y1, x2, y2, xpos, ypos);
}

void F_DsGridMultiplyGridRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind  = YYGetInt32(arg, 0);
    int src  = YYGetInt32(arg, 1);
    int x1   = YYGetInt32(arg, 2);
    int y1   = YYGetInt32(arg, 3);
    int x2   = YYGetInt32(arg, 4);
    int y2   = YYGetInt32(arg, 5);
    int xpos = YYGetInt32(arg, 6);
    int ypos = YYGetInt32(arg, 7);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL) ||
        (src < 0) || (src >= gridnumb) || (thegrids.arr[src] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Grid_Operation(CDS_GRID_MULT, thegrids.arr[src], x1, y1, x2, y2, xpos, ypos);
}

void F_DsGridGet_release(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x   = YYGetInt32(arg, 1);
    int y   = YYGetInt32(arg, 2);
    CDS_Grid* pGrid = thegrids.arr[ind];
    COPY_RValue(&Result, &pGrid->m_pGrid[x + y * pGrid->i_w]);
}

void F_DsGridGet_debug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x   = YYGetInt32(arg, 1);
    int y   = YYGetInt32(arg, 2);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    CDS_Grid* pGrid = thegrids.arr[ind];
    if ((x < 0) || (x >= pGrid->i_w) || (y < 0) || (y >= pGrid->i_h))
    {
        dbg_csol.Output("Grid %d, index out of bounds writing [%d,%d] - size is [%d,%d]\n", ind, x, y, pGrid->i_w, pGrid->i_h);
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
        return;
    }
    COPY_RValue(&Result, &pGrid->m_pGrid[x + y * pGrid->i_w]);
}

void YYGML_ds_grid_set(int _index, int _x, int _y, const YYRValue& _val)
{
    using namespace Function_Data_Structures;
    if (g_DebugMode)
    {
        if ((_index < 0) || (_index >= gridnumb) || (thegrids.arr[_index] == NULL))
        {
            Error_Show_Action(kDsNotExistError, false);
            return;
        }
        CDS_Grid* pGrid = thegrids.arr[_index];
        if (((unsigned int)_x >= (unsigned int)pGrid->i_w) || ((unsigned int)_y >= (unsigned int)pGrid->i_h))
        {
            dbg_csol.Output("Grid %d, index out of bounds writing [%d,%d] - size is [%d,%d]\n", _index, _x, _y, pGrid->i_w, pGrid->i_h);
            return;
        }
        COPY_RValue(&pGrid->m_pGrid[_x + _y * pGrid->i_w], &_val);
    }
    else
    {
        CDS_Grid* pGrid = thegrids.arr[_index];
        COPY_RValue(&pGrid->m_pGrid[_x + _y * pGrid->i_w], &_val);
    }
}

YYRValue& YYGML_ds_grid_get(int _index, int _x, int _y)
{
    using namespace Function_Data_Structures;
    if (!g_DebugMode)
    {
        CDS_Grid* pGrid = thegrids.arr[_index];
        return *(YYRValue*)&pGrid->m_pGrid[_x + _y * pGrid->i_w];
    }
    if ((_index < 0) || (_index >= gridnumb) || (thegrids.arr[_index] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        YYRValue* pNull = NULL;
        return *pNull;
    }
    CDS_Grid* pGrid = thegrids.arr[_index];
    if (((unsigned int)_x >= (unsigned int)pGrid->i_w) || ((unsigned int)_y >= (unsigned int)pGrid->i_h))
    {
        dbg_csol.Output("Grid %d, index out of bounds reading [%d,%d] - size is [%d,%d]\n", _index, _x, _y, pGrid->i_w, pGrid->i_h);
        return *(YYRValue*)&pGrid->m_pGrid[0];
    }
    return *(YYRValue*)&pGrid->m_pGrid[_x + _y * pGrid->i_w];
}

void F_DsGridGetSum(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Get_Sum(Result, x1, y1, x2, y2);
}

void F_DsGridGetMax(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Get_Max(Result, x1, y1, x2, y2);
}

void F_DsGridGetMin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Get_Min(Result, x1, y1, x2, y2);
}

void F_DsGridGetMean(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Get_Mean(Result, x1, y1, x2, y2);
}

void F_DsGridGetDiskSum(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Get_Disk_Sum(Result, x, y, r);
}

void F_DsGridGetDiskMin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Get_Disk_Min(Result, x, y, r);
}

void F_DsGridGetDiskMax(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Get_Disk_Max(Result, x, y, r);
}

void F_DsGridGetDiskMean(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Get_Disk_Mean(Result, x, y, r);
}

void F_DsGridValueExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Value_Exists(Result, x1, y1, x2, y2, &arg[5]);
}

void F_DsGridValueX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Value_X(Result, x1, y1, x2, y2, &arg[5]);
}

void F_DsGridValueY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    int x1  = YYGetInt32(arg, 1);
    int y1  = YYGetInt32(arg, 2);
    int x2  = YYGetInt32(arg, 3);
    int y2  = YYGetInt32(arg, 4);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Value_Y(Result, x1, y1, x2, y2, &arg[5]);
}

void F_DsGridValueDiskExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Value_Disk_Exists(Result, x, y, r, &arg[4]);
}

void F_DsGridValueDiskX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Value_Disk_X(Result, x, y, r, &arg[4]);
}

void F_DsGridValueDiskY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int    ind = YYGetInt32(arg, 0);
    double x   = YYGetReal(arg, 1);
    double y   = YYGetReal(arg, 2);
    double r   = YYGetReal(arg, 3);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Value_Disk_Y(Result, x, y, r, &arg[4]);
}

void F_DsGridShuffle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Shuffle();
}

void F_DsGridWrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    String res = NULL;
    thegrids.arr[ind]->WriteToString(res);
    YYCreateString(&Result, res);
    YYFree(res);
}

void F_DsGridRead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    using namespace Function_Data_Structures;
    int ind = YYGetInt32(arg, 0);
    String str = YYGetString(arg, 1);
    bool fLegacy = (argc == 3) && (YYGetInt32(arg, 2) > 0);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->ReadFromString(str, fLegacy);
}

void F_DsGridSort(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    int  ind = YYGetInt32(arg, 0);
    int  col = YYGetInt32(arg, 1);
    bool asc = YYGetBool(arg, 2);
    if ((ind < 0) || (ind >= gridnumb) || (thegrids.arr[ind] == NULL))
    {
        Error_Show_Action(kDsNotExistError, false);
        return;
    }
    thegrids.arr[ind]->Sort(col, asc ? 1 : -1);
}

// ============================================================================
// ds_exists and registration / debug setup
// ============================================================================

void F_DsExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    using namespace Function_Data_Structures;
    DS_AutoMutex lock;
    Result.kind = VALUE_REAL;
    Result.val  = 1.0;
    int ind  = YYGetInt32(arg, 0);
    int type = YYGetInt32(arg, 1);
    bool exists = false;
    switch (type)
    {
    case eDS_TypeMap:
        exists = (ind >= 0) && (ind < mapnumb) && (themaps.arr[ind] != NULL);
        break;
    case eDS_TypeList:
        exists = (ind >= 0) && (ind < listnumb) && (thelists.arr[ind] != NULL);
        break;
    case eDS_TypeStack:
        exists = (ind >= 0) && (ind < stacknumb) && (thestacks.arr[ind] != NULL);
        break;
    case eDS_TypeQueue:
        exists = (ind >= 0) && (ind < queuenumb) && (thequeues.arr[ind] != NULL);
        break;
    case eDS_TypeGrid:
        exists = (ind >= 0) && (ind < gridnumb) && (thegrids.arr[ind] != NULL);
        break;
    case eDS_TypePriority:
        exists = (ind >= 0) && (ind < prionumb) && (theprio.arr[ind] != NULL);
        break;
    default:
        exists = false;
        break;
    }
    if (!exists)
    {
        Result.val = 0.0;
    }
}

void Setup_SetupDataStructureFunctions(bool _debug)
{
    if (_debug)
    {
        Function_Replace("ds_grid_set", F_DsGridSet_debug);
        Function_Replace("ds_grid_get", F_DsGridGet_debug);
    }
    else
    {
        Function_Replace("ds_grid_set", F_DsGridSet_release);
        Function_Replace("ds_grid_get", F_DsGridGet_release);
    }
}

void InitDataStructuresFunctions()
{
    Function_Add("ds_set_precision", F_DsSetPrecision, 1, true);
    Function_Add("ds_exists", F_DsExists, 2, true);
    Function_Add("ds_stack_create", F_DsStackCreate, 0, true);
    Function_Add("ds_stack_destroy", F_DsStackDestroy, 1, true);
    Function_Add("ds_stack_clear", F_DsStackClear, 1, true);
    Function_Add("ds_stack_copy", F_DsStackCopy, 2, true);
    Function_Add("ds_stack_size", F_DsStackSize, 1, true);
    Function_Add("ds_stack_empty", F_DsStackEmpty, 1, true);
    Function_Add("ds_stack_push", F_DsStackPush, -1, true);
    Function_Add("ds_stack_pop", F_DsStackPop, 1, true);
    Function_Add("ds_stack_top", F_DsStackTop, 1, true);
    Function_Add("ds_stack_write", F_DsStackWrite, 1, true);
    Function_Add("ds_stack_read", F_DsStackRead, 2, true);
    Function_Add("ds_queue_create", F_DsQueueCreate, 0, true);
    Function_Add("ds_queue_destroy", F_DsQueueDestroy, 1, true);
    Function_Add("ds_queue_clear", F_DsQueueClear, 1, true);
    Function_Add("ds_queue_copy", F_DsQueueCopy, 2, true);
    Function_Add("ds_queue_size", F_DsQueueSize, 1, true);
    Function_Add("ds_queue_empty", F_DsQueueEmpty, 1, true);
    Function_Add("ds_queue_enqueue", F_DsQueueEnqueue, -1, true);
    Function_Add("ds_queue_dequeue", F_DsQueueDequeue, 1, true);
    Function_Add("ds_queue_head", F_DsQueueHead, 1, true);
    Function_Add("ds_queue_tail", F_DsQueueTail, 1, true);
    Function_Add("ds_queue_write", F_DsQueueWrite, 1, true);
    Function_Add("ds_queue_read", F_DsQueueRead, 2, true);
    Function_Add("ds_list_create", F_DsListCreate, 0, true);
    Function_Add("ds_list_destroy", F_DsListDestroy, 1, true);
    Function_Add("ds_list_clear", F_DsListClear, 1, true);
    Function_Add("ds_list_copy", F_DsListCopy, 2, true);
    Function_Add("ds_list_size", F_DsListSize, 1, true);
    Function_Add("ds_list_empty", F_DsListEmpty, 1, true);
    Function_Add("ds_list_add", F_DsListAdd, -1, true);
    Function_Add("ds_list_insert", F_DsListInsert, 3, true);
    Function_Add("ds_list_replace", F_DsListReplace, 3, true);
    Function_Add("ds_list_delete", F_DsListDelete, 2, true);
    Function_Add("ds_list_find_index", F_DsListFindIndex, 2, true);
    Function_Add("ds_list_find_value", F_DsListFindValue, 2, true);
    Function_Add("ds_list_mark_as_list", F_DsListMarkAsList, 2, true);
    Function_Add("ds_list_mark_as_map", F_DsListMarkAsMap, 2, true);
    Function_Add("ds_list_sort", F_DsListSort, 2, true);
    Function_Add("ds_list_shuffle", F_DsListShuffle, 1, true);
    Function_Add("ds_list_write", F_DsListWrite, 1, true);
    Function_Add("ds_list_read", F_DsListRead, 2, true);
    Function_Add("ds_list_set", F_DsListSet, 3, true);
    Function_Add("ds_list_set_post", F_DsListSetPost, 3, true);
    Function_Add("ds_list_set_pre", F_DsListSetPre, 3, true);
    Function_Add("ds_map_create", F_DsMapCreate, 0, true);
    Function_Add("ds_map_destroy", F_DsMapDestroy, 1, true);
    Function_Add("ds_map_clear", F_DsMapClear, 1, true);
    Function_Add("ds_map_copy", F_DsMapCopy, 2, true);
    Function_Add("ds_map_size", F_DsMapSize, 1, true);
    Function_Add("ds_map_empty", F_DsMapEmpty, 1, true);
    Function_Add("ds_map_add", F_DsMapAdd, 3, true);
    Function_Add("ds_map_set", F_DsMapSet, 3, true);
    Function_Add("ds_map_set_pre", F_DsMapSetPre, 3, true);
    Function_Add("ds_map_set_post", F_DsMapSetPost, 3, true);
    Function_Add("ds_map_add_list", F_DsMapAddList, 3, true);
    Function_Add("ds_map_add_map", F_DsMapAddMap, 3, true);
    Function_Add("ds_map_replace", F_DsMapReplace, 3, true);
    Function_Add("ds_map_replace_list", F_DsMapReplaceList, 3, true);
    Function_Add("ds_map_replace_map", F_DsMapReplaceMap, 3, true);
    Function_Add("ds_map_delete", F_DsMapDelete, 2, true);
    Function_Add("ds_map_exists", F_DsMapExists, 2, true);
    Function_Add("ds_map_find_value", F_DsMapFindValue, 2, true);
    Function_Add("ds_map_find_previous", F_DsMapFindPrevious, 2, true);
    Function_Add("ds_map_find_next", F_DsMapFindNext, 2, true);
    Function_Add("ds_map_find_first", F_DsMapFindFirst, 1, true);
    Function_Add("ds_map_find_last", F_DsMapFindLast, 1, true);
    Function_Add("ds_map_write", F_DsMapWrite, 1, true);
    Function_Add("ds_map_read", F_DsMapRead, 2, true);
    Function_Add("ds_map_secure_save", F_DsMapSecureSave, 2, true);
    Function_Add("ds_map_secure_load", F_DsMapSecureLoad, 1, true);
    Function_Add("ds_map_secure_load_buffer", F_DsMapSecureLoadBuffer, 1, true);
    Function_Add("ds_map_secure_save_buffer", F_DsMapSecureSaveBuffer, 2, true);
    Function_Add("ds_priority_create", F_DsPriorityCreate, 0, true);
    Function_Add("ds_priority_destroy", F_DsPriorityDestroy, 1, true);
    Function_Add("ds_priority_clear", F_DsPriorityClear, 1, true);
    Function_Add("ds_priority_copy", F_DsPriorityCopy, 2, true);
    Function_Add("ds_priority_size", F_DsPrioritySize, 1, true);
    Function_Add("ds_priority_empty", F_DsPriorityEmpty, 1, true);
    Function_Add("ds_priority_add", F_DsPriorityAdd, 3, true);
    Function_Add("ds_priority_change_priority", F_DsPriorityChangePriority, 3, true);
    Function_Add("ds_priority_find_priority", F_DsPriorityFindPriority, 2, true);
    Function_Add("ds_priority_delete_value", F_DsPriorityDeleteValue, 2, true);
    Function_Add("ds_priority_delete_min", F_DsPriorityDeleteMin, 1, true);
    Function_Add("ds_priority_find_min", F_DsPriorityFindMin, 1, true);
    Function_Add("ds_priority_delete_max", F_DsPriorityDeleteMax, 1, true);
    Function_Add("ds_priority_find_max", F_DsPriorityFindMax, 1, true);
    Function_Add("ds_priority_write", F_DsPriorityWrite, 1, true);
    Function_Add("ds_priority_read", F_DsPriorityRead, 2, true);
    Function_Add("ds_grid_create", F_DsGridCreate, 2, true);
    Function_Add("ds_grid_destroy", F_DsGridDestroy, 1, true);
    Function_Add("ds_grid_copy", F_DsGridCopy, 2, true);
    Function_Add("ds_grid_resize", F_DsGridResize, 3, true);
    Function_Add("ds_grid_width", F_DsGridWidth, 1, true);
    Function_Add("ds_grid_height", F_DsGridHeight, 1, true);
    Function_Add("ds_grid_clear", F_DsGridClear, 2, true);
    Function_Add("ds_grid_set", F_DsGridSet_debug, 4, true);
    Function_Add("ds_grid_set_pre", F_DsGridSetPre, 4, true);
    Function_Add("ds_grid_set_post", F_DsGridSetPost, 4, true);
    Function_Add("ds_grid_add", F_DsGridAdd, 4, true);
    Function_Add("ds_grid_multiply", F_DsGridMultiply, 4, true);
    Function_Add("ds_grid_set_region", F_DsGridSetRegion, 6, true);
    Function_Add("ds_grid_add_region", F_DsGridAddRegion, 6, true);
    Function_Add("ds_grid_multiply_region", F_DsGridMultiplyRegion, 6, true);
    Function_Add("ds_grid_set_disk", F_DsGridSetDisk, 5, true);
    Function_Add("ds_grid_add_disk", F_DsGridAddDisk, 5, true);
    Function_Add("ds_grid_multiply_disk", F_DsGridMultiplyDisk, 5, true);
    Function_Add("ds_grid_set_grid_region", F_DsGridSetGridRegion, 8, true);
    Function_Add("ds_grid_add_grid_region", F_DsGridAddGridRegion, 8, true);
    Function_Add("ds_grid_multiply_grid_region", F_DsGridMultiplyGridRegion, 8, true);
    Function_Add("ds_grid_get", F_DsGridGet_debug, 3, true);
    Function_Add("ds_grid_get_sum", F_DsGridGetSum, 5, true);
    Function_Add("ds_grid_get_max", F_DsGridGetMax, 5, true);
    Function_Add("ds_grid_get_min", F_DsGridGetMin, 5, true);
    Function_Add("ds_grid_get_mean", F_DsGridGetMean, 5, true);
    Function_Add("ds_grid_get_disk_sum", F_DsGridGetDiskSum, 4, true);
    Function_Add("ds_grid_get_disk_max", F_DsGridGetDiskMax, 4, true);
    Function_Add("ds_grid_get_disk_min", F_DsGridGetDiskMin, 4, true);
    Function_Add("ds_grid_get_disk_mean", F_DsGridGetDiskMean, 4, true);
    Function_Add("ds_grid_value_exists", F_DsGridValueExists, 6, true);
    Function_Add("ds_grid_value_x", F_DsGridValueX, 6, true);
    Function_Add("ds_grid_value_y", F_DsGridValueY, 6, true);
    Function_Add("ds_grid_value_disk_exists", F_DsGridValueDiskExists, 5, true);
    Function_Add("ds_grid_value_disk_x", F_DsGridValueDiskX, 5, true);
    Function_Add("ds_grid_value_disk_y", F_DsGridValueDiskY, 5, true);
    Function_Add("ds_grid_shuffle", F_DsGridShuffle, 1, true);
    Function_Add("ds_grid_write", F_DsGridWrite, 1, true);
    Function_Add("ds_grid_read", F_DsGridRead, 2, true);
    Function_Add("ds_grid_sort", F_DsGridSort, 3, true);
}

// ============================================================================
// Extern "C" extension DS helper API (dsMap*, dsList*)
// ============================================================================

extern "C"
{

void dsMapClear(int _dsMap)
{
    RValue res;
    RValue arg;
    memset(&res, 0, sizeof(res));
    memset(&arg, 0, sizeof(arg));
    arg.kind = VALUE_REAL;
    arg.val  = (double)_dsMap;
    F_DsMapClear(res, NULL, NULL, 1, &arg);
}

int dsMapCreate()
{
    RValue res;
    memset(&res, 0, sizeof(res));
    F_DsMapCreate(res, NULL, NULL, 0, NULL);
    return (int)res.val;
}

void dsMapAddInt(int _dsMap, char* _key, int _value)
{
    RValue res;
    RValue args[3];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[1].kind = VALUE_UNSET;
    args[2].kind = VALUE_UNSET;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsMap;
    YYSetString(&args[1], _key);
    args[2].kind = VALUE_REAL;
    args[2].val  = (double)_value;
    F_DsMapAdd(res, NULL, NULL, 3, args);
}

void dsMapAddDouble(int _dsMap, char* _key, double _value)
{
    RValue res;
    RValue args[3];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[1].kind = VALUE_UNSET;
    args[2].kind = VALUE_UNSET;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsMap;
    YYSetString(&args[1], _key);
    args[2].kind = VALUE_REAL;
    args[2].val  = _value;
    F_DsMapAdd(res, NULL, NULL, 3, args);
}

void dsMapAddInt64(int _dsMap, char* _key, int64 _value)
{
    RValue res;
    RValue args[3];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[1].kind = VALUE_UNSET;
    args[2].kind = VALUE_UNSET;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsMap;
    YYSetString(&args[1], _key);
    args[2].kind = VALUE_INT64;
    args[2].v64  = _value;
    F_DsMapAdd(res, NULL, NULL, 3, args);
}

void dsMapAddString(int _dsMap, char* _key, char* _value)
{
    RValue res;
    RValue args[3];
    memset(&res, 0, sizeof(res));
    res.kind = VALUE_UNSET;
    memset(args, 0, sizeof(args));
    args[1].kind = VALUE_UNSET;
    args[2].kind = VALUE_UNSET;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsMap;
    YYSetString(&args[1], _key);
    YYSetString(&args[2], _value);
    F_DsMapAdd(res, NULL, NULL, 3, args);
}

void dsMapAddPtr(int _dsMap, char* _key, intptr_t _value)
{
    RValue res;
    RValue args[3];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[1].kind = VALUE_UNSET;
    args[2].kind = VALUE_UNSET;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsMap;
    YYSetString(&args[1], _key);
    args[2].kind = VALUE_PTR;
    args[2].ptr  = (void*)_value;
    F_DsMapAdd(res, NULL, NULL, 3, args);
}

void dsMapAddList(int _dsMap, char* _key, int _listIndex)
{
    RValue res;
    RValue args[3];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[1].kind = VALUE_UNSET;
    args[2].kind = VALUE_UNSET;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsMap;
    YYSetString(&args[1], _key);
    args[2].kind = VALUE_REAL;
    args[2].val  = (double)_listIndex;
    F_DsMapAddList(res, NULL, NULL, 3, args);
}

void dsMapAddRValue(int _dsMap, char* _key, RValue* _pRValue)
{
    RValue res;
    RValue args[3];
    memset(&res, 0, sizeof(res));
    res.kind = VALUE_UNSET;
    memset(args, 0, sizeof(args));
    args[1].kind = VALUE_UNSET;
    args[2].kind = VALUE_UNSET;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsMap;
    YYSetString(&args[1], _key);
    COPY_RValue(&args[2], _pRValue);
    F_DsMapAdd(res, NULL, NULL, 3, args);
    FREE_RValue(&args[2]);
}

int dsListCreate()
{
    RValue res;
    memset(&res, 0, sizeof(res));
    F_DsListCreate(res, NULL, NULL, 0, NULL);
    return (int)res.val;
}

void dsListClear(int _dsList)
{
    RValue res;
    RValue arg;
    memset(&res, 0, sizeof(res));
    memset(&arg, 0, sizeof(arg));
    arg.kind = VALUE_REAL;
    arg.val  = (double)_dsList;
    F_DsListClear(res, NULL, NULL, 1, &arg);
}

void dsListAddInt(int _dsList, int _value)
{
    RValue res;
    RValue args[2];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsList;
    args[1].kind = VALUE_REAL;
    args[1].val  = (double)_value;
    F_DsListAdd(res, NULL, NULL, 2, args);
}

void dsListAddInt64(int _dsList, int64 _value)
{
    RValue res;
    RValue args[2];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsList;
    args[1].kind = VALUE_INT64;
    args[1].v64  = _value;
    F_DsListAdd(res, NULL, NULL, 2, args);
}

void dsListAddDouble(int _dsList, double _value)
{
    RValue res;
    RValue args[2];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsList;
    args[1].kind = VALUE_REAL;
    args[1].val  = _value;
    F_DsListAdd(res, NULL, NULL, 2, args);
}

void dsListAddString(int _dsList, char* _value)
{
    RValue res;
    RValue args[2];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[1].kind = VALUE_UNSET;
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsList;
    YYSetString(&args[1], _value);
    F_DsListAdd(res, NULL, NULL, 2, args);
}

void dsListAddMap(int _dsList, int _mapIndex)
{
    RValue res;
    RValue args[2];
    memset(&res, 0, sizeof(res));
    memset(args, 0, sizeof(args));
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsList;
    args[1].kind = VALUE_REAL;
    args[1].val  = (double)_mapIndex;
    F_DsListAdd(res, NULL, NULL, 2, args);

    if ((_dsList >= 0) && (_dsList < listnumb) && (thelists.arr[_dsList] != NULL))
    {
        args[1].val = (double)(thelists.arr[_dsList]->Size() - 1);
        F_DsListMarkAsMap(res, NULL, NULL, 2, args);
    }
}

} // extern "C"
