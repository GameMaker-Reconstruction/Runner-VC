// ============================================================================
// Platform/Matrix.cpp
// ============================================================================

#include <math.h>
#include "Platform/Matrix.h"

static const float kDegToRad = 0.017453292519943295f;

// ----------------------------------------------------------------------------
// yyMatrix::SetZRotation
// ----------------------------------------------------------------------------
void yyMatrix::SetZRotation(yyMatrix* _pDest, float _angle)
{
    _pDest->Unit();
    float a = _angle * kDegToRad;
    float s = sinf(a);
    float c = cosf(a);

    _pDest->m[0] = c;
    _pDest->m[1] = -s;
    _pDest->m[4] = s;
    _pDest->m[5] = c;
}

// ----------------------------------------------------------------------------
// yyMatrix::SetYRotation
// ----------------------------------------------------------------------------
void yyMatrix::SetYRotation(yyMatrix* _pDest, float _angle)
{
    _pDest->Unit();
    float a = _angle * kDegToRad;
    float s = sinf(a);
    float c = cosf(a);

    _pDest->m[0]  = c;
    _pDest->m[2]  = s;
    _pDest->m[8]  = -s;
    _pDest->m[10] = c;
}

// ----------------------------------------------------------------------------
// yyMatrix::SetXRotation
// ----------------------------------------------------------------------------
void yyMatrix::SetXRotation(yyMatrix* _pDest, float _angle)
{
    _pDest->Unit();
    float a = _angle * kDegToRad;
    float s = sinf(a);
    float c = cosf(a);

    _pDest->m[5]  = c;
    _pDest->m[6]  = -s;
    _pDest->m[9]  = s;
    _pDest->m[10] = c;
}

// ----------------------------------------------------------------------------
// yyMatrix::CreateRotationAxis
// Normalizes _v in place and writes a rotation matrix around _v by _angle degrees.
// ----------------------------------------------------------------------------
void yyMatrix::CreateRotationAxis(yyMatrix* _Matrix, yyVector3* _v, float _angle)
{
    _v->Normalise();

    float c = cosf(_angle * kDegToRad);
    float s = sinf(_angle * kDegToRad);
    float omc = 1.0f - c;

    _Matrix->m[0]  = ((omc * _v->x) * _v->x) + c;
    _Matrix->m[1]  = (_v->z * s) + ((_v->x * omc) * _v->y);
    _Matrix->m[2]  = ((_v->x * omc) * _v->z) - (_v->y * s);
    _Matrix->m[3]  = 0.0f;

    _Matrix->m[4]  = ((_v->x * omc) * _v->y) - (_v->z * s);
    _Matrix->m[5]  = ((omc * _v->y) * _v->y) + c;
    _Matrix->m[6]  = (_v->x * s) + ((_v->y * omc) * _v->z);
    _Matrix->m[7]  = 0.0f;

    _Matrix->m[8]  = (_v->y * s) + ((_v->x * omc) * _v->z);
    _Matrix->m[9]  = ((_v->y * omc) * _v->z) - (s * _v->x);
    _Matrix->m[10] = ((omc * _v->z) * _v->z) + c;
    _Matrix->m[11] = 0.0f;

    _Matrix->m[12] = 0.0f;
    _Matrix->m[13] = 0.0f;
    _Matrix->m[14] = 0.0f;
    _Matrix->m[15] = 1.0f;
}

