// ============================================================================
// Files/Steam/steam_remotestorage.cpp
// Steamworks ISteamRemoteStorage cloud file I/O, quota queries, file sharing,
// and legacy Workshop file publication.
// ============================================================================

#include <stdio.h>
#include <stddef.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/Steam/Steam_Internal.h"

void OnFileShareResult(RemoteStorageFileShareResult_t* pCallback, bool bIOFailure);

// ============================================================================
// Callback & call-result handlers
// ============================================================================

class RemoteStorageCallbacks
{
public:
    /* +0x0000 */ CCallResult<RemoteStorageCallbacks, RemoteStoragePublishFileResult_t> m_SteamCallResultWorkshopPublish;

    void OnWorkshopPublish(RemoteStoragePublishFileResult_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(RemoteStorageCallbacks) == 32, "RemoteStorageCallbacks size mismatch");

class CFileShareResultHandler
{
public:
    /* +0x0000 */ CCallResult<CFileShareResultHandler, RemoteStorageFileShareResult_t> m_SteamCallResultFileShare;

    void OnFileShare(RemoteStorageFileShareResult_t* pCallback, bool bIOFailure);
    void OnFileShareWorkshop(RemoteStorageFileShareResult_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CFileShareResultHandler) == 32, "CFileShareResultHandler size mismatch");

// ============================================================================
// File-scope state (Files/Steam/steam_remotestorage.cpp:14-21)
// ============================================================================

static RemoteStorageCallbacks* mpRemoteStorageCallback     = NULL;
static bool                    mbWorkshopPublishInProgress = false;
static bool                    mbWorkshopPublishFailed     = false;
static int                     mFileShareCount             = 0;
static const char*             mpWSFilename                = NULL;
static const char*             mpWSPreview                 = NULL;
static const char*             mpWSTitle                   = NULL;
static const char*             mpWSDesc                    = NULL;

// ============================================================================
// Handler method implementations
// ============================================================================

void RemoteStorageCallbacks::OnWorkshopPublish(RemoteStoragePublishFileResult_t* pCallback, bool bIOFailure)
{
    if (pCallback->m_eResult == k_EResultOK && !bIOFailure)
    {
        dbg_csol.Output("workshop publish success\n");
    }
    else
    {
        dbg_csol.Output("Error publishing to workshop - error code %d\n", pCallback->m_eResult);
    }
    mbWorkshopPublishInProgress = false;
}

void CFileShareResultHandler::OnFileShare(RemoteStorageFileShareResult_t* pCallback, bool bIOFailure)
{
    if (bIOFailure)
    {
        dbg_csol.Output("File share failed : IO Failure\n");
    }
    else if (pCallback->m_eResult == k_EResultOK)
    {
        dbg_csol.Output("File share success\n");
    }
    else
    {
        dbg_csol.Output("File share failed with error: %d\n", pCallback->m_eResult);
    }
}

void CFileShareResultHandler::OnFileShareWorkshop(RemoteStorageFileShareResult_t* pCallback, bool bIOFailure)
{
    OnFileShareResult(pCallback, bIOFailure);
    delete this;
}

// ============================================================================
// Steam_RemoteStorage_* API
// ============================================================================

double Steam_RemoteStorage_IsCloudEnabledForApp()
{
    return SteamRemoteStorage()->IsCloudEnabledForApp() ? 1.0 : 0.0;
}

double Steam_RemoteStorage_IsCloudEnabledForAccount()
{
    return SteamRemoteStorage()->IsCloudEnabledForAccount() ? 1.0 : 0.0;
}

double Steam_RemoteStorage_FilePersisted(const char* pFilename)
{
    return SteamRemoteStorage()->FilePersisted(pFilename) ? 1.0 : 0.0;
}

double Steam_RemoteStorage_GetQuotaTotal()
{
    int32 totalBytes = 0;
    int32 availBytes = 0;
    SteamRemoteStorage()->GetQuota(&totalBytes, &availBytes);
    return (double)totalBytes;
}

double Steam_RemoteStorage_GetQuotaFree()
{
    int32 totalBytes = 0;
    int32 availBytes = 0;
    SteamRemoteStorage()->GetQuota(&totalBytes, &availBytes);
    return (double)availBytes;
}

double Steam_RemoteStorage_FileWrite(const char* filename, const char* pData, double size)
{
    SteamRemoteStorage()->FileForget(filename);
    if (SteamRemoteStorage()->FileWrite(filename, pData, (int32)size))
    {
        SteamRemoteStorage()->SetSyncPlatforms(filename, k_ERemoteStoragePlatformAll);
        return 1.0;
    }
    return 0.0;
}

double Steam_RemoteStorage_FileWriteFile(const char* pszSteamFilename, const char* pszLocalFilename)
{
    char fullPath[1024];
    if (LoadSave::SaveFileExists(pszLocalFilename))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), pszLocalFilename);
    }
    else if (LoadSave::BundleFileExists(pszLocalFilename))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), pszLocalFilename);
    }
    else
    {
        dbg_csol.Output("Failed to find local file %s\n", pszLocalFilename);
        return 0.0;
    }

    FILE* fp = fopen(fullPath, "rb");
    if (fp == NULL)
    {
        dbg_csol.Output("ERROR!!! :: Failed to open file: %s\n", fullPath);
        return 0.0;
    }

    fseek(fp, 0, SEEK_END);
    size_t fileSize = (size_t)ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char* pBuf = (char*)MemoryManager::Alloc(fileSize + 1, "Files/Steam/steam_remotestorage.cpp", 174, true);
    size_t nRead = fread(pBuf, 1u, fileSize, fp);
    (void)nRead;
    pBuf[fileSize] = '\0';
    fclose(fp);

    SteamRemoteStorage()->FileForget(pszSteamFilename);
    double result = 0.0;
    if (SteamRemoteStorage()->FileWrite(pszSteamFilename, pBuf, (int32)fileSize))
    {
        SteamRemoteStorage()->SetSyncPlatforms(pszSteamFilename, k_ERemoteStoragePlatformAll);
        result = 1.0;
    }

    MemoryManager::Free(pBuf);
    return result;
}

