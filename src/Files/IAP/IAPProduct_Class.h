#ifndef __IAPPRODUCT_CLASS_H__
#define __IAPPRODUCT_CLASS_H__

// ============================================================================
// Files/IAP/IAPProduct_Class.h
// Represents a single In-App Purchase product catalog entry and provides
// conversion routines between JSON objects, GML ds_maps, and native fields.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/LLVM/YYStd.h"

#include "Files/Function/YoYo_InAppPurchases.h"


struct json_object;

typedef const char* String;

// ============================================================================
// CIAPProduct (Files/IAP/IAPProduct_Class.h:11, sizeof == 24 / 0x18)
// ============================================================================

class CIAPProduct
{
private:
    /* +0x0000 */ String m_productID;
    /* +0x0004 */ String m_title;
    /* +0x0008 */ String m_description;
    /* +0x000c */ String m_price;
    /* +0x0010 */ String m_type;
    /* +0x0014 */ bool   m_verified;

public:
    CIAPProduct()
        : m_productID(NULL)
        , m_title(NULL)
        , m_description(NULL)
        , m_price(NULL)
        , m_type(NULL)
        , m_verified(false)
    {
    }

    ~CIAPProduct()
    {
        if (m_productID != NULL)   { YYFree(m_productID);   m_productID = NULL; }
        if (m_title != NULL)       { YYFree(m_title);       m_title = NULL; }
        if (m_description != NULL) { YYFree(m_description); m_description = NULL; }
        if (m_price != NULL)       { YYFree(m_price);       m_price = NULL; }
        if (m_type != NULL)        { YYFree(m_type);        m_type = NULL; }
    }

    void SetFromProduct(const CIAPProduct& _product);
    void SetFromJSON(json_object* jobj);
    void SetFromMap(int map);

    void PopulateMap(int _dsMap);

    void SetProductID(String _id)
    {
        if (m_productID != NULL) { YYFree(m_productID); }
        m_productID = YYStrDup(_id);
    }

    void SetTitle(String _title)
    {
        if (m_title != NULL) { YYFree(m_title); }
        m_title = YYStrDup(_title);
    }

    void SetDescription(String _desc)
    {
        if (m_description != NULL) { YYFree(m_description); }
        m_description = YYStrDup(_desc);
    }

    void SetPrice(String _price)
    {
        if (m_price != NULL) { YYFree(m_price); }
        m_price = YYStrDup(_price);
    }

    void SetType(String _type)
    {
        if (m_type != NULL) { YYFree(m_type); }
        m_type = YYStrDup(_type);
    }

    void SetVerified()
    {
        m_verified = true;
    }

    String GetProductID() const   { return m_productID; }
    String GetTitle() const       { return m_title; }
    String GetDescription() const { return m_description; }
    String GetPrice() const       { return m_price; }
    String GetType() const        { return m_type; }
    bool   GetVerified() const    { return m_verified; }

    static eProductType GetProductType(const CIAPProduct& _product);

    friend struct _CIAPProductLayoutCheck;
};

struct _CIAPProductLayoutCheck
{
    YY_LAYOUT_ASSERT(sizeof(CIAPProduct) == 24,                        "CIAPProduct size mismatch");
    YY_LAYOUT_ASSERT(offsetof(CIAPProduct, m_productID)   == 0x00,     "CIAPProduct::m_productID offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CIAPProduct, m_title)       == 0x04,     "CIAPProduct::m_title offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CIAPProduct, m_description) == 0x08,     "CIAPProduct::m_description offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CIAPProduct, m_price)       == 0x0c,     "CIAPProduct::m_price offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CIAPProduct, m_type)        == 0x10,     "CIAPProduct::m_type offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CIAPProduct, m_verified)    == 0x14,     "CIAPProduct::m_verified offset mismatch");
};

#endif // __IAPPRODUCT_CLASS_H__
