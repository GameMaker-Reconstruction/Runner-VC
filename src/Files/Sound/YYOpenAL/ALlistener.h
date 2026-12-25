#ifndef __YYOPENAL_ALLISTENER_H__
#define __YYOPENAL_ALLISTENER_H__

// ============================================================================
// Files/Sound/YYOpenAL/ALlistener.h
// YYOpenAL 3D audio listener state (ALlistener, 56 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

struct ALlistener
{
    float position[3];
    float velocity[3];
    float up[3];
    float forward[3];
    float gain;
    float metersPerUnit;

    ALlistener()
    {
        position[0]   = 0.0f;
        position[1]   = 0.0f;
        position[2]   = 0.0f;
        velocity[0]   = 0.0f;
        velocity[1]   = 0.0f;
        velocity[2]   = 0.0f;
        up[0]         = 0.0f;
        up[1]         = 1.0f;
        up[2]         = 0.0f;
        forward[0]    = 0.0f;
        forward[1]    = 0.0f;
        forward[2]    = -1.0f;
        gain          = 1.0f;
        metersPerUnit = 1.0f;
    }
};

#endif // __YYOPENAL_ALLISTENER_H__
