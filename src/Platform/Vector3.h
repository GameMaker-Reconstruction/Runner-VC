#ifndef __VECTOR3_H__
#define __VECTOR3_H__

#include <math.h>
#include "Platform/common.h"

// ============================================================================
// 3D Vector class (Platform/Vector3.h:22, sizeof == 12)
// ============================================================================
class yyVector3
{
public:
    union
    {
        float v[3];
        struct
        {
            float X;
            float Y;
            float Z;
        };
        struct
        {
            float x;
            float y;
            float z;
        };
    };

    yyVector3()
    {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
    }

    yyVector3(float newx, float newy, float newz)
    {
        x = newx;
        y = newy;
        z = newz;
    }

    yyVector3& operator=(const float& v2)
    {
        x = v2;
        y = v2;
        z = v2;
        return *this;
    }

    void operator+=(const yyVector3& v2)
    {
        x += v2.x;
        y += v2.y;
        z += v2.z;
    }

    void operator-=(const yyVector3& v2)
    {
        x -= v2.x;
        y -= v2.y;
        z -= v2.z;
    }

    void operator*=(const float& s)
    {
        x *= s;
        y *= s;
        z *= s;
    }

    void operator/=(const float& s)
    {
        float inv = 1.0f / s;
        x *= inv;
        y *= inv;
        z *= inv;
    }

    float Projection(yyVector3& _pVec)
    {
        return (x * _pVec.x) + (y * _pVec.y) + (z * _pVec.z);
    }

    void Normalise()
    {
        float len = 1.0f / sqrtf((x * x) + (y * y) + (z * z));
        x *= len;
        y *= len;
        z *= len;
    }

    void Normalise(yyVector3& _pVec)
    {
        float len = 1.0f / sqrtf((x * x) + (y * y) + (z * z));
        _pVec.x = x * len;
        _pVec.y = y * len;
        _pVec.z = z * len;
    }

    void GetCrossProduct(yyVector3& _pDest, yyVector3& _pVec)
    {
        _pDest.x = (y * _pVec.z) - (z * _pVec.y);
        _pDest.y = (z * _pVec.x) - (x * _pVec.z);
        _pDest.z = (x * _pVec.y) - (y * _pVec.x);
    }

    float LengthSq()
    {
        float lensq = (x * x) + (y * y) + (z * z);
        return lensq;
    }

    float Length()
    {
        float lensq = (x * x) + (y * y) + (z * z);
        if (lensq > 0.0f)
        {
            return sqrtf(lensq);
        }
        return 0.0f;
    }
};

inline yyVector3 operator+(const yyVector3& v1, const yyVector3& v2)
{
    return yyVector3(v1.x + v2.x, v1.y + v2.y, v1.z + v2.z);
}

inline yyVector3 operator-(const yyVector3& v1, const yyVector3& v2)
{
    return yyVector3(v1.x - v2.x, v1.y - v2.y, v1.z - v2.z);
}

inline yyVector3 operator*(const yyVector3& v1, const float& s)
{
    return yyVector3(v1.x * s, v1.y * s, v1.z * s);
}

inline yyVector3 operator/(const yyVector3& v1, const float& s)
{
    float inv = 1.0f / s;
    return yyVector3(v1.x * inv, v1.y * inv, v1.z * inv);
}

// ============================================================================
// 3D Plane class (Platform/Vector3.h:213, sizeof == 16)
// Inherits normal vector (x, y, z) from yyVector3 plus plane distance d.
// ============================================================================
class Plane : public yyVector3
{
public:
    union
    {
        float distance;
        float d;
    };

    float DistanceFromPlane(float _x, float _y, float _z)
    {
        yyVector3 _v(_x, _y, _z);
        return Projection(_v) + d;
    }
};

YY_LAYOUT_ASSERT(sizeof(yyVector3) == 12, "yyVector3 size mismatch");
YY_LAYOUT_ASSERT(sizeof(Plane) == 16, "Plane size mismatch");

#endif // __VECTOR3_H__
