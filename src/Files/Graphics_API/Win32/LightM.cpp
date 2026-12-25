// ============================================================================
// Files/Graphics_API/Win32/LightM.cpp
// Direct3D 9 fixed-function lighting and default material control: ambient
// colour, directional/point light definitions, and light enable state.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <string.h>
#include <d3d9.h>
#include <d3dx9.h>

#include "Platform/common.h"
#include "Platform/Vector3.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics/Graphics_D3DX.h"

// ============================================================================
// External Direct3D 9 Device Global
// ============================================================================

extern LPDIRECT3DDEVICE9 GR_D3D_Device;

// ============================================================================
// File-Scope Lighting State
// ============================================================================

int g_LightEnabledFlags = 0;

// ============================================================================
// Lighting Control Functions
// ============================================================================

void GR_3D_Set_Ambient(TColor _col)
{
    D3DMATERIAL9 mtrl;
    memset(&mtrl, 0, sizeof(mtrl));

    mtrl.Diffuse.r  = 1.0f;
    mtrl.Diffuse.g  = 1.0f;
    mtrl.Diffuse.b  = 1.0f;
    mtrl.Diffuse.a  = 1.0f;
    mtrl.Ambient.r  = 1.0f;
    mtrl.Ambient.g  = 1.0f;
    mtrl.Ambient.b  = 1.0f;
    mtrl.Ambient.a  = 1.0f;
    mtrl.Specular.r = 1.0f;
    mtrl.Specular.g = 1.0f;
    mtrl.Specular.b = 1.0f;
    mtrl.Specular.a = 1.0f;
    mtrl.Power      = 1.0f;

    GR_D3D_Device->SetMaterial(&mtrl);

    DWORD ambientColor = (_col & 0xFF00FF00u) | ((_col & 0x000000FFu) << 16) | ((_col & 0x00FF0000u) >> 16);
    GR_D3D_Device->SetRenderState(D3DRS_AMBIENT, ambientColor);
}

void GR_3D_Light_Define_Direction(int ind, float x, float y, float z, TColor col)
{
    D3DLIGHT9 light;
    memset(&light, 0, sizeof(light));

    light.Type        = D3DLIGHT_DIRECTIONAL;
    light.Direction.x = x;
    light.Direction.y = y;
    light.Direction.z = z;
    light.Diffuse.r   = (float)((double)(col & 0xFFu) / 255.0);
    light.Diffuse.g   = (float)((double)((col >> 8) & 0xFFu) / 255.0);
    light.Diffuse.b   = (float)((double)((col >> 16) & 0xFFu) / 255.0);

    GR_D3D_Device->SetLight((DWORD)(ind & 7), &light);
}

void GR_3D_Light_Define_Point(int ind, float x, float y, float z, float range, TColor col)
{
    D3DLIGHT9 light;
    memset(&light, 0, sizeof(light));

    light.Type      = D3DLIGHT_POINT;
    light.Diffuse.r = (float)((double)(col & 0xFFu) / 255.0);
    light.Diffuse.g = (float)((double)((col >> 8) & 0xFFu) / 255.0);
    light.Diffuse.b = (float)((double)((col >> 16) & 0xFFu) / 255.0);

    TD3DXVector3 _v01;
    D3DXVector3(x, y, z, _v01);
    light.Position.x = _v01.x;
    light.Position.y = _v01.y;
    light.Position.z = _v01.z;

    light.Range        = range;
    light.Attenuation0 = 1.0f;
    if (range > 0.0f)
    {
        light.Attenuation1 = 1.0f / range;
    }

    GR_D3D_Device->SetLight((DWORD)(ind & 7), &light);
}

void GR_3D_Light_Enable(int ind, bool enable)
{
    GR_D3D_Device->LightEnable((DWORD)(ind & 7), enable ? TRUE : FALSE);
}

void GR_3D_Light_Process()
{
}
