#ifndef __RUN_HANDLE_OTHERS_H__
#define __RUN_HANDLE_OTHERS_H__

// ============================================================================
// Files/Run/Run_Handle_Others.h
// Per-step alarm, step, web/async, outside/boundary, and timeline event
// dispatch routines.
// ============================================================================

#include "Platform/common.h"

struct HTTP_REQ_CONTEXT;

void HandleAlarm();
void HandleStep(int kind);
void HandleWebEvent(int _kind);
int  HttpCreateUpdateMap(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap);
void HandleAsyncEvents();
void HandleOther();
void HandleTimeLine();

#endif // __RUN_HANDLE_OTHERS_H__
