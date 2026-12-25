#ifndef __GRAPHICS_D3DX_H__
#define __GRAPHICS_D3DX_H__

// ============================================================================
// Files/Graphics/Graphics_D3DX.h
// Legacy D3DX compatibility vector typedef and constructor helper.
// ============================================================================

#include "Platform/Vector3.h"

typedef yyVector3 TD3DXVector3;

void D3DXVector3(float _x, float _y, float _z, TD3DXVector3& Result);
#if defined(_WIN32)
void D3DError(long hID, wchar_t* pString, ...);
#endif

#endif // __GRAPHICS_D3DX_H__
