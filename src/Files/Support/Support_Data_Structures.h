#ifndef __SUPPORT_DATA_STRUCTURES_H__
#define __SUPPORT_DATA_STRUCTURES_H__

// ============================================================================
// Files/Support/Support_Data_Structures.h
// Core GML runtime data structures: CDS_Stack, CDS_Queue, CDS_List, MapStore,
// CDS_Map, CDS_Priority, CDS_Grid, DS_AutoMutex, and C/GML DS helper API.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Files/LLVM/YYGML.h"

class CStream;
class CGCGeneration;

// ============================================================================
// Grid operation modes & data structure type enumeration
// (Files/Support/Support_Data_Structures.h:41, 535-537)
// ============================================================================

const int CDS_GRID_SET  = 1;
const int CDS_GRID_ADD  = 2;
const int CDS_GRID_MULT = 3;

enum eDS_Type
{
    eDS_TypeMap      = 1,
    eDS_TypeList     = 2,
    eDS_TypeStack    = 3,
    eDS_TypeQueue    = 4,
    eDS_TypeGrid     = 5,
    eDS_TypePriority = 6,
};

YY_LAYOUT_ASSERT(sizeof(eDS_Type) == 4, "eDS_Type size mismatch");

// Nested DS ownership flags stored in high bits of RValue::kind
const uint32 kDS_MapFlag  = 0x80000000u;
const uint32 kDS_ListFlag = 0x40000000u;

// ============================================================================
// CDS_Stack (Files/Support/Support_Data_Structures.h:87, sizeof == 16)
// ============================================================================

class CDS_Stack
{
public:
    /* +0x0000 */ // vptr$CDS_Stack
    /* +0x0004 */ int                  i_numb;
    /* +0x0008 */ DynamicArrayOfRValue i_val;

    CDS_Stack();
    void    Assign(CDS_Stack* data);
    void    WriteToString(String& Result);
    bool    ReadFromString(String str, bool _fLegacy = false);
    void    Clear();
    void    Push(RValue* val);
    RValue* Pop();
    RValue* Top();
    bool    Empty();
    virtual ~CDS_Stack();
    int     Size();

    void    Mark4GC(uint32* _pM, int _num);
    void    Add4GC(CGCGeneration* _pGen);
    void    MarkOnlyChildren4GC(uint32* _pM, int _num);
};

YY_LAYOUT_ASSERT(sizeof(CDS_Stack) == 16,                     "CDS_Stack size mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Stack, i_numb) == 0x04,         "CDS_Stack::i_numb offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Stack, i_val) == 0x08,          "CDS_Stack::i_val offset mismatch");

// ============================================================================
// CDS_Queue (Files/Support/Support_Data_Structures.h:161, sizeof == 20)
// ============================================================================

class CDS_Queue
{
public:
    /* +0x0000 */ // vptr$CDS_Queue
    /* +0x0004 */ int                  i_first;
    /* +0x0008 */ int                  i_last;
    /* +0x000c */ DynamicArrayOfRValue i_val;

    int     GetSize();
    CDS_Queue();
    void    Assign(CDS_Queue* data);
    void    WriteToString(String& Result);
    bool    ReadFromString(String str, bool _fLegacy = false);
    void    Clear();
    void    Enqueue(RValue* val);
    RValue* Dequeue();
    RValue* Head();
    RValue* Tail();
    bool    Empty();
    virtual ~CDS_Queue();
    int     Size();

    void    Mark4GC(uint32* _pM, int _num);
    void    Add4GC(CGCGeneration* _pGen);
    void    MarkOnlyChildren4GC(uint32* _pM, int _num);
};

YY_LAYOUT_ASSERT(sizeof(CDS_Queue) == 20,                     "CDS_Queue size mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Queue, i_first) == 0x04,        "CDS_Queue::i_first offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Queue, i_last) == 0x08,         "CDS_Queue::i_last offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Queue, i_val) == 0x0c,          "CDS_Queue::i_val offset mismatch");

// ============================================================================
// CDS_List (Files/Support/Support_Data_Structures.h:246, sizeof == 16)
// ============================================================================

