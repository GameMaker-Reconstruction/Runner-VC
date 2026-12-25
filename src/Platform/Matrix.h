#ifndef __MATRIX_H__
#define __MATRIX_H__

#include <math.h>
#include "Platform/common.h"
#include "Platform/Vector3.h"

// ============================================================================
// 4x4 Floating-Point Matrix class (Platform/Matrix.h:24, sizeof == 64)
// Row-major DirectX / GameMaker convention (translation in m[12..14] / _41.._43).
// ============================================================================
class yyMatrix
{
public:
    union
    {
        float m[16];
        struct
        {
            float _11, _12, _13, _14;
            float _21, _22, _23, _24;
            float _31, _32, _33, _34;
            float _41, _42, _43, _44;
        };
        struct
        {
            unsigned int _d11, _d12, _d13, _d14;
            unsigned int _d21, _d22, _d23, _d24;
            unsigned int _d31, _d32, _d33, _d34;
            unsigned int _d41, _d42, _d43, _d44;
        };
    };

    void Unit()
    {
        _11 = 1.0f; _12 = 0.0f; _13 = 0.0f; _14 = 0.0f;
        _21 = 0.0f; _22 = 1.0f; _23 = 0.0f; _24 = 0.0f;
        _31 = 0.0f; _32 = 0.0f; _33 = 1.0f; _34 = 0.0f;
        _41 = 0.0f; _42 = 0.0f; _43 = 0.0f; _44 = 1.0f;
    }

    void SetTranslation(float _x, float _y, float _z)
    {
        Unit();
        _41 = _x;
        _42 = _y;
        _43 = _z;
    }

    void Translation(float _x, float _y, float _z)
    {
        _41 += _x;
        _42 += _y;
        _43 += _z;
    }

    void SetScale(float _Xscale, float _Yscale, float _Zscale)
    {
        Unit();
        _11 = _Xscale;
        _22 = _Yscale;
        _33 = _Zscale;
    }

    void Scale(float _Xscale, float _Yscale, float _Zscale)
    {
        m[0] *= _Xscale; m[1] *= _Yscale; m[2]  *= _Zscale;
        m[4] *= _Xscale; m[5] *= _Yscale; m[6]  *= _Zscale;
        m[8] *= _Xscale; m[9] *= _Yscale; m[10] *= _Zscale;
    }

    void BuildMatrix(
        float _x, float _y, float _z,
        float _xrot, float _yrot, float _zrot,
        float _xscale, float _yscale, float _zscale)
    {
        const float kDegToRad = 0.017453292519943295f;

        float sinp = sinf(-_xrot * kDegToRad);
        float cosp = cosf(-_xrot * kDegToRad);
        float sinh = sinf(-_yrot * kDegToRad);
        float cosh = cosf(-_yrot * kDegToRad);
        float sinr = sinf(-_zrot * kDegToRad);
        float cosr = cosf(-_zrot * kDegToRad);

        float sinrsinp = sinr * sinp;
        float cosrsinp = cosr * sinp;

        m[0]  = ((cosh * cosr) - (sinrsinp * sinh)) * _xscale;
        m[4]  = (-cosp * sinr) * _xscale;
        m[8]  = ((sinh * cosr) + (cosh * sinrsinp)) * _xscale;

        m[1]  = ((sinh * cosrsinp) + (cosh * sinr)) * _yscale;
        m[5]  = (cosr * cosp) * _yscale;
        m[9]  = ((sinh * sinr) - (cosrsinp * cosh)) * _yscale;

        m[2]  = (-sinh * cosp) * _zscale;
        m[6]  = sinp * _zscale;
        m[10] = (cosp * cosh) * _zscale;

        m[3]  = 0.0f;
        m[7]  = 0.0f;
        m[11] = 0.0f;

        m[12] = _x;
        m[13] = _y;
        m[14] = _z;
        m[15] = 1.0f;
    }

