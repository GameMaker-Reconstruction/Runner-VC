// ============================================================================
// Files/Steam/steam_funcs.cpp
// Dynamic runtime loader for libsteam_api.so and Steamworks C API entry point
// function pointers.
// ============================================================================

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#include <string.h>
#endif
#include <stddef.h>

#include "Platform/common.h"
#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Steam/Steam_Internal.h"

#if defined(__APPLE__)
extern char* g_pGameName;
#endif

// ============================================================================
// Global Steamworks function pointers & context (Files/Steam/steam_funcs.cpp)
// ============================================================================

bool          (*g_pSteamAPI_InitSafe)()                                               = NULL;
bool          (*g_pSteamAPI_Init)()                                                   = NULL;
void          (*g_pSteamAPI_RunCallbacks)()                                           = NULL;
bool          (*g_pSteamAPI_RestartAppIfNecessary)(uint32 unOwnAppID)                 = NULL;
void          (*g_pSteamAPI_Shutdown)()                                               = NULL;
ISteamClient* (*g_pSteamClient)()                                                     = NULL;
void          (*g_pSteamAPI_RegisterCallback)(CCallbackBase* pCallback, int iCallback) = NULL;
void          (*g_pSteamAPI_UnregisterCallback)(CCallbackBase* pCallback)             = NULL;
void          (*g_pSteamAPI_RegisterCallResult)(CCallbackBase* pCallback, SteamAPICall_t hAPICall)   = NULL;
void          (*g_pSteamAPI_UnregisterCallResult)(CCallbackBase* pCallback, SteamAPICall_t hAPICall) = NULL;
HSteamUser    (*g_pSteamAPI_GetHSteamUser)()                                          = NULL;
HSteamPipe    (*g_pSteamAPI_GetHSteamPipe)()                                          = NULL;

CSteamAPIContext* g_SteamContext = NULL;

static void* s_hLib = NULL;

// ============================================================================
// GetFunc (0x006bdff0)
// ============================================================================

void* GetFunc(const char* pszFuncName)
{
#if defined(_WIN32)
    void* pSym = (void*)GetProcAddress((HMODULE)s_hLib, pszFuncName);
    if (pSym == NULL)
    {
        dbg_csol.Output("ERROR: Failed to find function %s :error %lu\n", pszFuncName, (unsigned long)GetLastError());
    }
    return pSym;
#else
    dlerror();
    void* pSym = dlsym(s_hLib, pszFuncName);
    char* pErr = dlerror();
    if (pErr != NULL)
    {
        dbg_csol.Output("ERROR: Failed to find function %s :error %s\n", pszFuncName, pErr);
    }
    return pSym;
#endif
}

// ============================================================================
// InitFunctions (0x006be040)
// ============================================================================

bool InitFunctions()
{
    g_pSteamAPI_Init                   = (bool (*)())GetFunc("SteamAPI_Init");
    g_pSteamAPI_InitSafe               = (bool (*)())GetFunc("SteamAPI_InitSafe");
    g_pSteamClient                     = (ISteamClient* (*)())GetFunc("SteamClient");
    g_pSteamAPI_RunCallbacks           = (void (*)())GetFunc("SteamAPI_RunCallbacks");
    g_pSteamAPI_RestartAppIfNecessary  = (bool (*)(uint32))GetFunc("SteamAPI_RestartAppIfNecessary");
    g_pSteamAPI_Shutdown               = (void (*)())GetFunc("SteamAPI_Shutdown");
    g_pSteamAPI_GetHSteamUser          = (HSteamUser (*)())GetFunc("SteamAPI_GetHSteamUser");
    g_pSteamAPI_GetHSteamPipe          = (HSteamPipe (*)())GetFunc("SteamAPI_GetHSteamPipe");
    g_pSteamAPI_RegisterCallback       = (void (*)(CCallbackBase*, int))GetFunc("SteamAPI_RegisterCallback");
    g_pSteamAPI_UnregisterCallback     = (void (*)(CCallbackBase*))GetFunc("SteamAPI_UnregisterCallback");
    g_pSteamAPI_RegisterCallResult     = (void (*)(CCallbackBase*, SteamAPICall_t))GetFunc("SteamAPI_RegisterCallResult");
    g_pSteamAPI_UnregisterCallResult   = (void (*)(CCallbackBase*, SteamAPICall_t))GetFunc("SteamAPI_UnregisterCallResult");
    return true;
}

// ============================================================================
// LoadSteamLib (0x006be3f0)
// ============================================================================

bool LoadSteamLib()
{
#if defined(_WIN32)
#if defined(_WIN64)
    const char* pSteamDll = "steam_api64.dll";
#else
    const char* pSteamDll = "steam_api.dll";
#endif
    s_hLib = (void*)LoadLibraryA(pSteamDll);
    if (s_hLib != NULL)
    {
        InitFunctions();
        return true;
    }

    dbg_csol.Output("Error: Failed to load %s: %lu\n", pSteamDll, (unsigned long)GetLastError());
    g_pSteamErrorMsg = "Error loading steam_api.dll";
    return false;
#elif defined(__APPLE__)
    char pathBuf[2056];
    const char* pExe = GetExeName();
    strcpy(pathBuf, pExe ? pExe : "");
    char* pSlash = strrchr(pathBuf, '/');
    if (pSlash != NULL)
    {
        strcpy(pSlash + 1, "libsteam_api.dylib");
    }
    else
    {
        strcpy(pathBuf, "libsteam_api.dylib");
    }

    s_hLib = dlopen(pathBuf, RTLD_LAZY);
    if (s_hLib == NULL)
    {
        char* pErr = dlerror();
        dbg_csol.Output("Error: Failed to load libsteam_api.dylib from  %s\n", pathBuf);
        if (pErr != NULL)
        {
            dbg_csol.Output("dlerror:%s\n", pErr);
        }

        if (g_pGameName == NULL)
        {
            dbg_csol.Output("GameName not set\n");
            g_pSteamErrorMsg = "Error loading libsteam_api.dylib";
            return false;
        }

        strcpy(pathBuf, g_pGameName);
        pSlash = strrchr(pathBuf, '/');
        if (pSlash != NULL)
        {
            strcpy(pSlash + 1, "libsteam_api.dylib");
        }
        else
        {
            strcpy(pathBuf, "libsteam_api.dylib");
        }

        s_hLib = dlopen(pathBuf, RTLD_LAZY);
        if (s_hLib == NULL)
        {
            pErr = dlerror();
            dbg_csol.Output("Error: Failed to load libsteam_api.dylib: %s\n", pErr ? pErr : "");
            g_pSteamErrorMsg = "Error loading libsteam_api.dylib";
            return false;
        }
    }

    InitFunctions();
    return true;
#else
    s_hLib = dlopen("libsteam_api.so", RTLD_LAZY);
    if (s_hLib != NULL)
    {
        InitFunctions();
        return true;
    }

    char* pErr = dlerror();
    dbg_csol.Output("Error: Failed to load libsteam_api.so: %s\n", pErr);
    g_pSteamErrorMsg = "Error loading libsteam_api.so";
    return false;
#endif
}

// ============================================================================
// UnloadSteamLib (0x006be450)
// ============================================================================

void UnloadSteamLib()
{
    if (s_hLib != NULL)
    {
#if defined(_WIN32)
        FreeLibrary((HMODULE)s_hLib);
#else
        dlclose(s_hLib);
#endif
        s_hLib = NULL;
    }
}
