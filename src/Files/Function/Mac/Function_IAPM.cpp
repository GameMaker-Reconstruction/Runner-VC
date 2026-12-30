// ============================================================================
// Files/Function/Mac/Function_IAPM.cpp
// macOS In-App Purchases bridge loading ../Frameworks/libYoYoIAP.dylib.
// ============================================================================

#include <alloca.h>
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/IAP/IAPProduct_Class.h"
#include "Files/Function/YoYo_Functions.h"
#include "Files/Function/YoYo_InAppPurchases.h"
#include "Mac_Runner/UDID/UDID.h"

extern DynamicArrayOfCIAPProduct theproducts;

typedef void (*PFN_YYIAPEvent)(int _eventType, char* _json);
typedef void (*PFN_EnableServerlessInAppPurchases)(char** _productIDs, int _numProducts);
typedef void (*PFN_RestoreInAppPurchases)();
typedef void (*PFN_AcquireInAppPurchase)(String _productId, String _payload, int _purchaseIndex);
typedef void (*PFN_ConsumeInAppPurchase)(String _productId);
typedef void (*PFN_SetYYIAPEventFunc)(PFN_YYIAPEvent _func);
typedef void (*PFN_SetUDID)(char* _udid);

char* g_pIAPSandbox = NULL;

static PFN_EnableServerlessInAppPurchases sEnableServerlessInAppPurchases = NULL;
static PFN_RestoreInAppPurchases          sRestoreInAppPurchases          = NULL;
static PFN_AcquireInAppPurchase           sAcquireInAppPurchase           = NULL;
static PFN_ConsumeInAppPurchase           sConsumeInAppPurchase           = NULL;

extern "C" void YYIAPEvent(int _eventType, char* _json)
{
    switch (_eventType)
    {
        case eIAPEventType_StoreLoad:
            YYIAPStoreLoadEvent(atoi(_json));
            break;

        case eIAPEventType_ProductUpdate:
            YYIAPProductDetailsReceived(_json);
            break;

        case eIAPEventType_PurchaseUpdate:
            YYIAPPurchaseEvent(_json);
            break;

        case eIAPEventType_Consume:
            YYIAPConsumeEvent(_json);
            break;

        case eIAPEventType_Restore:
            YYIAPRestoreEvent(atoi(_json));
            break;

        default:
            break;
    }
}

static bool LoadIAPdylib()
{
    uint32_t bufsize = 0;
    _NSGetExecutablePath(NULL, &bufsize);

    char* path = (char*)alloca(bufsize + 128);
    _NSGetExecutablePath(path, &bufsize);

    char* pSlash = strrchr(path, '/');
    if (pSlash != NULL)
    {
        *pSlash = '\0';
    }
    strcat(path, "/../Frameworks/libYoYoIAP.dylib");

    void* handle = dlopen(path, RTLD_LAZY);
    if (handle != NULL)
    {
        sRestoreInAppPurchases          = (PFN_RestoreInAppPurchases)dlsym(handle, "RestoreInAppPurchases");
        sAcquireInAppPurchase           = (PFN_AcquireInAppPurchase)dlsym(handle, "AcquireInAppPurchase");
        sConsumeInAppPurchase           = (PFN_ConsumeInAppPurchase)dlsym(handle, "ConsumeInAppPurchase");
        sEnableServerlessInAppPurchases = (PFN_EnableServerlessInAppPurchases)dlsym(handle, "EnableServerlessInAppPurchases");

        PFN_SetYYIAPEventFunc pSetEventFunc = (PFN_SetYYIAPEventFunc)dlsym(handle, "SetYYIAPEventFunc");
        if (pSetEventFunc != NULL)
        {
            pSetEventFunc(YYIAPEvent);
        }

        PFN_SetUDID pSetUDID = (PFN_SetUDID)dlsym(handle, "SetUDID");
        if (pSetUDID != NULL)
        {
            pSetUDID(GetUDID());
        }

        rel_csol.Output("libYoYoIAP.dylib found at path %s\n", path);
        return true;
    }
    else
    {
        char* pErr = dlerror();
        if (pErr != NULL)
        {
            rel_csol.Output("Unable to find libYoYoIAP.dylib at path %s. Error %s\n", path, pErr);
        }
        else
        {
            rel_csol.Output("Unable to find libYoYoIAP.dylib at path %s. No dlerror \n", path);
        }
        return false;
    }
}

int IAP_ActivateM()
{
    if (LoadIAPdylib())
    {
        char** productIDs = (char**)alloca((size_t)theproducts.length * sizeof(char*));
        for (int i = 0; i < theproducts.length; ++i)
        {
            const char* pId = theproducts.arr[i]->GetProductID();
            productIDs[i] = (char*)alloca(strlen(pId) + 1);
            strcpy(productIDs[i], pId);
        }
        if (sEnableServerlessInAppPurchases != NULL)
        {
            sEnableServerlessInAppPurchases(productIDs, theproducts.length);
        }
        return 1;
    }
    return 0;
}

void IAP_RestoreM()
{
    if (sRestoreInAppPurchases != NULL)
    {
        sRestoreInAppPurchases();
    }
}

void IAP_AcquireM(String _productId, String _payload, int _purchaseIndex)
{
    if (sAcquireInAppPurchase != NULL)
    {
        sAcquireInAppPurchase(_productId, _payload, _purchaseIndex);
    }
}

void IAP_ConsumeM(String _productId)
{
    if (sConsumeInAppPurchase != NULL)
    {
        sConsumeInAppPurchase(_productId);
    }
}

void IAP_GetProductDetailM(String _productId)
{
    char json[512];
    sprintf(json, "{ \"productId\":\"%s\" }", _productId);
    YYIAPProductDetailsReceived(json);
}
