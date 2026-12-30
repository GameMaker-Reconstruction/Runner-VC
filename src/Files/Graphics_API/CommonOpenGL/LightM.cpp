// ============================================================================
// Files/Graphics_API/CommonOpenGL/LightM.cpp
// Maintains OpenGL 3D fixed-function emulation lighting state (ambient colour,
// up to 8 directional/point lights, active masks, and light counts).
// ============================================================================

#include "Platform/common.h"
#include "Files/Graphics_API/Graphics.h"

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

extern int g_UsingGL2;

// ============================================================================
// Lighting State Globals
// ============================================================================

GLfloat      g_LightAmbient[4]          = { 0.0f, 0.0f, 0.0f, 1.0f };
GLfloat      g_LightColour[32]          = { 1.0f };
GLfloat      g_LightPos[32]             = { 0.0f };
GLfloat      g_LightRange[8]            = { 0.0f };
int          g_LightTypes[8]            = { 0 };
unsigned int g_LightFlags               = 0;
unsigned int g_HighestUsedLight         = 0;
unsigned int g_NumUsedDirectionalLights = 0;
unsigned int g_NumUsedPointLights       = 0;
unsigned int g_MaxUsedLights            = 0;

// ============================================================================
// Lighting Control Functions
// ============================================================================

void GR_3D_Light_Set_Ambient()
{
}

void GR_3D_Light_Update(int ind)
{
    (void)ind;
}

void GR_3D_Set_Ambient(TColor _col)
{
    g_LightAmbient[0] = (float)(_col & 0xFFu) / 255.0f;
    g_LightAmbient[1] = (float)((_col >> 8) & 0xFFu) / 255.0f;
    g_LightAmbient[2] = (float)((_col >> 16) & 0xFFu) / 255.0f;
    g_LightAmbient[3] = 1.0f;
}

void GR_3D_Light_Define_Direction(int ind, float x, float y, float z, TColor col)
{
    int idx = ind & 7;
    int base = 4 * idx;
    g_LightColour[base + 0] = (float)(col & 0xFFu) / 255.0f;
    g_LightColour[base + 1] = (float)((col >> 8) & 0xFFu) / 255.0f;
    g_LightColour[base + 2] = (float)((col >> 16) & 0xFFu) / 255.0f;
    g_LightColour[base + 3] = 1.0f;

    if (g_UsingGL2 == 1)
    {
        g_LightPos[base + 0] = x;
        g_LightPos[base + 1] = y;
        g_LightPos[base + 2] = z;
        g_LightPos[base + 3] = 0.0f;
        g_LightRange[idx]    = 1000000.0f;
        g_LightTypes[idx]    = 0;
    }
}

void GR_3D_Light_Define_Point(int ind, float x, float y, float z, float range, TColor col)
{
    int idx = ind & 7;
    int base = 4 * idx;
    g_LightColour[base + 0] = (float)(col & 0xFFu) / 255.0f;
    g_LightColour[base + 1] = (float)((col >> 8) & 0xFFu) / 255.0f;
    g_LightColour[base + 2] = (float)((col >> 16) & 0xFFu) / 255.0f;
    g_LightColour[base + 3] = 1.0f;

    g_LightPos[base + 0] = x;
    g_LightPos[base + 1] = y;
    g_LightPos[base + 2] = z;
    g_LightPos[base + 3] = 1.0f;

    g_LightRange[idx] = (range > 0.0f) ? range : 0.001f;

    if (g_UsingGL2 == 1)
    {
        g_LightTypes[idx] = 1;
    }
}

void GR_3D_Light_Enable(int ind, bool enable)
{
    if (g_UsingGL2 == 1)
    {
        unsigned int bit = 1u << (ind & 7);
        if (enable)
            g_LightFlags |= bit;
        else
            g_LightFlags &= ~bit;

        g_HighestUsedLight         = 0;
        g_NumUsedDirectionalLights = 0;
        g_NumUsedPointLights       = 0;

        unsigned int numPoint = 0;
        unsigned int numDir   = 0;
        for (unsigned int i = 0; i < 8; ++i)
        {
            if ((g_LightFlags & (1u << i)) != 0)
            {
                g_HighestUsedLight = i;
                if (g_LightTypes[i] == 1)
                {
                    g_NumUsedPointLights = ++numPoint;
                }
                else if (g_LightTypes[i] == 0)
                {
                    g_NumUsedDirectionalLights = ++numDir;
                }
            }
        }
        g_MaxUsedLights = (numDir > numPoint) ? numDir : numPoint;
    }
}

void GR_3D_Light_Process()
{
}

void GR_D3D_Lights_Resume()
{
}
