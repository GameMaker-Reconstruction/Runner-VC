// ============================================================================
// Files/Steam/steam_screenshots.cpp
// Steamworks ISteamScreenshots callback hook and screenshot submission.
// ============================================================================

#include <stddef.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/IO/LoadSave.h"
#include "Files/Steam/Steam_Internal.h"

class ScreenshotCallbacks
{
public:
    ScreenshotCallbacks()
        : m_CallbackScreenshotRequest(this, &ScreenshotCallbacks::OnScreenshotRequest)
        , m_bScreenShotRequested(false)
    {
    }

    STEAM_CALLBACK(ScreenshotCallbacks, OnScreenshotRequest, ScreenshotRequested_t, m_CallbackScreenshotRequest);

    /* +0x0018 */ bool m_bScreenShotRequested;
};

YY_LAYOUT_ASSERT(sizeof(ScreenshotCallbacks) == 28, "ScreenshotCallbacks size mismatch");
YY_LAYOUT_ASSERT(offsetof(ScreenshotCallbacks, m_bScreenShotRequested) == 0x18, "ScreenshotCallbacks::m_bScreenShotRequested offset mismatch");

void ScreenshotCallbacks::OnScreenshotRequest(ScreenshotRequested_t* pCallback)
{
    (void)pCallback;
    m_bScreenShotRequested = true;
}

static ScreenshotCallbacks* m_pScreenshotCallback = NULL;

void Steam_Screenshots_Init()
{
    m_pScreenshotCallback = new ScreenshotCallbacks();
    SteamScreenshots()->HookScreenshots(true);
}

void Steam_Screenshots_Shutdown()
{
    if (m_pScreenshotCallback != NULL)
    {
        delete m_pScreenshotCallback;
    }
    m_pScreenshotCallback = NULL;
}

double Steam_Screenshots_IsScreenshotRequested()
{
    if (m_pScreenshotCallback->m_bScreenShotRequested)
    {
        m_pScreenshotCallback->m_bScreenShotRequested = false;
        return 1.0;
    }
    return 0.0;
}

double Steam_Screenshots_SendScreenshotToSteam(const char* pFilePathName, double width, double height)
{
    char fullPath[1024];
    if (LoadSave::SaveFileExists(pFilePathName))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), pFilePathName);
    }
    else if (LoadSave::BundleFileExists(pFilePathName))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), pFilePathName);
    }
    else
    {
        dbg_csol.Output("steam_send_screenshot: failed to find file %s\n", pFilePathName);
        return -1.0;
    }

    ScreenshotHandle handle = SteamScreenshots()->AddScreenshotToLibrary(fullPath, NULL, (int)width, (int)height);
    return (double)handle;
}
