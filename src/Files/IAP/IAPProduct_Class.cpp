// ============================================================================
// Files/IAP/IAPProduct_Class.cpp
// ============================================================================

#include <stdio.h>
#include <string.h>
#if !defined(_WIN32)
#include <strings.h>

#endif
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/IAP/IAPProduct_Class.h"

extern "C" {
#include "json-c-0.9/json_object.h"
#include "json-c-0.9/linkhash.h"
}

// Peer data-structure GML builtin functions (owned by Files/Support/Support_Data_Structures.cpp)
extern void F_DsMapFindValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsMapClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsMapAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// ----------------------------------------------------------------------------
// CIAPProduct::SetFromProduct (0x0063c290)
// ----------------------------------------------------------------------------
void CIAPProduct::SetFromProduct(const CIAPProduct& _product)
{
    SetProductID(_product.m_productID);
    SetTitle(_product.m_title);
    SetDescription(_product.m_description);
    SetPrice(_product.m_price);
    SetType(_product.m_type);
}

// ----------------------------------------------------------------------------
// CIAPProduct::GetProductType (0x0063c340)
// ----------------------------------------------------------------------------
eProductType CIAPProduct::GetProductType(const CIAPProduct& _product)
{
    if (_product.m_type != NULL)
    {
        if (strcasecmp(_product.m_type, "subscription") == 0)
        {
            return eProductTypeSubscription;
        }
        if (strcasecmp(_product.m_type, "consumable") == 0)
        {
            return eProductTypeConsumable;
        }
    }
    return eProductTypeDurable;
}

// ----------------------------------------------------------------------------
// CIAPProduct::SetFromJSON (0x0063c390)
// ----------------------------------------------------------------------------
void CIAPProduct::SetFromJSON(json_object* jobj)
{
    lh_table* pTable = json_object_get_object(jobj);
    for (lh_entry* entry = pTable->head; entry != NULL; entry = entry->next)
    {
        json_object* val = (json_object*)entry->v;
        if (val == NULL)
        {
            continue;
        }

        const char* key = (const char*)entry->k;
        if (json_object_get_type(val) == json_type_string)
        {
            if (strcasecmp(key, "productId") == 0)
            {
                SetProductID(json_object_get_string(val));
            }
            else if (strcasecmp(key, "title") == 0)
            {
                SetTitle(json_object_get_string(val));
            }
            else if (strcasecmp(key, "price") == 0)
            {
                SetPrice(json_object_get_string(val));
            }
            else if (strcasecmp(key, "description") == 0)
            {
                SetDescription(json_object_get_string(val));
            }
            else if (strcasecmp(key, "type") == 0)
            {
                SetType(json_object_get_string(val));
            }
        }
    }
}

// ----------------------------------------------------------------------------
// CIAPProduct::SetFromMap (0x0063c530)
// ----------------------------------------------------------------------------
void CIAPProduct::SetFromMap(int map)
{
    RValue res;
    RValue args[2];

    // Product ID
    memset(&res, 0, sizeof(RValue));
    res.kind = VALUE_UNDEFINED;
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)map;
    YYSetString(&args[1], "id");
    F_DsMapFindValue(res, NULL, NULL, 2, args);
    if (((res.kind & MASK_KIND_RVALUE) == VALUE_STRING) && (res.pRefString != NULL) && (res.pRefString->get() != NULL))
    {
        SetProductID(res.pRefString->get());
    }
    FREE_RValue(&res);

    // Title
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)map;
    YYSetString(&args[1], "title");
    F_DsMapFindValue(res, NULL, NULL, 2, args);
    if (((res.kind & MASK_KIND_RVALUE) == VALUE_STRING) && (res.pRefString != NULL) && (res.pRefString->get() != NULL))
    {
        SetTitle(res.pRefString->get());
    }
    FREE_RValue(&res);

    // Description
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)map;
    YYSetString(&args[1], "description");
    F_DsMapFindValue(res, NULL, NULL, 2, args);
    if (((res.kind & MASK_KIND_RVALUE) == VALUE_STRING) && (res.pRefString != NULL) && (res.pRefString->get() != NULL))
    {
        SetDescription(res.pRefString->get());
    }
    FREE_RValue(&res);

    // Price (may be a string or a numeric real)
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)map;
    YYSetString(&args[1], "price");
    F_DsMapFindValue(res, NULL, NULL, 2, args);
    if (res.kind == VALUE_REAL)
    {
        char* pBuf = (char*)MemoryManager::Alloc(512, "Files/IAP/IAPProduct_Class.cpp", 133, true);
        sprintf(pBuf, "%.2f", res.val);
        SetPrice(pBuf);
        if (pBuf != NULL)
        {
            MemoryManager::Free(pBuf);
        }
    }
    else if (((res.kind & MASK_KIND_RVALUE) == VALUE_STRING) && (res.pRefString != NULL) && (res.pRefString->get() != NULL))
    {
        SetPrice(res.pRefString->get());
    }
    FREE_RValue(&res);

    // Type (falls back to "itemType" if "type" is absent or not a string)
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)map;
    YYSetString(&args[1], "type");
    F_DsMapFindValue(res, NULL, NULL, 2, args);
    if (((res.kind & MASK_KIND_RVALUE) == VALUE_STRING) && (res.pRefString != NULL) && (res.pRefString->get() != NULL))
    {
        SetType(res.pRefString->get());
    }
    else
    {
        FREE_RValue(&res);
        args[0].kind = VALUE_REAL;
        args[0].val  = (double)map;
        YYSetString(&args[1], "itemType");
        F_DsMapFindValue(res, NULL, NULL, 2, args);
        if (((res.kind & MASK_KIND_RVALUE) == VALUE_STRING) && (res.pRefString != NULL) && (res.pRefString->get() != NULL))
        {
            SetType(res.pRefString->get());
        }
    }
}

// ----------------------------------------------------------------------------
// CIAPProduct::PopulateMap (0x0063c9f0)
// ----------------------------------------------------------------------------
void CIAPProduct::PopulateMap(int _dsMap)
{
    RValue args[3];
    RValue res;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsMap;
    F_DsMapClear(res, NULL, NULL, 1, args);

    YYSetString(&args[1], "id");
    YYSetString(&args[2], m_productID);
    F_DsMapAdd(res, NULL, NULL, 3, args);

    if (m_title != NULL)
    {
        YYCreateString(&args[1], "title");
        YYCreateString(&args[2], m_title);
        F_DsMapAdd(res, NULL, NULL, 3, args);
    }

    if (m_description != NULL)
    {
        YYCreateString(&args[1], "description");
        YYCreateString(&args[2], m_description);
        F_DsMapAdd(res, NULL, NULL, 3, args);
    }

    if (m_price != NULL)
    {
        YYCreateString(&args[1], "price");
        YYCreateString(&args[2], m_price);
        F_DsMapAdd(res, NULL, NULL, 3, args);
    }

    if (m_type != NULL)
    {
        YYCreateString(&args[1], "type");
        YYCreateString(&args[2], m_type);
        F_DsMapAdd(res, NULL, NULL, 3, args);
    }

    YYCreateString(&args[1], "verified");
    args[2].kind = VALUE_REAL;
    args[2].val  = m_verified ? 1.0 : 0.0;
    F_DsMapAdd(res, NULL, NULL, 3, args);
}
