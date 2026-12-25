// ============================================================================
// Files/Runner/Runner_Form.cpp
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/Base/Utils.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Variable/Variable_Main.h"
#include "Files/Option/Option_Main.h"
#include "Files/Language/Language_Manager.h"
#include "Files/Runner/YYFile.h"
#include "Files/Runner/Runner_Form.h"

struct SYYStackTrace;


#include "Files/Code/VM.h"


#include "Files/Function/Function_Classification.h"


#include "Files/Graphics/Graphics_Texture.h"


#include "Files/Graphics_API/Texture.h"


#include "Files/Graphics_API/Graphics.h"


#include "Files/Graphics_API/Graphics_Perf.h"


#include "Files/Graphics/Graphics_Support.h"


#include "Files/IO/LoadSave.h"


#include "Files/Physics/PhysicsWorld_Class.h"


#include "Files/Support/Support_Timing.h"


// ============================================================================
// External runtime globals & subsystem entry points
// ============================================================================

extern bool               DebugMode;
extern int                g_ApplicationWidth;
extern int                g_ApplicationHeight;
extern char*              g_pGameName;
extern int                Game_Id;
extern YYGUID             Game_GUID;
extern bool               Registered_Mode;
extern bool               g_isZeus;
extern CTimingSource      g_GameTimer;
extern bool               g_UseNewAudio;
extern SYYStackTrace**    g_ppYYStackTrace;
extern bool               g_fJSGarbageCollection;
extern bool               g_fVMTrace;
extern cARRAY_OF_POINTERS g_VarNamesGlobal;
extern void*              g_pMainWindow;
extern char*              g_pOrigName;
extern bool               g_bLaunchedFromPlayer;
extern bool               g_SteamWorkshop;
extern bool               g_fHeadless;
extern bool               g_fInAWindow;

extern "C" const char* GetExeName();

extern const char* GetFilePrePend();
extern void        SetWorkingDirectory();
extern bool        FileExists(String fname);
extern void        Error_Show(String errstr, bool serious);
extern void        RestrictOrientation(bool _landscape, bool _portrait, bool _landscapeFlipped, bool _portraitFlipped);
extern void        IO_Setup(IniFile* _pIni);
extern void        Sound_Setup(IniFile* _pIni);
extern bool        DisplaySet(int w, int h, int freq, int coldepth);

extern void        InitGMLFunctions();
extern void        INITIALIZE_JavaScript();
extern void        JS_ResourceSetup();

extern void        Code_Variable_Init(int num_global, int num_instance, int num_local);
extern int         Code_Variable_Find(String name);
extern int         Code_Variable_Find_Set(String name, int scope, int setme);
extern void        Code_Variable_Read_Local_Names(uint8* _pChunk);
extern bool        Code_Function_Find(String name, int* ind);
extern bool        Code_Constant_Prepare();

extern void        Sound_Init();
extern bool        Sound_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern bool        Sound_WAVs(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern bool        Sound_Prepare();
extern bool        SND_Init();

extern bool        Audio_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern bool        AudioGroup_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern bool        Audio_WAVs(uint8* _pChunk, uint32 _sz, uint8* _pBase, int _groupId);
extern void        Audio_Prepare();

extern void        Sprite_Init();
extern bool        Sprite_Load(uint8* _pChunk, int _chunkSize, uint8* _pBase);
extern void        Sprite_InitTextures();

extern void        Background_Init();
extern bool        Background_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern void        Background_InitTextures();

extern void        Path_Init();
extern bool        Path_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern void        Path_Quit();

extern void        Script_Init();
extern bool        Script_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern bool        Script_Prepare();

extern bool        Shader_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);

extern void        Font_Init();
extern bool        Font_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern void        Font_InitTextures();

extern void        TimeLine_Init();
extern bool        TimeLine_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern bool        TimeLine_Prepare();
extern void        TimeLine_Quit();

extern void        Room_Init();
extern bool        Room_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern bool        Room_LoadOrder(YYHeader* _pHeader, int WAD_VERSION_NUMBER);
extern void        Room_Set_maxid(int value);
extern void        Room_Set_maxtileid(int value);
extern bool        Room_Prepare();
extern void        CreateDefaultCamera();

extern bool        Extension_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern bool        Extension_Prepare();

extern bool        EmbeddedImages_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
extern void        Part_SetupEmbeddedImages();

extern int         GR_Texture_Create(uint8* _pF, uint32 _sz, bool _rendertarget, bool _allowScaling);
extern bool        GR_D3D_Init(void* _winhandle, int _width, int _height, int _screen_flags);

// ============================================================================
// Globals owned by Files/Runner/Runner_Form.cpp
// ============================================================================

SLLVMVars*        g_pLLVMVars                      = NULL;
PFUNC_SetLLVMVar  g_pSetLLVMVar                    = NULL;
YYGMS2HeaderData* g_pGMS2Header                    = NULL;

int               g_DefaultOrient_landscape        = 0;
int               g_DefaultOrient_landscapeFlipped = 0;
int               g_DefaultOrient_portrait         = 0;
int               g_DefaultOrient_portraitFlipped  = 0;

char*             g_pGameProjectName               = "";
char*             g_pGameDisplayName               = "Made with GameMaker: Studio";

bool              g_fYYC                           = false;

uint8*            g_pWADBaseAddress                = NULL;
uint8*            g_pDEBUGBaseAddress              = NULL;
uint8*            g_pWADEndAddress                 = NULL;
int               g_DebugBuild                     = 0;
int               g_DebugWad                       = 0;
const char*       g_pGameFileName                  = NULL;
const char*       g_pGameININame                   = NULL;
const char*       g_pGameDBGName                   = NULL;
char*             g_pDebugFile                     = NULL;
int               g_DebugFileSize                  = 0;
uint32*           g_ppYYCode                       = NULL;
int               g_nYYCode                        = 0;
uint32*           g_ppDebugInfo                    = NULL;
uint32*           g_ppDebugScript                  = NULL;
uint32*           g_ppDebugInstNames               = NULL;
int               g_DebugInstNameCount             = 0;
bool              g_fCompiledToVM                  = false;
IniFile*          g_pGameINI                       = NULL;
int               g_IDE_Version                    = 3;

int64             g_LicensedTargets                = 0;
uint64            g_FunctionClassifications        = 0;
int32             g_SteamAppId                     = 0;
int32             g_DebuggerServerPort             = 6502;

bool              g_bEnablePushNotification        = false;
YYObjectBase*     g_pGlobal                        = NULL;
YYObjectBase*     g_pScopeHead                     = NULL;

int               gMainWindowCursor                = 0;
int               g_fileVersion                    = 0;
int               g_wadVersion                     = 0;
YYHeader*         g_pYYHeader                      = NULL;
int*              g_YYTextures                     = NULL;
uint32*           g_pTexturePageChunk              = NULL;

