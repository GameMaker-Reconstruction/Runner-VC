#ifndef __ROOM_DRAW_H__
#define __ROOM_DRAW_H__

// ============================================================================
// Files/Room/Room_Draw.h
// Declares room, layer, tilemap, view, camera, and GUI rendering entry points
// and shared display/GUI transform globals.
// ============================================================================

#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "yoyo_types.h"

class CRoom;
class CLayer;
class CLayerBackgroundElement;
class CLayerInstanceElement;
class CLayerOldTilemapElement;
class CLayerSpriteElement;
class CLayerTilemapElement;
class CLayerParticleElement;
class CLayerTileElement;
class CCamera;
class CBackground;
struct RTexture;

// ============================================================================
// Exported globals owned by Room_Draw.cpp
// ============================================================================

extern YYRECT   g_roomExtents;
extern YYRECT   g_transRoomExtents;
extern bool     g_transRoomExtentsDirty;

extern float    g_DisplayScaleX;
extern float    g_DisplayScaleY;
extern int      g_DisplayOffsetX;
extern int      g_DisplayOffsetY;

extern int      g_GUI_Width;
extern int      g_GUI_Height;
extern bool     g_GUI_Maximise;
extern float    g_GUI_Xoffset;
extern float    g_GUI_Yoffset;
extern float    g_GUI_X_Scale;
extern float    g_GUI_Y_Scale;
extern bool     g_InGUI_Zone;
extern yyMatrix g_ScreenToGUITransform;

extern int      g_DefaultCameraID;
extern CCamera  CachedDefaultCameras[16];
extern int      col;
extern bool     g_creatingApplicationSurface;
extern bool     g_Which;

// ============================================================================
// Rendering & view/camera functions owned by Room_Draw.cpp
// ============================================================================

void     CreateDefaultCamera();
void     CacheCamera(CCamera* CamToCache);
CCamera* FindCachedCamera(float x, float y, float w, float h, float angle);
void     UpdateDefaultCamera(float x, float y, float w, float h, float angle);
void     UpdateViews();

void     DoSlowDrawRoom(YYRECT* r);
void     DrawInstancesParticlesOnly(YYRECT* r);
void     DrawInstancesOnly(YYRECT* r);

void     SetLayerShader(int _shaderID);
void     ResetLayerShader(int _shaderID);
void     ExecuteLayerScript(int _layerID, int _scriptID, int _etype, int _enumb);
void     ExecuteDrawEvent(YYRECT* r, int _PrimaryEvent, int _SecondaryEvent);
bool     ExecutePreDrawEvent(YYRECT* r, int _PrimaryEvent, int _SecondaryEvent, bool _bShouldClear);

void     DrawLayerBackgroundElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerBackgroundElement* _pBackEl);
void     DrawLayerInstanceElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerInstanceElement* _pInstEl);
void     DrawLayerOldTilemapElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerOldTilemapElement* _pOldTilemapEl);
void     DrawLayerSpriteElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerSpriteElement* _pSpriteEl);
void     CalcLayerTilemapParams(CBackground* _pBack, RTexture** _ppTex, float& _origU, float& _origV, float& _tileWidth, float& _tileHeight, float& _tileIncU, float& _tileIncV, float& _uscale, float& _vscale, bool& _fastpath);
void     DrawTile(YYRECT* _viewrect, CBackground* _pBack, unsigned int _tiledata, int _frame, float _xpos, float _ypos, float _depth);
void     DrawLayerTilemapElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerTilemapElement* _pTilemapEl, float _xpos, float _ypos, float _depth);
void     DrawLayerParticleElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerParticleElement* _pParticleEl);
void     DrawLayerTileElement(YYRECT* _viewrect, CLayer* _pLayer, CLayerTileElement* _pTileEl);
void     DrawRoomLayers(YYRECT* _viewrect);
void     DrawTheRoom(YYRECT* r);

void     Draw_Room_SetSize();
void     DrawHardwareCursor(float _X, float _Y, float _alpha);
void     RenderSurface_AspectAdjusted(int _surface_id, int _dx, int _dy, int _dw, int _dh, bool _maintain_aspect, bool _interpolate, bool _override_states);
void     CalcGUITransformMat(yyMatrix& _guiMat, yyMatrix& _invGuiMat, float& _sx, float& _sy, float& _tx, float& _ty);
void     Calc_GUI_Scale();
void     Draw_Room();
void     SetGuiView();

#endif // __ROOM_DRAW_H__
