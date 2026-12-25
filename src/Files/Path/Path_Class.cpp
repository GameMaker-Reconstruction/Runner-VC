// ============================================================================
// Files/Path/Path_Class.cpp
// ============================================================================

#include <math.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Path/Path_Class.h"


#include "Files/Runner/YYFile.h"


#include "Files/Support/Support_Stream.h"


#include "Files/Graphics_API/Graphics.h"


#include "Files/Graphics/Graphics_Texture.h"


extern float  GR_Depth;
extern uint32 Draw_Color;

// Default fallback waypoint returned for out-of-range GetPoint() queries (0x00837d84)
RWayPoint g_wayPoint = { 0.0f, 0.0f, 1.0f };

// ============================================================================
// CPath private helpers
// ============================================================================

void CPath::AddInternalPoint(float xx, float yy, float ss)
{
    int idx = i_intcount;
    i_intcount = idx + 1;
    if (idx >= i_intpoints.length)
    {
        MemoryManager::SetLength((void**)&i_intpoints.arr, sizeof(RIntPoint) * (idx + 11), __FILE__, __LINE__);
        i_intpoints.length = i_intcount + 10;
    }

    RIntPoint& pt = i_intpoints.arr[i_intcount - 1];
    pt.x     = xx;
    pt.y     = yy;
    pt.speed = ss;
}

void CPath::ComputeLength()
{
    i_length = 0.0f;
    i_time   = 0.0f;
    if (i_intcount <= 0)
    {
        return;
    }

    i_intpoints.arr[0].l = 0.0f;
    for (int i = 1; i < i_intcount; ++i)
    {
        float dx   = i_intpoints.arr[i].x - i_intpoints.arr[i - 1].x;
        float dy   = i_intpoints.arr[i].y - i_intpoints.arr[i - 1].y;
        float dist = sqrtf(dx * dx + dy * dy);
        i_length += dist;
        i_intpoints.arr[i].l = i_length;

        float avgSpeed = (i_intpoints.arr[i].speed + i_intpoints.arr[i - 1].speed) * 0.5f;
        i_time += dist / (avgSpeed / 100.0f);
    }
}

void CPath::ComputeLinear()
{
    i_intcount = 0;
    if (i_count <= 0)
    {
        return;
    }

    for (int i = 0; i < i_count; ++i)
    {
        AddInternalPoint(i_points.arr[i].x, i_points.arr[i].y, i_points.arr[i].speed);
    }

    if (i_closed)
    {
        AddInternalPoint(i_points.arr[0].x, i_points.arr[0].y, i_points.arr[0].speed);
    }
}

void CPath::HandlePiece(
    int depth,
    float x1, float y1, float s1,
    float x2, float y2, float s2,
    float x3, float y3, float s3)
{
    if (depth == 0)
    {
        return;
    }

    float mx = (x1 + x2 + x2 + x3) * 0.25f;
    float my = (y1 + y2 + y2 + y3) * 0.25f;
    float ms = (s1 + s2 + s2 + s3) * 0.25f;

    if ((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1) > 16.0f)
    {
        HandlePiece(
            depth - 1,
            x1, y1, s1,
            (x1 + x2) * 0.5f, (y1 + y2) * 0.5f, (s1 + s2) * 0.5f,
            mx, my, ms);
    }

    AddInternalPoint(mx, my, ms);

    if ((x2 - x3) * (x2 - x3) + (y2 - y3) * (y2 - y3) > 16.0f)
    {
        HandlePiece(
            depth - 1,
            mx, my, ms,
            (x2 + x3) * 0.5f, (y2 + y3) * 0.5f, (s2 + s3) * 0.5f,
            x3, y3, s3);
    }
}

