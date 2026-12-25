// ============================================================================
// Files/Function/Win32/Function_IAPM.cpp
// Win32 platform stubs for the In-App Purchases subsystem.
// ============================================================================

#include "Files/Function/YoYo_InAppPurchases.h"

int IAP_ActivateM()
{
    YYIAPStoreLoadEvent(eIAPStoreLoad_Failure);
    return 0;
}

void IAP_RestoreM()
{
}

void IAP_AcquireM(String _productId, String _payload, int _purchaseIndex)
{
    (void)_productId;
    (void)_payload;
    (void)_purchaseIndex;
}

void IAP_ConsumeM(String _productId)
{
    (void)_productId;
}

void IAP_GetProductDetailM(String _productId)
{
    (void)_productId;
}
