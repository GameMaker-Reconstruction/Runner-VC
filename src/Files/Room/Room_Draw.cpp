// ============================================================================
// Files/Room/Room_Draw.cpp
// Implements default camera caching, view updates, legacy and layered room
// rendering, tilemap vertex batching, GUI transform/viewport setup, and
// application surface presentation.
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Platform/LinkedList.h"
#include "Platform/OLinkedList.h"
#include "Platform/SLinkedList.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Event/Event_Main.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Script/Script_Main.h"
#include "Files/IO/IO_Main.h"
#include "Files/Runner/YYFile.h"
#include "Files/Background/Background_Class.h"
#include "Files/Background/Background_Main.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Layers.h"
#include "Files/Room/Room_Draw.h"


// --- Files/Graphics/Graphics_Surface.h ---
#include "Files/Graphics/Graphics_Surface.h"

// --- Files/Graphics/Graphics_Texture.h ---
#include "Files/Graphics/Graphics_Texture.h"

// --- Files/Graphics_API/Graphics.h ---
#include "Files/Graphics_API/Graphics.h"

// --- Files/Graphics/Graphics_Support.h (CCamera & CCameraManager) ---
#include "Files/Graphics/Graphics_Support.h"

// --- Files/Animation/SkeletonAnimation_Class.h ---
#include "Files/Animation/SkeletonAnimation_Class.h"

// --- Files/Debug/Debug_Profile.h & Files/Debug/Profiler.h ---
#include "Files/Debug/Debug_Profile.h"

#include "Files/Debug/Profiler.h"

// ============================================================================
// External Runner globals and functions
// ============================================================================

extern CRoom*             Run_Room;
extern CCameraManager     g_CM;
extern RenderStateManager g_States;
extern CProfiler          g_Profiler;
extern bool               g_bProfile;
extern bool               g_isZeus;
extern bool               g_fJSGarbageCollection;
extern YYObjectBase*      g_pGlobal;
extern double             g_GMLMathEpsilon;

extern int                Current_Object;
extern int                Current_Event_Type;
extern int                Current_Event_Number;
extern int                Current_View;
extern int                Cursor_Sprite;
extern int                Cursor_Subimage;

extern bool               GR_3DMode;
extern float              GR_Depth;
extern bool               set_perspective;
extern int                StackSP;

extern bool               g_AppSurfaceEnabled;
extern bool               g_bUsingAppSurface;
extern bool               g_Application_Surface_Autodraw;
extern bool               g_KeepAspectRatio;
extern int                g_ApplicationSurface;
extern int                g_ApplicationWidth;
extern int                g_ApplicationHeight;
extern int                g_OldApplicationWidth;
extern int                g_OldApplicationHeight;
extern bool               g_NewApplicationSize;
extern int                g_NewApplicationWidth;
extern int                g_NewApplicationHeight;
extern int                g_DeviceWidth;
extern int                g_DeviceHeight;
extern int                wind_regionwidth;
extern int                wind_regionheight;
extern int                g_WindowClientX;
extern int                g_WindowClientY;
extern int                g_Display_x1;
extern int                g_Display_x2;
extern int                g_Display_y1;
extern int                g_Display_y2;
extern int                g_RenderTargetActive;

extern float              g_ViewAreaX;
extern float              g_ViewAreaY;
extern float              g_ViewAreaW;
extern float              g_ViewAreaH;
extern float              g_ViewAreaA;

class Shader;
extern Shader*            g_ActiveUserShader;
extern RTexture*          g_SolidWhiteTexturePtr;
extern void*              g_CurrViewSurfaceTexture;
extern void*              g_MouseCursor[16];

extern void   DirtyRoomExtents();
extern void   SetViewExtents(float _x, float _y, float _w, float _h, float _a);
extern void   GR_Window_View_Define(int _ind, float _px, float _py, float _pw, float _ph, float _vx, float _vy, float _vw, float _vh, float _angle, int _surfID, int _camID);
extern void   GR_Window_View_UnDefine(int _ind);
extern uint32 GR_Window_Get_Color();
extern int    GR_Window_Get_Region_Width();
extern int    GR_Window_Get_Region_Height();
extern int    Graphics_DisplayWidth();
extern int    Graphics_DisplayHeight();
extern void   GR_D3D_Set_Region(int _w, int _h);
extern void   GR_D3D_Set_View_Port(int _x, int _y, int _w, int _h);
extern void   GR_D3D_Set_View_Area(float _x, float _y, float _w, float _h, float _angle);
extern void   GR_Draw_Clear(uint32 _col);
extern void   GR_3D_Set_Depth(float _depth);
extern bool   GR_3D_Set_Mode(bool _enable);
extern void   Get_FullScreenOffset(int& _left, int& _top, int& _right, int& _bottom);

extern float  ParticleSystem_LargestDepth();
extern float  ParticleSystem_NextDepth(float _depth);
extern void   ParticleSystem_DrawDepth(float _depth);
extern void   ParticleSystem_AutoDraw(int _sysID);

