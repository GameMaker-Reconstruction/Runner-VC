#ifndef __RUNNER_FORM_H__
#define __RUNNER_FORM_H__

// ============================================================================
// Files/Runner/Runner_Form.h
// WAD / IFF loader globals, bytecode patching, graphics/game bootstrap, and
// platform-specific Runner_FormM hooks.
// ============================================================================

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Runner/YYFile.h"

class IniFile;
class YYObjectBase;

// ============================================================================
// Globals owned by Files/Runner/Runner_Form.cpp
// ============================================================================

extern SLLVMVars*        g_pLLVMVars;
extern PFUNC_SetLLVMVar  g_pSetLLVMVar;
extern YYGMS2HeaderData* g_pGMS2Header;

extern int               g_DefaultOrient_landscape;
extern int               g_DefaultOrient_landscapeFlipped;
extern int               g_DefaultOrient_portrait;
extern int               g_DefaultOrient_portraitFlipped;

extern char*             g_pGameProjectName;
extern char*             g_pGameDisplayName;

extern bool              g_fYYC;

extern uint8*            g_pWADBaseAddress;
extern uint8*            g_pDEBUGBaseAddress;
extern uint8*            g_pWADEndAddress;
extern int               g_DebugBuild;
extern int               g_DebugWad;
extern const char*       g_pGameFileName;
extern const char*       g_pGameININame;
extern const char*       g_pGameDBGName;
extern char*             g_pDebugFile;
extern int               g_DebugFileSize;
extern uint32*           g_ppYYCode;
extern int               g_nYYCode;
extern uint32*           g_ppDebugInfo;
extern uint32*           g_ppDebugScript;
extern uint32*           g_ppDebugInstNames;
extern int               g_DebugInstNameCount;
extern bool              g_fCompiledToVM;
extern IniFile*          g_pGameINI;
extern int               g_IDE_Version;

extern int64             g_LicensedTargets;
extern uint64            g_FunctionClassifications;
extern int32             g_SteamAppId;
extern int32             g_DebuggerServerPort;

extern bool              g_bEnablePushNotification;
extern YYObjectBase*     g_pGlobal;
extern YYObjectBase*     g_pScopeHead;

extern int               gMainWindowCursor;
extern int               g_fileVersion;
extern int               g_wadVersion;
extern YYHeader*         g_pYYHeader;
extern int*              g_YYTextures;
extern uint32*           g_pTexturePageChunk;

extern int               g_InitialScreenSizeX;
extern int               g_InitialScreenSizeY;
extern int               g_InitialScreenFlags;

extern unsigned char     g_MD5[16];
extern unsigned int      g_MD5CRC;
extern int64             g_WadDateTime;
extern int64             g_WadDateTime2;
extern int               g_WadExpiryStatus;
extern char*             g_PackageInfo;
extern char*             g_PackageVersion;
extern int64             g_StartTime;
extern double            g_WadGameSpeed;

extern char*             g_pYoYoConfig;
extern char*             g_pGameFileBuffer;
extern int               g_GameFileLength;
extern int               g_GameFileSize;
extern uint32*           g_ppYYString;
extern int               g_YYStringCount;
extern char**            g_ppVariables;
extern int               g_VariableCount;

extern bool              g_subFunctionsOption;
extern int               g_numSubFunctions;
extern SubFunction*      g_pSubFunctions;

extern int               g_nLocalVariables;
extern int               g_nGlobalVariables;
extern int               g_nInstanceVariables;

extern int               g_numGlobalScripts;
extern int*              g_pGlobalScripts;

// ============================================================================
// Functions implemented in Files/Runner/Runner_Form.cpp
// ============================================================================

int   Code_Patch_Instruction(uint8* _pCode, int _offs, void* _pBase);
void  Code_Patch(uint8* _pCode, void* _pBase, int _size);
bool  Code_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
int   RewriteOldCodeInstruction(uint8* _pCode, int _offs, void* _pBase);
void  RewriteOldCode(uint8* _pCode, void* _pBase, int _size);
bool  Code_Patch(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool  OLD_VARI_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool  VARI_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool  OLD_FUNC_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool  FUNC_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool  GLOB_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
void  PatchArray(uint8* _pChunk, uint8* _pBase);
bool  Header_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
void  GetResolution(uint8* _pBuffer, int _length);
bool  Texture_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
void  YYPATCH(void* _add, void* _pBase);
void* YYPATCH2(void* _add, void* _pBase);
bool  LoadGameData(void* _pBuffer, uint32 _length);
bool  DebugScript_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool  DebugInfo_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
void  DebugInstNames_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool  LoadDebugInfo(void* _pBuffer, uint32 _length);
void  Facebook_Setup(IniFile* _pIni);
void  Misc_Setup(IniFile* _pIni);
void  Purchases_Setup(IniFile* _pIni);
void  Platform_Setup(IniFile* _pIni);
int   RunnerGetWADSize();
void  OverwriteGameINIKey(IniFile* pMergeTo, IniFile* pMergeFrom, const char* pPlatform, const char* pKey);
void  OverwriteGameINI(IniFile* pMergeTo, IniFile* pMergeFrom);
bool  RunnerLoadGame();
bool  RunnerLoadWad();
bool  InitGraphics();
bool  PrepareGame();
void  FINALIZE_Runner_Form();

// ============================================================================
// Platform functions implemented in Files/Runner/Linux/Runner_FormM.cpp
// ============================================================================

unsigned int LocalRandom(unsigned int& _z, unsigned int& _w);
void         DecryptWad(char* _pFileBuffer, int _size);
void         SetPriority();
char*        YYGetFileName();
void         Platform_SetupM(IniFile* _pIni);

#endif // __RUNNER_FORM_H__
