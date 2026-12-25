#ifndef __YOYO_INAPPPURCHASES_H__
#define __YOYO_INAPPPURCHASES_H__

// ============================================================================
// Files/Function/YoYo_InAppPurchases.h
// In-App Purchase enumerations, event dispatcher declarations, and platform
// bridge prototypes.
// ============================================================================

#include "Platform/common.h"

// ============================================================================
// In-App Purchase enumerations (Files/Function/YoYo_InAppPurchases.h:18-65)
// ============================================================================

#ifndef __YY_IAP_ENUMS_DEFINED__
#define __YY_IAP_ENUMS_DEFINED__

enum eIAPRequest
{
    eIAPRequest_Activate       = 0,
    eIAPRequest_Acquire        = 1,
    eIAPRequest_Consume        = 2,
    eIAPRequest_ProductDetails = 3,
    eIAPRequest_Restore        = 4,
};

enum eIAPEventType
{
    eIAPEventType_StoreLoad      = 0,
    eIAPEventType_ProductUpdate  = 1,
    eIAPEventType_PurchaseUpdate = 2,
    eIAPEventType_Consume        = 3,
    eIAPEventType_Restore        = 4,
};

enum eIAPStoreLoadResult
{
    eIAPStoreLoad_Failure = -1,
    eIAPStoreLoad_Success = 0,
};

enum eProductStoreState
{
    eStoreUninitialised = -2,
    eStoreUnavailable   = -1,
    eStoreLoading       = 0,
    eStoreAvailable     = 1,
    eStoreProcessing    = 2,
    eStoreRestoring     = 3,
};

enum eProductType
{
    eProductTypeConsumable   = 0,
    eProductTypeDurable      = 1,
    eProductTypeSubscription = 2,
};

enum ePurchaseState
{
    ePurchaseFailed      = -3,
    ePurchaseUnavailable = -2,
    ePurchaseAvailable   = -1,
    ePurchasePurchased   = 0,
    ePurchaseCanceled    = 1,
    ePurchaseRefunded    = 2,
};

#endif // __YY_IAP_ENUMS_DEFINED__

YY_LAYOUT_ASSERT(sizeof(eIAPRequest)         == 4, "eIAPRequest size mismatch");
YY_LAYOUT_ASSERT(sizeof(eIAPEventType)       == 4, "eIAPEventType size mismatch");
YY_LAYOUT_ASSERT(sizeof(eIAPStoreLoadResult) == 4, "eIAPStoreLoadResult size mismatch");
YY_LAYOUT_ASSERT(sizeof(eProductStoreState)  == 4, "eProductStoreState size mismatch");
YY_LAYOUT_ASSERT(sizeof(eProductType)        == 4, "eProductType size mismatch");
YY_LAYOUT_ASSERT(sizeof(ePurchaseState)      == 4, "ePurchaseState size mismatch");

// ============================================================================
// Global IAP store state (defined in Files/Function/Function_IAP.cpp)
// ============================================================================

extern eProductStoreState g_IAPStoreState;

// ============================================================================
// IAP event callbacks & dispatch (defined in Files/Function/Function_IAP.cpp)
// ============================================================================

void YYIAPEventsDispatch();
void YYIAPProductDetailsReceived(const char* _pJson);
void YYIAPPurchaseEvent(const char* _pJson);
void YYIAPConsumeEvent(const char* _pJson);
void YYIAPStoreLoadEvent(int _status);
void YYIAPRestoreEvent(int _status);
void InitIAPFunctions();

// ============================================================================
// Platform-specific IAP hooks (defined in Files/Function/Linux/Function_IAPM.cpp)
// ============================================================================

int  IAP_ActivateM();
void IAP_RestoreM();
void IAP_AcquireM(const char* _productId, const char* _payload, int _purchaseIndex);
void IAP_ConsumeM(const char* _productId);
void IAP_GetProductDetailM(const char* _productId);

#endif // __YOYO_INAPPPURCHASES_H__