extern void   F_Shader_Set(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void   F_Shader_Reset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void   Error_Show(const char* _msg, bool _fatal);

// ============================================================================
// Vertex formats used by Room_Draw.cpp
// ============================================================================

struct sRoomVertTex
{
#if defined(_WIN32)
    float  x;
    float  y;
    float  z;
    uint32 col;
    float  u;
    float  v;
#else
    float  u;
    float  v;
    uint32 col;
    float  x;
    float  y;
    float  z;
#endif
};
static_assert(sizeof(sRoomVertTex) == 24, "sRoomVertTex size mismatch");

struct sRoomVertCol
{
    float  x;
    float  y;
    float  z;
    uint32 col;
};
YY_LAYOUT_ASSERT(sizeof(sRoomVertCol) == 16, "sRoomVertCol size mismatch");

// ============================================================================
// Exported globals owned by Room_Draw.cpp
// ============================================================================

YYRECT   g_roomExtents                = { 0, 0, 0, 0 };
YYRECT   g_transRoomExtents           = { 0, 0, 0, 0 };
bool     g_transRoomExtentsDirty      = true;

float    g_DisplayScaleX              = 1.0f;
float    g_DisplayScaleY              = 1.0f;
int      g_DisplayOffsetX             = 0;
int      g_DisplayOffsetY             = 0;

int      g_GUI_Width                  = -1;
int      g_GUI_Height                 = -1;
bool     g_GUI_Maximise               = false;
float    g_GUI_Xoffset                = -1.0f;
float    g_GUI_Yoffset                = -1.0f;
float    g_GUI_X_Scale                = 1.0f;
float    g_GUI_Y_Scale                = 1.0f;
bool     g_InGUI_Zone                 = false;
yyMatrix g_ScreenToGUITransform;

int      g_DefaultCameraID            = -1;
CCamera  CachedDefaultCameras[16];
int      col                          = 0xFF00;
bool     g_creatingApplicationSurface = false;
bool     g_Which                      = true;

static const int kInvalidAppSurface = -17899859; // 0xFEEEDDDD

// ============================================================================
// Default camera creation & caching
// ============================================================================

void CreateDefaultCamera()
{
    CCamera* pCam = g_CM.CreateCamera();
    g_DefaultCameraID = pCam->GetID();
}

void CacheCamera(CCamera* CamToCache)
{
    int oldestFrame = GraphicsPerf::ms_frameCount + 1;
    int slot        = -1;

    for (int i = 0; i < 16; ++i)
    {
        int frame = CachedDefaultCameras[i].m_lastFrameUsed;
        if (frame == -1)
        {
            slot = i;
            break;
        }
        if (frame < oldestFrame)
        {
            oldestFrame = frame;
            slot        = i;
        }
    }

    if (slot >= 0)
    {
        CachedDefaultCameras[slot].m_lastFrameUsed = GraphicsPerf::ms_frameCount;
        CachedDefaultCameras[slot].CopyFrom(CamToCache);
    }
}

CCamera* FindCachedCamera(float x, float y, float w, float h, float angle)
{
    for (int i = 0; i < 16; ++i)
    {
        CCamera* pCam = &CachedDefaultCameras[i];
        if (pCam->m_lastFrameUsed != -1)
        {
            if (fabs((double)(h - pCam->GetViewHeight())) <= g_GMLMathEpsilon &&
                fabs((double)(w - pCam->GetViewWidth())) <= g_GMLMathEpsilon &&
                fabs((double)(x - pCam->GetViewX())) <= g_GMLMathEpsilon &&
                fabs((double)(y - pCam->GetViewY())) <= g_GMLMathEpsilon &&
                fabs((double)(angle - pCam->GetViewAngle())) <= g_GMLMathEpsilon)
            {
                pCam->m_lastFrameUsed = GraphicsPerf::ms_frameCount;
                return pCam;
            }
        }
    }
    return NULL;
}

void UpdateDefaultCamera(float x, float y, float w, float h, float angle)
{
    CCamera* pCam = g_CM.GetCamera(g_DefaultCameraID);
    if (pCam == NULL)
    {
        return;
    }

    if (pCam->Is2D())
    {
        CCamera* pCached = FindCachedCamera(x, y, w, h, angle);
        if (pCached != NULL)
        {
            pCam->CopyFrom(pCached);
        }
        else
        {
            pCam->SetViewX(x);
            pCam->SetViewY(y);
            pCam->SetViewWidth(w);
            pCam->SetViewHeight(h);
            pCam->SetViewAngle(angle);

            float cx = pCam->GetViewX() + pCam->GetViewWidth() * 0.5f;
            float cy = pCam->GetViewY() + pCam->GetViewHeight() * 0.5f;
            pCam->Build2DView(cx, cy);
            pCam->ApplyMatrices();
            CacheCamera(pCam);
        }
    }
    else
    {
        yyVector3 eye(x + w * 0.5f, y + h * 0.5f, -w);
        yyVector3 at(eye.x, eye.y, 0.0f);
        yyVector3 up(sinf(-0.017453292f * angle), cosf(-0.017453292f * angle), 0.0f);

        yyMatrix mat;
        yyMatrix::LookAtLH(&mat, &eye, &at, &up);
        pCam->SetViewMat(mat);

        yyMatrix::PerspectiveLH(&mat, w / w, -(h / w), 1.0f, 32000.0f);
        pCam->SetProjMat(mat);
        pCam->ApplyMatrices();

        g_ViewAreaX = x;
        g_ViewAreaY = y;
        g_ViewAreaW = w;
        g_ViewAreaH = h;
        g_ViewAreaA = angle;
        SetViewExtents(x, y, w, h, angle);
    }

    g_CM.SetActiveCamera(g_DefaultCameraID);
    pCam->ApplyMatrices();
}

// ============================================================================
// UpdateViews
// ============================================================================

void UpdateViews()
{
    if (!Run_Room->r_enableviews)
    {
        for (int i = 0; i < MAX_VIEW; ++i)
        {
            GR_Window_View_UnDefine(i);
        }
        return;
    }

    for (int i = 0; i < MAX_VIEW; ++i)
    {
        CViewGM* pView = Run_Room->r_view[i];
        if (!pView->visible)
        {
            continue;
        }

        if (g_isZeus)
        {
            Current_View = i;
            if (pView->cameraID != -1)
            {
                CCamera* pCam = g_CM.GetCamera(pView->cameraID);
                if (pCam != NULL)
                {
                    pCam->CameraUpdate();
                }
            }
            Current_View = 0;
            continue;
        }

        CInstance* pFollow = NULL;
        int        target  = pView->index;
        if (target > 99999)
        {
            CInstance* pInst = CInstance::ms_ID2Instance.Find((unsigned int)target);
            if (pInst != NULL && !pInst->i_marked && !pInst->i_deactivated)
            {
                pFollow = pInst;
            }
        }
        else
        {
            CObjectGM* pObj = g_ObjectHash->Find((unsigned int)target);
            if (pObj != NULL)
            {
                for (SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
                     pNode != NULL && pNode->m_pObj != NULL;
                     pNode = pNode->m_pNext)
                {
                    CInstance* pInst = pNode->m_pObj;
                    if (!pInst->i_marked && !pInst->i_deactivated)
                    {
                        pFollow = pInst;
                        break;
                    }
                }
            }
        }

        if (pFollow != NULL)
        {
            float oldX = pView->xview;
            float oldY = pView->yview;

            if (pFollow->m_bbox_dirty)
            {
                pFollow->Compute_BoundingBox(true);
            }

            float fx = floorf(pFollow->i_x);
            float fy = floorf(pFollow->i_y);

            float newX = oldX;
            if ((float)(2 * pView->hborder) >= pView->wview)
            {
                newX = fx - pView->wview * 0.5f;
            }
            else if (fx - (float)pView->hborder < pView->xview)
            {
                newX = fx - (float)pView->hborder;
            }
            else if (fx + (float)pView->hborder > pView->xview + pView->wview)
            {
                newX = (fx + (float)pView->hborder) - pView->wview;
            }

            float newY = oldY;
            if ((float)(2 * pView->vborder) >= pView->hview)
            {
                newY = fy - pView->hview * 0.5f;
            }
            else if (fy - (float)pView->vborder < pView->yview)
            {
                newY = fy - (float)pView->vborder;
            }
            else if (fy + (float)pView->vborder > pView->yview + pView->hview)
            {
                newY = (fy + (float)pView->vborder) - pView->hview;
            }

            newX = fmaxf(0.0f, newX);
            if (newX + pView->wview > (float)Run_Room->r_width)
            {
                newX = (float)Run_Room->r_width - pView->wview;
            }

            newY = fmaxf(0.0f, newY);
            if (newY + pView->hview > (float)Run_Room->r_height)
            {
                newY = (float)Run_Room->r_height - pView->hview;
            }

            if (pView->hspeed >= 0)
            {
                if (newX < pView->xview && (pView->xview - newX) > (float)pView->hspeed)
                {
                    newX = pView->xview - (float)pView->hspeed;
                }
                if (newX > pView->xview && (newX - pView->xview) > (float)pView->hspeed)
                {
                    newX = pView->xview + (float)pView->hspeed;
                }
            }

            if (pView->vspeed >= 0)
            {
                if (newY < pView->yview && (pView->yview - newY) > (float)pView->vspeed)
                {
                    newY = pView->yview - (float)pView->vspeed;
                }
                if (newY > pView->yview && (newY - pView->yview) > (float)pView->vspeed)
                {
                    newY = pView->yview + (float)pView->vspeed;
                }
            }

            pView->xview = newX;
            pView->yview = newY;
        }
    }

    int minX = 999999;
    int maxX = -999999;
    int minY = 999999;
    int maxY = -999999;

    for (int i = 0; i < MAX_VIEW; ++i)
    {
        CViewGM* pView = Run_Room->r_view[i];
        GR_Window_View_UnDefine(i);
        if (pView->visible)
        {
            if (pView->xport < minX) minX = pView->xport;
            if (pView->xport + pView->wport > maxX) maxX = pView->xport + pView->wport;
            if (pView->yport < minY) minY = pView->yport;
            if (pView->yport + pView->hport > maxY) maxY = pView->yport + pView->hport;

            GR_Window_View_Define(
                i,
                (float)pView->xport,
                (float)pView->yport,
                (float)pView->wport,
                (float)pView->hport,
                pView->xview,
                pView->yview,
                pView->wview,
                pView->hview,
                pView->angle,
                pView->SurfaceID,
                pView->cameraID);
        }
    }

    g_DisplayScaleX = (float)g_ApplicationWidth / (float)(maxX - minX);
    g_DisplayScaleY = (float)g_ApplicationHeight / (float)(maxY - minY);
}

// ============================================================================
// Legacy depth-sorted room draw paths (GMS1)
// ============================================================================

void DoSlowDrawRoom(YYRECT* r)
{
    float      partDepth = ParticleSystem_LargestDepth();
    CInstance* pInst     = Run_Room->m_Active.m_pLast;
    int        tileIdx   = 0;

    while (tileIdx < Run_Room->r_tnumb || pInst != NULL || partDepth > -100000000.0f)
    {
        RTile* pTile = (tileIdx < Run_Room->r_tnumb) ? &Run_Room->r_tile.Array[tileIdx] : NULL;

        if (pInst != NULL && (pInst->i_marked || pInst->i_deactivated || !pInst->i_visible))
        {
            pInst = pInst->m_pPrev;
            continue;
        }

        if (pTile != NULL && !pTile->visible)
        {
            ++tileIdx;
            continue;
        }

        bool drawPart = false;
        if (partDepth > -100000000.0f)
        {
            if (pInst == NULL || partDepth > pInst->i_depth)
            {
                if (pTile == NULL || partDepth >= pTile->depth)
                {
                    drawPart = true;
                }
            }
        }

        if (drawPart)
        {
            GR_3D_Set_Depth(fminf(11000.0f, partDepth));
            ParticleSystem_DrawDepth(partDepth);
            partDepth = ParticleSystem_NextDepth(partDepth);
            continue;
        }

        bool drawInst = false;
        if (pInst != NULL)
        {
            if (pTile == NULL || pTile->depth <= pInst->i_depth)
            {
                drawInst = true;
            }
        }

        if (drawInst)
        {
            GR_3D_Set_Depth(fminf(11000.0f, pInst->i_depth));
            if (pInst->m_pObject->HasEventRecursive(EVENT_DRAW, 0))
            {
                CSkeletonSprite::ms_drawInstance = pInst;
                Perform_Event(pInst, pInst, EVENT_DRAW, 0);
                CSkeletonSprite::ms_drawInstance = NULL;
            }
            else
            {
                CSprite* pSprite = Sprite_Data(pInst->i_spriteindex);
                if (pSprite != NULL)
                {
                    CSkeletonSprite::ms_drawInstance = pInst;
                    if (pInst->i_imagescalex == 1.0f &&
                        pInst->i_imagescaley == 1.0f &&
                        pInst->i_imageangle == 0.0f &&
                        pInst->i_imageblend == 0xFFFFFF &&
                        pInst->i_imagealpha == 1.0f)
                    {
                        pSprite->DrawSimple((int)floorf(pInst->i_imageindex), pInst->i_x, pInst->i_y);
                    }
                    else
                    {
                        pSprite->Draw(
                            (int)pInst->i_imageindex,
                            pInst->i_x,
                            pInst->i_y,
                            pInst->i_imagescalex,
                            pInst->i_imagescaley,
                            pInst->i_imageangle,
                            pInst->i_imageblend,
                            pInst->i_imagealpha);
                    }
                    CSkeletonSprite::ms_drawInstance = NULL;
                }
            }
            pInst = pInst->m_pPrev;
        }
        else if (pTile != NULL)
        {
            GR_3D_Set_Depth(fminf(11000.0f, pTile->depth));
            float tx = pTile->x;
            float ty = pTile->y;
            float tw = (float)pTile->w * pTile->xscale;
            float th = (float)pTile->h * pTile->yscale;

            if (Background_Exists(pTile->index))
            {
                if ((float)r->right >= fminf(tx, tx + tw) &&
                    (float)r->bottom >= fminf(ty, ty + th) &&
                    fmaxf(tx, tx + tw) >= (float)r->left &&
                    fmaxf(ty, ty + th) >= (float)r->top)
                {
                    CBackground* pBack = Background_Data(pTile->index);
                    pBack->DrawPart(
                        (float)pTile->xo,
                        (float)pTile->yo,
                        (float)pTile->w,
                        (float)pTile->h,
                        pTile->x,
                        pTile->y,
                        pTile->xscale,
                        pTile->yscale,
                        (uint32)pTile->blend,
                        pTile->alpha);
                }
            }
            ++tileIdx;
        }
    }

    Graphics::Flush();
}

void DrawInstancesParticlesOnly(YYRECT* r)
{
    (void)r;
    float      partDepth = ParticleSystem_LargestDepth();
    CInstance* pInst     = Run_Room->m_Active.m_pLast;

    while (partDepth > -100000000.0f && pInst != NULL)
    {
        if (pInst->i_marked || pInst->i_deactivated || !pInst->i_visible)
        {
            pInst = pInst->m_pPrev;
            continue;
        }

        if (partDepth <= pInst->i_depth)
        {
            if (GR_3DMode)
            {
                GR_3D_Set_Depth(fminf(11000.0f, pInst->i_depth));
            }
            if (pInst->m_pObject->HasEventRecursive(EVENT_DRAW, 0))
            {
                CSkeletonSprite::ms_drawInstance = pInst;
                Perform_Event(pInst, pInst, EVENT_DRAW, 0);
                CSkeletonSprite::ms_drawInstance = NULL;
            }
            else
            {
                CSprite* pSprite = Sprite_Data(pInst->i_spriteindex);
                if (pSprite != NULL)
                {
                    CSkeletonSprite::ms_drawInstance = pInst;
                    if (pInst->i_imagescalex == 1.0f &&
                        pInst->i_imagescaley == 1.0f &&
                        pInst->i_imageangle == 0.0f &&
                        pInst->i_imageblend == 0xFFFFFF &&
                        pInst->i_imagealpha == 1.0f)
                    {
                        pSprite->DrawSimple((int)floorf(pInst->i_imageindex), pInst->i_x, pInst->i_y);
                    }
                    else
                    {
                        pSprite->Draw(
                            (int)pInst->i_imageindex,
                            pInst->i_x,
                            pInst->i_y,
                            pInst->i_imagescalex,
                            pInst->i_imagescaley,
                            pInst->i_imageangle,
                            pInst->i_imageblend,
                            pInst->i_imagealpha);
                    }
                    CSkeletonSprite::ms_drawInstance = NULL;
                }
            }
            pInst = pInst->m_pPrev;
        }
        else
        {
            if (GR_3DMode)
            {
                GR_3D_Set_Depth(fminf(11000.0f, partDepth));
            }
            ParticleSystem_DrawDepth(partDepth);
            partDepth = ParticleSystem_NextDepth(partDepth);
        }
    }

    while (pInst != NULL)
    {
        if (!pInst->i_marked && !pInst->i_deactivated && pInst->i_visible)
        {
            if (GR_3DMode)
            {
                GR_3D_Set_Depth(fminf(11000.0f, pInst->i_depth));
            }
            if (pInst->m_pObject->HasEventRecursive(EVENT_DRAW, 0))
            {
                CSkeletonSprite::ms_drawInstance = pInst;
                Perform_Event(pInst, pInst, EVENT_DRAW, 0);
                CSkeletonSprite::ms_drawInstance = NULL;
            }
            else
            {
                CSprite* pSprite = Sprite_Data(pInst->i_spriteindex);
                if (pSprite != NULL)
                {
                    CSkeletonSprite::ms_drawInstance = pInst;
                    if (pInst->i_imagescalex == 1.0f &&
                        pInst->i_imagescaley == 1.0f &&
                        pInst->i_imageangle == 0.0f &&
                        pInst->i_imageblend == 0xFFFFFF &&
                        pInst->i_imagealpha == 1.0f)
                    {
                        pSprite->DrawSimple((int)floorf(pInst->i_imageindex), pInst->i_x, pInst->i_y);
                    }
                    else
                    {
                        pSprite->Draw(
                            (int)pInst->i_imageindex,
                            pInst->i_x,
                            pInst->i_y,
                            pInst->i_imagescalex,
                            pInst->i_imagescaley,
                            pInst->i_imageangle,
                            pInst->i_imageblend,
                            pInst->i_imagealpha);
                    }
                    CSkeletonSprite::ms_drawInstance = NULL;
                }
            }
        }
        pInst = pInst->m_pPrev;
    }

    while (partDepth > -100000000.0f)
    {
        if (GR_3DMode)
        {
            GR_3D_Set_Depth(fminf(11000.0f, partDepth));
        }
        ParticleSystem_DrawDepth(partDepth);
        partDepth = ParticleSystem_NextDepth(partDepth);
    }
}

void DrawInstancesOnly(YYRECT* r)
{
    (void)r;
    for (CInstance* pInst = Run_Room->m_Active.m_pLast; pInst != NULL; )
    {
        CInstance* pCurr = pInst;
        pInst = pInst->m_pPrev;
        if (!pCurr->i_marked && !pCurr->i_deactivated && pCurr->i_visible)
        {
            if (GR_3DMode)
            {
                GR_3D_Set_Depth(fminf(11000.0f, pCurr->i_depth));
            }
            if (pCurr->m_pObject->HasEventRecursive(EVENT_DRAW, 0))
            {
                CSkeletonSprite::ms_drawInstance = pCurr;
                Perform_Event(pCurr, pCurr, EVENT_DRAW, 0);
                CSkeletonSprite::ms_drawInstance = NULL;
            }
            else
            {
                CSprite* pSprite = Sprite_Data(pCurr->i_spriteindex);
                if (pSprite != NULL)
                {
                    CSkeletonSprite::ms_drawInstance = pCurr;
                    if (pCurr->i_imagescalex == 1.0f &&
                        pCurr->i_imagescaley == 1.0f &&
                        pCurr->i_imageangle == 0.0f &&
                        pCurr->i_imageblend == 0xFFFFFF &&
                        pCurr->i_imagealpha == 1.0f)
                    {
                        pSprite->DrawSimple((int)pCurr->i_imageindex, pCurr->i_x, pCurr->i_y);
                    }
                    else
                    {
                        pSprite->Draw(
                            (int)pCurr->i_imageindex,
                            pCurr->i_x,
                            pCurr->i_y,
                            pCurr->i_imagescalex,
                            pCurr->i_imagescaley,
                            pCurr->i_imageangle,
                            pCurr->i_imageblend,
                            pCurr->i_imagealpha);
                    }
                    CSkeletonSprite::ms_drawInstance = NULL;
                }
            }
        }
    }
}

// ============================================================================
// Layer shader & script hooks, draw events
// ============================================================================

void SetLayerShader(int _shaderID)
{
    if (_shaderID != -1)
    {
        RValue result;
        RValue arg;
        arg.kind = VALUE_REAL;
        arg.val  = (double)_shaderID;
        F_Shader_Set(result, NULL, NULL, 1, &arg);
    }
}

void ResetLayerShader(int _shaderID)
{
    if (_shaderID != -1)
    {
        RValue result;
        F_Shader_Reset(result, NULL, NULL, 0, NULL);
    }
}

void ExecuteLayerScript(int _layerID, int _scriptID, int _etype, int _enumb)
{
    if (_scriptID == -1)
    {
        return;
    }

    RValue res;
    res.v32 = 0;

    int prevObject = Current_Object;
    int prevType   = Current_Event_Type;
    int prevNumber = Current_Event_Number;

    Current_Object       = _layerID;
    Current_Event_Type   = _etype;
    Current_Event_Number = _enumb;

    if (g_fJSGarbageCollection)
    {
        Script_Perform(_scriptID, (CInstance*)g_pGlobal, (CInstance*)g_pGlobal, 0, &res, NULL);
        FREE_RValue(&res);
    }
    else
    {
        if (CLayerManager::GetScriptInstance() != NULL)
        {
            Script_Perform(
                _scriptID,
                CLayerManager::GetScriptInstance(),
                CLayerManager::GetScriptInstance(),
                0,
                &res,
                NULL);
        }
        FREE_RValue(&res);
    }

    Current_Object       = prevObject;
    Current_Event_Type   = prevType;
    Current_Event_Number = prevNumber;
}

void ExecuteDrawEvent(YYRECT* r, int _PrimaryEvent, int _SecondaryEvent)
{
    g_roomExtents = *r;
    DirtyRoomExtents();

    if (Run_Room != NULL && Run_Room->m_Layers.m_Count > 0)
    {
        // Fast path when no layer script instance exists: check if only 0 or 1 instance has this event
        if (CLayerManager::GetScriptInstance() == NULL)
        {
            int numObjs = obj_numb_event[_PrimaryEvent][_SecondaryEvent];
            if (numObjs <= 0)
            {
                return;
            }

            CInstance* pSingleInst = NULL;
            for (int i = 0; i < numObjs; ++i)
            {
                int        objIdx = obj_has_event[_PrimaryEvent][_SecondaryEvent].arr[i];
                CObjectGM* pObj   = g_ObjectHash->Find((unsigned int)objIdx);
                SLinkedList<CInstance>::SLinkedListNode* pFirstNode = (pObj != NULL) ? pObj->GetIterator().m_pCurrent : NULL;
                if (pFirstNode != NULL && pFirstNode->m_pObj != NULL)
                {
                    pSingleInst = pFirstNode->m_pObj;
                    if (numObjs == 1 && (pFirstNode->m_pNext == NULL || pFirstNode->m_pNext->m_pObj == NULL))
                    {
                        CLayer* pLayer = CLayerManager::GetLayerFromID(Run_Room, pSingleInst->m_nLayerID);
                        if (pLayer->m_visible)
                        {
                            SetLayerShader(pLayer->m_shaderID);
                            ExecuteLayerScript(pLayer->m_id, pLayer->m_beginScriptID, _PrimaryEvent, _SecondaryEvent);
                            if (!pSingleInst->i_deactivated)
                            {
                                if (!pSingleInst->i_marked && pSingleInst->i_visible)
                                {
                                    if (pSingleInst->m_pObject != NULL &&
                                        pSingleInst->m_pObject->HasEventRecursive(_PrimaryEvent, _SecondaryEvent))
                                    {
                                        Perform_Event(pSingleInst, pSingleInst, _PrimaryEvent, _SecondaryEvent);
                                    }
                                }
                                ExecuteLayerScript(pLayer->m_id, pLayer->m_endScriptID, _PrimaryEvent, _SecondaryEvent);
                                ResetLayerShader(pLayer->m_shaderID);
                            }
                        }
                        return;
                    }
                    goto walk_layers;
                }
            }
            return;
        }

    walk_layers:
        for (CLayer* pLayer = Run_Room->m_Layers.m_pLast; pLayer != NULL; pLayer = pLayer->m_pPrev)
        {
            if (!pLayer->m_visible)
            {
                continue;
            }
            SetLayerShader(pLayer->m_shaderID);
            ExecuteLayerScript(pLayer->m_id, pLayer->m_beginScriptID, _PrimaryEvent, _SecondaryEvent);

            for (CLayerElementBase* pEl = pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
            {
                if (pEl->m_type == eLayerElementType_Instance)
                {
                    CInstance* pInst = ((CLayerInstanceElement*)pEl)->m_pInstance;
                    if (pInst != NULL)
                    {
                        if (pInst->i_deactivated)
                        {
                            break;
                        }
                        if (!pInst->i_marked && pInst->i_visible &&
                            pInst->m_pObject != NULL &&
                            pInst->m_pObject->HasEventRecursive(_PrimaryEvent, _SecondaryEvent))
                        {
                            Perform_Event(pInst, pInst, _PrimaryEvent, _SecondaryEvent);
                        }
                    }
                }
            }

            ExecuteLayerScript(pLayer->m_id, pLayer->m_endScriptID, _PrimaryEvent, _SecondaryEvent);
            ResetLayerShader(pLayer->m_shaderID);
        }
    }
    else
    {
        for (CInstance* pInst = Run_Room->m_Active.m_pLast; pInst != NULL; pInst = pInst->m_pPrev)
        {
            if (!pInst->i_marked && !pInst->i_deactivated && pInst->i_visible)
            {
                if (pInst->m_pObject != NULL &&
                    pInst->m_pObject->HasEventRecursive(_PrimaryEvent, _SecondaryEvent))
                {
                    Perform_Event(pInst, pInst, _PrimaryEvent, _SecondaryEvent);
                }
            }
        }
    }
}

bool ExecutePreDrawEvent(YYRECT* r, int _PrimaryEvent, int _SecondaryEvent, bool _bShouldClear)
{
    g_roomExtents = *r;
    DirtyRoomExtents();

    bool cleared = false;

    if (Run_Room != NULL && Run_Room->m_Layers.m_Count > 0)
    {
        for (CLayer* pLayer = Run_Room->m_Layers.m_pLast; pLayer != NULL; pLayer = pLayer->m_pPrev)
        {
            if (!pLayer->m_visible)
            {
                continue;
            }
            SetLayerShader(pLayer->m_shaderID);
            ExecuteLayerScript(pLayer->m_id, pLayer->m_beginScriptID, _PrimaryEvent, _SecondaryEvent);

            for (CLayerElementBase* pEl = pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
            {
                if (pEl->m_type == eLayerElementType_Instance)
                {
                    CInstance* pInst = ((CLayerInstanceElement*)pEl)->m_pInstance;
                    if (pInst != NULL)
                    {
                        if (pInst->i_deactivated)
                        {
                            break;
                        }
                        if (!pInst->i_marked && pInst->i_visible &&
                            pInst->m_pObject != NULL &&
                            pInst->m_pObject->HasEventRecursive(_PrimaryEvent, _SecondaryEvent))
                        {
                            if (!cleared && _bShouldClear)
                            {
                                GR_Draw_Clear(GR_Window_Get_Color());
                                cleared = true;
                            }
                            Perform_Event(pInst, pInst, _PrimaryEvent, _SecondaryEvent);
                        }
                    }
                }
            }

            ExecuteLayerScript(pLayer->m_id, pLayer->m_endScriptID, _PrimaryEvent, _SecondaryEvent);
            ResetLayerShader(pLayer->m_shaderID);
        }
    }
    else
    {
        for (CInstance* pInst = Run_Room->m_Active.m_pLast; pInst != NULL; pInst = pInst->m_pPrev)
        {
            if (!pInst->i_marked && !pInst->i_deactivated && pInst->i_visible)
            {
                if (pInst->m_pObject != NULL &&
                    pInst->m_pObject->HasEventRecursive(_PrimaryEvent, _SecondaryEvent))
                {
                    if (!cleared && _bShouldClear)
                    {
                        GR_Draw_Clear(GR_Window_Get_Color());
                        cleared = true;
                    }
                    Perform_Event(pInst, pInst, _PrimaryEvent, _SecondaryEvent);
                }
            }
        }
    }

    return cleared;
}

// ============================================================================
// Layer Element Rendering (GMS2)
// ============================================================================

void DrawLayerBackgroundElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerBackgroundElement* _pBackEl)
{
    CBackGM2* pBack = _pBackEl->m_pBackground;
    if (!pBack->visible)
    {
        return;
    }

    CSprite* pSprite = Sprite_Data(pBack->index);
    if (pSprite != NULL)
    {
        float xscale;
        float yscale;
        if (pBack->stretch && Run_Room != NULL)
        {
            xscale = (float)Run_Room->r_width / (float)pSprite->i_w;
            yscale = (float)Run_Room->r_height / (float)pSprite->i_h;
        }
        else
        {
            xscale = pBack->xscale;
            yscale = pBack->yscale;
        }

        int savedXOrig = pSprite->i_xorig;
        int savedYOrig = pSprite->i_yorig;
        pSprite->i_xorig = 0;
        pSprite->i_yorig = 0;

        Sprite_Data(pBack->index)->DrawTiled(
            (int)pBack->image_index,
            _pLayer->m_xoffset,
            _pLayer->m_yoffset,
            xscale,
            yscale,
            pBack->htiled,
            pBack->vtiled,
            (float)_viewrect->left,
            (float)_viewrect->top,
            (float)(_viewrect->right - _viewrect->left),
            (float)(_viewrect->bottom - _viewrect->top),
            (TColor)pBack->blend,
            pBack->alpha);

        pSprite->i_xorig = savedXOrig;
        pSprite->i_yorig = savedYOrig;
    }
    else
    {
        bool useWhiteTex = (g_ActiveUserShader != NULL &&
                            g_SolidWhiteTexturePtr != NULL &&
                            g_SolidWhiteTexturePtr->tex != NULL);

        yyMatrix savedWorld;
        yyMatrix savedView;
        yyMatrix savedProj;
        Graphics::GetMatrix(eM_World, savedWorld.m);
        Graphics::GetMatrix(eM_View, savedView.m);
        Graphics::GetMatrix(eM_Projection, savedProj.m);

        yyMatrix identity;
        identity.Unit();
        Graphics::SetMatrix(eM_World, identity.m);
        Graphics::SetMatrix(eM_View, identity.m);
        Graphics::SetMatrix(eM_Projection, identity.m);

        g_States.SaveStates();
        g_States.SetRenderState(eRenderState_CullMode, 0);

        int    alphaInt = (int)(pBack->alpha * 255.0f);
        uint32 alphaByte;
        if (alphaInt > 255)
        {
            alphaByte = 0xFF000000U;
        }
        else if (alphaInt < 0)
        {
            alphaByte = 0U;
        }
        else
        {
            alphaByte = ((uint32)alphaInt) << 24;
        }
#if defined(_WIN32)
        uint32 blendCol = (uint32)pBack->blend;
        uint32 vertCol  = alphaByte | ((blendCol & 0x0000FFu) << 16) | (blendCol & 0x00FF00u) | ((blendCol >> 16) & 0x0000FFu);
#else
        uint32 vertCol = alphaByte | ((uint32)pBack->blend & 0x00FFFFFFU);
#endif

        if (useWhiteTex)
        {
            sRoomVertTex* pV = (sRoomVertTex*)Graphics::AllocVerts(
                ePrimType_TRISTRIP,
                g_SolidWhiteTexturePtr->tex,
                (int)sizeof(sRoomVertTex),
                4);

            pV[0].u = 0.0f; pV[0].v = 0.0f; pV[0].col = vertCol; pV[0].x = -1.0f; pV[0].y = -1.0f; pV[0].z = 1.0f;
            pV[1].u = 0.0f; pV[1].v = 1.0f; pV[1].col = vertCol; pV[1].x = -1.0f; pV[1].y =  1.0f; pV[1].z = 1.0f;
            pV[2].u = 1.0f; pV[2].v = 0.0f; pV[2].col = vertCol; pV[2].x =  1.0f; pV[2].y = -1.0f; pV[2].z = 1.0f;
            pV[3].u = 1.0f; pV[3].v = 1.0f; pV[3].col = vertCol; pV[3].x =  1.0f; pV[3].y =  1.0f; pV[3].z = 1.0f;
        }
        else
        {
            sRoomVertCol* pV = (sRoomVertCol*)Graphics::AllocVerts(
                ePrimType_TRISTRIP,
                NULL,
                (int)sizeof(sRoomVertCol),
                4);

            pV[0].x = -1.0f; pV[0].y = -1.0f; pV[0].z = 1.0f; pV[0].col = vertCol;
            pV[1].x = -1.0f; pV[1].y =  1.0f; pV[1].z = 1.0f; pV[1].col = vertCol;
            pV[2].x =  1.0f; pV[2].y = -1.0f; pV[2].z = 1.0f; pV[2].col = vertCol;
            pV[3].x =  1.0f; pV[3].y =  1.0f; pV[3].z = 1.0f; pV[3].col = vertCol;
        }

        Graphics::Flush();
        Graphics::SetMatrix(eM_World, savedWorld.m);
        Graphics::SetMatrix(eM_View, savedView.m);
        Graphics::SetMatrix(eM_Projection, savedProj.m);
        g_States.RestoreStates();
    }
}

void DrawLayerInstanceElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerInstanceElement* _pInstEl)
{
    (void)_viewrect;
    (void)_pLayer;
    CInstance* pInst = _pInstEl->m_pInstance;
    if (pInst == NULL || pInst->i_marked || pInst->i_deactivated || !pInst->i_visible || pInst->m_pObject == NULL)
    {
        return;
    }

    if (pInst->m_pObject->HasEventRecursive(EVENT_DRAW, 0))
    {
        CSkeletonSprite::ms_drawInstance = pInst;
        Perform_Event(pInst, pInst, EVENT_DRAW, 0);
        CSkeletonSprite::ms_drawInstance = NULL;
    }
    else
    {
        CSprite* pSprite = Sprite_Data(pInst->i_spriteindex);
        if (pSprite == NULL)
        {
            return;
        }
        CSkeletonSprite::ms_drawInstance = pInst;
        if (pInst->i_imagescalex == 1.0f &&
            pInst->i_imagescaley == 1.0f &&
            pInst->i_imageangle == 0.0f &&
            pInst->i_imageblend == 0xFFFFFF &&
            pInst->i_imagealpha == 1.0f)
        {
            pSprite->DrawSimple((int)floorf(pInst->i_imageindex), pInst->i_x, pInst->i_y);
        }
        else
        {
            pSprite->Draw(
                (int)pInst->i_imageindex,
                pInst->i_x,
                pInst->i_y,
                pInst->i_imagescalex,
                pInst->i_imagescaley,
                pInst->i_imageangle,
                pInst->i_imageblend,
                pInst->i_imagealpha);
        }
        CSkeletonSprite::ms_drawInstance = NULL;
    }
}

void DrawLayerOldTilemapElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerOldTilemapElement* _pOldTilemapEl)
{
    for (CTileSlab* pSlab = _pOldTilemapEl->m_tiles.m_pFirst; pSlab != NULL; pSlab = pSlab->m_pNext)
    {
        for (int i = 0; i < pSlab->m_nTilesUsed; ++i)
        {
            RTile& tile = pSlab->m_Tiles[i];
            if (!tile.visible)
            {
                continue;
            }

            float tx = tile.x;
            float ty = tile.y;
            float tw = (float)tile.w * tile.xscale;
            float th = (float)tile.h * tile.yscale;

            if (Sprite_Exists(tile.index))
            {
                if ((float)_viewrect->right >= fminf(tx, tx + tw) &&
                    (float)_viewrect->bottom >= fminf(ty, ty + th) &&
                    fmaxf(tx, tx + tw) >= (float)_viewrect->left &&
                    fmaxf(ty, ty + th) >= (float)_viewrect->top)
                {
                    CSprite* pSprite = Sprite_Data(tile.index);
                    pSprite->DrawPart(
                        0,
                        (float)tile.xo,
                        (float)tile.yo,
                        (float)tile.w,
                        (float)tile.h,
                        tile.x + _pLayer->m_xoffset,
                        tile.y + _pLayer->m_yoffset,
                        tile.xscale,
                        tile.yscale,
                        (TColor)tile.blend,
                        tile.alpha);
                }
            }
        }
    }
}

void DrawLayerSpriteElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerSpriteElement* _pSpriteEl)
{
    (void)_viewrect;
    if (Sprite_Exists(_pSpriteEl->m_spriteIndex))
    {
        CSprite* pSprite = Sprite_Data(_pSpriteEl->m_spriteIndex);
        pSprite->Draw(
            (int)_pSpriteEl->m_imageIndex,
            _pSpriteEl->m_x + _pLayer->m_xoffset,
            _pSpriteEl->m_y + _pLayer->m_yoffset,
            _pSpriteEl->m_imageScaleX,
            _pSpriteEl->m_imageScaleY,
            _pSpriteEl->m_imageAngle,
            (TColor)_pSpriteEl->m_imageBlend,
            _pSpriteEl->m_imageAlpha);
    }
}

void CalcLayerTilemapParams(
    CBackground* _pBack,
    RTexture**   _ppTex,
    float&       _origU,
    float&       _origV,
    float&       _tileWidth,
    float&       _tileHeight,
    float&       _tileIncU,
    float&       _tileIncV,
    float&       _uscale,
    float&       _vscale,
    bool&        _fastpath)
{
    if (_ppTex == NULL)
    {
        return;
    }

    if (_pBack == NULL)
    {
        *_ppTex = NULL;
        return;
    }

    int      width  = _pBack->GetWidth();
    int      height = _pBack->GetHeight();
    intptr_t texRef = _pBack->GetTexture();

    if (GR_Texture_Exists((int)texRef))
    {
        *_ppTex     = tex_textures.arr[(int)texRef];
        _tileWidth  = (float)_pBack->GetTileWidth() / (float)width;
        _tileHeight = (float)_pBack->GetTileHeight() / (float)height;
        float uSep  = (float)_pBack->GetTileHSep() / (float)width;
        float vSep  = (float)_pBack->GetTileVSep() / (float)height;
        _origU      = uSep;
        _origV      = vSep;
        _tileIncU   = uSep * 2.0f + _tileWidth;
        _tileIncV   = vSep * 2.0f + _tileHeight;
        _uscale     = 1.0f;
        _vscale     = 1.0f;
        _fastpath   = true;
        return;
    }

    if (texRef != -1 && (uint32)texRef >= (uint32)tex_textures.length)
    {
        YYTPageEntry* pTPE = (YYTPageEntry*)texRef;
        if (GR_Texture_Exists((int)pTPE->tp))
        {
            RTexture* pTex = tex_textures.arr[pTPE->tp];
            *_ppTex = pTex;

            if (pTPE->XOffset != 0 || pTPE->YOffset != 0 ||
                pTPE->CropWidth != pTPE->ow || pTPE->CropHeight != pTPE->oh)
            {
                _uscale   = (float)pTPE->w / (float)pTPE->ow;
                _vscale   = (float)pTPE->h / (float)pTPE->oh;
                _fastpath = false;
            }
            else
            {
                _uscale     = (float)pTPE->w / (float)pTPE->CropWidth;
                _vscale     = (float)pTPE->h / (float)pTPE->CropHeight;
                _tileWidth  = (float)_pBack->GetTileWidth() * pTex->wt * _uscale;
                _tileHeight = (float)_pBack->GetTileHeight() * pTex->ht * _vscale;
                float uSep  = (float)_pBack->GetTileHSep() * pTex->wt * _uscale;
                float vSep  = (float)_pBack->GetTileVSep() * pTex->ht * _vscale;
                _origU      = (float)pTPE->x * pTex->wt + uSep;
                _origV      = (float)pTPE->y * pTex->ht + vSep;
                _tileIncU   = uSep * 2.0f + _tileWidth;
                _tileIncV   = vSep * 2.0f + _tileHeight;
                _fastpath   = true;
            }
            return;
        }
    }

    *_ppTex = NULL;
}

