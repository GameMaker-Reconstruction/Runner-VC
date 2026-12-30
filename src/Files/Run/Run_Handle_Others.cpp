// ============================================================================
// Files/Run/Run_Handle_Others.cpp
// Dispatches alarm, begin/normal/end step, asynchronous web/HTTP/IAP/push/GML
// callback events, room & view outside/boundary events, and timeline moments.
// ============================================================================

#include <math.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/TimeLine/TimeLine_Class.h"
#include "Files/TimeLine/TimeLine_Main.h"
#include "Files/Event/Event_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/Room/Room_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Handle_Others.h"


#include "Files/Debug/Debug_Profile.h"
#include "Files/Debug/Profiler.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Support/Support_Data_Structures.h"


// External async subsystem dispatchers owned by later layers
extern void YYIAPEventsDispatch();
extern void Push_DispatchEvents();
extern void ProcessGMLCallbacks();

// ============================================================================
// HandleAlarm (Run_Handle_Others.cpp:51)
// ============================================================================

void HandleAlarm()
{
    CProfiler::ScopeBlock profileBlock(ePRF_HandleAlarm);

    int64 createLimit = CInstance::IncCreateCounter();

    for (int i = 0; i < MAXTIMER; ++i)
    {
        for (int j = 0; j < obj_numb_event[EVENT_ALARM][i]; ++j)
        {
            CObjectGM* pObj = Object_Data(obj_has_event[EVENT_ALARM][i].arr[j]);
            SLinkedList<CInstance>::iterator it = pObj->GetIterator();
            CInstance* inst = *it;
            while (inst != NULL)
            {
                CInstance* next = it.Next();
                if (!inst->GetMarked() && !inst->GetDeactivated() && inst->m_CreateCounter <= createLimit)
                {
                    if (inst->GetTimer(i) >= 0)
                    {
                        inst->SetTimer(i, inst->GetTimer(i) - 1);
                    }
                    if (inst->GetTimer(i) == 0)
                    {
                        Perform_Event(inst, inst, EVENT_ALARM, i);
                    }
                }
                inst = next;
            }
        }
    }
}

// ============================================================================
// HandleStep (Run_Handle_Others.cpp:93)
// ============================================================================

void HandleStep(int kind)
{
    CProfiler::ScopeBlock profileBlock(ePRF_HandleStep);

    int64 createLimit = CInstance::IncCreateCounter();

    int count = obj_numb_event[EVENT_STEP][kind];
    for (int i = 0; i < count; ++i)
    {
        CObjectGM* pObj = Object_Data(obj_has_event[EVENT_STEP][kind].arr[i]);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetIterator();
            CInstance* inst = *it;
            while (inst != NULL)
            {
                CInstance* next = it.Next();
                if (!inst->GetMarked() && !inst->GetDeactivated() && inst->m_CreateCounter <= createLimit)
                {
                    Perform_Event(inst, inst, EVENT_STEP, kind);
                }
                inst = next;
            }
        }
    }
}

// ============================================================================
// HandleWebEvent (Run_Handle_Others.cpp:129)
// ============================================================================

void HandleWebEvent(int _kind)
{
    // Allowed async sub-events (bits in 0xFE9F over [_kind - 60]):
    // 60, 61, 62, 63, 64, 67, 69, 70, 71, 72, 73, 74, 75
    unsigned int offset = (unsigned int)(_kind - 60);
    if (offset > 15u || ((0xFE9Fu >> offset) & 1u) == 0u)
    {
        return;
    }

    int64 createLimit = CInstance::IncCreateCounter();

    for (int i = 0; i < obj_numb_event[EVENT_OTHER][_kind]; ++i)
    {
        CObjectGM* pObj = Object_Data(obj_has_event[EVENT_OTHER][_kind].arr[i]);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetIterator();
            CInstance* inst = *it;
            while (inst != NULL)
            {
                CInstance* next = it.Next();
                if (!inst->GetMarked() && !inst->GetDeactivated() && inst->m_CreateCounter <= createLimit)
                {
                    Perform_Event_Object_ASync(inst, inst, inst->GetObjectIndex(), EVENT_OTHER, _kind);
                }
                inst = next;
            }
        }
    }
}

// ============================================================================
// HttpCreateUpdateMap (Run_Handle_Others.cpp:167)
// ============================================================================