int               g_InitialScreenSizeX             = 800;
int               g_InitialScreenSizeY             = 480;
int               g_InitialScreenFlags             = 2;

unsigned char     g_MD5[16]                        = { 0 };
unsigned int      g_MD5CRC                         = 0;
int64             g_WadDateTime                    = 0;
int64             g_WadDateTime2                   = 0;
int               g_WadExpiryStatus                = 0;
char*             g_PackageInfo                    = NULL;
char*             g_PackageVersion                 = NULL;
int64             g_StartTime                      = 0;
double            g_WadGameSpeed                   = 0.0;

char*             g_pYoYoConfig                    = NULL;
char*             g_pGameFileBuffer                = NULL;
int               g_GameFileLength                 = 0;
int               g_GameFileSize                   = 0;
uint32*           g_ppYYString                     = NULL;
int               g_YYStringCount                  = 0;
char**            g_ppVariables                    = NULL;
int               g_VariableCount                  = 0;

bool              g_subFunctionsOption             = false;
int               g_numSubFunctions                = 0;
SubFunction*      g_pSubFunctions                  = NULL;

// ============================================================================
// Legacy VM Opcode Remap Table (Runner_Form.cpp:390-467)
// ============================================================================

enum eOLD_VM_InstructionBase
{
    eOVMB_Push    = 0,
    eOVMB_Pop     = 1,
    eOVMB_Dup     = 2,
    eOVMB_Conv    = 3,
    eOVMB_Mul     = 4,
    eOVMB_Div     = 5,
    eOVMB_Rem     = 6,
    eOVMB_Mod     = 7,
    eOVMB_Add     = 8,
    eOVMB_Sub     = 9,
    eOVMB_And     = 10,
    eOVMB_Or      = 11,
    eOVMB_Xor     = 12,
    eOVMB_Neg     = 13,
    eOVMB_Not     = 14,
    eOVMB_Shl     = 15,
    eOVMB_Shr     = 16,
    eOVMB_Set_lt  = 17,
    eOVMB_Set_le  = 18,
    eOVMB_Set_eq  = 19,
    eOVMB_Set_ne  = 20,
    eOVMB_Set_ge  = 21,
    eOVMB_Set_gt  = 22,
    eOVMB_Branch  = 23,
    eOVMB_Btrue   = 24,
    eOVMB_Bfalse  = 25,
    eOVMB_Call    = 26,
    eOVMB_Pushenv = 27,
    eOVMB_Popenv  = 28,
    eOVMB_Ret     = 29,
    eOVMB_Exit    = 30,
    eOVMB_Popnull = 31,
    eOVMB_LastOne = 32,
};

struct Old2NewIns
{
    uint8 newIns;
};
YY_LAYOUT_ASSERT(sizeof(Old2NewIns) == 1, "Old2NewIns size mismatch");

Old2NewIns g_o2nIns[32] = {
    { eVMB_Push },
    { eVMB_Pop },
    { eVMB_Dup },
    { eVMB_Conv },
    { eVMB_Mul },
    { eVMB_Div },
    { eVMB_Rem },
    { eVMB_Mod },
    { eVMB_Add },
    { eVMB_Sub },
    { eVMB_And },
    { eVMB_Or },
    { eVMB_Xor },
    { eVMB_Neg },
    { eVMB_Not },
    { eVMB_Shl },
    { eVMB_Shr },
    { eVMB_Set },
    { eVMB_Set },
    { eVMB_Set },
    { eVMB_Set },
    { eVMB_Set },
    { eVMB_Set },
    { eVMB_Branch },
    { eVMB_Btrue },
    { eVMB_Bfalse },
    { eVMB_Call },
    { eVMB_Pushenv },
    { eVMB_Popenv },
    { eVMB_Ret },
    { eVMB_Exit },
    { 31 },
};

int  g_nLocalVariables    = 0;
int  g_nGlobalVariables   = 0;
int  g_nInstanceVariables = 0;

int  g_numGlobalScripts   = 0;
int* g_pGlobalScripts     = NULL;

// ============================================================================
// Bytecode Patching & Loading (0x006393a0 .. 0x00639c1f)
// ============================================================================

int Code_Patch_Instruction(uint8* _pCode, int _offs, void* _pBase)
{
    (void)_pBase;

    uint32 ins = *(uint32*)(_pCode + _offs);
    _offs += 4;
    if ((ins & ((uint32)kParam << 24)) != 0)
    {
        _offs += ParamSize((int)((ins >> 16) & 0xFFu));
    }
    return _offs;
}

void Code_Patch(uint8* _pCode, void* _pBase, int _size)
{
    int offs = 0;
    while (offs < _size)
    {
        offs = Code_Patch_Instruction(_pCode, offs, _pBase);
    }
}

bool Code_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    g_nYYCode  = *(int*)_pChunk;
    g_ppYYCode = (uint32*)(_pChunk + 4);
    return true;
}

int RewriteOldCodeInstruction(uint8* _pCode, int _offs, void* _pBase)
{
    (void)_pBase;

    uint32 ins     = *(uint32*)(_pCode + _offs);
    uint32 opcode  = (ins >> 24);
    uint8  newBase = g_o2nIns[opcode & 0x1Fu].newIns;
    uint32 newIns  = (ins & 0xE0FFFFFFu) | ((uint32)newBase << 24);

    if (newBase == eVMB_Set)
    {
        // Map legacy eOVMB_Set_lt (17)..eOVMB_Set_gt (22) to eVMB_Set + condition code 1..6
        newIns = (newIns & 0xFFFF00FFu) | ((opcode - 16u) << 8);
    }

    *(uint32*)(_pCode + _offs) = newIns;

    _offs += 4;
    if ((opcode & (uint32)kParam) != 0)
    {
        _offs += ParamSize((int)((ins >> 16) & 0xFFu));
    }
    return _offs;
}

void RewriteOldCode(uint8* _pCode, void* _pBase, int _size)
{
    int offs = 0;
    while (offs < _size)
    {
        offs = RewriteOldCodeInstruction(_pCode, offs, _pBase);
    }
}

bool Code_Patch(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;

    int     count    = *(int*)_pChunk;
    uint32* pOffsets = (uint32*)(_pChunk + 4);

    for (int i = 0; i < count; ++i)
    {
        YYCode* pCode = (YYCode*)(_pBase + pOffsets[i]);
        if (g_subFunctionsOption)
        {
            if (pCode->offsetStart == 0)
            {
                uint8* pCodeBytes = ((uint8*)&pCode->offsetCodeBase) + pCode->offsetCodeBase;
                Code_Patch(pCodeBytes, _pBase, pCode->size);
            }
        }
        else
        {
            uint8* pCodeBytes = (uint8*)pCode + 8;
            RewriteOldCode(pCodeBytes, _pBase, pCode->size);
            Code_Patch(pCodeBytes, _pBase, pCode->size);
        }
    }

    return true;
}