class CDS_List
{
public:
    /* +0x0000 */ // vptr$CDS_List
    /* +0x0004 */ int                  i_numb;
    /* +0x0008 */ DynamicArrayOfRValue i_val;

    CDS_List();
    void    Assign(CDS_List* data);
    void    WriteToString(String& Result);
    bool    ReadFromString(String str, bool _fLegacy = false);
    void    Clear();
    void    Add(RValue* val);
    RValue* Set(int ind, RValue* val, RValue* _pOrig = NULL);
    void    Insert(int ind, RValue* val);
    void    Replace(int ind, RValue* val);
    void    Delete(int ind);
    bool    Empty();
    int     Find(RValue* val);
    RValue* GetValue(int ind);
    void    Sort(bool ascend);
    void    Shuffle();
    virtual ~CDS_List();
    int     Size();

    void    Mark4GC(uint32* _pM, int _num);
    void    Add4GC(CGCGeneration* _pGen);
    void    MarkOnlyChildren4GC(uint32* _pM, int _num);
};

YY_LAYOUT_ASSERT(sizeof(CDS_List) == 16,                      "CDS_List size mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_List, i_numb) == 0x04,          "CDS_List::i_numb offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_List, i_val) == 0x08,           "CDS_List::i_val offset mismatch");

// ============================================================================
// MapStore (Files/Support/Support_Data_Structures.h:351, sizeof == 32)
// ============================================================================

class MapStore
{
public:
    /* +0x0000 */ RValue key;
    /* +0x0010 */ RValue value;

    MapStore()
    {
        key.v64     = 0;
        key.flags   = 0;
        key.kind    = VALUE_REAL;
        value.v64   = 0;
        value.flags = 0;
        value.kind  = VALUE_REAL;
    }

    ~MapStore()
    {
        FREE_RValue(&key);
        FREE_RValue(&value);
    }

    void SetKey(RValue* _key)
    {
        FREE_RValue(&key);
        COPY_RValue__Post(&key, _key);
    }

    void SetValue(RValue* _value)
    {
        FREE_RValue(&value);
        COPY_RValue__Post(&value, _value);
    }

    void GetValue(RValue* _value)
    {
        COPY_RValue(_value, &value);
    }

    void GetKey(RValue* _key)
    {
        COPY_RValue(_key, &key);
    }
};

