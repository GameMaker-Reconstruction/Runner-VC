#ifndef __EVENT_MAIN_H__
#define __EVENT_MAIN_H__

#include "Platform/common.h"
#include "Files/Event/Event_Class.h"

// ============================================================================
// Event lookup and dispatch entry points
// ============================================================================

class CInstance;

CEvent* Find_Event(int objind, int etype, int enumb, int& actualobjind);
void    Perform_Event_TimeLine(CInstance* self, CInstance* other, int tlind, int evind);
void    Perform_Event_Object_ASync(CInstance* self, CInstance* other, int objind, int etype, int enumb);
void    Perform_Event_Object(CInstance* self, CInstance* other, int objind, int etype, int enumb);
void    Perform_Event(CInstance* self, CInstance* other, int etype, int enumb);
void    Perform_Event_All(int etype, int enumb);

#endif // __EVENT_MAIN_H__
