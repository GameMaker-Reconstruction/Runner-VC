#ifndef __IAPPURCHASE_CLASS_H__
#define __IAPPURCHASE_CLASS_H__

// ============================================================================
// Files/IAP/IAPPurchase_Class.h
// Represents an individual In-App Purchase transaction receipt and state.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/LLVM/YYStd.h"

#include "Files/Function/YoYo_InAppPurchases.h"

struct json_object;

typedef const char* String;

// ============================================================================
// CIAPPurchase (Files/IAP/IAPPurchase_Class.h:11, sizeof == 32 / 0x20)
// ============================================================================

class CIAPPurchase
{
private:
    String         m_orderID;
    String         m_productID;
    String         m_receipt;
    String         m_token;
    String         m_payload;
    int            m_responseCode;
    long int       m_purchaseTime;
    ePurchaseState m_purchaseState;

public:
    CIAPPurchase()
        : m_orderID(NULL)
        , m_productID(NULL)
        , m_receipt(NULL)
        , m_token(NULL)
        , m_payload(NULL)
        , m_responseCode(0)
        , m_purchaseTime(0)
        , m_purchaseState(ePurchaseUnavailable)
    {
    }

    CIAPPurchase(const CIAPPurchase& _other)
        : m_orderID(NULL)
        , m_productID(NULL)
        , m_receipt(NULL)
        , m_token(NULL)
        , m_payload(NULL)
        , m_responseCode(0)
        , m_purchaseTime(0)
        , m_purchaseState(ePurchaseUnavailable)
    {
        SetFromPurchase(_other);
    }

    ~CIAPPurchase()
    {
        if (m_orderID != NULL)   { YYFree(m_orderID);   m_orderID = NULL; }
        if (m_productID != NULL) { YYFree(m_productID); m_productID = NULL; }
        if (m_receipt != NULL)   { YYFree(m_receipt);   m_receipt = NULL; }
        if (m_token != NULL)     { YYFree(m_token);     m_token = NULL; }
        if (m_payload != NULL)   { YYFree(m_payload);   m_payload = NULL; }
    }

    void SetFromPurchase(const CIAPPurchase& _purchase);
    int  SetFromJSON(json_object* jobj);

    void PopulateMap(int _dsMap);

    void SetProductID(String _id)
    {
        if (m_productID != NULL) { YYFree(m_productID); }
        m_productID = YYStrDup(_id);
    }

    void SetOrderID(String _id)
    {
        if (m_orderID != NULL) { YYFree(m_orderID); }
        m_orderID = YYStrDup(_id);
    }

    void SetReceipt(String _receipt)
    {
        if (m_receipt != NULL) { YYFree(m_receipt); }
        m_receipt = YYStrDup(_receipt);
    }

    void SetToken(String _token)
    {
        if (m_token != NULL) { YYFree(m_token); }
        m_token = YYStrDup(_token);
    }

    void SetPayload(String _payload)
    {
        if (m_payload != NULL) { YYFree(m_payload); }
        m_payload = YYStrDup(_payload);
    }

    void SetTime(long int _time)           { m_purchaseTime = _time; }
    void SetState(ePurchaseState _state)   { m_purchaseState = _state; }
    void SetResponseCode(int _code)        { m_responseCode = _code; }

    String         GetProductID() const    { return m_productID; }
    String         GetOrderID() const      { return m_orderID; }
    String         GetReceipt() const      { return m_receipt; }
    String         GetToken() const        { return m_token; }
    String         GetPayload() const      { return m_payload; }
    int            GetResponseCode() const { return m_responseCode; }
    long int       GetTime() const         { return m_purchaseTime; }
    ePurchaseState GetState() const        { return m_purchaseState; }

    friend struct _CIAPPurchaseLayoutCheck;
};

struct _CIAPPurchaseLayoutCheck
{
};

#endif // __IAPPURCHASE_CLASS_H__