YY_LAYOUT_ASSERT(sizeof(MapStore) == 32,                      "MapStore size mismatch");
YY_LAYOUT_ASSERT(offsetof(MapStore, key) == 0x00,             "MapStore::key offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MapStore, value) == 0x10,           "MapStore::value offset mismatch");

// ============================================================================
// CDS_Map (Files/Support/Support_Data_Structures.h:436, sizeof == 4)
// ============================================================================

class CDS_Map
{
public:
    /* +0x0000 */ Hash<MapStore>* m_pHashTable;

    CDS_Map();
    CDS_Map(int _mapsize);
    ~CDS_Map();

    MapStore* Find(RValue* _key);
    void      Assign(CDS_Map* _pMap);
    void      WriteToString(String& Result);
    bool      ReadFromString(String str, bool _fLegacy = false);
    void      Clear();
    void      Set(RValue* key, RValue* val, RValue* _pOrig = NULL);
    bool      Add(RValue* key, RValue* val);
    bool      Add(const char* _key, double _realvalue, const char* _stringvalue);
    bool      Replace(RValue* _key, RValue* _val);
    void      Delete(RValue* _key);
    bool      Empty();
    bool      Exists(RValue* key);

    MapStore* FindPrevious(RValue* _key);
    MapStore* FindNext(RValue* _key);
    MapStore* FindFirst();
    MapStore* FindLast();
    int       Size();

    void      Mark4GC(uint32* _pM, int _num);
    void      Add4GC(CGCGeneration* _pGen);
    void      MarkOnlyChildren4GC(uint32* _pM, int _num);
};

YY_LAYOUT_ASSERT(sizeof(CDS_Map) == 4,                        "CDS_Map size mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Map, m_pHashTable) == 0x00,     "CDS_Map::m_pHashTable offset mismatch");

// ============================================================================
// CDS_Priority (Files/Support/Support_Data_Structures.h:484, sizeof == 24)
// ============================================================================

class CDS_Priority
{
public:
    /* +0x0000 */ // vptr$CDS_Priority
    /* +0x0004 */ int                  i_numb;
    /* +0x0008 */ DynamicArrayOfRValue i_val;
    /* +0x0010 */ DynamicArrayOfRValue i_priority;

    CDS_Priority();
    void    Assign(CDS_Priority* data);
    void    WriteToString(String& Result);
    bool    ReadFromString(String str, bool _fLegacy = false);
    void    Clear();
    void    Add(RValue* val, RValue* priority);
    void    Change(RValue* val, RValue* priority);
    RValue* Find(RValue* val);
    void    Delete(RValue* val);
    void    DeleteMin(RValue* Result);
    RValue* FindMin();
    void    DeleteMax(RValue* Result);
    RValue* FindMax();
    bool    Empty();
    virtual ~CDS_Priority();
    int     Size();

    void    Mark4GC(uint32* _pM, int _num);
    void    Add4GC(CGCGeneration* _pGen);
    void    MarkOnlyChildren4GC(uint32* _pM, int _num);
};

YY_LAYOUT_ASSERT(sizeof(CDS_Priority) == 24,                  "CDS_Priority size mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Priority, i_numb) == 0x04,      "CDS_Priority::i_numb offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Priority, i_val) == 0x08,       "CDS_Priority::i_val offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Priority, i_priority) == 0x10,  "CDS_Priority::i_priority offset mismatch");

// ============================================================================
// CDS_Grid (Files/Support/Support_Data_Structures.h:605, sizeof == 12)
// ============================================================================

class CDS_Grid
{
public:
    /* +0x0000 */ RValue* m_pGrid;
    /* +0x0004 */ int     i_w;
    /* +0x0008 */ int     i_h;

    RValue* Get(int _x, int _y)
    {
        return &m_pGrid[_x + (_y * i_w)];
    }

    void Set(int _x, int _y, RValue* _pValue)
    {
        FREE_RValue(&m_pGrid[_x + (_y * i_w)]);
        COPY_RValue(&m_pGrid[_x + (_y * i_w)], _pValue);
    }

    CDS_Grid(int w, int h);
    ~CDS_Grid();

    void SetSize(int _w, int _h);
    void Assign(CDS_Grid* _pGrid);
    void WriteToString(String& Result);
    bool ReadFromString(String str, bool _fLegacy = false);
    void Resize(int w, int h);
    void Clear(RValue* val);
    void Cell_Operation(int _id, int op, int x, int y, RValue* val);
    void Region_Operation(int op, int x1, int y1, int x2, int y2, RValue* val);
    void Disk_Operation(int op, double x, double y, double r, RValue* val);
    void Grid_Operation(int op, CDS_Grid* _pSrc, int x1, int y1, int x2, int y2, int xpos, int ypos);

    void Get_Sum(RValue& Result, int x1, int y1, int x2, int y2);
    void Get_Max(RValue& Result, int x1, int y1, int x2, int y2);
    void Get_Min(RValue& Result, int x1, int y1, int x2, int y2);
    void Get_Mean(RValue& Result, int x1, int y1, int x2, int y2);
    void Get_Disk_Sum(RValue& Result, double x, double y, double r);
    void Get_Disk_Max(RValue& Result, double x, double y, double r);
    void Get_Disk_Min(RValue& Result, double x, double y, double r);
    void Get_Disk_Mean(RValue& Result, double x, double y, double r);
    void Value_Exists(RValue& Result, int x1, int y1, int x2, int y2, RValue* val);
    void Value_X(RValue& Result, int x1, int y1, int x2, int y2, RValue* val);
    void Value_Y(RValue& Result, int x1, int y1, int x2, int y2, RValue* val);
    void Value_Disk_Exists(RValue& Result, double x, double y, double r, RValue* val);
    void Value_Disk_X(RValue& Result, double x, double y, double r, RValue* val);
    void Value_Disk_Y(RValue& Result, double x, double y, double r, RValue* val);
    void Shuffle();
    void Sort(int _column, int _ascending);
    int  Width()  { return i_w; }
    int  Height() { return i_h; }

    void Mark4GC(uint32* _pM, int _num);
    void Add4GC(CGCGeneration* _pGen);
    void MarkOnlyChildren4GC(uint32* _pM, int _num);
};

YY_LAYOUT_ASSERT(sizeof(CDS_Grid) == 12,                      "CDS_Grid size mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Grid, m_pGrid) == 0x00,         "CDS_Grid::m_pGrid offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Grid, i_w) == 0x04,             "CDS_Grid::i_w offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CDS_Grid, i_h) == 0x08,             "CDS_Grid::i_h offset mismatch");

// ============================================================================
// Dynamic arrays & mutex guard (Files/Support/Support_Data_Structures.h:690-712)
// ============================================================================

struct DynamicArrayOfCDS_Map
{
    /* +0x0000 */ int       length;
    /* +0x0004 */ CDS_Map** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCDS_Map) == 8,          "DynamicArrayOfCDS_Map size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCDS_Map, length) == 0, "DynamicArrayOfCDS_Map::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCDS_Map, arr) == 4,   "DynamicArrayOfCDS_Map::arr offset mismatch");