bool OLD_VARI_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    uint32  remaining = _sz;
    uint32* pEntry    = (uint32*)_pChunk;

    while (remaining != 0)
    {
        const char* pName = (pEntry[0] != 0) ? (const char*)(g_pWADBaseAddress + pEntry[0]) : NULL;
        int varIdx = Code_Variable_Find(pName);
        if (varIdx < 0)
        {
            char errstr[1024];
            snprintf(errstr, sizeof(errstr), "Error on load\nUnable to find variable %s\n", pName);
            Error_Show(errstr, true);
            if (!g_bLaunchedFromPlayer)
            {
                exit(1);
            }
            YYGML_game_end();
        }

        int count = (int)pEntry[1];
        if (count > 0)
        {
            int    offs      = (int)pEntry[2];
            uint32 maskedIdx = (uint32)varIdx & (uint32)kVARIND_mask;
            do
            {
                uint32 cur  = *(uint32*)(_pBase + offs + 4);
                int32  next = ((int32)(cur << 3)) >> 3;
                *(uint32*)(_pBase + offs + 4) = (cur & 0xF0000000u) | maskedIdx;
                offs += next;
                --count;
            }
            while (count != 0);
        }

        pEntry    += 3;
        remaining -= 12;
    }

    return true;
}

bool VARI_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    if (_sz < 0x20u)
    {
        return false;
    }

    g_nLocalVariables    = 0;
    g_nInstanceVariables = 0;
    g_nGlobalVariables   = 0;

    if (g_subFunctionsOption)
    {
        int* pHeader         = (int*)_pChunk;
        g_nGlobalVariables   = pHeader[0];
        g_nInstanceVariables = (pHeader[1] != 0) ? pHeader[1] : 2;
        g_nLocalVariables    = pHeader[2];

        uint32 remaining = _sz - 12u;

        Code_Variable_Init(g_nGlobalVariables, g_nInstanceVariables, g_nLocalVariables);
        init_csol.Output("got %d global variables\n", g_nGlobalVariables);
        init_csol.Output("got %d instance variables\n", g_nInstanceVariables);
        init_csol.Output("got %d local variables\n", g_nLocalVariables);
        Code_Variable_Find_Set("arguments", -1, 10000000);

        uint32* pEntry = (uint32*)(_pChunk + 12);
        while (remaining >= 20u)
        {
            if (pEntry[0] == 0)
            {
                break;
            }

            const char* pName = (const char*)(g_pWADBaseAddress + pEntry[0]);
            if (pName == NULL)
            {
                break;
            }

            int scope = (int)pEntry[1];
            int varId = (int)pEntry[2];
            if (varId == -6)
            {
                if (strcmp(pName, "arguments") == 0)
                {
                    scope = -1;
                    varId = 10000000;
                }
                else
                {
                    scope = -6;
                    varId = -6;
                }
            }

            int idx = Code_Variable_Find_Set(pName, scope, varId);
            if (idx < 0)
            {
                YYError("Error on load\nUnable to find variable %s\n", pName);
                if (!g_bLaunchedFromPlayer)
                {
                    exit(1);
                }
                YYGML_game_end();
            }

            int count = (int)pEntry[3];
            if (count > 0)
            {
                int    offs      = (int)pEntry[4];
                uint32 maskedIdx = (uint32)idx & (uint32)kVARIND_mask;
                do
                {
                    uint32 cur  = *(uint32*)(_pBase + offs + 4);
                    int32  next = ((int32)(cur << 4)) >> 4;
                    *(uint32*)(_pBase + offs + 4) = (cur & 0xF0000000u) | maskedIdx;
                    offs += next;
                    --count;
                }
                while (count != 0);
            }

            pEntry    += 5;
            remaining -= 20u;
        }
    }
    else
    {
        OLD_VARI_Load(_pChunk, _sz, _pBase);
    }

    return true;
}

bool OLD_FUNC_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    uint32  remaining = _sz;
    uint32* pEntry    = (uint32*)_pChunk;

    while (remaining != 0)
    {
        const char* pName = (pEntry[0] != 0) ? (const char*)(g_pWADBaseAddress + pEntry[0]) : NULL;
        int funcIdx = -1;
        Code_Function_Find(pName, &funcIdx);
        if (funcIdx < 0)
        {
            char errstr[1024];
            snprintf(errstr, sizeof(errstr), "Error on load\nUnable to find function %s\n", pName);
            Error_Show(errstr, true);
            if (!g_bLaunchedFromPlayer)
            {
                exit(1);
            }
            YYGML_game_end();
        }

        int count = (int)pEntry[1];
        if (count > 0)
        {
            int offs = (int)pEntry[2];
            do
            {
                int next = *(int*)(_pBase + offs + 4);
                *(int*)(_pBase + offs + 4) = funcIdx;
                offs += next;
                --count;
            }
            while (count != 0);
        }

        pEntry    += 3;
        remaining -= 12u;
    }

    return true;
}

bool FUNC_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    if (g_subFunctionsOption)
    {
        int     count  = *(int*)_pChunk;
        uint32* pEntry = (uint32*)(_pChunk + 4);

        for (int i = 0; i < count; ++i)
        {
            const char* pName = (pEntry[0] != 0) ? (const char*)(g_pWADBaseAddress + pEntry[0]) : NULL;
            int funcIdx = -1;
            Code_Function_Find(pName, &funcIdx);
            if (funcIdx < 0)
            {
                char errstr[1024];
                snprintf(errstr, sizeof(errstr), "Error on load\nUnable to find function %s\n", pName);
                Error_Show(errstr, true);
                if (!g_bLaunchedFromPlayer)
                {
                    exit(1);
                }
                YYGML_game_end();
            }

            int occurrences = (int)pEntry[1];
            if (occurrences > 0)
            {
                int offs = (int)pEntry[2];
                do
                {
                    int next = *(int*)(_pBase + offs + 4);
                    *(int*)(_pBase + offs + 4) = funcIdx;
                    offs += next;
                    --occurrences;
                }
                while (occurrences != 0);
            }

            pEntry += 3;
        }

        Code_Variable_Read_Local_Names((uint8*)pEntry);
    }
    else
    {
        OLD_FUNC_Load(_pChunk, _sz, _pBase);
    }

    return true;
}

bool GLOB_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    g_numGlobalScripts = *(int*)_pChunk;
    g_pGlobalScripts   = (int*)(_pChunk + 4);
    return true;
}

void PatchArray(uint8* _pChunk, uint8* _pBase)
{
    int     count = *(int*)_pChunk;
    uint32* pArr  = (uint32*)(_pChunk + 4);

    for (int i = 0; i < count; ++i)
    {
        if (pArr[i] != 0)
        {
            pArr[i] += (uint32)(uintptr_t)_pBase;
        }
    }
}

