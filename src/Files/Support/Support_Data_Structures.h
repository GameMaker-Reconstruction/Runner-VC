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

// Nested DS ownership flags stored in high bits of RValue::kind
const uint32 kDS_MapFlag  = 0x80000000u;
const uint32 kDS_ListFlag = 0x40000000u;

// ============================================================================
// CDS_Stack (Files/Support/Support_Data_Structures.h:87, sizeof == 16)
// ============================================================================

class CDS_Stack
{
public:
    // vptr$CDS_Stack
    int                  i_numb;
    DynamicArrayOfRValue i_val;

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

// ============================================================================
// CDS_Queue (Files/Support/Support_Data_Structures.h:161, sizeof == 20)
// ============================================================================

class CDS_Queue
{
public:
    // vptr$CDS_Queue
    int                  i_first;
    int                  i_last;
    DynamicArrayOfRValue i_val;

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

// ============================================================================
// CDS_List (Files/Support/Support_Data_Structures.h:246, sizeof == 16)
// ============================================================================

class CDS_List
{
public:
    // vptr$CDS_List
    int                  i_numb;
    DynamicArrayOfRValue i_val;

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

// ============================================================================
// MapStore (Files/Support/Support_Data_Structures.h:351, sizeof == 32)
// ============================================================================

class MapStore
{
public:
    RValue key;
    RValue value;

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

// ============================================================================
// CDS_Map (Files/Support/Support_Data_Structures.h:436, sizeof == 4)
// ============================================================================

class CDS_Map
{
public:
    Hash<MapStore>* m_pHashTable;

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

// ============================================================================
// CDS_Priority (Files/Support/Support_Data_Structures.h:484, sizeof == 24)
// ============================================================================

class CDS_Priority
{
public:
    // vptr$CDS_Priority
    int                  i_numb;
    DynamicArrayOfRValue i_val;
    DynamicArrayOfRValue i_priority;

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

// ============================================================================
// CDS_Grid (Files/Support/Support_Data_Structures.h:605, sizeof == 12)
// ============================================================================

class CDS_Grid
{
public:
    RValue* m_pGrid;
    int     i_w;
    int     i_h;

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

// ============================================================================
// Dynamic arrays & mutex guard (Files/Support/Support_Data_Structures.h:690-712)
// ============================================================================

struct DynamicArrayOfCDS_Map
{
    int       length;
    CDS_Map** arr;
};

struct DS_AutoMutex
{
    DS_AutoMutex();
    ~DS_AutoMutex();
};

struct DynamicArrayOfCDS_List
{
    int        length;
    CDS_List** arr;
};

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