int HttpCreateUpdateMap(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;
    *_pMap = CreateDsMap(
        5,
        "id",             (double)_pContext->ID,              (const char*)NULL,
        "status",         1.0,                                (const char*)NULL,
        "url",            0.0,                                _pContext->pFilename,
        "contentLength",  (double)_pContext->contentLength,   (const char*)NULL,
        "sizeDownloaded", (double)_pContext->nDownloadOffset, (const char*)NULL);
    return EVENT_OTHER_WEB_ASYNC;
}

// ============================================================================
// HandleAsyncEvents (Run_Handle_Others.cpp:184)
// ============================================================================

void HandleAsyncEvents()
{
    YYIAPEventsDispatch();
    Push_DispatchEvents();
    ProcessGMLCallbacks();
#if !defined(__APPLE__)
    ProcessHttpRequests();
#endif

    HTTP_AutoMutex httpLock;
    DS_AutoMutex   dsLock;

    HTTP_REQ_CONTEXT* pCurr = g_pHttpHead;
    HTTP_REQ_CONTEXT* pPrev = NULL;

    while (pCurr != NULL)
    {
        HTTP_REQ_CONTEXT* pNext = pCurr->pNext;
        if (pCurr->fInUse)
        {
            if (pCurr->pProcess != NULL)
            {
                pCurr->pProcess(pCurr);
            }

            if (pCurr->State == HTTP_STATE_COMPLETE)
            {
                if (pPrev != NULL)
                {
                    pPrev->pNext = pNext;
                }
                else
                {
                    g_pHttpHead = pNext;
                }

                g_HTTP_AsyncLoad = -1;
                if (pCurr->pFunc != NULL)
                {
                    int evKind = pCurr->pFunc(pCurr, pCurr->pPayload, &g_HTTP_AsyncLoad);
                    if (evKind >= EVENT_OTHER_WEB_IMAGE_LOAD)
                    {
                        HandleWebEvent(evKind);
                    }
                    if (g_HTTP_AsyncLoad >= 0)
                    {
                        if (themaps.arr[g_HTTP_AsyncLoad] != NULL)
                        {
                            delete themaps.arr[g_HTTP_AsyncLoad];
                        }
                        themaps.arr[g_HTTP_AsyncLoad] = NULL;
                    }
                }

                g_HTTP_AsyncLoad = -1;
                if (pCurr->pCleanup != NULL)
                {
                    pCurr->pCleanup(pCurr);
                }

                delete pCurr;
                pNext = g_pHttpHead;
                pCurr = NULL;
            }
            else if (pCurr->State == HTTP_STATE_DOWNLOADING)
            {
                g_HTTP_AsyncLoad = -1;
                if (pCurr->pFunc != NULL)
                {
                    int evKind = HttpCreateUpdateMap(pCurr, pCurr->pPayload, &g_HTTP_AsyncLoad);
                    HandleWebEvent(evKind);
                    if (g_HTTP_AsyncLoad >= 0)
                    {
                        if (themaps.arr[g_HTTP_AsyncLoad] != NULL)
                        {
                            delete themaps.arr[g_HTTP_AsyncLoad];
                        }
                        themaps.arr[g_HTTP_AsyncLoad] = NULL;
                    }
                }
                g_HTTP_AsyncLoad = -1;
            }
        }

        pPrev = pCurr;
        pCurr = pNext;
    }
}

// ============================================================================
// HandleOther (Run_Handle_Others.cpp:295)
// ============================================================================