void YYPATCH(void* _add, void* _pBase)
{
    uint32* pField = (uint32*)_add;
    if (*pField != 0)
    {
        *pField = (uint32)(uintptr_t)((uint8*)_pBase + *pField);
    }
    else
    {
        *pField = 0;
    }
}

void* YYPATCH2(void* _add, void* _pBase)
{
    uint32 off = *(uint32*)_add;
    return (off != 0) ? ((uint8*)_pBase + off) : NULL;
}

// ============================================================================
// Header, Resolution, and Texture Loading (0x00639c20 .. 0x0063a4c3)
// ============================================================================

bool Header_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    YYHeader* pHeader = (YYHeader*)_pChunk;
    g_pYYHeader       = pHeader;

    uint32 wadVer = (uint32)((pHeader->debug >> 8) & 0xFF);
    g_wadVersion  = (int)wadVer;
    Game_Id       = pHeader->id;
    memcpy(&Game_GUID, &pHeader->buildNumber, sizeof(YYGUID));

    Room_Set_maxid(pHeader->roomMaxId);
    Room_Set_maxtileid(pHeader->roomMaxTileId);

    if (wadVer >= 8u)
    {
        g_InitialScreenSizeX = pHeader->xscreensize;
        g_InitialScreenSizeY = pHeader->yscreensize;
        g_InitialScreenFlags = pHeader->screenflags;
        if (g_fInAWindow)
        {
            g_InitialScreenFlags &= ~1;
        }
    }

    memcpy(g_MD5, g_pYYHeader->md5, sizeof(g_MD5));
    g_MD5CRC      = (unsigned int)g_pYYHeader->crc;
    memcpy(&g_WadDateTime, &g_pYYHeader->datetimeUTCLow, sizeof(g_WadDateTime));

    Room_LoadOrder(pHeader, g_wadVersion);
    Registered_Mode = true;

    if (g_fJSGarbageCollection)
    {
        INITIALIZE_JavaScript();
    }

    if (g_wadVersion >= 14 && g_isZeus)
    {
        // GMS2 header extension follows the room-order array after YYHeader_000E
        YYHeader_000E* pHE         = (YYHeader_000E*)g_pYYHeader;
        int32          roomCount   = pHE->count;
        uint64*        pAfterRooms = (uint64*)((uint8*)(pHE + 1) + (size_t)roomCount * sizeof(int32));

        uint64 seedXor = pAfterRooms[0] ^ (uint64)(int64)g_wadVersion;

        int idx = (int)(((uint16)g_WadDateTime / 7u) + (uint32)roomCount + (uint32)Game_Id - (uint32)pHE->xscreensize);
        if (idx < 0)
        {
            idx = -idx;
        }
        int    slot = idx % 4;
        uint64 raw  = pAfterRooms[1 + slot];

        int64 s1    = (int64)(pHE->xscreensize + pHE->screenflags);
        int64 s2    = (int64)(pHE->yscreensize + pHE->screenflags);
        uint64 mask1 = (uint64)(s1 | (s1 << 48) | (s2 << 16) | (s2 << 32));
        uint64 mask2 = (uint64)((int64)Game_Id | ((int64)Game_Id << 32));

        uint64 unmasked = ~(seedXor ^ raw ^ mask2 ^ mask1);

        // Byte de-interleave permutation: output[0..7] = [b7, b5, b3, b1, b0, b2, b4, b6]
        uint32 lo = (uint32)(unmasked & 0xFFFFFFFFull);
        uint32 hi = (uint32)(unmasked >> 32);

        uint32 outLo = ((hi >> 24) & 0x000000FFu)
                     | (hi         & 0x0000FF00u)
                     | ((lo >> 8)  & 0x00FF0000u)
                     | ((lo << 16) & 0xFF000000u);

        uint32 outHi = (lo         & 0x000000FFu)
                     | ((lo >> 8)  & 0x0000FF00u)
                     | ((hi << 16) & 0x00FF0000u)
                     | ((hi << 8)  & 0xFF000000u);

        g_WadDateTime2 = (int64)(((uint64)outHi << 32) | (uint64)outLo);

        for (int i = 0; i < 4; ++i)
        {
            if (i != slot && pAfterRooms[1 + i] == raw)
            {
                g_WadDateTime2 = ~g_WadDateTime;
            }
        }

        g_pGMS2Header  = (YYGMS2HeaderData*)&pAfterRooms[5];
        g_WadGameSpeed = (double)g_pGMS2Header->GameSpeed;
        g_GameTimer.SetFrameRate(g_WadGameSpeed);
    }
    else
    {
        g_WadDateTime2 = 0;
    }

    return true;
}