void DrawTile(YYRECT* _viewrect, CBackground* _pBack, unsigned int _tiledata, int _frame, float _xpos, float _ypos, float _depth)
{
    if (_viewrect == NULL || _pBack == NULL)
    {
        return;
    }

    RTexture* pTex = NULL;
    float     origU, origV, tileWidth, tileHeight, tileIncU, tileIncV, uscale, vscale;
    bool      fastpath = false;

    CalcLayerTilemapParams(_pBack, &pTex, origU, origV, tileWidth, tileHeight, tileIncU, tileIncV, uscale, vscale, fastpath);
    if (pTex == NULL)
    {
        return;
    }

    float tileW = (float)_pBack->GetTileWidth();
    float tileH = (float)_pBack->GetTileHeight();

    if (fastpath)
    {
        uint32 rawIdx = _tiledata & TileIndex_ShiftedMask;
        if (rawIdx == 0)
        {
            return;
        }
        uint32 animIdx = (uint32)_pBack->GetAnimatedTileIndex((int)rawIdx, _frame);
        if (animIdx == 0)
        {
            return;
        }

        uint32 cols = (uint32)_pBack->GetTileColumns();
        sRoomVertTex* pV = (sRoomVertTex*)Graphics::AllocVerts(ePrimType_TRILIST, pTex->tex, (int)sizeof(sRoomVertTex), 6);

        float u0 = origU + (float)(animIdx % cols) * tileIncU;
        float v0 = origV + (float)(animIdx / cols) * tileIncV;
        float u1 = u0 + tileWidth;
        float v1 = v0 + tileHeight;

        float tl_u = u0, tl_v = v0;
        float tr_u = u1, tr_v = v0;
        float bl_u = u0, bl_v = v1;
        float br_u = u1, br_v = v1;

        if ((_tiledata & (uint32)TileScaleRot_Mask) != 0)
        {
            if ((_tiledata & (uint32)TileMirror_Mask) != 0)
            {
                float tmp = u0; u0 = u1; u1 = tmp;
            }
            if ((_tiledata & (uint32)TileFlip_Mask) != 0)
            {
                float tmp = v0; v0 = v1; v1 = tmp;
            }
            if ((_tiledata & (uint32)TileRotate_Mask) != 0)
            {
                tl_u = u0; tl_v = v1;
                tr_u = u0; tr_v = v0;
                bl_u = u1; bl_v = v1;
                br_u = u1; br_v = v0;
            }
            else
            {
                tl_u = u0; tl_v = v0;
                tr_u = u1; tr_v = v0;
                bl_u = u0; bl_v = v1;
                br_u = u1; br_v = v1;
            }
        }

        pV[0].x = _xpos;         pV[0].y = _ypos;         pV[0].z = _depth; pV[0].u = tl_u; pV[0].v = tl_v; pV[0].col = 0xFFFFFFFFU;
        pV[1].x = _xpos + tileW; pV[1].y = _ypos;         pV[1].z = _depth; pV[1].u = tr_u; pV[1].v = tr_v; pV[1].col = 0xFFFFFFFFU;
        pV[2].x = _xpos;         pV[2].y = _ypos + tileH; pV[2].z = _depth; pV[2].u = bl_u; pV[2].v = bl_v; pV[2].col = 0xFFFFFFFFU;
        pV[3].x = _xpos;         pV[3].y = _ypos + tileH; pV[3].z = _depth; pV[3].u = bl_u; pV[3].v = bl_v; pV[3].col = 0xFFFFFFFFU;
        pV[4].x = _xpos + tileW; pV[4].y = _ypos;         pV[4].z = _depth; pV[4].u = tr_u; pV[4].v = tr_v; pV[4].col = 0xFFFFFFFFU;
        pV[5].x = _xpos + tileW; pV[5].y = _ypos + tileH; pV[5].z = _depth; pV[5].u = br_u; pV[5].v = br_v; pV[5].col = 0xFFFFFFFFU;
    }
    else
    {
        uint32 maskedData = CLayerManager::GetTiledataMask() & _tiledata;
        uint32 rawIdx     = maskedData & TileIndex_ShiftedMask;
        if (rawIdx == 0)
        {
            return;
        }
        uint32 animIdx = (uint32)_pBack->GetAnimatedTileIndex((int)rawIdx, _frame);
        if (animIdx == 0)
        {
            return;
        }

        uint32 cols    = (uint32)_pBack->GetTileColumns();
        float  wScaled = tileW * uscale;
        float  hScaled = tileH * vscale;
        float  hSep    = (float)_pBack->GetTileHSep() * uscale;
        float  vSep    = (float)_pBack->GetTileVSep() * vscale;

        float sx = ((maskedData & (uint32)TileMirror_Mask) != 0) ? -1.0f : 1.0f;
        float sy = ((maskedData & (uint32)TileFlip_Mask) != 0) ? -1.0f : 1.0f;

        float xo = (float)(animIdx % cols) * (hSep * 2.0f + wScaled) + hSep;
        float yo = (float)(animIdx / cols) * (vSep * 2.0f + hScaled) + vSep;

        float halfW = tileW * 0.5f;
        float halfH = tileH * 0.5f;
        float offX;
        float offY;
        float rotAngle = 0.0f;
        if ((maskedData & (uint32)TileRotate_Mask) != 0)
        {
            offX     = halfH + halfH * sy;
            offY     = halfW - halfW * sx;
            rotAngle = -90.0f;
        }
        else
        {
            offX = halfW - halfW * sx;
            offY = halfH - halfH * sy;
        }

        _pBack->DrawGeneral(
            xo, yo, wScaled, hScaled,
            _xpos + offX, _ypos + offY,
            sx * (1.0f / uscale), sy * (1.0f / vscale),
            rotAngle,
            0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU,
            1.0f);
    }
}

void DrawLayerTilemapElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerTilemapElement* _pTilemapEl, float _xpos, float _ypos, float _depth)
{
    if (!Background_Exists(_pTilemapEl->m_backgroundIndex))
    {
        return;
    }

    CBackground* pBack = Background_Data(_pTilemapEl->m_backgroundIndex);
    RTexture*    pTex  = NULL;
    float        origU, origV, tileWidth, tileHeight, tileIncU, tileIncV, uscale, vscale;
    bool         fastpath = false;

    CalcLayerTilemapParams(pBack, &pTex, origU, origV, tileWidth, tileHeight, tileIncU, tileIncV, uscale, vscale, fastpath);

    float startX;
    float startY;
    float zDepth;
    if (_pLayer != NULL)
    {
        startX = _pLayer->m_xoffset + _pTilemapEl->m_x;
        startY = _pLayer->m_yoffset + _pTilemapEl->m_y;
        zDepth = GR_Depth;
    }
    else
    {
        startX = _xpos;
        startY = _ypos;
        zDepth = _depth;
    }

    if (pTex == NULL)
    {
        return;
    }

    uint32 mask = CLayerManager::GetTiledataMask() & _pTilemapEl->m_tiledataMask;

    if (fastpath)
    {
        int maxBatchTiles = Graphics::GetMaxDynamicVertexCount() / 6;
        int iTileW        = pBack->GetTileWidth();
        int iTileH        = pBack->GetTileHeight();

        int x0 = (_viewrect->left - (int)startX) / iTileW;
        int x1 = (_viewrect->right + iTileW - (int)startX) / iTileW;
        int y0 = (_viewrect->top - (int)startY) / iTileH;
        int y1 = (_viewrect->bottom + iTileH - (int)startY) / iTileH;

        if (x0 < 0) x0 = 0;
        if (x1 > _pTilemapEl->m_mapWidth) x1 = _pTilemapEl->m_mapWidth;
        if (y0 < 0) y0 = 0;
        if (y1 > _pTilemapEl->m_mapHeight) y1 = _pTilemapEl->m_mapHeight;

        if (y1 <= y0)
        {
            return;
        }

        float        fTileW         = (float)iTileW;
        float        fTileH         = (float)iTileH;
        uint32       cols           = (uint32)pBack->GetTileColumns();
        int          remainingCells = (x1 - x0) * (y1 - y0);
        int          batchLeft      = 0;
        sRoomVertTex* pV            = NULL;

        for (int ty = y0; ty < y1; ++ty)
        {
            if (x1 <= x0)
            {
                continue;
            }
            float   py0  = startY + (float)ty * fTileH;
            float   py1  = py0 + fTileH;
            uint32* pRow = &_pTilemapEl->m_pTiles[ty * _pTilemapEl->m_mapWidth];

            for (int tx = x0; tx < x1; ++tx)
            {
                uint32 tiledata = mask & pRow[tx];
                uint32 rawIdx   = tiledata & TileIndex_ShiftedMask;
                if (rawIdx != 0)
                {
                    uint32 animIdx = (uint32)pBack->GetAnimatedTileIndex((int)rawIdx, (int)_pTilemapEl->m_frame);
                    if (animIdx != 0)
                    {
                        if (batchLeft == 0)
                        {
                            int allocTiles = (remainingCells <= maxBatchTiles) ? remainingCells : maxBatchTiles;
                            batchLeft      = allocTiles;
                            pV             = (sRoomVertTex*)Graphics::AllocVerts(
                                ePrimType_TRILIST,
                                pTex->tex,
                                (int)sizeof(sRoomVertTex),
                                6 * allocTiles);
                        }

                        float u0 = origU + (float)(animIdx % cols) * tileIncU;
                        float v0 = origV + (float)(animIdx / cols) * tileIncV;
                        float u1 = u0 + tileWidth;
                        float v1 = v0 + tileHeight;

                        float tl_u = u0, tl_v = v0;
                        float tr_u = u1, tr_v = v0;
                        float bl_u = u0, bl_v = v1;
                        float br_u = u1, br_v = v1;

                        if ((tiledata & (uint32)TileScaleRot_Mask) != 0)
                        {
                            if ((tiledata & (uint32)TileMirror_Mask) != 0)
                            {
                                float tmp = u0; u0 = u1; u1 = tmp;
                            }
                            if ((tiledata & (uint32)TileFlip_Mask) != 0)
                            {
                                float tmp = v0; v0 = v1; v1 = tmp;
                            }
                            if ((tiledata & (uint32)TileRotate_Mask) != 0)
                            {
                                tl_u = u0; tl_v = v1;
                                tr_u = u0; tr_v = v0;
                                bl_u = u1; bl_v = v1;
                                br_u = u1; br_v = v0;
                            }
                            else
                            {
                                tl_u = u0; tl_v = v0;
                                tr_u = u1; tr_v = v0;
                                bl_u = u0; bl_v = v1;
                                br_u = u1; br_v = v1;
                            }
                        }

                        float px0 = startX + (float)tx * fTileW;
                        float px1 = px0 + fTileW;

                        pV[0].x = px0; pV[0].y = py0; pV[0].z = zDepth; pV[0].u = tl_u; pV[0].v = tl_v; pV[0].col = 0xFFFFFFFFU;
                        pV[1].x = px1; pV[1].y = py0; pV[1].z = zDepth; pV[1].u = tr_u; pV[1].v = tr_v; pV[1].col = 0xFFFFFFFFU;
                        pV[2].x = px0; pV[2].y = py1; pV[2].z = zDepth; pV[2].u = bl_u; pV[2].v = bl_v; pV[2].col = 0xFFFFFFFFU;
                        pV[3].x = px0; pV[3].y = py1; pV[3].z = zDepth; pV[3].u = bl_u; pV[3].v = bl_v; pV[3].col = 0xFFFFFFFFU;
                        pV[4].x = px1; pV[4].y = py0; pV[4].z = zDepth; pV[4].u = tr_u; pV[4].v = tr_v; pV[4].col = 0xFFFFFFFFU;
                        pV[5].x = px1; pV[5].y = py1; pV[5].z = zDepth; pV[5].u = br_u; pV[5].v = br_v; pV[5].col = 0xFFFFFFFFU;

                        pV += 6;
                        --batchLeft;
                    }
                }
                --remainingCells;
            }
        }

        if (batchLeft > 0)
        {
            Graphics::FreeVerts(6 * batchLeft);
        }
    }
    else if (_pTilemapEl->m_mapHeight > 0)
    {
        float  wScaled = (float)pBack->GetTileWidth() * uscale;
        float  hScaled = (float)pBack->GetTileHeight() * vscale;
        float  hSep    = (float)pBack->GetTileHSep() * uscale;
        float  vSep    = (float)pBack->GetTileVSep() * vscale;
        float  invU    = 1.0f / uscale;
        float  invV    = 1.0f / vscale;
        float  layerOX = (_pLayer != NULL) ? _pLayer->m_xoffset : 0.0f;
        float  layerOY = (_pLayer != NULL) ? _pLayer->m_yoffset : 0.0f;
        uint32 cols    = (uint32)pBack->GetTileColumns();

        for (int ty = 0; ty < _pTilemapEl->m_mapHeight; ++ty)
        {
            int rowBase = ty * _pTilemapEl->m_mapWidth;
            for (int tx = 0; tx < _pTilemapEl->m_mapWidth; ++tx)
            {
                uint32 tiledata = mask & _pTilemapEl->m_pTiles[rowBase + tx];
                uint32 rawIdx   = tiledata & TileIndex_ShiftedMask;
                if (rawIdx != 0)
                {
                    uint32 animIdx = (uint32)pBack->GetAnimatedTileIndex((int)rawIdx, (int)_pTilemapEl->m_frame);
                    if (animIdx != 0)
                    {
                        float xo = (float)(animIdx % cols) * (hSep * 2.0f + wScaled) + hSep;
                        float yo = (float)(animIdx / cols) * (vSep * 2.0f + hScaled) + vSep;

                        float sx = ((tiledata & (uint32)TileMirror_Mask) != 0) ? -1.0f : 1.0f;
                        float sy = ((tiledata & (uint32)TileFlip_Mask) != 0) ? -1.0f : 1.0f;

                        float halfW = (float)pBack->GetTileWidth() * 0.5f;
                        float halfH = (float)pBack->GetTileHeight() * 0.5f;
                        float offX;
                        float offY;
                        float rotAngle = 0.0f;
                        if ((tiledata & (uint32)TileRotate_Mask) != 0)
                        {
                            offX     = halfH + halfH * sy;
                            offY     = halfW - halfW * sx;
                            rotAngle = -90.0f;
                        }
                        else
                        {
                            offX = halfW - halfW * sx;
                            offY = halfH - halfH * sy;
                        }

                        pBack->DrawGeneral(
                            xo, yo, wScaled, hScaled,
                            (float)(tx * pBack->GetTileWidth()) + startX + offX + layerOX,
                            (float)(ty * pBack->GetTileHeight()) + startY + offY + layerOY,
                            sx * invU, sy * invV,
                            rotAngle,
                            0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU,
                            1.0f);
                    }
                }
            }
        }
    }
}

void DrawLayerParticleElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerParticleElement* _pParticleEl)
{
    (void)_viewrect;
    (void)_pLayer;
    ParticleSystem_AutoDraw(_pParticleEl->m_systemID);
}

void DrawLayerTileElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerTileElement* _pTileEl)
{
    if (!_pTileEl->m_visible)
    {
        return;
    }

    float tx = _pTileEl->m_x;
    float ty = _pTileEl->m_y;
    float tw = (float)_pTileEl->m_w * _pTileEl->m_imageScaleX;
    float th = (float)_pTileEl->m_h * _pTileEl->m_imageScaleY;

    if (Sprite_Exists(_pTileEl->m_index))
    {
        if ((float)_viewrect->right >= fminf(tx, tx + tw) &&
            (float)_viewrect->bottom >= fminf(ty, ty + th) &&
            fmaxf(tx, tx + tw) >= (float)_viewrect->left &&
            fmaxf(ty, ty + th) >= (float)_viewrect->top)
        {
            CSprite* pSprite = Sprite_Data(_pTileEl->m_index);
            pSprite->DrawPart(
                0,
                (float)_pTileEl->m_xo,
                (float)_pTileEl->m_yo,
                (float)_pTileEl->m_w,
                (float)_pTileEl->m_h,
                _pTileEl->m_x + _pLayer->m_xoffset,
                _pTileEl->m_y + _pLayer->m_yoffset,
                _pTileEl->m_imageScaleX,
                _pTileEl->m_imageScaleY,
                (TColor)_pTileEl->m_imageBlend,
                _pTileEl->m_imageAlpha);
        }
    }
}

void DrawRoomLayers(YYRECT* _viewrect)
{
    if (Run_Room == NULL)
    {
        return;
    }

    for (CLayer* pLayer = Run_Room->m_Layers.m_pLast; pLayer != NULL; pLayer = pLayer->m_pPrev)
    {
        if (!pLayer->m_visible)
        {
            continue;
        }

        int depth = CLayerManager::IsDepthForced() ? CLayerManager::GetForcedDepth() : pLayer->m_depth;
        GR_3D_Set_Depth((float)depth);

        SetLayerShader(pLayer->m_shaderID);
        ExecuteLayerScript(pLayer->m_id, pLayer->m_beginScriptID, EVENT_DRAW, 0);

        for (CLayerElementBase* pEl = pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
        {
            switch (pEl->m_type)
            {
            case eLayerElementType_Background:
                DrawLayerBackgroundElement(_viewrect, pLayer, (CLayerBackgroundElement*)pEl);
                break;
            case eLayerElementType_Instance:
            {
                CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)pEl;
                if (pInstEl->m_pInstance != NULL && pInstEl->m_pInstance->i_deactivated)
                {
                    goto done_elements;
                }
                DrawLayerInstanceElement(_viewrect, pLayer, pInstEl);
                break;
            }
            case eLayerElementType_OldTilemap:
                DrawLayerOldTilemapElement(_viewrect, pLayer, (CLayerOldTilemapElement*)pEl);
                break;
            case eLayerElementType_Sprite:
                DrawLayerSpriteElement(_viewrect, pLayer, (CLayerSpriteElement*)pEl);
                break;
            case eLayerElementType_Tilemap:
                DrawLayerTilemapElement(_viewrect, pLayer, (CLayerTilemapElement*)pEl, 0.0f, 0.0f, 0.0f);
                break;
            case eLayerElementType_ParticleSystem:
                DrawLayerParticleElement(_viewrect, pLayer, (CLayerParticleElement*)pEl);
                break;
            case eLayerElementType_Tile:
                DrawLayerTileElement(_viewrect, pLayer, (CLayerTileElement*)pEl);
                break;
            default:
                break;
            }
        }

    done_elements:
        ExecuteLayerScript(pLayer->m_id, pLayer->m_endScriptID, EVENT_DRAW, 0);
        ResetLayerShader(pLayer->m_shaderID);
    }

    Graphics::Flush();
}

// ============================================================================
// DrawTheRoom & Draw_Room_SetSize
// ============================================================================

