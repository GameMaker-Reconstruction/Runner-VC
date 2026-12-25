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
    int      m_ID;
    yyMatrix m_projMat;
    yyMatrix m_viewMat;
    yyMatrix m_viewProjMat;
    yyMatrix m_invProjMat;
    yyMatrix m_invViewMat;
    yyMatrix m_invViewProjMat;
    float    m_viewX;
    float    m_viewY;
    float    m_viewWidth;
    float    m_viewHeight;
    float    m_viewSpeedX;
    float    m_viewSpeedY;
    float    m_viewBorderX;
    float    m_viewBorderY;
    float    m_viewAngle;
    union
    {
        int m_targetInstance;
        int m_lastFrameUsed;
    };
    int      m_beginScriptID;
    int      m_endScriptID;
    int      m_updateScriptID;
    bool     m_is2D;
    bool     m_isViewDirty;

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

// ============================================================================
// CCameraManager (Files/Graphics/Graphics_Support.h:209, sizeof == 0x20 / 32B)
// ============================================================================
class CCameraManager
{
public:
    int        m_currCameraID;
    CCamera*   m_activeCamera;
    CInstance* m_pScriptInstance;
    CCamera**  m_cameras;
    CCamera**  m_roomcameras;
    int        m_cameraListSize;
    int        m_cameraListCurr;
    int        m_lastCamPos;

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

extern CCameraManager g_CM;

#endif // __GRAPHICS_SUPPORT_H__