void GetResolution(uint8* _pBuffer, int _length)
{
    g_pWADBaseAddress = _pBuffer;
    g_pWADEndAddress  = _pBuffer + _length;

    uint32 uLen = (uint32)_length;
    if (*(uint32*)(_pBuffer + 4) == uLen - 8u && uLen >= 9u)
    {
        uint32 pos = 8u;
        do
        {
            uint32 id        = *(uint32*)(_pBuffer + pos);
            uint32 sz        = *(uint32*)(_pBuffer + pos + 4);
            uint32 dataStart = pos + 8u;

            if (sz != 0)
            {
                switch (id)
                {
                case ID_GEN7:
                case ID_GEN8:
                case ID_GENL:
                {
                    init_csol.Output("Get Header Information\n");
                    YYHeader* pHeader = (YYHeader*)(_pBuffer + dataStart);
                    g_pYYHeader       = pHeader;
                    g_DebugWad        = (int)(uint8)(pHeader->debug & 0xFF);
                    g_DebugBuild      = (int)(uint8)(pHeader->debug & 0xFF);

                    uint32 wadVer = (uint32)((pHeader->debug >> 8) & 0xFF);

                    const char* pConfig = (pHeader->pConfig != 0) ? (const char*)(g_pWADBaseAddress + pHeader->pConfig) : NULL;
                    g_pYoYoConfig = strdup(pConfig);

                    const char* pProjName = (pHeader->pGameName != 0) ? (const char*)(g_pWADBaseAddress + pHeader->pGameName) : NULL;
                    g_pGameProjectName = strdup(pProjName);

                    Game_Id = pHeader->id;

                    int32 flags = pHeader->screenflags;
                    if ((flags & 0x600) == 0x600)
                    {
                        g_IDE_Version = 4;
                    }
                    else if ((flags & 0x200) != 0)
                    {
                        g_IDE_Version = 1;
                    }
                    else if ((flags & 0x400) != 0)
                    {
                        g_IDE_Version = 2;
                    }
                    else if ((flags & 0x800) != 0)
                    {
                        g_IDE_Version = 3;
                    }

                    if ((flags & 0x1000) != 0)
                    {
                        g_SteamWorkshop = true;
                    }
                    if (g_bLaunchedFromPlayer)
                    {
                        g_SteamWorkshop = true;
                    }

                    if (wadVer >= 10u)
                    {
                        if (g_IDE_Version == 2 || g_IDE_Version == 3)
                        {
                            YYHeader_000A* pHA = (YYHeader_000A*)pHeader;
                            if (pHA->pDisplayName != 0)
                            {
                                const char* pDisp = (const char*)(g_pWADBaseAddress + pHA->pDisplayName);
                                if (pDisp != NULL)
                                {
                                    g_pGameDisplayName = strdup(pDisp);
                                }
                            }
                        }

                        if (wadVer >= 11u)
                        {
                            YYHeader_000B* pHB = (YYHeader_000B*)pHeader;
                            g_LicensedTargets = ((int64)pHB->Licensed_High << 32) | (int64)pHB->Licensed_Low;

                            if (wadVer >= 12u)
                            {
                                YYHeader_000C* pHC = (YYHeader_000C*)pHeader;
                                g_FunctionClassifications = ((uint64)(int64)pHC->functionClasses_High << 32)
                                                          | (uint64)(int64)pHC->functionClasses_Low;

                                if (wadVer >= 13u)
                                {
                                    YYHeader_000D* pHD = (YYHeader_000D*)pHeader;
                                    g_SteamAppId = pHD->steamAppId;

                                    if (wadVer >= 14u)
                                    {
                                        YYHeader_000E* pHE = (YYHeader_000E*)pHeader;
                                        g_DebuggerServerPort = pHE->debuggerServerPort;
                                    }
                                }
                            }
                            else
                            {
                                g_FunctionClassifications = (uint64)eFunctionClassification_All;
                            }
                        }
                        else
                        {
                            g_FunctionClassifications = (uint64)eFunctionClassification_All;
                        }
                    }
                    else
                    {
                        g_FunctionClassifications = (uint64)eFunctionClassification_All;
                    }

                    if (wadVer >= 8u)
                    {
                        g_InitialScreenSizeX   = pHeader->xscreensize;
                        g_InitialScreenSizeY   = pHeader->yscreensize;
                        g_InitialScreenFlags   = pHeader->screenflags;
                        g_ApplicationWidth     = g_InitialScreenSizeX;
                        g_ApplicationHeight    = g_InitialScreenSizeY;
                        g_fJSGarbageCollection = (g_InitialScreenFlags & 0x8000) != 0;
                        if (g_fInAWindow)
                        {
                            g_InitialScreenFlags &= ~1;
                        }
                    }

                    g_subFunctionsOption = (wadVer > 14u);
                    g_fileVersion        = 800;

                    init_csol.Output("InitGMLFunctions\n");
                    g_isZeus = (pHeader->MajorVersion > 1);
                    InitGMLFunctions();
                    break;
                }

                case ID_CODE:
                    init_csol.Output("Code_Load()\n");
                    g_fCompiledToVM = true;
                    Code_Load(_pBuffer + dataStart, sz, _pBuffer);
                    break;

                case ID_STRG:
                    init_csol.Output("ID_STRG\n");
                    g_ppYYString    = (uint32*)(_pBuffer + dataStart + 4);
                    g_YYStringCount = *(int*)(_pBuffer + dataStart);
                    break;

                case ID_VARI:
                    init_csol.Output("VARI_Load()\n");
                    VARI_Load(_pBuffer + dataStart, sz, _pBuffer);
                    g_ppVariables   = (char**)(_pBuffer + dataStart);
                    g_VariableCount = (int)(sz >> 2);
                    break;

                default:
                    break;
                }
            }

            pos = dataStart + sz;
        }
        while (pos < uLen);
    }
}

bool Texture_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_pBase;

    int     texCount = *(int*)_pChunk;
    uint32* pOffsets = (uint32*)(_pChunk + 4);

    g_YYTextures = new int[texCount];

    for (int i = 0; i < texCount; ++i)
    {
        if (g_isZeus)
        {
            YYTextureInfo2* pInfo = (YYTextureInfo2*)(g_pWADBaseAddress + pOffsets[i]);
            bool   allowScaling   = (pInfo->Flags & 1) != 0;
            uint8* pTexData       = (pInfo->pTexture != 0) ? (g_pWADBaseAddress + pInfo->pTexture) : NULL;
            int    texID          = GR_Texture_Create(pTexData, _sz, false, allowScaling);
            g_YYTextures[i]       = texID;

            if (pInfo->MipsToGenerate != 0)
            {
                RTexture* pRTex = tex_textures.arr[texID];
                if (pRTex != NULL)
                {
                    Texture* pTex = (Texture*)pRTex->tex;
                    if (pTex != NULL)
                    {
                        pTex->m_Flags |= eInternalTextureFlags_GenerateMips;
                        pTex->numMips  = pInfo->MipsToGenerate;
                    }
                }
            }
        }
        else
        {
            YYTextureInfo* pInfo = (YYTextureInfo*)(g_pWADBaseAddress + pOffsets[i]);
            bool   allowScaling  = (pInfo->Flags & 1) != 0;
            uint8* pTexData      = (pInfo->pTexture != 0) ? (g_pWADBaseAddress + pInfo->pTexture) : NULL;
            g_YYTextures[i]      = GR_Texture_Create(pTexData, _sz, false, allowScaling);
        }
    }

    int tpeCount = (int)g_pTexturePageChunk[0];
    for (int i = 0; i < tpeCount; ++i)
    {
        uint32        off  = g_pTexturePageChunk[i + 1];
        YYTPageEntry* pTPE = (off != 0) ? (YYTPageEntry*)(g_pWADBaseAddress + off) : NULL;
        int           tp   = pTPE->tp;

        if (tp < 0 || tp >= texCount)
        {
            dbg_csol.Output("what!!!!\n");
        }
        else
        {
            pTPE->tp = (int16)g_YYTextures[tp];
        }
    }

    return true;
}

// ============================================================================
// Main WAD / Debug Chunk Dispatch (0x0063a4f0 .. 0x0063af5c)
// ============================================================================

