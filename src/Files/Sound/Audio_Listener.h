#ifndef __AUDIO_LISTENER_H__
#define __AUDIO_LISTENER_H__

// ============================================================================
// Files/Sound/Audio_Listener.h
// 3D OpenAL audio listener state (CListener, 52 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Vector3.h"

// ============================================================================
// CListener (Files/Sound/Audio_Listener.h:8, sizeof == 52)
// ============================================================================

class CListener
{
public:
    CListener();
    ~CListener();

    /* +0x0000 */ yyVector3 mPos;
    /* +0x000c */ yyVector3 mVel;
    /* +0x0018 */ float     mOrientation[6];
    /* +0x0030 */ float     mGain;

    void  SetGain(float gain);
    float GetGain();

    void  Clear();
    void  Update();
    void  Reset();
};

YY_LAYOUT_ASSERT(sizeof(CListener) == 52,                         "CListener size mismatch");
YY_LAYOUT_ASSERT(offsetof(CListener, mPos)         == 0x00,       "CListener::mPos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CListener, mVel)         == 0x0c,       "CListener::mVel offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CListener, mOrientation) == 0x18,       "CListener::mOrientation offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CListener, mGain)        == 0x30,       "CListener::mGain offset mismatch");

#endif // __AUDIO_LISTENER_H__