// ----------------------------------------------------------------------------
// yyMatrix::Multiply
// Computes _pDest = _pS1 * _pS2 (standard 4x4 row-major matrix product).
// ----------------------------------------------------------------------------
void yyMatrix::Multiply(yyMatrix* _pDest, yyMatrix* _pS1, yyMatrix* _pS2)
{
    _pDest->m[0]  = (_pS1->m[0]  * _pS2->m[0]) + (_pS1->m[1]  * _pS2->m[4]) + (_pS1->m[2]  * _pS2->m[8])  + (_pS1->m[3]  * _pS2->m[12]);
    _pDest->m[1]  = (_pS1->m[0]  * _pS2->m[1]) + (_pS1->m[1]  * _pS2->m[5]) + (_pS1->m[2]  * _pS2->m[9])  + (_pS1->m[3]  * _pS2->m[13]);
    _pDest->m[2]  = (_pS1->m[0]  * _pS2->m[2]) + (_pS1->m[1]  * _pS2->m[6]) + (_pS1->m[2]  * _pS2->m[10]) + (_pS1->m[3]  * _pS2->m[14]);
    _pDest->m[3]  = (_pS1->m[0]  * _pS2->m[3]) + (_pS1->m[1]  * _pS2->m[7]) + (_pS1->m[2]  * _pS2->m[11]) + (_pS1->m[3]  * _pS2->m[15]);

    _pDest->m[4]  = (_pS1->m[4]  * _pS2->m[0]) + (_pS1->m[5]  * _pS2->m[4]) + (_pS1->m[6]  * _pS2->m[8])  + (_pS1->m[7]  * _pS2->m[12]);
    _pDest->m[5]  = (_pS1->m[4]  * _pS2->m[1]) + (_pS1->m[5]  * _pS2->m[5]) + (_pS1->m[6]  * _pS2->m[9])  + (_pS1->m[7]  * _pS2->m[13]);
    _pDest->m[6]  = (_pS1->m[4]  * _pS2->m[2]) + (_pS1->m[5]  * _pS2->m[6]) + (_pS1->m[6]  * _pS2->m[10]) + (_pS1->m[7]  * _pS2->m[14]);
    _pDest->m[7]  = (_pS1->m[4]  * _pS2->m[3]) + (_pS1->m[5]  * _pS2->m[7]) + (_pS1->m[6]  * _pS2->m[11]) + (_pS1->m[7]  * _pS2->m[15]);

    _pDest->m[8]  = (_pS1->m[8]  * _pS2->m[0]) + (_pS1->m[9]  * _pS2->m[4]) + (_pS1->m[10] * _pS2->m[8])  + (_pS1->m[11] * _pS2->m[12]);
    _pDest->m[9]  = (_pS1->m[8]  * _pS2->m[1]) + (_pS1->m[9]  * _pS2->m[5]) + (_pS1->m[10] * _pS2->m[9])  + (_pS1->m[11] * _pS2->m[13]);
    _pDest->m[10] = (_pS1->m[8]  * _pS2->m[2]) + (_pS1->m[9]  * _pS2->m[6]) + (_pS1->m[10] * _pS2->m[10]) + (_pS1->m[11] * _pS2->m[14]);
    _pDest->m[11] = (_pS1->m[8]  * _pS2->m[3]) + (_pS1->m[9]  * _pS2->m[7]) + (_pS1->m[10] * _pS2->m[11]) + (_pS1->m[11] * _pS2->m[15]);

    _pDest->m[12] = (_pS1->m[12] * _pS2->m[0]) + (_pS1->m[13] * _pS2->m[4]) + (_pS1->m[14] * _pS2->m[8])  + (_pS1->m[15] * _pS2->m[12]);
    _pDest->m[13] = (_pS1->m[12] * _pS2->m[1]) + (_pS1->m[13] * _pS2->m[5]) + (_pS1->m[14] * _pS2->m[9])  + (_pS1->m[15] * _pS2->m[13]);
    _pDest->m[14] = (_pS1->m[12] * _pS2->m[2]) + (_pS1->m[13] * _pS2->m[6]) + (_pS1->m[14] * _pS2->m[10]) + (_pS1->m[15] * _pS2->m[14]);
    _pDest->m[15] = (_pS1->m[12] * _pS2->m[3]) + (_pS1->m[13] * _pS2->m[7]) + (_pS1->m[14] * _pS2->m[11]) + (_pS1->m[15] * _pS2->m[15]);
}

// ----------------------------------------------------------------------------
// yyMatrix::Transpose
// ----------------------------------------------------------------------------
void yyMatrix::Transpose(yyMatrix* _pDest, yyMatrix* _pS)
{
    _pDest->_11 = _pS->_11;
    _pDest->_12 = _pS->_21;
    _pDest->_13 = _pS->_31;
    _pDest->_14 = _pS->_41;

    _pDest->_21 = _pS->_12;
    _pDest->_22 = _pS->_22;
    _pDest->_23 = _pS->_32;
    _pDest->_24 = _pS->_42;

    _pDest->_31 = _pS->_13;
    _pDest->_32 = _pS->_23;
    _pDest->_33 = _pS->_33;
    _pDest->_34 = _pS->_43;

    _pDest->_41 = _pS->_14;
    _pDest->_42 = _pS->_24;
    _pDest->_43 = _pS->_34;
    _pDest->_44 = _pS->_44;
}

