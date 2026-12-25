// ============================================================================
// Files/Sound/YYOpenAL/ALc.cpp
// Global current context pointer, global AL error state, ALCInit, and
// alGetError entry point.
// ============================================================================

#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALcontext.h"

ALCcontext_struct* g_pCurrentContext = NULL;
ALenum             g_ALError         = AL_NO_ERROR;

void ALCInit()
{
}

extern "C" ALenum alGetError(void)
{
    ALenum err = g_ALError;
    g_ALError = AL_NO_ERROR;
    return err;
}
