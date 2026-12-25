#ifndef __GRAPHICS_SUPPORT_H__
#define __GRAPHICS_SUPPORT_H__

// ============================================================================
// Files/Graphics/Graphics_Support.h
// Color conversion helpers, BMP/PNG image export utilities, and the GMS2/Zeus
// camera system (CCamera, CCameraManager, g_CM).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"

typedef unsigned int TColor;

// Forward declarations
class  IBuffer;
class  CInstance;
struct YYRoomView;
struct RValue;

// ============================================================================
// Color conversion & image export helpers (Files/Graphics/Graphics_Support.cpp)
// ============================================================================

unsigned int ConvertAlpha(float _alpha);
TColor       GR_RGBA_To_D3DColor(int _red, int _green, int _blue, unsigned int _alpha);
TColor       GR_Color_To_D3DColor(TColor _col, unsigned int _alpha);
TColor       GR_D3DColor_Change_Alpha(TColor _col, unsigned int _alpha);
TColor       GR_D3DColor_To_Color(TColor _col);
TColor       GR_Color_Merge(TColor _col1, TColor _col2, float _lerp);

char*        CreateBMP(void* _pBuffer, int _width, int _height, int* out_pFileSize, int _bytesPerPixel);
bool         WritePNG32(char* _pFilename, void* _pBuffer, int _width, int _height);

void         SerializeMatrix(yyMatrix* _m, IBuffer* _buffer);
void         DeSerializeMatrix(yyMatrix* _m, IBuffer* _buffer);

// ============================================================================
// CCamera (Files/Graphics/Graphics_Support.h:77, sizeof == 0x1bc / 444 bytes)
// ============================================================================
class CCamera
{
public:
    /* +0x0000 */ int      m_ID;
    /* +0x0004 */ yyMatrix m_projMat;
    /* +0x0044 */ yyMatrix m_viewMat;
    /* +0x0084 */ yyMatrix m_viewProjMat;
    /* +0x00c4 */ yyMatrix m_invProjMat;
    /* +0x0104 */ yyMatrix m_invViewMat;
    /* +0x0144 */ yyMatrix m_invViewProjMat;
    /* +0x0184 */ float    m_viewX;
    /* +0x0188 */ float    m_viewY;
    /* +0x018c */ float    m_viewWidth;
    /* +0x0190 */ float    m_viewHeight;
    /* +0x0194 */ float    m_viewSpeedX;
    /* +0x0198 */ float    m_viewSpeedY;
    /* +0x019c */ float    m_viewBorderX;
    /* +0x01a0 */ float    m_viewBorderY;
    /* +0x01a4 */ float    m_viewAngle;
    /* +0x01a8 */ union
    {
        int m_targetInstance;
        int m_lastFrameUsed;
    };
    /* +0x01ac */ int      m_beginScriptID;
    /* +0x01b0 */ int      m_endScriptID;
    /* +0x01b4 */ int      m_updateScriptID;
    /* +0x01b8 */ bool     m_is2D;
    /* +0x01b9 */ bool     m_isViewDirty;

    CCamera();
    ~CCamera();

    void      ApplyMatrices();

    void      Begin();
    void      End();
    void      CameraUpdate();

    void      SetID(int _id);
    int       GetID();

    void      SetProjMat(yyMatrix& _mat);
    yyMatrix  GetProjMat();
    void      SetViewMat(yyMatrix& _mat);
    yyMatrix  GetViewMat();
    yyMatrix  GetViewProjMat();
    yyMatrix  GetInvProjMat();
    yyMatrix  GetInvViewMat();
    yyMatrix  GetInvViewProjMat();

    void      SetViewX(float _viewX);
    float     GetViewX();
    void      SetViewY(float _viewY);
    float     GetViewY();
    void      SetViewWidth(float _width);
    float     GetViewWidth();
    void      SetViewHeight(float _height);
    float     GetViewHeight();
    void      SetViewSpeedX(float _speed);
    float     GetViewSpeedX();
    void      SetViewSpeedY(float _speed);
    float     GetViewSpeedY();
    void      SetViewBorderX(float _border);
    float     GetViewBorderX();
    void      SetViewBorderY(float _border);
    float     GetViewBorderY();

    void      SetViewAngle(float _angle);
    float     GetViewAngle();

    void      SetTargetInstance(int _instance);
    int       GetTargetInstance();

    void      SetCachedFrame(int _frame) { m_lastFrameUsed = _frame; }
    int       GetCachedFrame()           { return m_lastFrameUsed; }

    void      SetBeginScript(int _scriptID);
    int       GetBeginScript();
    void      SetEndScript(int _scriptID);
    int       GetEndScript();
    void      SetUpdateScript(int _scriptID);
    int       GetUpdateScript();

    void      SetViewDirty();
    bool      IsViewDirty();