bool LoadGameData(void* _pBuffer, uint32 _length)
{
    init_csol.Output("initialise everything!\n");

    Sound_Init();
    Sprite_Init();
    Background_Init();
    Path_Init();
    Script_Init();
    Font_Init();
    TimeLine_Init();
    Object_Init();
    Room_Init();
    Option_Init();

    if (g_isZeus)
    {
        g_CM.Clean();
        CreateDefaultCamera();
    }

    if (g_pGlobal == NULL)
    {
        if (g_pLLVMVars != NULL)
        {
            if (g_pLLVMVars->nGlobalVariables > 0)
            {
                g_nGlobalVariables = g_pLLVMVars->nGlobalVariables;
            }
        }
    }

    if (g_pLLVMVars != NULL)
    {
        if (g_pLLVMVars->nInstanceVariables > 0)
        {
            g_nInstanceVariables = g_pLLVMVars->nInstanceVariables;
        }

        Code_Variable_Init(g_nGlobalVariables, g_nInstanceVariables, 0);

        for (int i = 0; i < g_pLLVMVars->nInstanceVariables; ++i)
        {
            if (g_pLLVMVars->ppVars != NULL && g_pLLVMVars->ppVars[i] != NULL)
            {
                Code_Variable_Find_Set(g_pLLVMVars->ppVars[i]->pName, -1, i);
            }
        }

        for (int i = 0; i < g_pLLVMVars->nGlobalVariables; ++i)
        {
            if (g_pLLVMVars->ppVars != NULL && g_pLLVMVars->ppVars[i] != NULL)
            {
                g_VarNamesGlobal.AddPointer((void*)YYStrDup(g_pLLVMVars->ppVars[i]->pName));
            }
        }

        YYVAR** ppV = g_pLLVMVars->ppVars;
        if (ppV != NULL)
        {
            while (*ppV != NULL)
            {
                if ((*ppV)->val == -1)
                {
                    (*ppV)->val = Variable_BuiltIn_Find((*ppV)->pName);
                }
                ++ppV;
            }
        }
    }

    g_GCGens[0].m_gen = 0;
    g_GCGens[1].m_gen = 1;
    g_GCGens[2].m_gen = 2;
    g_GCGens[3].m_gen = 3;

    int maxVars = (g_nInstanceVariables >= g_nGlobalVariables) ? g_nInstanceVariables : g_nGlobalVariables;
    g_pGlobal = YYObjectBase::Alloc((uint32)maxVars, VALUE_UNSET, false);
    g_pGlobal->m_GCgen       = 3;
    g_pScopeHead             = g_pGlobal;
    g_pGlobal->m_pPrevObject = NULL;

    if (g_pSetLLVMVar != NULL)
    {
        YYRValue rv;
        rv.pObj = g_pGlobal;
        g_pSetLLVMVar(eYYVar_Global, &rv);
    }

    if (_pBuffer == NULL)
    {
        return false;
    }

    bool   ok    = true;
    uint8* pBase = (uint8*)_pBuffer;

    if (*(uint32*)(pBase + 4) == _length - 8u)
    {
        char chunkName[5];
        chunkName[4] = '\0';

        if (_length >= 9u)
        {
            uint32 pos = 8u;
            do
            {
                uint32 id        = *(uint32*)(pBase + pos);
                uint32 sz        = *(uint32*)(pBase + pos + 4);
                uint32 dataStart = pos + 8u;

                *(uint32*)chunkName = id;
                init_csol.Output("Process Chunk: %s   %d\n", chunkName, sz);
                memLogPushContext(chunkName);

                if (sz != 0)
                {
                    switch (id)
                    {
                    case ID_GEN7:
                    case ID_GENL:
                        g_fileVersion = 700;
                        /* fall through */
                    case ID_GEN8:
                        Header_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_OPTN:
                        Option_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_LANG:
                        CLangMan::Language_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_EXTN:
                        Extension_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_SOND:
                        if (g_UseNewAudio)
                        {
                            Audio_Load(pBase + dataStart, sz, pBase);
                        }
                        else
                        {
                            Sound_Load(pBase + dataStart, sz, pBase);
                        }
                        break;

                    case ID_AGRP:
                        if (g_UseNewAudio)
                        {
                            AudioGroup_Load(pBase + dataStart, sz, pBase);
                        }
                        break;

                    case ID_SPRT:
                        Sprite_Load(pBase + dataStart, (int)sz, pBase);
                        break;

                    case ID_BGND:
                        Background_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_PATH:
                        Path_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_SCPT:
                        Script_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_GLOB:
                        GLOB_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_SHDR:
                        Shader_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_FONT:
                        Font_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_TMLN:
                        TimeLine_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_OBJT:
                        Object_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_ROOM:
                        Room_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_EMBI:
                        EmbeddedImages_Load(pBase + dataStart, sz, pBase);
                        Part_SetupEmbeddedImages();
                        break;

                    case ID_TPAG:
                        g_pTexturePageChunk = (uint32*)(pBase + dataStart);
                        break;

                    case ID_CODE:
                        Code_Patch(pBase + dataStart, sz, pBase);
                        break;

                    case ID_FUNC:
                        FUNC_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_TXTR:
                        Texture_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_AUDO:
                        if (g_UseNewAudio)
                        {
                            Audio_WAVs(pBase + dataStart, sz, pBase, 0);
                        }
                        else
                        {
                            Sound_WAVs(pBase + dataStart, sz, pBase);
                        }
                        break;

                    case ID_DAFL:
                    case ID_VARI:
                    case ID_STRG:
                    case ID_HELP:
                    case ID_RASP:
                    case ID_PSPS:
                    case ID_STAT:
                        break;

                    default:
                        dbg_csol.Output("unknown Chunk %s:%d\n", chunkName, id);
                        ok = false;
                        break;
                    }
                }

                memLogPopContext();
                pos = dataStart + sz;
            }
            while (pos < _length);
        }
    }

    if (g_fJSGarbageCollection)
    {
        JS_ResourceSetup();
    }

    if (g_pLLVMVars != NULL)
    {
        YYVAR** ppVars = g_pLLVMVars->ppVars;
        while (*ppVars != NULL)
        {
            (*ppVars)->val = Code_Variable_Find((*ppVars)->pName);
            ++ppVars;
        }

        YYVAR** ppFuncs = g_pLLVMVars->ppFuncs;
        while (*ppFuncs != NULL)
        {
            int funcIdx = -1;
            Code_Function_Find((*ppFuncs)->pName, &funcIdx);
            (*ppFuncs)->val = funcIdx;
            ++ppFuncs;
        }
    }

    return ok;
}

bool DebugScript_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    g_ppDebugScript = (uint32*)(_pChunk + 4);
    return true;
}

bool DebugInfo_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    g_ppDebugInfo = (uint32*)(_pChunk + 4);
    return true;
}

void DebugInstNames_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    g_DebugInstNameCount = *(int*)_pChunk;
    g_ppDebugInstNames   = (uint32*)(_pChunk + 4);
}

bool LoadDebugInfo(void* _pBuffer, uint32 _length)
{
    uint8* pBase        = (uint8*)_pBuffer;
    g_pDEBUGBaseAddress = pBase;

    if (*(uint32*)(pBase + 4) == _length - 8u)
    {
        char chunkName[5];
        chunkName[4] = '\0';

        if (_length >= 9u)
        {
            uint32 pos = 8u;
            do
            {
                uint32 id        = *(uint32*)(pBase + pos);
                uint32 sz        = *(uint32*)(pBase + pos + 4);
                uint32 dataStart = pos + 8u;

                *(uint32*)chunkName = id;
                init_csol.Output("Process Chunk: %s   %d\n", chunkName, sz);

                if (sz != 0)
                {
                    switch (id)
                    {
                    case ID_DBGI:
                        DebugInfo_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_INST:
                        DebugInstNames_Load(pBase + dataStart, sz, pBase);
                        break;

                    case ID_SCPT:
                        DebugScript_Load(pBase + dataStart, sz, pBase);
                        break;

                    default:
                        break;
                    }
                }

                pos = dataStart + sz;
            }
            while (pos < _length);
        }
    }

    return true;
}

