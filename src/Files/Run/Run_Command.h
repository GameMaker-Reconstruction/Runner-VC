#ifndef __RUN_COMMAND_H__
#define __RUN_COMMAND_H__

// ============================================================================
// Files/Run/Run_Command.h
// Runtime collision query commands, instance movement/bouncing/creation/
// destruction helpers, room navigation commands, screenshot, and zip
// extraction.
// ============================================================================

#include "Platform/common.h"

class CInstance;
class CObjectGM;
class CDS_List;

// ============================================================================
// Fast collision dispatch mode (Files/Run/Run_Command.h:173)
// ============================================================================

enum
{
    COLLISION_NONE_POSSIBLE          = -1,
    COLLISION_USE_TREE_COLLISION     = 1,
    COLLISION_USE_ORIGINAL_COLLISION = 2,
};

// ============================================================================
// Global query scratch state (defined in Files/Run/Run_Command.cpp)
// ============================================================================

extern CInstance* s_instancePtr;
extern CDS_List*  s_instanceList;

// ============================================================================
// Collision & instance query commands
// ============================================================================

int        ShouldUseFastCollision(int objectind, CObjectGM** pObj);

CInstance* Command_CollisionPoint(CInstance* inst, float x, float y, int objectind, bool prec, bool notme, CDS_List* list = NULL);
CInstance* Command_CollisionRectangle(CInstance* inst, float x1, float y1, float x2, float y2, int objectind, bool prec, bool notme, CDS_List* list = NULL);
CInstance* Command_CollisionEllipse(CInstance* inst, float x1, float y1, float x2, float y2, int objectind, bool prec, bool notme, CDS_List* list = NULL);
CInstance* Command_CollisionLine(CInstance* inst, float x1, float y1, float x2, float y2, int objectind, bool prec, bool notme, CDS_List* list = NULL);

int        Command_InstanceNumber(int objectind);
CInstance* Command_InstancePosition(float x, float y, int objectind, CDS_List* list = NULL);
CInstance* Command_InstanceNearest(float x, float y, int objectind);
CInstance* Command_InstanceFurthest(float x, float y, int objectind);
CInstance* Command_InstancePlace(CInstance* inst, float x, float y, int objectind, CDS_List* list = NULL);

bool       Command_IsEmpty(CInstance* inst, float x, float y);
bool       Command_IsFree(CInstance* inst, float x, float y);
bool       Command_IsMeeting(CInstance* inst, int objectind, float x, float y);

// ============================================================================
// Movement, contact, and bounce commands
// ============================================================================

void       Command_Snap(CInstance* inst, float hsnap, float vsnap);
void       Command_Wrap(CInstance* inst, bool hor, bool vert);
void       Command_MoveTowards(CInstance* inst, float x, float y, float speed);
bool       Contact_TestFree(CInstance* inst, float x, float y, bool useall);
void       Command_MoveContact(CInstance* inst, float dir, float maxdist, bool useall);
void       Command_MoveOutside(CInstance* inst, float dir, float maxdist, bool useall);
bool       Bounce_Test(CInstance* inst, float x, float y, bool useall);
void       Command_Bounce(CInstance* inst, bool advanced, bool useall);

// ============================================================================
// Instance lifecycle, room transition, screenshot, and archive commands
// ============================================================================

CInstance* Command_Create(int objectind, float x, float y);
CInstance* Command_Create_Depth(int objectind, float x, float y, int depth);
CInstance* Command_Create_Layer(int objectind, float x, float y, int _layerID);
CInstance* Command_Create_Layer(int objectind, float x, float y, const char* _layerName);
void       Command_Destroy(CInstance* inst);
void       Command_Change(CInstance* inst, int objectind, bool performevents);
void       Command_DestroyAt(float x, float y);
void       Command_ChangeAt(float x, float y, int objectind, bool performevents);
bool       Command_ObjectAt(float x, float y, int objectind);
void       Command_SetSprite(CInstance* inst, int spriteind);

void       Command_GotoRoom(int room, int trans = 0);
void       Command_PreviousRoom(int trans = 0);
void       Command_NextRoom(int trans = 0);
void       Command_CurrentRoom(int trans = 0);
void       Command_EndGame();
void       Command_RestartGame();

void       Command_ScreenShot(String fname);
int        Command_Unzip(String _fname, String _targetDir, int _maxFileNames, int _fileNameStrLen, char* _fileNamesExtracted);

#endif // __RUN_COMMAND_H__