    bool      IsOrthoProj();
    bool      Is2D();
    yyVector3 GetCamPos();
    yyVector3 GetCamDir();
    yyVector3 GetCamUp();
    yyVector3 GetCamRight();

    void      Build2DView(float _targX, float _targY);
    void      Build3DView(float _targX, float _targY);

    void      Serialize(IBuffer* _buffer);
    void      DeSerialize(IBuffer* _buffer);

    void      CopyFrom(CCamera* _pFrom);

private:
    void      ExecuteScript(int _scriptID);
    void      Update2D();
};

YY_LAYOUT_ASSERT(sizeof(CCamera) == 444,                        "CCamera size mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_ID)             == 0x0000, "CCamera::m_ID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_projMat)        == 0x0004, "CCamera::m_projMat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewMat)        == 0x0044, "CCamera::m_viewMat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewProjMat)    == 0x0084, "CCamera::m_viewProjMat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_invProjMat)     == 0x00c4, "CCamera::m_invProjMat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_invViewMat)     == 0x0104, "CCamera::m_invViewMat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_invViewProjMat) == 0x0144, "CCamera::m_invViewProjMat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewX)          == 0x0184, "CCamera::m_viewX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewY)          == 0x0188, "CCamera::m_viewY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewWidth)      == 0x018c, "CCamera::m_viewWidth offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewHeight)     == 0x0190, "CCamera::m_viewHeight offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewSpeedX)     == 0x0194, "CCamera::m_viewSpeedX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewSpeedY)     == 0x0198, "CCamera::m_viewSpeedY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewBorderX)    == 0x019c, "CCamera::m_viewBorderX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewBorderY)    == 0x01a0, "CCamera::m_viewBorderY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_viewAngle)      == 0x01a4, "CCamera::m_viewAngle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_targetInstance) == 0x01a8, "CCamera::m_targetInstance offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_lastFrameUsed)  == 0x01a8, "CCamera::m_lastFrameUsed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_beginScriptID)  == 0x01ac, "CCamera::m_beginScriptID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_endScriptID)    == 0x01b0, "CCamera::m_endScriptID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_updateScriptID) == 0x01b4, "CCamera::m_updateScriptID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_is2D)           == 0x01b8, "CCamera::m_is2D offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCamera, m_isViewDirty)    == 0x01b9, "CCamera::m_isViewDirty offset mismatch");

// ============================================================================
// CCameraManager (Files/Graphics/Graphics_Support.h:209, sizeof == 0x20 / 32B)
// ============================================================================
class CCameraManager
{
public:
    /* +0x0000 */ int        m_currCameraID;
    /* +0x0004 */ CCamera*   m_activeCamera;
    /* +0x0008 */ CInstance* m_pScriptInstance;
    /* +0x000c */ CCamera**  m_cameras;
    /* +0x0010 */ CCamera**  m_roomcameras;
    /* +0x0014 */ int        m_cameraListSize;
    /* +0x0018 */ int        m_cameraListCurr;
    /* +0x001c */ int        m_lastCamPos;

    CCameraManager();
    ~CCameraManager();

    void       Clean();
    void       SetupGMLFunctions();

    CCamera*   CreateCamera();
    CCamera*   CreateCameraFromView(YYRoomView* _pView);
    CCamera*   CloneCamera(int _id);
    void       DestroyCamera(int _id);
    CCamera*   GetCamera(int _id);

    void       SetActiveCamera(int _id);
    CCamera*   GetActiveCamera();

    void       StartRoom();
    void       EndRoom();

    CInstance* GetScriptInstance() { return m_pScriptInstance; }

    void       Serialize(IBuffer* _buffer);
    bool       DeSerialize(IBuffer* _buffer);

private:
    void       AddCameraToList(CCamera* _pCam, int _cameraID = -1);
    int        FindCameraInList(int _id);
    void       BuildRoomCameraList();
};

YY_LAYOUT_ASSERT(sizeof(CCameraManager) == 32,                         "CCameraManager size mismatch");
YY_LAYOUT_ASSERT(offsetof(CCameraManager, m_currCameraID)    == 0x00,  "CCameraManager::m_currCameraID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCameraManager, m_activeCamera)    == 0x04,  "CCameraManager::m_activeCamera offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCameraManager, m_pScriptInstance) == 0x08,  "CCameraManager::m_pScriptInstance offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCameraManager, m_cameras)         == 0x0c,  "CCameraManager::m_cameras offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCameraManager, m_roomcameras)     == 0x10,  "CCameraManager::m_roomcameras offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCameraManager, m_cameraListSize)  == 0x14,  "CCameraManager::m_cameraListSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCameraManager, m_cameraListCurr)  == 0x18,  "CCameraManager::m_cameraListCurr offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CCameraManager, m_lastCamPos)      == 0x1c,  "CCameraManager::m_lastCamPos offset mismatch");

extern CCameraManager g_CM;

#endif // __GRAPHICS_SUPPORT_H__