// ============================================================================
// INI Configuration & Platform Setup (0x0063af60 .. 0x0063b321)
// ============================================================================

void Facebook_Setup(IniFile* _pIni)
{
    (void)_pIni;
}

void Misc_Setup(IniFile* _pIni)
{
    (void)_pIni;
}

void Purchases_Setup(IniFile* _pIni)
{
    (void)_pIni;
}

void Platform_Setup(IniFile* _pIni)
{
    Platform_SetupM(_pIni);

    Key* pLandscape        = _pIni->GetKey("Linux", "OrientLandscape");
    Key* pLandscapeFlipped = _pIni->GetKey("Linux", "OrientLandscapeFlipped");
    Key* pPortrait         = _pIni->GetKey("Linux", "OrientPortrait");
    Key* pPortraitFlipped  = _pIni->GetKey("Linux", "OrientPortraitFlipped");

    if (pLandscape != NULL)
    {
        const char* val = pLandscape->m_pValue;
        if (strcmp(val, "True") == 0)
        {
            g_DefaultOrient_landscape = 1;
        }
        else if (strcmp(val, "False") == 0)
        {
            g_DefaultOrient_landscape = 0;
        }
        else
        {
            g_DefaultOrient_landscape = (strtol(val, NULL, 10) != 0) ? 1 : 0;
        }
    }

    if (pLandscapeFlipped != NULL)
    {
        const char* val = pLandscapeFlipped->m_pValue;
        if (strcmp(val, "True") == 0)
        {
            g_DefaultOrient_landscapeFlipped = 1;
        }
        else if (strcmp(val, "False") == 0)
        {
            g_DefaultOrient_landscapeFlipped = 0;
        }
        else
        {
            g_DefaultOrient_landscapeFlipped = (strtol(val, NULL, 10) != 0) ? 1 : 0;
        }
    }

    if (pPortrait != NULL)
    {
        const char* val = pPortrait->m_pValue;
        if (strcmp(val, "True") == 0)
        {
            g_DefaultOrient_portrait = 1;
        }
        else if (strcmp(val, "False") == 0)
        {
            g_DefaultOrient_portrait = 0;
        }
        else
        {
            g_DefaultOrient_portrait = (strtol(val, NULL, 10) != 0) ? 1 : 0;
        }
    }

    if (pPortraitFlipped != NULL)
    {
        const char* val = pPortraitFlipped->m_pValue;
        if (strcmp(val, "True") == 0)
        {
            g_DefaultOrient_portraitFlipped = 1;
        }
        else if (strcmp(val, "False") == 0)
        {
            g_DefaultOrient_portraitFlipped = 0;
        }
        else
        {
            g_DefaultOrient_portraitFlipped = (strtol(val, NULL, 10) != 0) ? 1 : 0;
        }
    }

    RestrictOrientation(
        g_DefaultOrient_landscape != 0,
        g_DefaultOrient_portrait != 0,
        g_DefaultOrient_landscapeFlipped != 0,
        g_DefaultOrient_portraitFlipped != 0);

    Key* pDebug = _pIni->GetKey("Linux", "Debug");
    if (pDebug != NULL)
    {
        int dbgVal = (int)strtol(pDebug->m_pValue, NULL, 10);
        DebugMode = (dbgVal != 0);
        if (DebugMode)
        {
            GraphicsPerf::ms_DisplayFlags = 2;
            CPhysicsWorld::SetDebugMode();
        }
    }

    Key* pTrace = _pIni->GetKey("Linux", "Trace");
    if (pTrace != NULL)
    {
        g_fVMTrace = (strtol(pTrace->m_pValue, NULL, 10) != 0);
    }
}

int RunnerGetWADSize()
{
    return 0;
}

void OverwriteGameINIKey(IniFile* pMergeTo, IniFile* pMergeFrom, const char* pPlatform, const char* pKey)
{
    Key* pKeyObj = pMergeFrom->GetKey(pPlatform, pKey);
    if (pKeyObj != NULL)
    {
        pMergeTo->SetKey(pPlatform, pKey, pKeyObj->m_pValue);
    }
}

void OverwriteGameINI(IniFile* pMergeTo, IniFile* pMergeFrom)
{
    (void)pMergeTo;
    (void)pMergeFrom;
}

// ============================================================================
// Runner Boot, Graphics Init, Game Prepare & Shutdown (0x0063b330 .. 0x0063bc25)
// ============================================================================