struct DS_AutoMutex
{
    DS_AutoMutex();
    ~DS_AutoMutex();
};

YY_LAYOUT_ASSERT(sizeof(DS_AutoMutex) == 1,                   "DS_AutoMutex size mismatch");

struct DynamicArrayOfCDS_List
{
    /* +0x0000 */ int        length;
    /* +0x0004 */ CDS_List** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCDS_List) == 8,          "DynamicArrayOfCDS_List size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCDS_List, length) == 0, "DynamicArrayOfCDS_List::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCDS_List, arr) == 4,   "DynamicArrayOfCDS_List::arr offset mismatch");

// ============================================================================
// Globals & functions owned by Support_Data_Structures.cpp
// ============================================================================

extern double    theprec;
extern char      g_HexText[17];
extern int       g_ascending;
extern int       g_sortColumn;
extern CDS_Grid* g_pCurrGrid;

void     DS_SetPrecision(double prec);
int      YYCompareVal(const RValue& val1, const RValue& val2, double _prec);
void     DoOperation(int op, RValue* val1, RValue* val2);
void     WriteValue(CStream& str, RValue& val);
void     ReadValue(RValue& Result, CStream& str, int Version);
int      FUNC_GridSort(const void* _p0, const void* _p1);

int      CreateDsMap(int _num, ...);
CDS_Map* GetDsMap(int _num);
bool     AddToDsMap(int _num, char* _pKey, double _val);
bool     AddToDsMap(int _num, char* _pKey, char* _pS);
void     DestroyDsMap(int _map);
void     DestroyDsList(int _index);
int      DsQueueCreate();
void     DsQueueEnqueue(int _dsqueue, int _num, ...);
void     DsQueueEnqueuePtr(int _dsqueue, int _num, ...);
void     DsQueueDequeue(int _dsqueue, RValue& Result);
int      DsQueueSize(int _dsqueue);
void     DsQueueClear(int _dsqueue);
void     FreeAllDataStructures();

// ============================================================================
// Global DS tables & accessors owned by Function_Data_Structures.cpp / runtime
// ============================================================================

extern DynamicArrayOfCDS_Map  themaps;
extern int                    mapnumb;
extern DynamicArrayOfCDS_List thelists;
extern int                    listnumb;
extern int                    g_HTTP_AsyncLoad;

extern int            FindFreeDsMapIndex();
extern int            FindFreeDsListIndex();
extern CDS_List**     GetTheLists(int& _count);
extern CDS_Map**      GetTheMaps(int& _count);
extern CDS_Stack**    GetTheStacks(int& _count);
extern CDS_Queue**    GetTheQueues(int& _count);
extern CDS_Grid**     GetTheGrids(int& _count);
extern CDS_Priority** GetThePriorityQueues(int& _count);
extern int            GetNumLists();
extern int            GetNumMaps();
extern int            GetNumStacks();
extern int            GetNumQueues();
extern int            GetNumGrids();
extern int            GetNumPriorityQueues();

#endif // __SUPPORT_DATA_STRUCTURES_H__
