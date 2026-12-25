#ifndef __IO_INPUTEVENTS_H__
#define __IO_INPUTEVENTS_H__

// ============================================================================
// Files/IO/IO_InputEvents.h
// Pointer / touch input event queue entry used by virtual key processing.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

#define MAX_INPUT_EVENTS 128

// Input event queue entry (Files/IO/IO_InputEvents.h:32, sizeof == 20)
struct SInputEventList
{
    int Flags;
    int x;
    int y;
    int padding;
    int device;
};

// Global input event list owned by Files/IO/IO_Main.cpp
extern SInputEventList g_InputEvents[MAX_INPUT_EVENTS];

#endif // __IO_INPUTEVENTS_H__
