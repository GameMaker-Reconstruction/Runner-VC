#ifndef __VARIABLE_BUILTIN_H__
#define __VARIABLE_BUILTIN_H__

// ============================================================================
// Files/Variable/Variable_BuiltIn.h
// Declares all built-in GML global and instance variable getter (GV_*) and
// setter (SV_*) callbacks, async/event-data globals, and built-in variable
// registration entry points.
// ============================================================================

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"

class CInstance;

// ============================================================================
// Globals owned by Variable_BuiltIn.cpp
// ============================================================================

extern int g_nStartGlobalVariables;
extern int g_HTTP_AsyncLoad;
extern int g_Generic_EventData;
extern int g_IAP_EventData;

// ============================================================================
// Initialization & helper entry points
// ============================================================================

void INITIALIZE_Variable_BuiltIn();
void InitLocalVariables();
void InitGlobalVariables();
void CreateNameFile();
void SetWorkingDirectory();
void CreateDirectoryWithTrailingSlash(RValue* _pVal, const char* _pDir);
bool CheckPhysicsError(CInstance* _inst, bool _checkobj, bool _checkworld);

// ============================================================================
// Built-in global variable getters (GV_*)
// ============================================================================

bool GV_ArgumentRelative(CInstance* inst, int ind, RValue* val);
bool GV_Argument(CInstance* inst, int ind, RValue* val);
bool GV_ArgumentCount(CInstance* inst, int ind, RValue* val);
bool GV_DebugMode(CInstance* inst, int ind, RValue* val);
bool GV_PointerInvalid(CInstance* inst, int ind, RValue* val);
bool GV_PointerNull(CInstance* inst, int ind, RValue* val);
bool GV_Undefined(CInstance* inst, int ind, RValue* val);

bool GV_Argument0(CInstance* inst, int ind, RValue* val);
bool GV_Argument1(CInstance* inst, int ind, RValue* val);
bool GV_Argument2(CInstance* inst, int ind, RValue* val);
bool GV_Argument3(CInstance* inst, int ind, RValue* val);
bool GV_Argument4(CInstance* inst, int ind, RValue* val);
bool GV_Argument5(CInstance* inst, int ind, RValue* val);
bool GV_Argument6(CInstance* inst, int ind, RValue* val);
bool GV_Argument7(CInstance* inst, int ind, RValue* val);
bool GV_Argument8(CInstance* inst, int ind, RValue* val);
bool GV_Argument9(CInstance* inst, int ind, RValue* val);
bool GV_Argument10(CInstance* inst, int ind, RValue* val);
bool GV_Argument11(CInstance* inst, int ind, RValue* val);
bool GV_Argument12(CInstance* inst, int ind, RValue* val);
bool GV_Argument13(CInstance* inst, int ind, RValue* val);
bool GV_Argument14(CInstance* inst, int ind, RValue* val);
bool GV_Argument15(CInstance* inst, int ind, RValue* val);

bool GV_Room(CInstance* inst, int ind, RValue* val);
bool GV_RoomFirst(CInstance* inst, int ind, RValue* val);
bool GV_RoomLast(CInstance* inst, int ind, RValue* val);
bool GV_TransitionKind(CInstance* inst, int ind, RValue* val);
bool GV_TransitionSteps(CInstance* inst, int ind, RValue* val);
bool GV_Score(CInstance* inst, int ind, RValue* val);
bool GV_Lives(CInstance* inst, int ind, RValue* val);
bool GV_Health(CInstance* inst, int ind, RValue* val);
bool GV_GameDisplayName(CInstance* inst, int ind, RValue* val);
bool GV_GameProjectName(CInstance* inst, int ind, RValue* val);
bool GV_GameId(CInstance* inst, int ind, RValue* val);
bool GV_GameGuId(CInstance* inst, int ind, RValue* val);
bool GV_ProgramDirectory(CInstance* inst, int ind, RValue* val);
bool GV_WorkingDirectory(CInstance* inst, int ind, RValue* val);
bool GV_SaveDirectory(CInstance* inst, int ind, RValue* val);
bool GV_TempDirectory(CInstance* inst, int ind, RValue* val);
bool GV_InstanceCount(CInstance* inst, int ind, RValue* val);
bool GV_InstanceId(CInstance* inst, int ind, RValue* val);

