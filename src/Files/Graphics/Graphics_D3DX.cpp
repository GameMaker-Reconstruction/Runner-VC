// ============================================================================
// Files/Graphics/Graphics_D3DX.cpp
// Implements the D3DXVector3 vector construction helper.
// ============================================================================

#include "Files/Graphics/Graphics_D3DX.h"

void D3DXVector3(float _x, float _y, float _z, TD3DXVector3& Result)
{
    Result.x = _x;
    Result.y = _y;
    Result.z = _z;
}