void DrawTheRoom(YYRECT* r)
{
    if (g_bProfile)
    {
        g_Profiler.Push(6, 13);
    }

    g_roomExtents = *r;
    DirtyRoomExtents();

    uint32 clearFlags = (GR_3DMode || g_isZeus) ? eClearFlags_ClearZBuffer : eClearFlags_ClearNone;
    TColor clearCol   = 0;
    bool   doClear    = (GR_3DMode || g_isZeus);

    if (Run_Room->r_showcolor)
    {
        clearCol    = Run_Room->r_color | 0xFF000000U;
        clearFlags |= eClearFlags_ClearColour;
        doClear     = true;
    }

    if (doClear)
    {
        Graphics::Clear(clearCol, 1.0f, 0, (eClearFlags)(clearFlags | eClearFlags_ClearZBuffer | eClearFlags_ClearStencil));
    }

    ExecuteDrawEvent(r, EVENT_DRAW, 72); // ev_draw_begin

    if (Run_Room != NULL && Run_Room->m_Layers.m_Count > 0)
    {
        DrawRoomLayers(r);
    }
    else
    {
        GR_3D_Set_Depth(12000.0f);
        for (int i = 0; i < MAX_BACKGROUND; ++i)
        {
            CBackGM* pBack = Run_Room->r_background[i];
            if (pBack->visible && !pBack->foreground && Background_Exists(pBack->index))
            {
                Background_Data(pBack->index)->DrawTiled(
                    pBack->x, pBack->y,
                    pBack->xscale, pBack->yscale,
                    pBack->htiled, pBack->vtiled,
                    (float)r->left, (float)r->top,
                    (float)(r->right - r->left), (float)(r->bottom - r->top),
                    (uint32)pBack->blend, pBack->alpha);
            }
        }

        float partDepth = ParticleSystem_LargestDepth();
        if (Run_Room->r_tnumb != 0)
        {
            DoSlowDrawRoom(r);
        }
        else if (Run_Room->m_Active.m_Count != 0 && partDepth > -1000000000.0f)
        {
            DrawInstancesParticlesOnly(r);
        }
        else if (Run_Room->m_Active.m_Count == 0 || partDepth > -1000000000.0f)
        {
            DoSlowDrawRoom(r);
        }
        else
        {
            DrawInstancesOnly(r);
        }

        GR_3D_Set_Depth(-12000.0f);
        for (int i = 0; i < MAX_BACKGROUND; ++i)
        {
            CBackGM* pBack = Run_Room->r_background[i];
            if (pBack->visible && pBack->foreground && Background_Exists(pBack->index))
            {
                Background_Data(pBack->index)->DrawTiled(
                    pBack->x, pBack->y,
                    pBack->xscale, pBack->yscale,
                    pBack->htiled, pBack->vtiled,
                    (float)r->left, (float)r->top,
                    (float)(r->right - r->left), (float)(r->bottom - r->top),
                    (uint32)pBack->blend, pBack->alpha);
            }
        }

        GR_3D_Set_Depth(-13000.0f);
    }

    ExecuteDrawEvent(r, EVENT_DRAW, 73); // ev_draw_end

    if (g_bProfile)
    {
        g_Profiler.Pop();
    }
}

void Draw_Room_SetSize()
{
    int w;
    int h;

    if (Run_Room->r_enableviews)
    {
        w = 8;
        h = 8;
        for (int i = 0; i < MAX_VIEW; ++i)
        {
            CViewGM* pView = Run_Room->r_view[i];
            if (pView->visible)
            {
                if (w < pView->xport + pView->wport) w = pView->xport + pView->wport;
                if (h < pView->yport + pView->hport) h = pView->yport + pView->hport;
            }
        }
    }
    else
    {
        w = Run_Room->r_width;
        h = Run_Room->r_height;
    }

    if (w > Graphics_DisplayWidth())  w = Graphics_DisplayWidth();
    if (h > Graphics_DisplayHeight()) h = Graphics_DisplayHeight();

    if (w != GR_Window_Get_Region_Width() || h != GR_Window_Get_Region_Height())
    {
        GR_D3D_Set_Region(w, h);
    }
}

// ============================================================================
// Hardware cursor, application surface aspect adjustment, GUI transform & Draw_Room
// ============================================================================

void DrawHardwareCursor(float _X, float _Y, float _alpha)
{
    sRoomVertTex* pV = (sRoomVertTex*)Graphics::AllocVerts(
        ePrimType_TRILIST,
        (void*)g_MouseCursor,
        (int)sizeof(sRoomVertTex),
        6);

    uint32 aByte = (uint32)(_alpha * 255.0f);
    uint32 vCol  = (aByte << 24) | 0x00FFFFFFU;

    pV[0].x = _X - 32.0f; pV[0].y = _Y - 32.0f; pV[0].z = 1.0f; pV[0].u = 0.0f; pV[0].v = 0.0f; pV[0].col = vCol;
    pV[1].x = _X + 32.0f; pV[1].y = _Y - 32.0f; pV[1].z = 1.0f; pV[1].u = 1.0f; pV[1].v = 0.0f; pV[1].col = vCol;
    pV[2].x = _X + 32.0f; pV[2].y = _Y + 32.0f; pV[2].z = 1.0f; pV[2].u = 1.0f; pV[2].v = 1.0f; pV[2].col = vCol;
    pV[3].x = _X + 32.0f; pV[3].y = _Y + 32.0f; pV[3].z = 1.0f; pV[3].u = 1.0f; pV[3].v = 1.0f; pV[3].col = vCol;
    pV[4].x = _X - 32.0f; pV[4].y = _Y + 32.0f; pV[4].z = 1.0f; pV[4].u = 0.0f; pV[4].v = 1.0f; pV[4].col = vCol;
    pV[5].x = _X - 32.0f; pV[5].y = _Y - 32.0f; pV[5].z = 1.0f; pV[5].u = 0.0f; pV[5].v = 0.0f; pV[5].col = vCol;
}

void RenderSurface_AspectAdjusted(
    int  _surface_id,
    int  _dx,
    int  _dy,
    int  _dw,
    int  _dh,
    bool _maintain_aspect,
    bool _interpolate,
    bool _override_states)
{
    (void)_interpolate;
    Graphics::Flush();

    int texID = GR_Surface_Get_Texture(_surface_id);
    if (GR_Texture_Get_Surface(texID) == NULL)
    {
        return;
    }

    int surfW = GR_Surface_Get_Width(_surface_id);
    int surfH = GR_Surface_Get_Height(_surface_id);

    if (_override_states)
    {
        Graphics::SetRenderState(eRenderState_CullMode, 0);
        Graphics::SetRenderState(eRenderState_ZEnable, 0);
        Graphics::SetRenderState(eRenderState_Lighting, 0);
        Graphics::SetRenderState(eRenderState_FogEnable, 0);
        Graphics::SetRenderState(eRenderState_AlphaBlendEnable, 0);
        Graphics::SetRenderState(eRenderState_AlphaTestEnable, 0);
        Graphics::SetRenderState(eRenderState_StencilEnable, 0);
    }

    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = (float)_dw;
    float y1 = (float)_dh;

    if (_maintain_aspect)
    {
        float aspect = (float)surfW / (float)surfH;
        float fitH   = (float)_dw / aspect;
        if ((float)_dh > fitH)
        {
            float scaledH = ((float)surfH / (float)surfW) * (float)_dw;
            x0 = 0.0f;
            y0 = ((float)_dh - scaledH) * 0.5f;
            y1 = scaledH + y0;
        }
        else if (fitH > (float)_dh)
        {
            float scaledW = aspect * (float)_dh;
            y0 = 0.0f;
            x0 = ((float)_dw - scaledW) * 0.5f;
            x1 = scaledW + x0;
        }
    }

    GR_Surface_DrawStretched(
        g_ApplicationSurface,
        (float)_dx + x0,
        (float)_dy + y0,
        x1 - x0,
        y1 - y0,
        0x00FFFFFFU,
        1.0f);

    Graphics::Flush();

    if (_override_states)
    {
        g_WindowClientX = (int)x0;
        g_WindowClientY = 0;
        g_Display_x1    = (int)x0;
        g_Display_x2    = (int)x1;
        g_Display_y1    = 0;
        g_Display_y2    = g_DeviceHeight;
        g_States.Force();
    }
}

void CalcGUITransformMat(yyMatrix& _guiMat, yyMatrix& _invGuiMat, float& _sx, float& _sy, float& _tx, float& _ty)
{
    _guiMat.Unit();
    _invGuiMat.Unit();

    int width  = g_GUI_Width;
    int height = g_GUI_Height;
    if (width < 0)
    {
        width = (g_ApplicationSurface == kInvalidAppSurface)
            ? g_DeviceWidth
            : GR_Surface_Get_Width(g_ApplicationSurface);
    }
    if (height < 0)
    {
        height = (g_ApplicationSurface == kInvalidAppSurface)
            ? g_DeviceHeight
            : GR_Surface_Get_Height(g_ApplicationSurface);
    }

    int left, top, right, bottom;
    Get_FullScreenOffset(left, top, right, bottom);

    if (g_GUI_Maximise)
    {
        float halfW = floorf((float)g_DeviceWidth * 0.5f);
        float halfH = floorf((float)g_DeviceHeight * 0.5f);
        float ox    = (g_GUI_Xoffset == 2147483648.0f) ? 0.0f : g_GUI_Xoffset;
        float oy    = (g_GUI_Yoffset == 2147483648.0f) ? 0.0f : g_GUI_Yoffset;

        _tx = ox - halfW;
        _ty = oy - halfH;
        _sx = g_GUI_X_Scale;
        _sy = g_GUI_Y_Scale;
    }
    else
    {
        float fw = (float)(right - left);
        float fh = (float)(bottom - top);
        _sx = fw / (float)width;
        _sy = fh / (float)height;
        _tx = -floorf(fw * 0.5f);
        _ty = -floorf(fh * 0.5f);
    }

    _guiMat.Scale(_sx, _sy, 1.0f);
    _guiMat.Translation(_tx, _ty, 1.0f);

    float invSx = 1.0f / _sx;
    float invSy = 1.0f / _sy;
    _invGuiMat.Scale(invSx, invSy, 1.0f);
    _invGuiMat.Translation(
        -((float)g_DeviceWidth * 0.5f + _tx) / _sx,
        -((float)g_DeviceHeight * 0.5f + _ty) / _sy,
        -1.0f);
}

void Calc_GUI_Scale()
{
    yyMatrix guiMat;
    float    sx, sy, tx, ty;
    CalcGUITransformMat(guiMat, g_ScreenToGUITransform, sx, sy, tx, ty);
    Graphics::SetMatrix(eM_View, guiMat.m);

    g_roomExtents.left   = (int)floorf((-(float)g_DeviceWidth * 0.5f - tx) / sx);
    g_roomExtents.right  = (int)ceilf(((float)g_DeviceWidth * 0.5f - tx) / sx);
    g_roomExtents.top    = (int)floorf((-(float)g_DeviceHeight * 0.5f - ty) / sy);
    g_roomExtents.bottom = (int)ceilf(((float)g_DeviceHeight * 0.5f - ty) / sy);
    DirtyRoomExtents();
}