bool RunnerLoadGame()
{
    init_csol.Output("RunnerLoadGame: %s\n", g_pGameName);

    g_pLLVMVars = (SLLVMVars*)MemoryManager::Alloc(sizeof(SLLVMVars), __FILE__, __LINE__, true);
    InitLLVM(g_pLLVMVars);
    g_fYYC           = (g_pLLVMVars->nYYCode > 0);
    g_nYYCode        = g_pLLVMVars->nYYCode;
    g_ppYYStackTrace = (SYYStackTrace**)g_pLLVMVars->pYYStackTrace;

    char* pFilePath = NULL;
    bool  bIsBundle = false;

    if (g_pLLVMVars != NULL && g_pLLVMVars->pWad != NULL)
    {
        pFilePath = (char*)YYStrDup(GetExeName());
        bIsBundle = true;
    }
    else
    {
        if (g_pGameName != NULL && g_pGameName[0] != '\0')
        {
            const char* pPrepend = GetFilePrePend();
            size_t      bufLen   = strlen(g_pGameName) + strlen(pPrepend) + 1;
            char*       pBuf     = (char*)MemoryManager::Alloc(bufLen, __FILE__, __LINE__, true);

            g_pGameFileName = g_pGameName;
            SetWorkingDirectory();

            if (LoadSave::BundleFileExists(g_pGameName))
            {
                LoadSave::_GetBundleFileName(pBuf, (int)bufLen, g_pGameName);
                bIsBundle = true;
            }
            else
            {
                LoadSave::_GetSaveFileName(pBuf, (int)bufLen, g_pGameName);
                bIsBundle = false;
            }
            pFilePath = pBuf;
        }
        else
        {
            if (g_fHeadless || (pFilePath = YYGetFileName()) == NULL)
            {
                if (!g_bLaunchedFromPlayer)
                {
                    exit(1);
                }
                YYGML_game_end();
                pFilePath = NULL;
            }
            bIsBundle = true;
        }

        init_csol.Output("RunnerLoadGame() - %s\n", pFilePath);
    }

    g_pGameFileName = pFilePath;
    g_pGameName     = pFilePath;
    SetWorkingDirectory();

    size_t pathAllocLen = strlen(pFilePath) + 12;
    char*  pIniPath     = (char*)MemoryManager::Alloc(pathAllocLen, __FILE__, __LINE__, true);
    strcpy(pIniPath, pFilePath);

    char* pSlash = strrchr(pIniPath, '/');
    if (pSlash == NULL)
    {
        pSlash = strrchr(pIniPath, '\\');
    }

    init_csol.Output("YYG Game launching. Game file: %s\n", g_pGameFileName);

    if (pSlash != NULL)
    {
        strcpy(pSlash, "/options.ini");
        init_csol.Output("Checking if INIFile exists at %s\n", pIniPath);
        if (FileExists(pIniPath))
        {
            init_csol.Output("INIFile %s Exists, loading....\n", pIniPath);
            IniFile* pIni = new IniFile(pIniPath, true);
            if (g_pGameINI == NULL || !g_bLaunchedFromPlayer)
            {
                g_pGameINI = pIni;
            }
            IO_Setup(g_pGameINI);
            LoadSave::SetUp(g_pGameINI);
            Sound_Setup(g_pGameINI);
            Platform_Setup(g_pGameINI);
        }
    }
    g_pGameININame = pIniPath;

    char* pDbgPath = (char*)MemoryManager::Alloc(pathAllocLen, __FILE__, __LINE__, true);
    strcpy(pDbgPath, pFilePath);
    char* pDot = strrchr(pDbgPath, '.');
    if (pDot != NULL)
    {
        strcpy(pDot, ".yydebug");
        if (LoadSave::BundleFileExists(pDbgPath))
        {
            int dbgLen = 0;
            g_pDebugFile    = LoadSave::ReadBundleFile(pDbgPath, &dbgLen);
            g_DebugFileSize = dbgLen;
            LoadDebugInfo(g_pDebugFile, (uint32)dbgLen);
        }
    }
    g_pGameDBGName = pDbgPath;

    g_GameFileLength = 0;
    init_csol.Output("Reading File %s\n", pFilePath);

    if (g_pLLVMVars != NULL && g_pLLVMVars->pWad != NULL)
    {
        g_GameFileLength  = g_pLLVMVars->nWadFileLength;
        g_pGameFileBuffer = g_pLLVMVars->pWad;
    }
    else
    {
        memLogPushContext("WAD file");
        if (bIsBundle)
        {
            g_pGameFileBuffer = LoadSave::ReadBundleFile(pFilePath, &g_GameFileLength);
        }
        else
        {
            g_pGameFileBuffer = LoadSave::ReadSaveFile(pFilePath, &g_GameFileLength);
        }
        memLogPopContext();

        if (g_pGameFileBuffer != NULL)
        {
            init_csol.Output("Loaded File %s(%d)\n", pFilePath, g_GameFileLength);
        }
        else
        {
            rel_csol.Output("FAILED to load File %s\n", pFilePath);
        }

        g_GameFileSize = g_GameFileLength + 128;
    }

    if (g_pGameFileBuffer != NULL)
    {
        uint32 magic = *(uint32*)g_pGameFileBuffer;
        if (magic == ID_MROF || magic == ID_FORM)
        {
            init_csol.Output("IFF wad found\n");
            DecryptWad(g_pGameFileBuffer, g_GameFileLength);
        }
    }
    else
    {
        char msg[1024];
        snprintf(msg, sizeof(msg), "Unable to find game!!: %s", g_pGameName);
        ShowMessage(msg);
        if (!g_bLaunchedFromPlayer)
        {
            exit(1);
        }
        YYGML_game_end();
    }

    if (g_pOrigName == NULL)
    {
        g_pOrigName = (char*)YYStrDup(g_pGameName);
    }

    return false;
}

bool RunnerLoadWad()
{
    init_csol.Output("LoadGameData()\n");
    return LoadGameData(g_pGameFileBuffer, (uint32)g_GameFileLength);
}

bool InitGraphics()
{
    if (option_changeresolution)
    {
        DisplaySet(-1, -1, -1, -1);
    }

    init_csol.Output("GR_D3D_Init()\n");
    if (GR_D3D_Init(g_pMainWindow, g_InitialScreenSizeX, g_InitialScreenSizeY, g_InitialScreenFlags))
    {
        init_csol.Output("Background_InitTextures()\n");
        Background_InitTextures();

        init_csol.Output("Sprite_InitTextures()\n");
        Sprite_InitTextures();

        init_csol.Output("Font_InitTextures()\n");
        Font_InitTextures();

        Graphics::EndInit();
        return true;
    }

    return false;
}

bool PrepareGame()
{
    init_csol.Output("Extension_Prepare() \n");
    if (!Extension_Prepare())
    {
        ShowMessage("Failed to prepare extension packages.");
        return false;
    }

    init_csol.Output("Code_Constant_Prepare() \n");
    if (!Code_Constant_Prepare())
    {
        ShowMessage("Failed to define the constants.");
        return false;
    }

    init_csol.Output("Script_Prepare() \n");
    if (!Script_Prepare())
    {
        ShowMessage("Failed to compile the scripts.");
        return false;
    }

    init_csol.Output("TimeLine_Prepare() \n");
    if (!TimeLine_Prepare())
    {
        ShowMessage("Failed to compile the actions in the time lines.");
        return false;
    }

    init_csol.Output("Object_Prepare() \n");
    if (!Object_Prepare())
    {
        ShowMessage("Failed to compile the actions in the objects.");
        return false;
    }

    init_csol.Output("Room_Prepare() \n");
    if (!Room_Prepare())
    {
        ShowMessage("Failed to compile the actions in the objects.");
        return false;
    }

    init_csol.Output("Sound_Prepare() \n");
    SND_Init();
    if (!Sound_Prepare())
    {
        ShowMessage("Failed to prepare the sounds.");
        return false;
    }

    Audio_Prepare();
    init_csol.Output("InitGraphics() \n");
    init_csol.Output("Finished PrepareGame() \n");
    return true;
}

void FINALIZE_Runner_Form()
{
    Path_Quit();
    TimeLine_Quit();

    if (g_pGameFileBuffer != NULL)
    {
        g_pGameFileBuffer = NULL;
    }

    if (g_pLLVMVars != NULL)
    {
        MemoryManager::Free(g_pLLVMVars);
        g_pLLVMVars = NULL;
    }

    if (g_pDebugFile != NULL)
    {
        MemoryManager::Free(g_pDebugFile);
    }

    g_pDebugFile         = NULL;
    g_ppDebugInfo        = NULL;
    g_ppDebugInstNames   = NULL;
    g_DebugInstNameCount = 0;
    g_ppDebugScript      = NULL;
}