// ----------------------------------------------------------------------------
// yyMatrix::LookAtLH
// Builds a left-handed look-at view matrix.
// ----------------------------------------------------------------------------
void yyMatrix::LookAtLH(yyMatrix* _pDest, yyVector3* _pPos, yyVector3* _pAt, yyVector3* _pUp)
{
    yyVector3 Look = *_pAt - *_pPos;
    Look.Normalise();

    yyVector3 Up;
    _pUp->Normalise(Up);

    yyVector3 Right;
    Up.GetCrossProduct(Right, Look);
    Right.Normalise();

    Look.GetCrossProduct(Up, Right);
    Up.Normalise();

    float X = Right.Projection(*_pPos);
    float Y = Up.Projection(*_pPos);
    float Z = Look.Projection(*_pPos);

    _pDest->m[0]  = Right.x;
    _pDest->m[1]  = Up.x;
    _pDest->m[2]  = Look.x;
    _pDest->m[3]  = 0.0f;

    _pDest->m[4]  = Right.y;
    _pDest->m[5]  = Up.y;
    _pDest->m[6]  = Look.y;
    _pDest->m[7]  = 0.0f;

    _pDest->m[8]  = Right.z;
    _pDest->m[9]  = Up.z;
    _pDest->m[10] = Look.z;
    _pDest->m[11] = 0.0f;

    _pDest->m[12] = -X;
    _pDest->m[13] = -Y;
    _pDest->m[14] = -Z;
    _pDest->m[15] = 1.0f;
}

// ----------------------------------------------------------------------------
// yyMatrix::PerspectiveFovLH
// ----------------------------------------------------------------------------
void yyMatrix::PerspectiveFovLH(yyMatrix* _pMatrix, float _fovY, float _aspect, float _zn, float _zf)
{
    if (_fovY == 0.0f || _aspect == 0.0f || _zn == _zf)
    {
        _pMatrix->Unit();
        return;
    }

    float yScale = 1.0f / tanf(_fovY * 0.5f);
    float xScale = yScale / _aspect;

    _pMatrix->m[0]  = xScale;
    _pMatrix->m[1]  = 0.0f;
    _pMatrix->m[2]  = 0.0f;
    _pMatrix->m[3]  = 0.0f;

    _pMatrix->m[4]  = 0.0f;
    _pMatrix->m[5]  = yScale;
    _pMatrix->m[6]  = 0.0f;
    _pMatrix->m[7]  = 0.0f;

    _pMatrix->m[8]  = 0.0f;
    _pMatrix->m[9]  = 0.0f;
    _pMatrix->m[10] = _zf / (_zf - _zn);
    _pMatrix->m[11] = 1.0f;

    _pMatrix->m[12] = 0.0f;
    _pMatrix->m[13] = 0.0f;
    _pMatrix->m[14] = -(_zn * _zf) / (_zf - _zn);
    _pMatrix->m[15] = 0.0f;
}

// ----------------------------------------------------------------------------
// yyMatrix::PerspectiveLH
// ----------------------------------------------------------------------------
void yyMatrix::PerspectiveLH(yyMatrix* _pMatrix, float _w, float _h, float _zn, float _zf)
{
    if (_w == 0.0f || _h == 0.0f || _zn == _zf)
    {
        _pMatrix->Unit();
        return;
    }

    _pMatrix->m[0]  = (2.0f * _zn) / _w;
    _pMatrix->m[1]  = 0.0f;
    _pMatrix->m[2]  = 0.0f;
    _pMatrix->m[3]  = 0.0f;

    _pMatrix->m[4]  = 0.0f;
    _pMatrix->m[5]  = (2.0f * _zn) / _h;
    _pMatrix->m[6]  = 0.0f;
    _pMatrix->m[7]  = 0.0f;

    _pMatrix->m[8]  = 0.0f;
    _pMatrix->m[9]  = 0.0f;
    _pMatrix->m[10] = _zf / (_zf - _zn);
    _pMatrix->m[11] = 1.0f;

    _pMatrix->m[12] = 0.0f;
    _pMatrix->m[13] = 0.0f;
    _pMatrix->m[14] = -(_zn * _zf) / (_zf - _zn);
    _pMatrix->m[15] = 0.0f;
}

// ----------------------------------------------------------------------------
// yyMatrix::OrthoLH
// ----------------------------------------------------------------------------
void yyMatrix::OrthoLH(yyMatrix* _pMatrix, float _w, float _h, float _zn, float _zf)
{
    if (_w == 0.0f || _h == 0.0f || _zn == _zf)
    {
        _pMatrix->Unit();
        return;
    }

    _pMatrix->m[0]  = 2.0f / _w;
    _pMatrix->m[1]  = 0.0f;
    _pMatrix->m[2]  = 0.0f;
    _pMatrix->m[3]  = 0.0f;

    _pMatrix->m[4]  = 0.0f;
    _pMatrix->m[5]  = 2.0f / _h;
    _pMatrix->m[6]  = 0.0f;
    _pMatrix->m[7]  = 0.0f;

    _pMatrix->m[8]  = 0.0f;
    _pMatrix->m[9]  = 0.0f;
    _pMatrix->m[10] = 1.0f / (_zf - _zn);
    _pMatrix->m[11] = 0.0f;

    _pMatrix->m[12] = 0.0f;
    _pMatrix->m[13] = 0.0f;
    _pMatrix->m[14] = _zn / (_zn - _zf);
    _pMatrix->m[15] = 1.0f;
}