void HandleOther()
{
    CProfiler::ScopeBlock profileBlock(ePRF_HandleOther);

    // ------------------------------------------------------------------------
    // 1. Outside room (EVENT_OTHER_OUTSIDE = 0)
    // ------------------------------------------------------------------------
    int64 createLimit = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_OTHER][EVENT_OTHER_OUTSIDE]; ++i)
    {
        CObjectGM* pObj = Object_Data(obj_has_event[EVENT_OTHER][EVENT_OTHER_OUTSIDE].arr[i]);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetIterator();
            CInstance* inst = *it;
            while (inst != NULL)
            {
                CInstance* next = it.Next();
                if (!inst->GetMarked() && !inst->GetDeactivated() && inst->m_CreateCounter <= createLimit)
                {
                    bool outside = false;
                    if (Sprite_Exists(inst->GetSpriteIndex()) || Sprite_Exists(inst->GetMaskIndex()))
                    {
                        if ((inst->GetBBox()->right  < 0) ||
                            (inst->GetBBox()->left   > Run_Room->GetWidth()) ||
                            (inst->GetBBox()->bottom < 0) ||
                            (inst->GetBBox()->top    > Run_Room->GetHeight()))
                        {
                            outside = true;
                        }
                    }
                    else
                    {
                        if ((inst->GetX() < 0.0f) ||
                            (inst->GetX() > (float)Run_Room->GetWidth()) ||
                            (inst->GetY() < 0.0f) ||
                            (inst->GetY() > (float)Run_Room->GetHeight()))
                        {
                            outside = true;
                        }
                    }

                    if (outside && !inst->m_bOutsideRoom)
                    {
                        Perform_Event(inst, inst, EVENT_OTHER, EVENT_OTHER_OUTSIDE);
                    }
                    inst->m_bOutsideRoom = outside;
                }
                inst = next;
            }
        }
    }

    // ------------------------------------------------------------------------
    // 2. Intersect boundary (EVENT_OTHER_BOUNDARY = 1)
    // ------------------------------------------------------------------------
    createLimit = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_OTHER][EVENT_OTHER_BOUNDARY]; ++i)
    {
        CObjectGM* pObj = Object_Data(obj_has_event[EVENT_OTHER][EVENT_OTHER_BOUNDARY].arr[i]);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetIterator();
            CInstance* inst = *it;
            while (inst != NULL)
            {
                CInstance* next = it.Next();
                if (!inst->GetMarked() && !inst->GetDeactivated() && inst->m_CreateCounter <= createLimit)
                {
                    bool boundary = false;
                    if (Sprite_Exists(inst->GetSpriteIndex()) || Sprite_Exists(inst->GetMaskIndex()))
                    {
                        if ((inst->GetBBox()->left   < 0) ||
                            (inst->GetBBox()->right  > Run_Room->GetWidth()) ||
                            (inst->GetBBox()->top    < 0) ||
                            (inst->GetBBox()->bottom > Run_Room->GetHeight()))
                        {
                            boundary = true;
                        }
                    }
                    else
                    {
                        if ((inst->GetX() < 0.0f) ||
                            (inst->GetX() > (float)Run_Room->GetWidth()) ||
                            (inst->GetY() < 0.0f) ||
                            (inst->GetY() > (float)Run_Room->GetHeight()))
                        {
                            boundary = true;
                        }
                    }

                    if (boundary)
                    {
                        Perform_Event(inst, inst, EVENT_OTHER, EVENT_OTHER_BOUNDARY);
                    }
                }
                inst = next;
            }
        }
    }

    // ------------------------------------------------------------------------
    // 3. Precompute active view AABBs, corners, and edges (views 0..7)
    // ------------------------------------------------------------------------
    int   viewMinX[MAX_VIEW];
    int   viewMinY[MAX_VIEW];
    int   viewMaxX[MAX_VIEW];
    int   viewMaxY[MAX_VIEW];
    float viewAngle[MAX_VIEW];
    float viewCorners[MAX_VIEW][4][2];
    float viewEdges[MAX_VIEW][4][2];

    memset(viewAngle, 0, sizeof(viewAngle));
    memset(viewCorners, 0, sizeof(viewCorners));
    memset(viewEdges, 0, sizeof(viewEdges));

    for (int v = 0; v < MAX_VIEW; ++v)
    {
        if (Run_Room->GetEnableViews() && Run_Room->GetView(v)->visible)
        {
            CViewGM* pView = Run_Room->GetView(v);
            if (g_isZeus)
            {
                CCamera* pCam = g_CM.GetCamera(pView->cameraID);
                if (pCam != NULL)
                {
                    if (pCam->IsViewDirty())
                    {
                        pCam->CameraUpdate();
                    }
                    yyMatrix invVP = pCam->GetInvViewProjMat();

                    yyVector3 ndc0(-1.0f,  1.0f, 0.0f);
                    yyVector3 ndc1( 1.0f,  1.0f, 0.0f);
                    yyVector3 ndc2( 1.0f, -1.0f, 0.0f);
                    yyVector3 ndc3(-1.0f, -1.0f, 0.0f);

                    yyVector3 c0 = invVP.TransformVec3(&ndc0);
                    yyVector3 c1 = invVP.TransformVec3(&ndc1);
                    yyVector3 c2 = invVP.TransformVec3(&ndc2);
                    yyVector3 c3 = invVP.TransformVec3(&ndc3);

                    viewCorners[v][0][0] = c0.x; viewCorners[v][0][1] = c0.y;
                    viewCorners[v][1][0] = c1.x; viewCorners[v][1][1] = c1.y;
                    viewCorners[v][2][0] = c2.x; viewCorners[v][2][1] = c2.y;
                    viewCorners[v][3][0] = c3.x; viewCorners[v][3][1] = c3.y;

                    viewMinX[v]  = (int)fminf(fminf(fminf(c0.x, c1.x), c3.x), c2.x);
                    viewMinY[v]  = (int)fminf(fminf(fminf(c0.y, c1.y), c3.y), c2.y);
                    viewMaxX[v]  = (int)fmaxf(fmaxf(fmaxf(c0.x, c1.x), c3.x), c2.x);
                    viewMaxY[v]  = (int)fmaxf(fmaxf(fmaxf(c0.y, c1.y), c3.y), c2.y);
                    viewAngle[v] = -1.0f;
                }
                else
                {
                    viewMinX[v] = 0;
                    viewMinY[v] = 0;
                    viewMaxX[v] = 0;
                    viewMaxY[v] = 0;
                }
            }
            else
            {
                if (pView->angle <= 0.0001f)
                {
                    viewMinX[v] = (int)lrint((double)pView->xview);
                    viewMinY[v] = (int)lrint((double)pView->yview);
                    viewMaxX[v] = (int)lrint((double)(pView->xview + pView->wview));
                    viewMaxY[v] = (int)lrint((double)(pView->yview + pView->hview));

                    viewCorners[v][0][0] = (float)viewMinX[v]; viewCorners[v][0][1] = (float)viewMinY[v];
                    viewCorners[v][1][0] = (float)viewMaxX[v]; viewCorners[v][1][1] = (float)viewMinY[v];
                    viewCorners[v][2][0] = (float)viewMaxX[v]; viewCorners[v][2][1] = (float)viewMaxY[v];
                    viewCorners[v][3][0] = (float)viewMinX[v]; viewCorners[v][3][1] = (float)viewMaxY[v];
                }
                else
                {
                    float s = sinf(-pView->angle * 0.017453292f);
                    float c = cosf(-pView->angle * 0.017453292f);

                    float hw = pView->wview * 0.5f;
                    float hh = pView->hview * 0.5f;
                    float cx = pView->xview + hw;
                    float cy = pView->yview + hh;

                    float c_hw = c * hw;
                    float s_hw = s * hw;
                    float s_hh = s * hh;
                    float c_hh = c * hh;

                    float c0x = (cx - c_hw) + s_hh;
                    float c0y = (cy + s_hw) + c_hh;
                    float c1x = (cx + c_hw) + s_hh;
                    float c1y = (cy - s_hw) + c_hh;
                    float c2x = (cx + c_hw) - s_hh;
                    float c2y = (cy - s_hw) - c_hh;
                    float c3x = (cx - c_hw) - s_hh;
                    float c3y = (cy + s_hw) - c_hh;

                    viewCorners[v][0][0] = c0x; viewCorners[v][0][1] = c0y;
                    viewCorners[v][1][0] = c1x; viewCorners[v][1][1] = c1y;
                    viewCorners[v][2][0] = c2x; viewCorners[v][2][1] = c2y;
                    viewCorners[v][3][0] = c3x; viewCorners[v][3][1] = c3y;

                    viewMinX[v]  = (int)fminf(fminf(fminf(c0x, c1x), c2x), c3x);
                    viewMinY[v]  = (int)fminf(fminf(fminf(c0y, c1y), c2y), c3y);
                    viewMaxX[v]  = (int)fmaxf(fmaxf(fmaxf(c0x, c1x), c2x), c3x);
                    viewMaxY[v]  = (int)fmaxf(fmaxf(fmaxf(c0y, c1y), c2y), c3y);
                    viewAngle[v] = pView->angle;
                }
            }

            viewEdges[v][0][0] = viewCorners[v][1][0] - viewCorners[v][0][0];
            viewEdges[v][0][1] = viewCorners[v][1][1] - viewCorners[v][0][1];
            viewEdges[v][1][0] = viewCorners[v][2][0] - viewCorners[v][1][0];
            viewEdges[v][1][1] = viewCorners[v][2][1] - viewCorners[v][1][1];
            viewEdges[v][2][0] = viewCorners[v][3][0] - viewCorners[v][2][0];
            viewEdges[v][2][1] = viewCorners[v][3][1] - viewCorners[v][2][1];
            viewEdges[v][3][0] = viewCorners[v][0][0] - viewCorners[v][3][0];
            viewEdges[v][3][1] = viewCorners[v][0][1] - viewCorners[v][3][1];
        }
    }

    // ------------------------------------------------------------------------
    // 4. Outside view 0..7 (EVENT_OTHER_OUTSIDE_VIEW0 + v)
    // ------------------------------------------------------------------------
    createLimit = CInstance::IncCreateCounter();
    for (int v = 0; v < MAX_VIEW; ++v)
    {
        if (Run_Room->GetEnableViews() && Run_Room->GetView(v)->visible && obj_numb_event[EVENT_OTHER][EVENT_OTHER_OUTSIDE_VIEW0 + v] > 0)
        {
            for (int i = 0; i < obj_numb_event[EVENT_OTHER][EVENT_OTHER_OUTSIDE_VIEW0 + v]; ++i)
            {
                CObjectGM* pObj = Object_Data(obj_has_event[EVENT_OTHER][EVENT_OTHER_OUTSIDE_VIEW0 + v].arr[i]);
                if (pObj != NULL)
                {
                    SLinkedList<CInstance>::iterator it = pObj->GetIterator();
                    CInstance* inst = *it;
                    while (inst != NULL)
                    {
                        CInstance* next = it.Next();
                        if (!inst->GetMarked() && !inst->GetDeactivated() && inst->m_CreateCounter <= createLimit)
                        {
                            if (Sprite_Exists(inst->GetSpriteIndex()) || Sprite_Exists(inst->GetMaskIndex()))
                            {
                                if ((inst->GetBBox()->right  < viewMinX[v]) ||
                                    (inst->GetBBox()->left   > viewMaxX[v]) ||
                                    (inst->GetBBox()->bottom < viewMinY[v]) ||
                                    (inst->GetBBox()->top    > viewMaxY[v]))
                                {
                                    Perform_Event(inst, inst, EVENT_OTHER, EVENT_OTHER_OUTSIDE_VIEW0 + v);
                                }
                                else if (viewAngle[v] != 0.0f)
                                {
                                    float pts[4][2];
                                    pts[0][0] = (float)inst->GetBBox()->left;  pts[0][1] = (float)inst->GetBBox()->top;
                                    pts[1][0] = (float)inst->GetBBox()->right; pts[1][1] = (float)inst->GetBBox()->top;
                                    pts[2][0] = (float)inst->GetBBox()->right; pts[2][1] = (float)inst->GetBBox()->bottom;
                                    pts[3][0] = (float)inst->GetBBox()->left;  pts[3][1] = (float)inst->GetBBox()->bottom;

                                    int e;
                                    for (e = 0; e < 4; ++e)
                                    {
                                        int p;
                                        for (p = 0; p < 4; ++p)
                                        {
                                            float cross = viewEdges[v][e][0] * (pts[p][1] - viewCorners[v][e][1])
                                                        - viewEdges[v][e][1] * (pts[p][0] - viewCorners[v][e][0]);
                                            if (cross < 0.0f)
                                            {
                                                break;
                                            }
                                        }
                                        if (p == 4)
                                        {
                                            break;
                                        }
                                    }
                                    if (e != 4)
                                    {
                                        Perform_Event(inst, inst, EVENT_OTHER, EVENT_OTHER_OUTSIDE_VIEW0 + v);
                                    }
                                }
                            }
                            else
                            {
                                if ((inst->GetX() < (float)viewMinX[v]) ||
                                    (inst->GetX() > (float)viewMaxX[v]) ||
                                    (inst->GetY() < (float)viewMinY[v]) ||
                                    (inst->GetY() > (float)viewMaxY[v]))
                                {
                                    Perform_Event(inst, inst, EVENT_OTHER, EVENT_OTHER_OUTSIDE_VIEW0 + v);
                                }
                                else if (viewAngle[v] != 0.0f)
                                {
                                    int e;
                                    for (e = 0; e < 4; ++e)
                                    {
                                        float cross = viewEdges[v][e][0] * (inst->GetY() - viewCorners[v][e][1])
                                                    - viewEdges[v][e][1] * (inst->GetX() - viewCorners[v][e][0]);
                                        if (cross < 0.0f)
                                        {
                                            break;
                                        }
                                    }
                                    if (e != 4)
                                    {
                                        Perform_Event(inst, inst, EVENT_OTHER, EVENT_OTHER_OUTSIDE_VIEW0 + v);
                                    }
                                }
                            }
                        }
                        inst = next;
                    }
                }
            }
        }
    }

    // ------------------------------------------------------------------------
    // 5. Intersect view boundary 0..7 (EVENT_OTHER_BOUNDARY_VIEW0 + v)
    // ------------------------------------------------------------------------
    createLimit = CInstance::IncCreateCounter();
    for (int v = 0; v < MAX_VIEW; ++v)
    {
        if (Run_Room->GetEnableViews() && Run_Room->GetView(v)->visible && obj_numb_event[EVENT_OTHER][EVENT_OTHER_BOUNDARY_VIEW0 + v] > 0)
        {
            for (int i = 0; i < obj_numb_event[EVENT_OTHER][EVENT_OTHER_BOUNDARY_VIEW0 + v]; ++i)
            {
                CObjectGM* pObj = Object_Data(obj_has_event[EVENT_OTHER][EVENT_OTHER_BOUNDARY_VIEW0 + v].arr[i]);
                if (pObj != NULL)
                {
                    SLinkedList<CInstance>::iterator it = pObj->GetIterator();
                    CInstance* inst = *it;
                    while (inst != NULL)
                    {
                        CInstance* next = it.Next();
                        if (!inst->GetMarked() && !inst->GetDeactivated() && inst->m_CreateCounter <= createLimit)
                        {
                            if (Sprite_Exists(inst->GetSpriteIndex()) || Sprite_Exists(inst->GetMaskIndex()))
                            {
                                if ((inst->GetBBox()->right  >= viewMinX[v]) &&
                                    (inst->GetBBox()->left   <= viewMaxX[v]) &&
                                    (inst->GetBBox()->bottom >= viewMinY[v]) &&
                                    (inst->GetBBox()->top    <= viewMaxY[v]))
                                {
                                    if (viewAngle[v] == 0.0f)
                                    {
                                        if ((inst->GetBBox()->right  >= viewMaxX[v]) ||
                                            (inst->GetBBox()->left   <= viewMinX[v]) ||
                                            (inst->GetBBox()->bottom >= viewMaxY[v]) ||
                                            (inst->GetBBox()->top    <= viewMinY[v]))
                                        {
                                            Perform_Event(inst, inst, EVENT_OTHER, EVENT_OTHER_BOUNDARY_VIEW0 + v);
                                        }
                                    }
                                    else
                                    {
                                        float pts[4][2];
                                        pts[0][0] = (float)inst->GetBBox()->left;  pts[0][1] = (float)inst->GetBBox()->top;
                                        pts[1][0] = (float)inst->GetBBox()->right; pts[1][1] = (float)inst->GetBBox()->top;
                                        pts[2][0] = (float)inst->GetBBox()->right; pts[2][1] = (float)inst->GetBBox()->bottom;
                                        pts[3][0] = (float)inst->GetBBox()->left;  pts[3][1] = (float)inst->GetBBox()->bottom;

                                        bool allInside = true;
                                        int e;
                                        for (e = 0; e < 4; ++e)
                                        {
                                            bool allOutsideEdge = true;
                                            for (int p = 0; p < 4; ++p)
                                            {
                                                float cross = viewEdges[v][e][0] * (pts[p][1] - viewCorners[v][e][1])
                                                            - viewEdges[v][e][1] * (pts[p][0] - viewCorners[v][e][0]);
                                                if (cross > 0.0f)
                                                {
                                                    allInside = false;
                                                }
                                                else if (cross < 0.0f)
                                                {
                                                    allOutsideEdge = false;
                                                }
                                                if (!allInside && !allOutsideEdge)
                                                {
                                                    break;
                                                }
                                            }
                                            if (allOutsideEdge)
                                            {
                                                break;
                                            }
                                        }
                                        if (e == 4 && !allInside)
                                        {
                                            Perform_Event(inst, inst, EVENT_OTHER, EVENT_OTHER_BOUNDARY_VIEW0 + v);
                                        }
                                    }
                                }
                            }
                        }
                        inst = next;
                    }
                }
            }
        }
    }
}