    bool Invert()
    {
        float temp[16];

        temp[0] = m[5]  * m[10] * m[15] -
                  m[5]  * m[11] * m[14] -
                  m[9]  * m[6]  * m[15] +
                  m[9]  * m[7]  * m[14] +
                  m[13] * m[6]  * m[11] -
                  m[13] * m[7]  * m[10];

        temp[4] = -m[4]  * m[10] * m[15] +
                   m[4]  * m[11] * m[14] +
                   m[8]  * m[6]  * m[15] -
                   m[8]  * m[7]  * m[14] -
                   m[12] * m[6]  * m[11] +
                   m[12] * m[7]  * m[10];

        temp[8] = m[4]  * m[9]  * m[15] -
                  m[4]  * m[11] * m[13] -
                  m[8]  * m[5]  * m[15] +
                  m[8]  * m[7]  * m[13] +
                  m[12] * m[5]  * m[11] -
                  m[12] * m[7]  * m[9];

        temp[12] = -m[4]  * m[9]  * m[14] +
                    m[4]  * m[10] * m[13] +
                    m[8]  * m[5]  * m[14] -
                    m[8]  * m[6]  * m[13] -
                    m[12] * m[5]  * m[10] +
                    m[12] * m[6]  * m[9];

        temp[1] = -m[1]  * m[10] * m[15] +
                   m[1]  * m[11] * m[14] +
                   m[9]  * m[2]  * m[15] -
                   m[9]  * m[3]  * m[14] -
                   m[13] * m[2]  * m[11] +
                   m[13] * m[3]  * m[10];

        temp[5] = m[0]  * m[10] * m[15] -
                  m[0]  * m[11] * m[14] -
                  m[8]  * m[2]  * m[15] +
                  m[8]  * m[3]  * m[14] +
                  m[12] * m[2]  * m[11] -
                  m[12] * m[3]  * m[10];

        temp[9] = -m[0]  * m[9]  * m[15] +
                   m[0]  * m[11] * m[13] +
                   m[8]  * m[1]  * m[15] -
                   m[8]  * m[3]  * m[13] -
                   m[12] * m[1]  * m[11] +
                   m[12] * m[3]  * m[9];

        temp[13] = m[0]  * m[9]  * m[14] -
                   m[0]  * m[10] * m[13] -
                   m[8]  * m[1]  * m[14] +
                   m[8]  * m[2]  * m[13] +
                   m[12] * m[1]  * m[10] -
                   m[12] * m[2]  * m[9];

        temp[2] = m[1]  * m[6] * m[15] -
                  m[1]  * m[7] * m[14] -
                  m[5]  * m[2] * m[15] +
                  m[5]  * m[3] * m[14] +
                  m[13] * m[2] * m[7]  -
                  m[13] * m[3] * m[6];

        temp[6] = -m[0]  * m[6] * m[15] +
                   m[0]  * m[7] * m[14] +
                   m[4]  * m[2] * m[15] -
                   m[4]  * m[3] * m[14] -
                   m[12] * m[2] * m[7]  +
                   m[12] * m[3] * m[6];

        temp[10] = m[0]  * m[5] * m[15] -
                   m[0]  * m[7] * m[13] -
                   m[4]  * m[1] * m[15] +
                   m[4]  * m[3] * m[13] +
                   m[12] * m[1] * m[7]  -
                   m[12] * m[3] * m[5];

        temp[14] = -m[0]  * m[5] * m[14] +
                    m[0]  * m[6] * m[13] +
                    m[4]  * m[1] * m[14] -
                    m[4]  * m[2] * m[13] -
                    m[12] * m[1] * m[6]  +
                    m[12] * m[2] * m[5];

        temp[3] = -m[1] * m[6] * m[11] +
                   m[1] * m[7] * m[10] +
                   m[5] * m[2] * m[11] -
                   m[5] * m[3] * m[10] -
                   m[9] * m[2] * m[7]  +
                   m[9] * m[3] * m[6];

        temp[7] = m[0] * m[6] * m[11] -
                  m[0] * m[7] * m[10] -
                  m[4] * m[2] * m[11] +
                  m[4] * m[3] * m[10] +
                  m[8] * m[2] * m[7]  -
                  m[8] * m[3] * m[6];

        temp[11] = -m[0] * m[5] * m[11] +
                    m[0] * m[7] * m[9]  +
                    m[4] * m[1] * m[11] -
                    m[4] * m[3] * m[9]  -
                    m[8] * m[1] * m[7]  +
                    m[8] * m[3] * m[5];

        temp[15] = m[0] * m[5] * m[10] -
                   m[0] * m[6] * m[9]  -
                   m[4] * m[1] * m[10] +
                   m[4] * m[2] * m[9]  +
                   m[8] * m[1] * m[6]  -
                   m[8] * m[2] * m[5];

        float det = m[0] * temp[0] + m[1] * temp[4] + m[2] * temp[8] + m[3] * temp[12];
        if (det == 0.0f)
        {
            return false;
        }

        det = 1.0f / det;
        for (int i = 0; i < 16; ++i)
        {
            m[i] = temp[i] * det;
        }
        return true;
    }

    yyVector3 TransformVec3(yyVector3* _pVec)
    {
        yyVector3 res;
        res.x = (_pVec->x * m[0]) + (_pVec->y * m[4]) + (_pVec->z * m[8])  + m[12];
        res.y = (_pVec->x * m[1]) + (_pVec->y * m[5]) + (_pVec->z * m[9])  + m[13];
        res.z = (_pVec->x * m[2]) + (_pVec->y * m[6]) + (_pVec->z * m[10]) + m[14];
        return res;
    }

    static void SetZRotation(yyMatrix* _pDest, float _angle);
    static void SetYRotation(yyMatrix* _pDest, float _angle);
    static void SetXRotation(yyMatrix* _pDest, float _angle);

    static void CreateRotationAxis(yyMatrix* _Matrix, yyVector3* _v, float _angle);
    static void Multiply(yyMatrix* _pDest, yyMatrix* _pS1, yyMatrix* _pS2);
    static void Transpose(yyMatrix* _pDest, yyMatrix* _pS);
    static void LookAtLH(yyMatrix* _pDest, yyVector3* _pPos, yyVector3* _pAt, yyVector3* _pUp);
    static void PerspectiveFovLH(yyMatrix* _pMatrix, float _fovY, float _aspect, float _zn, float _zf);
    static void PerspectiveLH(yyMatrix* _pMatrix, float _w, float _h, float _zn, float _zf);
    static void OrthoLH(yyMatrix* _pMatrix, float _w, float _h, float _zn, float _zf);
};

YY_LAYOUT_ASSERT(sizeof(yyMatrix) == 64, "yyMatrix size mismatch");

#endif // __MATRIX_H__
