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
    /* +0x0000 */ float x;
    /* +0x0004 */ float y;
    /* +0x0008 */ float speed;
    /* +0x000c */ float l;
};

YY_LAYOUT_ASSERT(sizeof(RIntPoint) == 16, "RIntPoint size mismatch");
YY_LAYOUT_ASSERT(offsetof(RIntPoint, x) == 0x00, "RIntPoint::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RIntPoint, y) == 0x04, "RIntPoint::y offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RIntPoint, speed) == 0x08, "RIntPoint::speed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RIntPoint, l) == 0x0c, "RIntPoint::l offset mismatch");

// ----------------------------------------------------------------------------
// DynamicArrayOfRIntPoint (Files/Path/Path_Class.h:59, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfRIntPoint
{
    /* +0x0000 */ int        length;
    /* +0x0004 */ RIntPoint* arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfRIntPoint) == 8, "DynamicArrayOfRIntPoint size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRIntPoint, length) == 0x00, "DynamicArrayOfRIntPoint::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRIntPoint, arr) == 0x04, "DynamicArrayOfRIntPoint::arr offset mismatch");

// ----------------------------------------------------------------------------
// RWayPoint (Files/Path/Path_Class.h:71, sizeof == 12)
// Control point defined on a path.
// ----------------------------------------------------------------------------
struct RWayPoint
{
    /* +0x0000 */ float x;
    /* +0x0004 */ float y;
    /* +0x0008 */ float speed;
};

YY_LAYOUT_ASSERT(sizeof(RWayPoint) == 12, "RWayPoint size mismatch");
YY_LAYOUT_ASSERT(offsetof(RWayPoint, x) == 0x00, "RWayPoint::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RWayPoint, y) == 0x04, "RWayPoint::y offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RWayPoint, speed) == 0x08, "RWayPoint::speed offset mismatch");

// ----------------------------------------------------------------------------
// DynamicArrayOfRWayPoint (Files/Path/Path_Class.h:83, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfRWayPoint
{
    /* +0x0000 */ int        length;
    /* +0x0004 */ RWayPoint* arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfRWayPoint) == 8, "DynamicArrayOfRWayPoint size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRWayPoint, length) == 0x00, "DynamicArrayOfRWayPoint::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRWayPoint, arr) == 0x04, "DynamicArrayOfRWayPoint::arr offset mismatch");

// ----------------------------------------------------------------------------
// CPath (Files/Path/Path_Class.h:95, sizeof == 44)
// ----------------------------------------------------------------------------
class CPath
{
    friend struct CPath_LayoutCheck;

private:
    /* +0x0000 */ DynamicArrayOfRWayPoint i_points;
    /* +0x0008 */ DynamicArrayOfRIntPoint i_intpoints;
    /* +0x0010 */ int                     i_count;
    /* +0x0014 */ int                     i_kind;
    /* +0x0018 */ bool                    i_closed;
    /* +0x001c */ int                     i_precision;
    /* +0x0020 */ int                     i_intcount;
    /* +0x0024 */ float                   i_length;
    /* +0x0028 */ float                   i_time;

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

YY_LAYOUT_ASSERT(sizeof(CPath) == 44, "CPath size mismatch");

struct CPath_LayoutCheck
{
    YY_LAYOUT_ASSERT(offsetof(CPath, i_points) == 0x00, "CPath::i_points offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CPath, i_intpoints) == 0x08, "CPath::i_intpoints offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CPath, i_count) == 0x10, "CPath::i_count offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CPath, i_kind) == 0x14, "CPath::i_kind offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CPath, i_closed) == 0x18, "CPath::i_closed offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CPath, i_precision) == 0x1c, "CPath::i_precision offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CPath, i_intcount) == 0x20, "CPath::i_intcount offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CPath, i_length) == 0x24, "CPath::i_length offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CPath, i_time) == 0x28, "CPath::i_time offset mismatch");
};

// ----------------------------------------------------------------------------
// DynamicArrayOfCPath (Files/Path/Path_Class.h:190, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfCPath
{
    /* +0x0000 */ int     length;
    /* +0x0004 */ CPath** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCPath) == 8, "DynamicArrayOfCPath size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCPath, length) == 0x00, "DynamicArrayOfCPath::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCPath, arr) == 0x04, "DynamicArrayOfCPath::arr offset mismatch");

// Registry accessor (defined in Path_Main.cpp; declared here so peer callers
// including only Path_Class.h such as Instance_Class.cpp resolve it cleanly).
extern CPath* Path_Data(int index);

#endif // __PATH_CLASS_H__