const char* Steam_RemoteStorage_FileRead(const char* filename)
{
    if (!SteamRemoteStorage()->FileExists(filename))
    {
        dbg_csol.Output("File read failed: file does not exist\n");
        return NULL;
    }

    int32 fileSize = SteamRemoteStorage()->GetFileSize(filename);
    if (fileSize > 0)
    {
        char* pBuf = (char*)MemoryManager::Alloc((size_t)(fileSize + 1), "Files/Steam/steam_remotestorage.cpp", 195, true);
        if (SteamRemoteStorage()->FileRead(filename, pBuf, fileSize) == fileSize)
        {
            pBuf[fileSize] = '\0';
            return pBuf;
        }
    }
    return NULL;
}

double Steam_RemoteStorage_FileDelete(const char* pFilename)
{
    return SteamRemoteStorage()->FileDelete(pFilename) ? 1.0 : 0.0;
}

double Steam_RemoteStorage_FileExists(const char* pFilename)
{
    return SteamRemoteStorage()->FileExists(pFilename) ? 1.0 : 0.0;
}

double Steam_RemoteStorage_FileSize(const char* pFilename)
{
    return (double)SteamRemoteStorage()->GetFileSize(pFilename);
}

double Steam_RemoteStorage_FileShare(const char* pFilename)
{
    if (!SteamUser()->BLoggedOn())
    {
        dbg_csol.Output("File share failed: must be logged on\n");
        return 0.0;
    }

    if (!SteamRemoteStorage()->FileExists(pFilename))
    {
        dbg_csol.Output("File share failed: \"%s\" does not exist, must write first\n", pFilename);
        return 0.0;
    }

    dbg_csol.Output("Uploading %s to cloud...\n", pFilename);
    SteamAPICall_t hCall = SteamRemoteStorage()->FileShare(pFilename);
    CFileShareResultHandler* pHandler = new CFileShareResultHandler();
    pHandler->m_SteamCallResultFileShare.Set(hCall, pHandler, &CFileShareResultHandler::OnFileShare);
    return 1.0;
}

