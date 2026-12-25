// ============================================================================
// Files/IAP/IAPPurchase_Class.cpp
// ============================================================================

#include <string.h>
#if !defined(_WIN32)
#include <strings.h>

#endif
#include "Platform/common.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/IAP/IAPPurchase_Class.h"

extern "C" {
#include "json-c-0.9/json_object.h"
#include "json-c-0.9/linkhash.h"
}

// Peer data-structure GML builtin functions (owned by Files/Support/Support_Data_Structures.cpp)
extern void F_DsMapClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsMapAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// ----------------------------------------------------------------------------
// CIAPPurchase::SetFromPurchase (0x0063bcf0)
// ----------------------------------------------------------------------------
void CIAPPurchase::SetFromPurchase(const CIAPPurchase& _purchase)
{
    SetProductID(_purchase.m_productID);
    SetOrderID(_purchase.m_orderID);
    SetReceipt(_purchase.m_receipt);
    SetToken(_purchase.m_token);
    SetPayload(_purchase.m_payload);

    m_responseCode  = _purchase.m_responseCode;
    m_purchaseTime  = _purchase.m_purchaseTime;
    m_purchaseState = _purchase.m_purchaseState;
}

// ----------------------------------------------------------------------------
// CIAPPurchase::SetFromJSON (0x0063bdb0)
// ----------------------------------------------------------------------------
int CIAPPurchase::SetFromJSON(json_object* jobj)
{
    lh_table* pTable = json_object_get_object(jobj);
    int purchaseIndex = -1;

    for (lh_entry* entry = pTable->head; entry != NULL; entry = entry->next)
    {
        json_object* val = (json_object*)entry->v;
        if (val == NULL)
        {
            continue;
        }

        const char* key = (const char*)entry->k;
        if (strcasecmp(key, "orderId") == 0)
        {
            SetOrderID(json_object_get_string(val));
        }
        else if (strcasecmp(key, "productId") == 0)
        {
            SetProductID(json_object_get_string(val));
        }
        else if (strcasecmp(key, "purchaseState") == 0)
        {
            m_purchaseState = (ePurchaseState)json_object_get_int(val);
        }
        else if (strcasecmp(key, "purchaseTime") == 0)
        {
            m_purchaseTime = (long int)json_object_get_double(val);
        }
        else if (strcasecmp(key, "purchaseToken") == 0)
        {
            SetToken(json_object_get_string(val));
        }
        else if (strcasecmp(key, "response") == 0)
        {
            m_responseCode = json_object_get_int(val);
        }
        else if (strcasecmp(key, "developerPayload") == 0)
        {
            SetPayload(json_object_get_string(val));
        }
        else if (strcasecmp(key, "receipt") == 0)
        {
            SetReceipt(json_object_get_string(val));
        }
        else if (strcasecmp(key, "purchaseIndex") == 0)
        {
            purchaseIndex = json_object_get_int(val);
        }
    }

    return purchaseIndex;
}

// ----------------------------------------------------------------------------
// CIAPPurchase::PopulateMap (0x0063bff0)
// ----------------------------------------------------------------------------
void CIAPPurchase::PopulateMap(int _dsMap)
{
    RValue args[3];
    RValue res;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsMap;
    F_DsMapClear(res, NULL, NULL, 1, args);

    YYSetString(&args[1], "product");
    YYSetString(&args[2], m_productID);
    F_DsMapAdd(res, NULL, NULL, 3, args);

    YYCreateString(&args[1], "order");
    YYCreateString(&args[2], m_orderID);
    F_DsMapAdd(res, NULL, NULL, 3, args);

    YYCreateString(&args[1], "receipt");
    YYCreateString(&args[2], m_receipt);
    F_DsMapAdd(res, NULL, NULL, 3, args);

    YYCreateString(&args[1], "payload");
    YYCreateString(&args[2], m_payload);
    F_DsMapAdd(res, NULL, NULL, 3, args);

    YYCreateString(&args[1], "token");
    YYCreateString(&args[2], m_token);
    F_DsMapAdd(res, NULL, NULL, 3, args);

    YYCreateString(&args[1], "status");
    args[2].kind = VALUE_REAL;
    args[2].val  = (double)(int)m_purchaseState;
    F_DsMapAdd(res, NULL, NULL, 3, args);

    YYCreateString(&args[1], "time");
    args[2].val = (double)m_purchaseTime;
    F_DsMapAdd(res, NULL, NULL, 3, args);

    YYCreateString(&args[1], "response");
    args[2].val = (double)m_responseCode;
    F_DsMapAdd(res, NULL, NULL, 3, args);
}
