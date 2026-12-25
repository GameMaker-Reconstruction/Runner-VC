#ifndef __DEBUG_PROFILE_H__
#define __DEBUG_PROFILE_H__

// ============================================================================
// Files/Debug/Debug_Profile.h
// Engine-level profiler scope tags (eProfileTag) and performance overlay hook.
// ============================================================================

#include "Platform/common.h"
#include "Files/Graphics_API/Graphics_Perf.h"

#ifndef __YY_EPROFILETAG_DEFINED__
#define __YY_EPROFILETAG_DEFINED__
enum eProfileTag
{
    ePRF_HandleCollision          = 0,
    ePRF_Collision_Instance       = 1,
    ePRF_Compute_BoundingBox      = 2,
    ePRF_PreciseCollision         = 3,
    ePRF_HandleStep               = 4,
    ePRF_HandleInstanceMovement   = 5,
    ePRF_PhysicsWorldUpdate       = 6,
    ePRF_UpdateActiveLists        = 7,
    ePRF_HandleAlarm              = 8,
    ePRF_HandleMouse              = 9,
    ePRF_HandleOther              = 10,
    ePRF_ParticleSystem_UpdateAll = 11,
    ePRF_DrawRoom                 = 12,
    ePRF_DrawTheRoom              = 13,
    ePRF_GraphicsFlush            = 14,
    ePRF_SpriteDraw               = 15,
    ePRF_SpriteDrawSimple         = 16,
    ePRF_SoundTick                = 17,
    ePRF_ProcessMessages          = 18,
    ePRF_Mainloop_Process         = 19,
    ePRF_RoomSpeedSync            = 20,
    ePRF_DoAStep                  = 21,
    ePRF_RoundTrip                = 22,
    ePRF_ProfileCode              = 23,
    ePRF_TickDebugger             = 24,
    ePRF_Start_Frame              = 25,
    ePRF_Finish_Frame             = 26,
    ePRF_TagCount                 = 27,
};
YY_LAYOUT_ASSERT(sizeof(eProfileTag) == 4, "eProfileTag size mismatch");
#endif // __YY_EPROFILETAG_DEFINED__

#endif // __DEBUG_PROFILE_H__