// ============================================================================
// HandleTimeLine (Run_Handle_Others.cpp:785)
// ============================================================================

void HandleTimeLine()
{
    int64 createLimit = CInstance::IncCreateCounter();

    OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
    CInstance* inst = *it;
    while (inst != NULL)
    {
        CInstance* next = it.Next();
        if (!inst->GetMarked() && !inst->GetDeactivated() && inst->m_CreateCounter <= createLimit)
        {
            if (inst->GetTimelineRunning() && inst->GetTimelineIndex() >= 0)
            {
                int tlind = inst->GetTimelineIndex();
                CTimeLine* pTL = TimeLine_Data(tlind);
                if (pTL != NULL && pTL->GetCount() > 0)
                {
                    float tlSpeed = inst->GetTimelineSpeed();
                    if (tlSpeed == 0.0f)
                    {
                        int   startIdx = pTL->FindLarger(inst->i_timelineprevposition);
                        float curPos   = inst->GetTimelinePosition();
                        float nextPos  = curPos + inst->GetTimelineSpeed();
                        int   endIdx   = pTL->FindLarger(nextPos);
                        for (int m = startIdx; m < endIdx; ++m)
                        {
                            Perform_Event_TimeLine(inst, inst, tlind, m);
                        }
                        if (inst->GetTimelinePosition() == curPos)
                        {
                            inst->SetTimelinePosition(nextPos);
                        }
                        inst->i_timelineprevposition = curPos;
                        if (inst->GetTimelineLoop())
                        {
                            int lastStep = pTL->GetStep(pTL->GetCount() - 1);
                            if (inst->GetTimelinePosition() > (float)lastStep)
                            {
                                inst->SetTimelinePosition(0.0f);
                            }
                        }
                    }
                    else if (tlSpeed > 0.0f)
                    {
                        float curPos   = inst->GetTimelinePosition();
                        int   startIdx = pTL->FindLarger(curPos);
                        float nextPos  = curPos + inst->GetTimelineSpeed();
                        int   endIdx   = pTL->FindLarger(nextPos);
                        for (int m = startIdx; m < endIdx; ++m)
                        {
                            Perform_Event_TimeLine(inst, inst, tlind, m);
                        }
                        if (inst->GetTimelinePosition() == curPos)
                        {
                            inst->SetTimelinePosition(nextPos);
                        }
                        inst->i_timelineprevposition = curPos;
                        if (inst->GetTimelineLoop())
                        {
                            int lastStep = pTL->GetStep(pTL->GetCount() - 1);
                            if (inst->GetTimelinePosition() > (float)lastStep)
                            {
                                inst->SetTimelinePosition(0.0f);
                            }
                        }
                    }
                    else
                    {
                        float curPos   = inst->GetTimelinePosition();
                        int   startIdx = pTL->FindSmaller(curPos);
                        float nextPos  = curPos + inst->GetTimelineSpeed();
                        int   endIdx   = pTL->FindLarger(nextPos);
                        for (int m = startIdx; m > endIdx; --m)
                        {
                            Perform_Event_TimeLine(inst, inst, tlind, m);
                        }
                        if (inst->GetTimelinePosition() == curPos)
                        {
                            inst->SetTimelinePosition(nextPos);
                        }
                        inst->i_timelineprevposition = curPos;
                        if (inst->GetTimelineLoop() && inst->GetTimelinePosition() < 0.0f)
                        {
                            int lastStep = pTL->GetStep(pTL->GetCount() - 1);
                            inst->SetTimelinePosition((float)lastStep);
                        }
                    }
                }
            }
        }
        inst = next;
    }
}