double Steam_RemoteStorage_PublishWorkshopFile(
    const char* pFilename,
    const char* pPreviewImg,
    const char* pTitle,
    const char* pDesc)
{
    if (mbWorkshopPublishInProgress)
    {
        dbg_csol.Output("Workshop publish already in progress...\n");
        return 0.0;
    }

    if (!SteamRemoteStorage()->FileExists(pFilename))
    {
        dbg_csol.Output("Write file \"%s\" to remote storage first\n", pFilename);
        return 0.0;
    }

    if (*pPreviewImg != '\0' && !SteamRemoteStorage()->FileExists(pPreviewImg))
    {
        dbg_csol.Output("Write file \"%s\" to remote storage first\n", pPreviewImg);
        return 0.0;
    }

    if (!SteamUser()->BLoggedOn())
    {
        dbg_csol.Output("Workshop publish error - user must be logged on\n");
        return 0.0;
    }

    dbg_csol.Output("workshop publish - uploading to cloud...\n");

    SteamAPICall_t hCall = SteamRemoteStorage()->FileShare(pFilename);
    CFileShareResultHandler* pHandler = new CFileShareResultHandler();
    pHandler->m_SteamCallResultFileShare.Set(hCall, pHandler, &CFileShareResultHandler::OnFileShareWorkshop);
    mFileShareCount = 1;

    if (*pPreviewImg != '\0')
    {
        SteamAPICall_t hPreviewCall = SteamRemoteStorage()->FileShare(pPreviewImg);
        CFileShareResultHandler* pPreviewHandler = new CFileShareResultHandler();
        pPreviewHandler->m_SteamCallResultFileShare.Set(
            hPreviewCall,
            pPreviewHandler,
            &CFileShareResultHandler::OnFileShareWorkshop);
        ++mFileShareCount;
    }

    mbWorkshopPublishInProgress = true;
    mbWorkshopPublishFailed     = false;

    if (mpWSFilename != NULL) YYFree(mpWSFilename);
    mpWSFilename = YYStrDup(pFilename);
    if (mpWSPreview != NULL) YYFree(mpWSPreview);
    mpWSPreview = YYStrDup(pPreviewImg);
    if (mpWSTitle != NULL) YYFree(mpWSTitle);
    mpWSTitle = YYStrDup(pTitle);
    if (mpWSDesc != NULL) YYFree(mpWSDesc);
    mpWSDesc = YYStrDup(pDesc);

    return 1.0;
}

void OnFileShareResult(RemoteStorageFileShareResult_t* pCallback, bool bIOFailure)
{
    if (pCallback->m_eResult == k_EResultOK && !bIOFailure)
    {
        dbg_csol.Output("File share success\n");
    }
    else
    {
        if (bIOFailure)
        {
            dbg_csol.Output("File share failed: IO Failure\n");
        }
        else
        {
            dbg_csol.Output("File share failed with error: %d\n", pCallback->m_eResult);
        }
        mbWorkshopPublishFailed = true;
    }

    if (mFileShareCount-- <= 1)
    {
        if (mbWorkshopPublishFailed)
        {
            mbWorkshopPublishInProgress = false;
        }
        else
        {
            SteamAPICall_t hCall = SteamRemoteStorage()->PublishWorkshopFile(
                mpWSFilename,
                mpWSPreview,
                SteamUtils()->GetAppID(),
                mpWSTitle,
                mpWSDesc,
                k_ERemoteStoragePublishedFileVisibilityPublic,
                NULL,
                k_EWorkshopFileTypeCommunity);
            mpRemoteStorageCallback->m_SteamCallResultWorkshopPublish.Set(
                hCall,
                mpRemoteStorageCallback,
                &RemoteStorageCallbacks::OnWorkshopPublish);
        }
    }
}

void Steam_RemoteStorage_Init()
{
    mpRemoteStorageCallback     = new RemoteStorageCallbacks();
    mbWorkshopPublishInProgress = false;
}

void Steam_RemoteStorage_Shutdown()
{
    if (mpRemoteStorageCallback != NULL)
    {
        delete mpRemoteStorageCallback;
    }
    mpRemoteStorageCallback = NULL;

    if (mpWSFilename != NULL) YYFree(mpWSFilename);
    if (mpWSPreview != NULL)  YYFree(mpWSPreview);
    if (mpWSTitle != NULL)    YYFree(mpWSTitle);
    if (mpWSDesc != NULL)     YYFree(mpWSDesc);

    mpWSFilename = NULL;
    mpWSPreview  = NULL;
    mpWSTitle    = NULL;
    mpWSDesc     = NULL;
}
