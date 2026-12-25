// ============================================================================
// Files/Function/Linux/Function_IAPM.cpp
// Linux platform stubs for the In-App Purchases subsystem.
// ============================================================================

#include "Files/Function/YoYo_InAppPurchases.h"

// ----------------------------------------------------------------------------
// IAP_ActivateM (0x0073b8d0)
// ----------------------------------------------------------------------------
int IAP_ActivateM()
{
    YYIAPStoreLoadEvent(eIAPStoreLoad_Failure);
    return 0;
}

// ----------------------------------------------------------------------------
// IAP_RestoreM (0x0073b8f0)
// ----------------------------------------------------------------------------
void IAP_RestoreM()
{
}

// ----------------------------------------------------------------------------
// IAP_AcquireM (0x0073b900)
// ----------------------------------------------------------------------------
void IAP_AcquireM(String _productId, String _payload, int _purchaseIndex)
{
    (void)_productId;
    (void)_payload;
    (void)_purchaseIndex;
}

// ----------------------------------------------------------------------------
// IAP_ConsumeM (0x0073b910)
// ----------------------------------------------------------------------------
void IAP_ConsumeM(String _productId)
{
    (void)_productId;
}

// ----------------------------------------------------------------------------
// IAP_GetProductDetailM (0x0073b920)
// ----------------------------------------------------------------------------
void IAP_GetProductDetailM(String _productId)
{
    (void)_productId;
}
