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
    /* +0x0000 */ int Flags;
    /* +0x0004 */ int x;
    /* +0x0008 */ int y;
    /* +0x000c */ int padding;
    /* +0x0010 */ int device;
};

YY_LAYOUT_ASSERT(sizeof(SInputEventList) == 20,              "SInputEventList size mismatch");
YY_LAYOUT_ASSERT(offsetof(SInputEventList, Flags) == 0,      "SInputEventList::Flags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SInputEventList, x) == 4,          "SInputEventList::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SInputEventList, y) == 8,          "SInputEventList::y offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SInputEventList, padding) == 12,   "SInputEventList::padding offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SInputEventList, device) == 16,    "SInputEventList::device offset mismatch");

// Global input event list owned by Files/IO/IO_Main.cpp
extern SInputEventList g_InputEvents[MAX_INPUT_EVENTS];

#endif // __IO_INPUTEVENTS_H__
