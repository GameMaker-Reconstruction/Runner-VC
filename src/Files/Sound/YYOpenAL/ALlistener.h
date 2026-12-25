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
    /* +0x0000 */ float position[3];
    /* +0x000c */ float velocity[3];
    /* +0x0018 */ float up[3];
    /* +0x0024 */ float forward[3];
    /* +0x0030 */ float gain;
    /* +0x0034 */ float metersPerUnit;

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

YY_LAYOUT_ASSERT(sizeof(ALlistener) == 0x38,                        "ALlistener size mismatch");
YY_LAYOUT_ASSERT(offsetof(ALlistener, position)      == 0x0000,     "ALlistener::position offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALlistener, velocity)      == 0x000c,     "ALlistener::velocity offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALlistener, up)            == 0x0018,     "ALlistener::up offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALlistener, forward)       == 0x0024,     "ALlistener::forward offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALlistener, gain)          == 0x0030,     "ALlistener::gain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALlistener, metersPerUnit) == 0x0034,     "ALlistener::metersPerUnit offset mismatch");

#endif // __YYOPENAL_ALLISTENER_H__