bool GV_RoomWidth(CInstance* inst, int ind, RValue* val);
bool GV_RoomHeight(CInstance* inst, int ind, RValue* val);
bool GV_RoomCaption(CInstance* inst, int ind, RValue* val);
bool GV_RoomSpeed(CInstance* inst, int ind, RValue* val);
bool GV_RoomPersistent(CInstance* inst, int ind, RValue* val);

bool GV_BackgroundColor(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundShowColor(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundVisible(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundForeground(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundIndex(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundX(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundY(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundWidth(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundHeight(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundHTiled(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundVTiled(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundXScale(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundYScale(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundHSpeed(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundVSpeed(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundBlend(CInstance* inst, int ind, RValue* val);
bool GV_BackgroundAlpha(CInstance* inst, int ind, RValue* val);

bool GV_ViewEnabled(CInstance* inst, int ind, RValue* val);
bool GV_ViewCurrent(CInstance* inst, int ind, RValue* val);
bool GV_ViewVisible(CInstance* inst, int ind, RValue* val);
bool GV_ViewXview(CInstance* inst, int ind, RValue* val);
bool GV_ViewYview(CInstance* inst, int ind, RValue* val);
bool GV_ViewWview(CInstance* inst, int ind, RValue* val);
bool GV_ViewHview(CInstance* inst, int ind, RValue* val);
bool GV_ViewXport(CInstance* inst, int ind, RValue* val);
bool GV_ViewYport(CInstance* inst, int ind, RValue* val);
bool GV_ViewWport(CInstance* inst, int ind, RValue* val);
bool GV_ViewHport(CInstance* inst, int ind, RValue* val);
bool GV_ViewAngle(CInstance* inst, int ind, RValue* val);
bool GV_ViewHBorder(CInstance* inst, int ind, RValue* val);
bool GV_ViewVBorder(CInstance* inst, int ind, RValue* val);
bool GV_ViewHSpeed(CInstance* inst, int ind, RValue* val);
bool GV_ViewVspeed(CInstance* inst, int ind, RValue* val);
bool GV_ViewObject(CInstance* inst, int ind, RValue* val);
bool GV_ViewSurfaceID(CInstance* inst, int ind, RValue* val);
bool GV_ViewCamera(CInstance* inst, int ind, RValue* val);

bool GV_MouseX(CInstance* inst, int ind, RValue* val);
bool GV_MouseY(CInstance* inst, int ind, RValue* val);
bool GV_MouseButton(CInstance* inst, int ind, RValue* val);
bool GV_MouseLastButton(CInstance* inst, int ind, RValue* val);
bool GV_KeyboardKey(CInstance* inst, int ind, RValue* val);
bool GV_KeyboardLastKey(CInstance* inst, int ind, RValue* val);
bool GV_KeyboardLastChar(CInstance* inst, int ind, RValue* val);
bool GV_KeyboardString(CInstance* inst, int ind, RValue* val);

bool GV_ShowScore(CInstance* inst, int ind, RValue* val);
bool GV_ShowLives(CInstance* inst, int ind, RValue* val);
bool GV_ShowHealth(CInstance* inst, int ind, RValue* val);
bool GV_CaptionScore(CInstance* inst, int ind, RValue* val);
bool GV_CaptionLives(CInstance* inst, int ind, RValue* val);
bool GV_CaptionHealth(CInstance* inst, int ind, RValue* val);
bool GV_CursorSprite(CInstance* inst, int ind, RValue* val);
bool GV_FontTexturePageSize(CInstance* inst, int ind, RValue* val);

bool GV_Fps(CInstance* inst, int ind, RValue* val);
bool GV_FpsReal(CInstance* inst, int ind, RValue* val);
bool GV_CurrentTime(CInstance* inst, int ind, RValue* val);
bool GV_CurrentYear(CInstance* inst, int ind, RValue* val);
bool GV_CurrentMonth(CInstance* inst, int ind, RValue* val);
bool GV_CurrentDay(CInstance* inst, int ind, RValue* val);
bool GV_CurrentWeekday(CInstance* inst, int ind, RValue* val);
bool GV_CurrentHour(CInstance* inst, int ind, RValue* val);
bool GV_CurrentMinute(CInstance* inst, int ind, RValue* val);
bool GV_CurrentSecond(CInstance* inst, int ind, RValue* val);

bool GV_EventType(CInstance* inst, int ind, RValue* val);
bool GV_EventNumber(CInstance* inst, int ind, RValue* val);
bool GV_EventObject(CInstance* inst, int ind, RValue* val);
bool GV_EventAction(CInstance* inst, int ind, RValue* val);
bool GV_SecureMode(CInstance* inst, int ind, RValue* val);
bool GV_ErrorOccurred(CInstance* inst, int ind, RValue* val);
bool GV_ErrorLast(CInstance* inst, int ind, RValue* val);
bool GV_GamemakerRegistered(CInstance* inst, int ind, RValue* val);
bool GV_ApplicationSurface(CInstance* inst, int ind, RValue* val);

// ============================================================================
// Built-in global variable setters (SV_*)
// ============================================================================

bool SV_Argument(CInstance* inst, int ind, RValue* val);
bool SV_Argument0(CInstance* inst, int ind, RValue* val);
bool SV_Argument1(CInstance* inst, int ind, RValue* val);
bool SV_Argument2(CInstance* inst, int ind, RValue* val);
bool SV_Argument3(CInstance* inst, int ind, RValue* val);
bool SV_Argument4(CInstance* inst, int ind, RValue* val);
bool SV_Argument5(CInstance* inst, int ind, RValue* val);
bool SV_Argument6(CInstance* inst, int ind, RValue* val);
bool SV_Argument7(CInstance* inst, int ind, RValue* val);
bool SV_Argument8(CInstance* inst, int ind, RValue* val);
bool SV_Argument9(CInstance* inst, int ind, RValue* val);
bool SV_Argument10(CInstance* inst, int ind, RValue* val);
bool SV_Argument11(CInstance* inst, int ind, RValue* val);
bool SV_Argument12(CInstance* inst, int ind, RValue* val);
bool SV_Argument13(CInstance* inst, int ind, RValue* val);
bool SV_Argument14(CInstance* inst, int ind, RValue* val);
bool SV_Argument15(CInstance* inst, int ind, RValue* val);

bool SV_Room(CInstance* inst, int ind, RValue* val);
bool SV_TransitionKind(CInstance* inst, int ind, RValue* val);
bool SV_TransitionSteps(CInstance* inst, int ind, RValue* val);
bool SV_Score(CInstance* inst, int ind, RValue* val);
bool SV_Lives(CInstance* inst, int ind, RValue* val);
bool SV_Health(CInstance* inst, int ind, RValue* val);

bool SV_RoomHeight(CInstance* inst, int ind, RValue* val);
bool SV_RoomWidth(CInstance* inst, int ind, RValue* val);
bool SV_RoomCaption(CInstance* inst, int ind, RValue* val);
bool SV_RoomSpeed(CInstance* inst, int ind, RValue* val);
bool SV_RoomPersistent(CInstance* inst, int ind, RValue* val);

bool SV_BackgroundColor(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundShowColor(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundVisible(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundForeground(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundIndex(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundX(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundY(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundHTiled(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundVTiled(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundXScale(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundYScale(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundHSpeed(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundVSpeed(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundBlend(CInstance* inst, int ind, RValue* val);
bool SV_BackgroundAlpha(CInstance* inst, int ind, RValue* val);

bool SV_ViewEnabled(CInstance* inst, int ind, RValue* val);
bool SV_ViewVisible(CInstance* inst, int ind, RValue* val);
bool SV_ViewXview(CInstance* inst, int ind, RValue* val);
bool SV_ViewYview(CInstance* inst, int ind, RValue* val);
bool SV_ViewWview(CInstance* inst, int ind, RValue* val);
bool SV_ViewHview(CInstance* inst, int ind, RValue* val);
bool SV_ViewXport(CInstance* inst, int ind, RValue* val);
bool SV_ViewYport(CInstance* inst, int ind, RValue* val);
bool SV_ViewWport(CInstance* inst, int ind, RValue* val);
bool SV_ViewHport(CInstance* inst, int ind, RValue* val);
bool SV_ViewAngle(CInstance* inst, int ind, RValue* val);
bool SV_ViewHBorder(CInstance* inst, int ind, RValue* val);
bool SV_ViewVBorder(CInstance* inst, int ind, RValue* val);
bool SV_ViewHSpeed(CInstance* inst, int ind, RValue* val);
bool SV_ViewVSpeed(CInstance* inst, int ind, RValue* val);
bool SV_ViewObject(CInstance* inst, int ind, RValue* val);
bool SV_ViewSurfaceID(CInstance* inst, int ind, RValue* val);
bool SV_ViewCamera(CInstance* inst, int ind, RValue* val);

bool SV_MouseLastButton(CInstance* inst, int ind, RValue* val);
bool SV_MouseButton(CInstance* inst, int ind, RValue* val);
bool SV_KeyboardLastKey(CInstance* inst, int ind, RValue* val);
bool SV_KeyboardKey(CInstance* inst, int ind, RValue* val);
bool SV_KeyboardLastChar(CInstance* inst, int ind, RValue* val);
bool SV_KeyboardString(CInstance* inst, int ind, RValue* val);

bool SV_ShowScore(CInstance* inst, int ind, RValue* val);
bool SV_ShowLives(CInstance* inst, int ind, RValue* val);
bool SV_ShowHealth(CInstance* inst, int ind, RValue* val);
bool SV_CaptionScore(CInstance* inst, int ind, RValue* val);
bool SV_CaptionLives(CInstance* inst, int ind, RValue* val);
bool SV_CaptionHealth(CInstance* inst, int ind, RValue* val);
bool SV_CursorSprite(CInstance* inst, int ind, RValue* val);
bool SV_FontTexturePageSize(CInstance* inst, int ind, RValue* val);
bool SV_ErrorOccurred(CInstance* inst, int ind, RValue* val);
bool SV_ErrorLast(CInstance* inst, int ind, RValue* val);

// ============================================================================
// Built-in instance variable getters (GV_*)
// ============================================================================

bool GV_X(CInstance* inst, int ind, RValue* val);
bool GV_Y(CInstance* inst, int ind, RValue* val);
bool GV_XPrevious(CInstance* inst, int ind, RValue* val);
bool GV_YPrevious(CInstance* inst, int ind, RValue* val);
bool GV_XStart(CInstance* inst, int ind, RValue* val);
bool GV_YStart(CInstance* inst, int ind, RValue* val);
bool GV_Hspeed(CInstance* inst, int ind, RValue* val);
bool GV_Vspeed(CInstance* inst, int ind, RValue* val);
bool GV_Direction(CInstance* inst, int ind, RValue* val);
bool GV_Speed(CInstance* inst, int ind, RValue* val);
bool GV_Friction(CInstance* inst, int ind, RValue* val);
bool GV_Gravity(CInstance* inst, int ind, RValue* val);
bool GV_GravityDir(CInstance* inst, int ind, RValue* val);
bool GV_Id(CInstance* inst, int ind, RValue* val);
bool GV_Alarm(CInstance* inst, int ind, RValue* val);
bool GV_Solid(CInstance* inst, int ind, RValue* val);
bool GV_Visible(CInstance* inst, int ind, RValue* val);
bool GV_Persistent(CInstance* inst, int ind, RValue* val);
bool GV_ObjectIndex(CInstance* inst, int ind, RValue* val);
bool GV_Depth(CInstance* inst, int ind, RValue* val);
bool GV_Bbl(CInstance* inst, int ind, RValue* val);
bool GV_Bbr(CInstance* inst, int ind, RValue* val);
bool GV_Bbb(CInstance* inst, int ind, RValue* val);
bool GV_Bbt(CInstance* inst, int ind, RValue* val);
bool GV_SpriteIndex(CInstance* inst, int ind, RValue* val);
bool GV_ImageIndex(CInstance* inst, int ind, RValue* val);
bool GV_ImageSingle(CInstance* inst, int ind, RValue* val);
bool GV_ImageNumber(CInstance* inst, int ind, RValue* val);
bool GV_SpriteWidth(CInstance* inst, int ind, RValue* val);
bool GV_SpriteHeight(CInstance* inst, int ind, RValue* val);
bool GV_SpriteXOffset(CInstance* inst, int ind, RValue* val);
bool GV_SpriteYOffset(CInstance* inst, int ind, RValue* val);
bool GV_ImageXScale(CInstance* inst, int ind, RValue* val);
bool GV_ImageYScale(CInstance* inst, int ind, RValue* val);
bool GV_ImageAngle(CInstance* inst, int ind, RValue* val);
bool GV_ImageAlpha(CInstance* inst, int ind, RValue* val);
bool GV_ImageBlend(CInstance* inst, int ind, RValue* val);
bool GV_ImageSpeed(CInstance* inst, int ind, RValue* val);
bool GV_MaskIndex(CInstance* inst, int ind, RValue* val);
bool GV_PathIndex(CInstance* inst, int ind, RValue* val);
bool GV_PathPosition(CInstance* inst, int ind, RValue* val);
bool GV_PathPositionPrevious(CInstance* inst, int ind, RValue* val);
bool GV_PathSpeed(CInstance* inst, int ind, RValue* val);
bool GV_PathScale(CInstance* inst, int ind, RValue* val);
bool GV_PathOrientation(CInstance* inst, int ind, RValue* val);
bool GV_PathEndAction(CInstance* inst, int ind, RValue* val);
bool GV_TimelineIndex(CInstance* inst, int ind, RValue* val);
bool GV_TimelinePosition(CInstance* inst, int ind, RValue* val);
bool GV_TimelineSpeed(CInstance* inst, int ind, RValue* val);
bool GV_TimelineRunning(CInstance* inst, int ind, RValue* val);
bool GV_TimelineLoop(CInstance* inst, int ind, RValue* val);
bool GV_AsyncLoad(CInstance* inst, int ind, RValue* val);
bool GV_EventData(CInstance* inst, int ind, RValue* val);
bool GV_IAPEventData(CInstance* inst, int ind, RValue* val);

bool GV_PhysicsMass(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsInertia(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsAngularVelocity(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsAngle(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsPositionX(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsPositionY(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsLinearVelocityX(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsLinearVelocityY(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsSpeedX(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsSpeedY(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsSpeed(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsAngularDamping(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsLinearDamping(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsCOM_X(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsCOM_Y(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsBodyDynamic(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsBodyKinematic(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsBullet(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsBodySleeping(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsPositionXPrevious(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsPositionYPrevious(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsCollisionPointCount(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsCollisionPositionX(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsCollisionPositionY(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsCollisionNormalX(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsCollisionNormalY(CInstance* inst, int ind, RValue* val);
bool GV_GetDisplayAA(CInstance* inst, int ind, RValue* val);
bool GV_GetDeltaTime(CInstance* inst, int ind, RValue* val);
bool GV_GetWebGLEnabled(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsFixedRotation(CInstance* inst, int ind, RValue* val);
bool GV_PhysicsActive(CInstance* inst, int ind, RValue* val);
bool GV_Layer(CInstance* inst, int ind, RValue* val);

// ============================================================================
// Built-in instance variable setters (SV_*)
// ============================================================================

bool SV_X(CInstance* inst, int ind, RValue* val);
bool SV_Y(CInstance* inst, int ind, RValue* val);
bool SV_XPrevious(CInstance* inst, int ind, RValue* val);
bool SV_YPrevious(CInstance* inst, int ind, RValue* val);
bool SV_XStart(CInstance* inst, int ind, RValue* val);
bool SV_YStart(CInstance* inst, int ind, RValue* val);
bool SV_HSpeed(CInstance* inst, int ind, RValue* val);
bool SV_VSpeed(CInstance* inst, int ind, RValue* val);
bool SV_Direction(CInstance* inst, int ind, RValue* val);
bool SV_Speed(CInstance* inst, int ind, RValue* val);
bool SV_Friction(CInstance* inst, int ind, RValue* val);
bool SV_Gravity(CInstance* inst, int ind, RValue* val);
bool SV_GravityDir(CInstance* inst, int ind, RValue* val);
bool SV_Alarm(CInstance* inst, int ind, RValue* val);
bool SV_Solid(CInstance* inst, int ind, RValue* val);
bool SV_Visible(CInstance* inst, int ind, RValue* val);
bool SV_Persistent(CInstance* inst, int ind, RValue* val);
bool SV_Depth(CInstance* inst, int ind, RValue* val);
bool SV_SpriteIndex(CInstance* inst, int ind, RValue* val);
bool SV_ImageIndex(CInstance* inst, int ind, RValue* val);
bool SV_ImageSingle(CInstance* inst, int ind, RValue* val);
bool SV_ImageXScale(CInstance* inst, int ind, RValue* val);
bool SV_ImageYScale(CInstance* inst, int ind, RValue* val);
bool SV_ImageAngle(CInstance* inst, int ind, RValue* val);
bool SV_ImageAlpha(CInstance* inst, int ind, RValue* val);
bool SV_ImageBlend(CInstance* inst, int ind, RValue* val);
bool SV_ImageSpeed(CInstance* inst, int ind, RValue* val);
bool SV_MaskIndex(CInstance* inst, int ind, RValue* val);
bool SV_PathPosition(CInstance* inst, int ind, RValue* val);
bool SV_PathPositionPrevious(CInstance* inst, int ind, RValue* val);
bool SV_PathSpeed(CInstance* inst, int ind, RValue* val);
bool SV_PathScale(CInstance* inst, int ind, RValue* val);
bool SV_PathOrientation(CInstance* inst, int ind, RValue* val);
bool SV_PathEndAction(CInstance* inst, int ind, RValue* val);
bool SV_TimelineIndex(CInstance* inst, int ind, RValue* val);
bool SV_TimelinePosition(CInstance* inst, int ind, RValue* val);
bool SV_TimelineSpeed(CInstance* inst, int ind, RValue* val);
bool SV_TimelineRunning(CInstance* inst, int ind, RValue* val);
bool SV_TimelineLoop(CInstance* inst, int ind, RValue* val);

bool SV_PhysicsAngularVelocity(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsAngle(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsPositionX(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsPositionY(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsLinearVelocityX(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsLinearVelocityY(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsSpeedX(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsSpeedY(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsAngularDamping(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsLinearDamping(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsBullet(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsFixedRotation(CInstance* inst, int ind, RValue* val);
bool SV_PhysicsActive(CInstance* inst, int ind, RValue* val);
bool SV_Layer(CInstance* inst, int ind, RValue* val);

#endif // __VARIABLE_BUILTIN_H__
