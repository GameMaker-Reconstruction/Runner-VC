#ifndef __PATH_CLASS_H__
#define __PATH_CLASS_H__

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Path resource definition and waypoint/interpolated-point structures
// ============================================================================

class CStream;
struct YYPath;

// Path interpolation kind constants (Files/Path/Path_Class.h:37)
const int P_STRAIGHT = 0;
const int P_SMOOTH   = 1;

// ----------------------------------------------------------------------------
// RIntPoint (Files/Path/Path_Class.h:46, sizeof == 16)
// Precomputed internal path sample point with cumulative arc length.
// ----------------------------------------------------------------------------
struct RIntPoint
{
    float x;
    float y;
    float speed;
    float l;
};

// ----------------------------------------------------------------------------
// DynamicArrayOfRIntPoint (Files/Path/Path_Class.h:59, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfRIntPoint
{
    int        length;
    RIntPoint* arr;
};

// ----------------------------------------------------------------------------
// RWayPoint (Files/Path/Path_Class.h:71, sizeof == 12)
// Control point defined on a path.
// ----------------------------------------------------------------------------
struct RWayPoint
{
    float x;
    float y;
    float speed;
};

// ----------------------------------------------------------------------------
// DynamicArrayOfRWayPoint (Files/Path/Path_Class.h:83, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfRWayPoint
{
    int        length;
    RWayPoint* arr;
};

// ----------------------------------------------------------------------------
// CPath (Files/Path/Path_Class.h:95, sizeof == 44)
// ----------------------------------------------------------------------------
class CPath
{
    friend struct CPath_LayoutCheck;

private:
    DynamicArrayOfRWayPoint i_points;
    DynamicArrayOfRIntPoint i_intpoints;
    int                     i_count;
    int                     i_kind;
    bool                    i_closed;
    int                     i_precision;
    int                     i_intcount;
    float                   i_length;
    float                   i_time;

    void AddInternalPoint(float xx, float yy, float ss);
    void ComputeLength();
    void ComputeLinear();
    void HandlePiece(int depth, float x1, float y1, float s1, float x2, float y2, float s2, float x3, float y3, float s3);
    void ComputeCurved();
    void ComputeInternal();

public:
    CPath();
    ~CPath();
    void Free();

    void       Clear();
    void       Assign(CPath* path);
    bool       LoadFromStream(CStream* str);
    bool       LoadFromChunk(YYPath* _pPath, uint8* _pBase);
    int        AddPoint(float xx, float yy, float ss);
    void       InsertPoint(int ind, float xx, float yy, float ss);
    void       ChangePoint(int ind, float xx, float yy, float ss);
    void       DeletePoint(int ind);
    void       GetPosition(float ind, float& x, float& y, float& sp);
    float      XPosition(float ind);
    float      YPosition(float ind);
    float      Speed(float ind);
    void       Center(float& xx, float& yy);
    void       Reverse();
    void       Mirror();
    void       Flip();
    void       Rotate(float _angle);
    void       Scale(float xscale, float yscale);
    void       Shift(float xtr, float ytr);
    void       Append(CPath* path);
    void       Draw(float xoff, float yoff, bool absol);

    float      GetPathLength();
    float      GetPathTime();
    int        GetCount();
    RWayPoint* GetPoint(int index);
    int        GetKind();
    void       SetKind(int val);
    bool       GetClosed();
    void       SetClosed(bool val);
    int        GetPrecision();
    void       SetPrecision(int val);
};

struct CPath_LayoutCheck
{
};

// ----------------------------------------------------------------------------
// DynamicArrayOfCPath (Files/Path/Path_Class.h:190, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfCPath
{
    int     length;
    CPath** arr;
};

// Registry accessor (defined in Path_Main.cpp; declared here so peer callers
// including only Path_Class.h such as Instance_Class.cpp resolve it cleanly).
extern CPath* Path_Data(int index);

#endif // __PATH_CLASS_H__
