#ifndef __FUNCTION_CLASSIFICATION_H__
#define __FUNCTION_CLASSIFICATION_H__

// ============================================================================
// Files/Function/Function_Classification.h
// Bitmask flags classifying GML function groups used to strip or guard
// optional runtime capabilities (Internet, Joystick, Gamepad).
// ============================================================================

#include "Platform/common.h"

enum eFunctionClassification : int64
{
    eFunctionClassification_None     = 0,
    eFunctionClassification_Internet = 1,
    eFunctionClassification_Joystick = 2,
    eFunctionClassification_Gamepad  = 4,
    eFunctionClassification_All      = -1,
};

YY_LAYOUT_ASSERT(sizeof(eFunctionClassification) == 8, "eFunctionClassification size mismatch");

#endif // __FUNCTION_CLASSIFICATION_H__