void CPath::ComputeCurved()
{
    i_intcount = 0;
    if (i_count <= 0)
    {
        return;
    }

    if (!i_closed)
    {
        AddInternalPoint(i_points.arr[0].x, i_points.arr[0].y, i_points.arr[0].speed);
    }

    int lastPiece = i_count + (i_closed ? 2 : 0) - 3;
    for (int i = 0; i <= lastPiece; ++i)
    {
        const RWayPoint& p0 = i_points.arr[i % i_count];
        const RWayPoint& p1 = i_points.arr[(i + 1) % i_count];
        const RWayPoint& p2 = i_points.arr[(i + 2) % i_count];

        HandlePiece(
            i_precision,
            (p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f, (p0.speed + p1.speed) * 0.5f,
            p1.x, p1.y, p1.speed,
            (p2.x + p1.x) * 0.5f, (p2.y + p1.y) * 0.5f, (p2.speed + p1.speed) * 0.5f);
    }

    if (i_closed)
    {
        AddInternalPoint(i_intpoints.arr[0].x, i_intpoints.arr[0].y, i_intpoints.arr[0].speed);
    }
    else
    {
        const RWayPoint& last = i_points.arr[i_count - 1];
        AddInternalPoint(last.x, last.y, last.speed);
    }
}

void CPath::ComputeInternal()
{
    if (i_kind == P_SMOOTH)
    {
        ComputeCurved();
    }
    else
    {
        ComputeLinear();
    }
    ComputeLength();
}

// ============================================================================
// CPath public lifecycle and editing API
// ============================================================================

CPath::CPath()
{
    i_intcount         = 0;
    i_points.arr       = NULL;
    i_points.length    = 0;
    i_intpoints.arr    = NULL;
    i_intpoints.length = 0;
    i_kind             = P_STRAIGHT;
    i_count            = 0;
    i_closed           = true;
    i_precision        = 4;
}

CPath::~CPath()
{
    Clear();
}

void CPath::Free()
{
    delete this;
}

void CPath::Clear()
{
    if (i_points.arr != NULL)
    {
        MemoryManager::Free(i_points.arr);
    }
    if (i_intpoints.arr != NULL)
    {
        MemoryManager::Free(i_intpoints.arr);
    }
    i_intcount         = 0;
    i_points.arr       = NULL;
    i_points.length    = 0;
    i_intpoints.arr    = NULL;
    i_intpoints.length = 0;
    i_count            = 0;
    ComputeInternal();
}

void CPath::Assign(CPath* path)
{
    i_kind      = path->i_kind;
    i_closed    = path->i_closed;
    i_precision = path->i_precision;

    if (i_points.arr != NULL)
    {
        MemoryManager::Free(i_points.arr);
        i_points.arr    = NULL;
        i_points.length = 0;
    }

    MemoryManager::SetLength((void**)&i_points.arr, sizeof(RWayPoint) * path->i_count, __FILE__, __LINE__);
    i_points.length = path->i_count;
    i_count         = path->i_count;

    for (int i = 0; i < i_count; ++i)
    {
        i_points.arr[i] = path->i_points.arr[i];
    }

    ComputeInternal();
}

bool CPath::LoadFromStream(CStream* str)
{
    if (str->ReadInteger() != 530)
    {
        return false;
    }

    i_kind      = str->ReadInteger();
    i_closed    = str->ReadBoolean();
    i_precision = str->ReadInteger();
    i_count     = str->ReadInteger();

    MemoryManager::SetLength((void**)&i_points.arr, sizeof(RWayPoint) * i_count, __FILE__, __LINE__);
    i_points.length = i_count;

    for (int i = 0; i < i_count; ++i)
    {
        i_points.arr[i].x     = (float)str->ReadReal();
        i_points.arr[i].y     = (float)str->ReadReal();
        i_points.arr[i].speed = (float)str->ReadReal();
    }

    ComputeInternal();
    return true;
}

bool CPath::LoadFromChunk(YYPath* _pPath, uint8* _pBase)
{
    (void)_pBase;

    i_kind      = _pPath->kind;
    i_closed    = (_pPath->closed != 0);
    i_precision = _pPath->precision;
    i_count     = _pPath->count;

    MemoryManager::SetLength((void**)&i_points.arr, sizeof(RWayPoint) * i_count, __FILE__, __LINE__);
    i_points.length = i_count;

    YYPathPoint* pPoints = (YYPathPoint*)(_pPath + 1);
    for (int i = 0; i < i_count; ++i)
    {
        i_points.arr[i].x     = pPoints[i].x;
        i_points.arr[i].y     = pPoints[i].y;
        i_points.arr[i].speed = pPoints[i].speed;
    }

    ComputeInternal();
    return true;
}

int CPath::AddPoint(float xx, float yy, float ss)
{
    InsertPoint(i_count, xx, yy, ss);
    return i_count - 1;
}

void CPath::InsertPoint(int ind, float xx, float yy, float ss)
{
    if (ind < 0 || ind > i_count)
    {
        return;
    }

    int oldCount = i_count;
    i_count = oldCount + 1;
    if (oldCount >= i_points.length)
    {
        MemoryManager::SetLength((void**)&i_points.arr, sizeof(RWayPoint) * (oldCount + 6), __FILE__, __LINE__);
        i_points.length = i_count + 5;
    }

    for (int i = i_count - 1; i > ind; --i)
    {
        i_points.arr[i] = i_points.arr[i - 1];
    }

    i_points.arr[ind].x     = xx;
    i_points.arr[ind].y     = yy;
    i_points.arr[ind].speed = ss;

    ComputeInternal();
}

void CPath::ChangePoint(int ind, float xx, float yy, float ss)
{
    if (ind < 0 || ind >= i_count)
    {
        return;
    }

    i_points.arr[ind].x     = xx;
    i_points.arr[ind].y     = yy;
    i_points.arr[ind].speed = ss;

    ComputeInternal();
}

void CPath::DeletePoint(int ind)
{
    if (ind < 0 || ind >= i_count)
    {
        return;
    }

    for (int i = ind; i < i_count - 1; ++i)
    {
        i_points.arr[i] = i_points.arr[i + 1];
    }
    --i_count;

    ComputeInternal();
}

void CPath::GetPosition(float ind, float& x, float& y, float& sp)
{
    x  = 0.0f;
    y  = 0.0f;
    sp = 100.0f;

    if (i_intcount <= 0)
    {
        return;
    }

    float t = fminf(1.0f, fmaxf(0.0f, ind));
    if (i_intcount == 1 || i_length == 0.0f || t == 0.0f)
    {
        x  = i_intpoints.arr[0].x;
        y  = i_intpoints.arr[0].y;
        sp = i_intpoints.arr[0].speed;
        return;
    }

    if (t == 1.0f)
    {
        const RIntPoint& last = i_intpoints.arr[i_intcount - 1];
        x  = last.x;
        y  = last.y;
        sp = last.speed;
        return;
    }

    float targetLen = t * i_length;
    int idx = 0;
    while (idx < i_intcount - 2)
    {
        if (targetLen < i_intpoints.arr[idx + 1].l)
        {
            break;
        }
        ++idx;
    }

    const RIntPoint& p0 = i_intpoints.arr[idx];
    const RIntPoint& p1 = i_intpoints.arr[idx + 1];
    x  = p0.x;
    y  = p0.y;
    sp = p0.speed;

    float segLen = p1.l - p0.l;
    if (segLen != 0.0f)
    {
        float delta = targetLen - p0.l;
        x  += ((p1.x - p0.x) * delta) / segLen;
        y  += ((p1.y - p0.y) * delta) / segLen;
        sp += ((p1.speed - p0.speed) * delta) / segLen;
    }
}

float CPath::XPosition(float ind)
{
    float x, y, sp;
    GetPosition(ind, x, y, sp);
    return x;
}

float CPath::YPosition(float ind)
{
    float x, y, sp;
    GetPosition(ind, x, y, sp);
    return y;
}

float CPath::Speed(float ind)
{
    float x, y, sp;
    GetPosition(ind, x, y, sp);
    return sp;
}

void CPath::Center(float& xx, float& yy)
{
    float minX =  100000000.0f;
    float maxX = -100000000.0f;
    float minY =  100000000.0f;
    float maxY = -100000000.0f;

    for (int i = 0; i < i_count; ++i)
    {
        minX = fminf(i_points.arr[i].x, minX);
        maxX = fmaxf(i_points.arr[i].x, maxX);
        minY = fminf(i_points.arr[i].y, minY);
        maxY = fmaxf(i_points.arr[i].y, maxY);
    }

    xx = (maxX + minX) * 0.5f;
    yy = (maxY + minY) * 0.5f;
}

void CPath::Reverse()
{
    if (i_count < 2)
    {
        return;
    }

    int half = i_count / 2;
    for (int i = 0; i < half; ++i)
    {
        RWayPoint tmp = i_points.arr[i];
        i_points.arr[i] = i_points.arr[i_count - 1 - i];
        i_points.arr[i_count - 1 - i] = tmp;
    }

    ComputeInternal();
}

void CPath::Mirror()
{
    float cx = 0.0f;
    float cy = 0.0f;
    if (i_count > 0)
    {
        Center(cx, cy);
    }

    Shift(-cx, -cy);
    for (int i = 0; i < i_count; ++i)
    {
        i_points.arr[i].x = -i_points.arr[i].x;
    }
    Shift(cx, cy);
    ComputeInternal();
}

void CPath::Flip()
{
    float cx = 0.0f;
    float cy = 0.0f;
    if (i_count > 0)
    {
        Center(cx, cy);
    }

    Shift(-cx, -cy);
    for (int i = 0; i < i_count; ++i)
    {
        i_points.arr[i].y = -i_points.arr[i].y;
    }
    Shift(cx, cy);
    ComputeInternal();
}

void CPath::Rotate(float _angle)
{
    float cx = 0.0f;
    float cy = 0.0f;
    if (i_count > 0)
    {
        Center(cx, cy);
    }

    Shift(-cx, -cy);
    float rad = (_angle * 3.1415927f) / 180.0f;
    for (int i = 0; i < i_count; ++i)
    {
        float ox = i_points.arr[i].x;
        float oy = i_points.arr[i].y;
        i_points.arr[i].x = ox * cosf(rad) + oy * sinf(rad);
        i_points.arr[i].y = oy * cosf(rad) - ox * sinf(rad);
    }
    Shift(cx, cy);
    ComputeInternal();
}

void CPath::Scale(float xscale, float yscale)
{
    float cx = 0.0f;
    float cy = 0.0f;
    if (i_count > 0)
    {
        Center(cx, cy);
    }

    Shift(-cx, -cy);
    for (int i = 0; i < i_count; ++i)
    {
        i_points.arr[i].x *= xscale;
        i_points.arr[i].y *= yscale;
    }
    Shift(cx, cy);
    ComputeInternal();
}

void CPath::Shift(float xtr, float ytr)
{
    for (int i = 0; i < i_count; ++i)
    {
        i_points.arr[i].x += xtr;
        i_points.arr[i].y += ytr;
    }
    ComputeInternal();
}

void CPath::Append(CPath* path)
{
    if (path == NULL || path->i_count == 0)
    {
        return;
    }

    if (i_count + path->i_count > i_points.length)
    {
        MemoryManager::SetLength((void**)&i_points.arr, sizeof(RWayPoint) * (i_count + path->i_count), __FILE__, __LINE__);
    }

    for (int i = 0; i < path->i_count; ++i)
    {
        i_points.arr[i_count + i] = path->i_points.arr[i];
    }

    i_count += path->i_count;
    ComputeInternal();
}

void CPath::Draw(float xoff, float yoff, bool absol)
{
    float px, py, psp;
    GetPosition(0.0f, px, py, psp);

    float ox = absol ? xoff : (xoff - px);
    float oy = absol ? yoff : (yoff - py);

    int steps = (int)lrint((double)(i_length * 0.25f));
    if (steps == 0)
    {
        return;
    }

    int numVerts = steps + (i_closed ? 1 : 0);

    struct PathVertex
    {
        float  x;
        float  y;
        float  z;
        uint32 col;
    };

    PathVertex* pVerts = (PathVertex*)Graphics::AllocVerts(
        ePrimType_LINESTRIP,
        g_SolidWhiteTexturePtr->tex,
        16,
        numVerts);

    if (numVerts > 0)
    {
        float stepT = 1.0f / (float)numVerts;
        float t     = 0.0f;
        for (int i = 0; i < numVerts; ++i)
        {
            GetPosition(t, px, py, psp);
            pVerts[i].x   = px + ox;
            pVerts[i].y   = py + oy;
            pVerts[i].z   = GR_Depth;
            pVerts[i].col = Draw_Color;
            t += stepT;
        }
    }
}

float CPath::GetPathLength()
{
    return i_length;
}

float CPath::GetPathTime()
{
    return i_time;
}

int CPath::GetCount()
{
    return i_count;
}

RWayPoint* CPath::GetPoint(int index)
{
    if (index >= 0 && index < i_count)
    {
        return &i_points.arr[index];
    }
    return &g_wayPoint;
}

int CPath::GetKind()
{
    return i_kind;
}

void CPath::SetKind(int val)
{
    i_kind = ((unsigned int)val <= 1u) ? val : 0;
    ComputeInternal();
}

bool CPath::GetClosed()
{
    return i_closed;
}

void CPath::SetClosed(bool val)
{
    i_closed = val;
    ComputeInternal();
}

int CPath::GetPrecision()
{
    return i_precision;
}

void CPath::SetPrecision(int val)
{
    int clamped = (val < 0) ? 0 : val;
    if (clamped > 8)
    {
        clamped = 8;
    }
    i_precision = clamped;
    ComputeInternal();
}