void Draw_Room()
{
    if (g_bProfile)
    {
        g_Profiler.Push(6, 12);
    }

    if (g_AppSurfaceEnabled)
    {
        if (!g_bUsingAppSurface)
        {
            g_ApplicationWidth  = g_OldApplicationWidth;
            g_ApplicationHeight = g_OldApplicationHeight;
        }
        if (g_ApplicationSurface < 0 || !GR_Surface_Exists(g_ApplicationSurface))
        {
            g_creatingApplicationSurface = true;
            g_ApplicationSurface         = GR_Surface_Create(g_ApplicationWidth, g_ApplicationHeight, -1);
            g_creatingApplicationSurface = false;
            wind_regionwidth             = g_ApplicationWidth;
            wind_regionheight            = g_ApplicationHeight;
        }
        if (g_NewApplicationSize)
        {
            g_NewApplicationSize = false;
            GR_Surface_Resize(g_ApplicationSurface, g_NewApplicationWidth, g_NewApplicationHeight);
            g_ApplicationWidth  = g_NewApplicationWidth;
            g_ApplicationHeight = g_NewApplicationHeight;
        }
    }
    else
    {
        g_ApplicationWidth  = g_DeviceWidth;
        g_ApplicationHeight = g_DeviceHeight;
        if (GR_Surface_Exists(g_ApplicationSurface))
        {
            GR_Surface_Free(g_ApplicationSurface, true);
            g_ApplicationSurface = kInvalidAppSurface;
        }
    }

    g_bUsingAppSurface = g_AppSurfaceEnabled;

    bool saved3D = GR_3DMode;
    if (g_isZeus)
    {
        GR_3DMode = false;
    }

    YYRECT r;
    r.left   = 0;
    r.top    = 0;
    r.right  = g_DeviceWidth;
    r.bottom = g_DeviceHeight;

    GR_D3D_Set_View_Port(0, 0, g_DeviceWidth, g_DeviceHeight);
    if (g_isZeus)
    {
        UpdateDefaultCamera(0.0f, 0.0f, (float)g_DeviceWidth, (float)g_DeviceHeight, 0.0f);
    }
    else
    {
        GR_D3D_Set_View_Area(0.0f, 0.0f, (float)g_DeviceWidth, (float)g_DeviceHeight, 0.0f);
    }

    g_DisplayScaleX = 1.0f;
    g_DisplayScaleY = 1.0f;

    bool shouldClearBuf = Run_Room->r_cleardisplaybuffer && g_bUsingAppSurface;
    bool preDrawCleared = ExecutePreDrawEvent(&r, EVENT_DRAW, 76, shouldClearBuf); // 76 = ev_draw_pre

    if (g_isZeus)
    {
        GR_3DMode = saved3D;
    }

    if (g_bUsingAppSurface)
    {
        YYGML_surface_set_target_ext(0, g_ApplicationSurface);
    }

    UpdateViews();

    bool needPostClear = !preDrawCleared && shouldClearBuf;

    if (Run_Room == NULL || Run_Room->m_Layers.m_Count == 0)
    {
        Run_Room->SortTiles();
    }

    g_CurrViewSurfaceTexture = NULL;

    if (Run_Room->r_enableviews)
    {
        if (Run_Room->r_clearscreen)
        {
            GR_Draw_Clear(GR_Window_Get_Color());
        }

        for (int i = 0; i < MAX_VIEW; ++i)
        {
            Current_View = i;
            CViewGM* pView = Run_Room->r_view[i];
            if (!pView->visible)
            {
                continue;
            }

            float savedScaleX = g_DisplayScaleX;
            float savedScaleY = g_DisplayScaleY;
            g_CurrViewSurfaceTexture = NULL;

            if (pView->SurfaceID != -1 && GR_Surface_Exists(pView->SurfaceID))
            {
                Graphics::Flush();
                YYGML_surface_set_target_ext(0, pView->SurfaceID);
                int surfTex = GR_Surface_Get_Texture(pView->SurfaceID);
                g_CurrViewSurfaceTexture = GR_Texture_Get_Surface(surfTex);
                RSurface* pSurf = GR_Surface_Get(pView->SurfaceID);
                GR_D3D_Set_View_Port(0, 0, pSurf->w, pSurf->h);
            }
            else
            {
                GR_D3D_Set_View_Port(
                    (int)((float)pView->xport * g_DisplayScaleX),
                    (int)((float)pView->yport * g_DisplayScaleY),
                    (int)((float)pView->wport * g_DisplayScaleX),
                    (int)((float)pView->hport * g_DisplayScaleY));
            }

            if (g_isZeus)
            {
                g_CM.SetActiveCamera(pView->cameraID);
                CCamera* pCam = g_CM.GetActiveCamera();
                if (pCam != NULL)
                {
                    pCam->Begin();
                    pCam->ApplyMatrices();
                }
            }
            else
            {
                GR_D3D_Set_View_Area(pView->xview, pView->yview, pView->wview, pView->hview, pView->angle);
            }

            r = g_roomExtents;
            DrawTheRoom(&r);

            if (g_CurrViewSurfaceTexture != NULL)
            {
                g_CurrViewSurfaceTexture = NULL;
                YYGML_surface_reset_target();
            }

            g_DisplayScaleX = savedScaleX;
            g_DisplayScaleY = savedScaleY;

            if (g_isZeus)
            {
                CCamera* pCam = g_CM.GetActiveCamera();
                if (pCam != NULL)
                {
                    pCam->End();
                }
                g_CM.SetActiveCamera(-1);
            }
        }

        Graphics::Flush();
    }
    else
    {
        Current_View = 0;
        Graphics::Flush();
        GR_D3D_Set_View_Port(0, 0, g_ApplicationWidth, g_ApplicationHeight);

        if (g_isZeus)
        {
            UpdateDefaultCamera(0.0f, 0.0f, (float)Run_Room->r_width, (float)Run_Room->r_height, 0.0f);
        }
        else
        {
            GR_D3D_Set_View_Area(0.0f, 0.0f, (float)Run_Room->r_width, (float)Run_Room->r_height, 0.0f);
        }

        r = g_roomExtents;
        DrawTheRoom(&r);
    }

    if (g_bUsingAppSurface)
    {
        YYGML_surface_reset_target();
    }

    bool prev3D = GR_3DMode;
    GR_3DMode   = false;

    r.left   = 0;
    r.top    = 0;
    r.right  = g_DeviceWidth;
    r.bottom = g_DeviceHeight;

    GR_D3D_Set_View_Port(0, 0, g_DeviceWidth, g_DeviceHeight);
    GR_D3D_Set_View_Area(0.0f, 0.0f, (float)g_DeviceWidth, (float)g_DeviceHeight, 0.0f);

    float prevScaleX = g_DisplayScaleX;
    float prevScaleY = g_DisplayScaleY;
    g_DisplayScaleX  = 1.0f;
    g_DisplayScaleY  = 1.0f;

    if (needPostClear)
    {
        GR_Draw_Clear(GR_Window_Get_Color());
    }

    ExecuteDrawEvent(&r, EVENT_DRAW, 77); // ev_draw_post

    if (StackSP != 0)
    {
        Error_Show("Unbalanced surface stack. You MUST use surface_reset_target() for each set.", false);
    }
    else
    {
        g_DisplayScaleX = prevScaleX;
        g_DisplayScaleY = prevScaleY;

        if (g_isZeus)
        {
            GR_3D_Set_Depth(0.0f);
        }

        if (g_Application_Surface_Autodraw && g_bUsingAppSurface)
        {
            if (g_Which)
            {
                RenderSurface_AspectAdjusted(
                    g_ApplicationSurface,
                    0,
                    0,
                    g_DeviceWidth,
                    g_DeviceHeight,
                    g_KeepAspectRatio,
                    false,
                    true);
            }
            else
            {
                GR_Surface_DrawStretched(
                    g_ApplicationSurface,
                    0.0f,
                    0.0f,
                    (float)g_DeviceWidth,
                    (float)g_DeviceHeight,
                    0x00FFFFFFU,
                    1.0f);
            }
        }

        GR_3DMode = prev3D;
        bool prevPerspective = set_perspective;
        GR_3D_Set_Mode(false);
        if (!g_isZeus)
        {
            GR_3D_Set_Depth(0.0f);
        }

        g_InGUI_Zone = true;
        SetGuiView();
        r = g_roomExtents;
        ExecuteDrawEvent(&r, EVENT_DRAW, 74); // ev_gui_begin
        ExecuteDrawEvent(&r, EVENT_DRAW, 64); // ev_gui
        ExecuteDrawEvent(&r, EVENT_DRAW, 75); // ev_gui_end
        g_InGUI_Zone = false;

        CSprite* pCursor = Sprite_Data(Cursor_Sprite);
        if (pCursor != NULL)
        {
            yyMatrix cursorView;
            cursorView.SetTranslation(-(float)g_DeviceWidth * 0.5f, -(float)g_DeviceHeight * 0.5f, 16000.0f);
            Graphics::SetMatrix(eM_View, cursorView.m);

            bool prevIgnoreCull = CSprite::GetCull();
            CSprite::SetIgnoreCull(true);
            pCursor->Draw(
                Cursor_Subimage,
                (float)g_MousePosX[0],
                (float)g_MousePosY[0],
                1.0f,
                1.0f,
                0.0f,
                0x00FFFFFFU,
                1.0f);
            CSprite::SetIgnoreCull(prevIgnoreCull);
        }

        GR_3D_Set_Mode(prev3D);
        set_perspective = prevPerspective;
        Current_View    = 0;
    }

    if (g_bProfile)
    {
        g_Profiler.Pop();
    }
}

void SetGuiView()
{
    GR_D3D_Set_View_Port(0, 0, g_DeviceWidth, g_DeviceHeight);

    yyMatrix projMat;
    projMat.Unit();
    yyMatrix::OrthoLH(&projMat, (float)g_DeviceWidth, (float)(g_RenderTargetActive * -g_DeviceHeight), 1.0f, 32000.0f);
    Graphics::SetMatrix(eM_Projection, projMat.m);

    yyMatrix guiMat;
    float    sx, sy, tx, ty;
    CalcGUITransformMat(guiMat, g_ScreenToGUITransform, sx, sy, tx, ty);
    Graphics::SetMatrix(eM_View, guiMat.m);

    g_roomExtents.left   = (int)floorf((-(float)g_DeviceWidth * 0.5f - tx) / sx);
    g_roomExtents.right  = (int)ceilf(((float)g_DeviceWidth * 0.5f - tx) / sx);
    g_roomExtents.top    = (int)floorf((-(float)g_DeviceHeight * 0.5f - ty) / sy);
    g_roomExtents.bottom = (int)ceilf(((float)g_DeviceHeight * 0.5f - ty) / sy);
    DirtyRoomExtents();
}
