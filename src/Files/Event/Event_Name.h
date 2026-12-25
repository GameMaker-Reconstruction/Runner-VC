#ifndef __EVENT_NAME_H__
#define __EVENT_NAME_H__

#include "Platform/common.h"

// ============================================================================
// Human-readable event and input name formatting utilities
// ============================================================================

String StepToStr(int val);
String KeyToStr(int val);
String MouseToStr(int val);
String OtherToStr(int val);
String WebToStr(int _enumb);
String Get_Event_Name(int etype, int enumb);
String Get_Event_Name_Short(int etype, int enumb);

#endif // __EVENT_NAME_H__
