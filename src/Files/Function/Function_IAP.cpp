// ============================================================================
// Files/Function/Function_IAP.cpp
// Cross-platform In-App Purchases (IAP) catalog, transaction cache, deferred
// request queue, async event dispatch, and GML runtime functions.
// ============================================================================

#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#if !defined(_WIN32)
#include <strings.h>

#endif
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Event/Event_Main.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Object/Object_Main.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Variable/Variable_BuiltIn.h"
#include "Files/IAP/IAPProduct_Class.h"
#include "Files/IAP/IAPPurchase_Class.h"
#include "Files/Function/YoYo_Functions.h"
#include "Files/Function/YoYo_InAppPurchases.h"

extern "C" {
#include "json-c-0.9/json_object.h"
#include "json-c-0.9/json_tokener.h"
#include "json-c-0.9/linkhash.h"
}

// Peer GML built-ins
extern void F_JsonDecode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsMapClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsMapDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsListSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsListFindValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// ============================================================================
// File-scope globals
// ============================================================================

eProductStoreState        g_IAPStoreState           = eStoreUninitialised;
DynamicArrayOfCIAPProduct theproducts               = { 0, NULL };
int                       productcount              = 0;
DynamicArrayOfCIAPPurchase thepurchases             = { 0, NULL };
int                       purchasecount             = 0;
static Mutex*             g_pIAPMutex               = NULL;
static int                g_IAPEventQueue           = -1;
static int                g_IAPPendingRequestsQueue = -1;

// ============================================================================
// Internal helpers
// ============================================================================

static inline bool IsJsonErrorPtr(const json_object* ptr)
{
    return ((uintptr_t)ptr > (uintptr_t)-4000L);
}

// ----------------------------------------------------------------------------
// SetupIAPDsMap (0x007167c0)
// ----------------------------------------------------------------------------
static CDS_Map* SetupIAPDsMap(int _num, ...)
{
    CDS_Map* pMap = new CDS_Map();

    va_list args;
    va_start(args, _num);
    for (int i = 0; i < _num; ++i)
    {
        RValue key;
        RValue val;
        memset(&key, 0, sizeof(key));
        memset(&val, 0, sizeof(val));

        const char* pKeyStr = va_arg(args, const char*);
        YYSetString(&key, pKeyStr);

        double      realVal = va_arg(args, double);
        const char* pValStr = va_arg(args, const char*);
        val.val = realVal;
        if (pValStr != NULL)
        {
            YYSetString(&val, pValStr);
        }

        pMap->Add(&key, &val);
        FREE_RValue(&key);
        FREE_RValue(&val);
    }
    va_end(args);

    return pMap;
}

// ----------------------------------------------------------------------------
// GetProductIndex (0x00716c00)
// ----------------------------------------------------------------------------
static int GetProductIndex(const RValue& arg)
{
    if (arg.kind == VALUE_REAL)
    {
        int idx = YYGetInt32(&arg, 0);
        if (idx >= 0 && idx < productcount)
        {
            return idx;
        }
        return -1;
    }

    if (productcount > 0)
    {
        const char* pId = NULL;
        if ((arg.kind & MASK_KIND_RVALUE) == VALUE_STRING && arg.pRefString != NULL)
        {
            pId = arg.pRefString->m_thing;
        }

        for (int i = 0; i < productcount; ++i)
        {
            if (strcmp(theproducts.arr[i]->GetProductID(), pId) == 0)
            {
                return i;
            }
        }
    }

    return -1;
}

// ----------------------------------------------------------------------------
// QueueOrExecute helper logic inlined by original compiler
// ----------------------------------------------------------------------------
static void QueuePendingIAPRequest(CDS_Map* _pMap)
{
    if (g_IAPPendingRequestsQueue == -1)
    {
        g_IAPPendingRequestsQueue = DsQueueCreate();
    }
    DsQueueEnqueuePtr(g_IAPPendingRequestsQueue, 1, 0.0, _pMap);
}

static void QueueIAPEvent(CDS_Map* _pMap)
{
    if (g_IAPEventQueue == -1)
    {
        g_IAPEventQueue = DsQueueCreate();
    }
    DsQueueEnqueuePtr(g_IAPEventQueue, 1, 0.0, _pMap);
}

// ----------------------------------------------------------------------------
// ExecuteIAPRequest (0x00717930)
// ----------------------------------------------------------------------------
static void ExecuteIAPRequest(CDS_Map* pMap)
{
    DS_AutoMutex lock;

    RValue key;
    YYSetString(&key, "type");
    MapStore* pTypeEntry = pMap->Find(&key);
    FREE_RValue(&key);

    int reqType = YYGetInt32(&pTypeEntry->value, 0);
    switch (reqType)
    {
        case eIAPRequest_Activate:
            g_IAPStoreState = eStoreLoading;
            IAP_ActivateM();
            break;

        case eIAPRequest_Acquire:
        {
            g_IAPStoreState = eStoreProcessing;

            YYSetString(&key, "product");
            MapStore* pProduct = pMap->Find(&key);
            FREE_RValue(&key);

            YYSetString(&key, "purchaseIndex");
            MapStore* pIndex = pMap->Find(&key);
            FREE_RValue(&key);

            YYSetString(&key, "payload");
            MapStore* pPayload = pMap->Find(&key);
            FREE_RValue(&key);

            const char* pProductId = NULL;
            if ((pProduct->value.kind & MASK_KIND_RVALUE) == VALUE_STRING && pProduct->value.pRefString != NULL)
            {
                pProductId = pProduct->value.pRefString->m_thing;
            }

            const char* pPayloadStr = NULL;
            if ((pPayload->value.kind & MASK_KIND_RVALUE) == VALUE_STRING && pPayload->value.pRefString != NULL)
            {
                pPayloadStr = pPayload->value.pRefString->m_thing;
            }

            int purchaseIdx = YYGetInt32(&pIndex->value, 0);
            IAP_AcquireM(pProductId, pPayloadStr, purchaseIdx);
            break;
        }

        case eIAPRequest_Consume:
        {
            g_IAPStoreState = eStoreProcessing;

            YYSetString(&key, "product");
            MapStore* pProduct = pMap->Find(&key);
            FREE_RValue(&key);

            const char* pProductId = NULL;
            if ((pProduct->value.kind & MASK_KIND_RVALUE) == VALUE_STRING && pProduct->value.pRefString != NULL)
            {
                pProductId = pProduct->value.pRefString->m_thing;
            }

            IAP_ConsumeM(pProductId);
            break;
        }

        case eIAPRequest_ProductDetails:
        {
            g_IAPStoreState = eStoreProcessing;

            YYSetString(&key, "product");
            MapStore* pProduct = pMap->Find(&key);
            FREE_RValue(&key);

            const char* pProductId = NULL;
            if ((pProduct->value.kind & MASK_KIND_RVALUE) == VALUE_STRING && pProduct->value.pRefString != NULL)
            {
                pProductId = pProduct->value.pRefString->m_thing;
            }

            IAP_GetProductDetailM(pProductId);
            break;
        }

        case eIAPRequest_Restore:
            g_IAPStoreState = eStoreRestoring;
            IAP_RestoreM();
            break;

        default:
            g_IAPStoreState = eStoreAvailable;
            break;
    }

    int mapIdx = FindFreeDsMapIndex();
    themaps.arr[mapIdx] = pMap;
    DestroyDsMap(mapIdx);
}

// ----------------------------------------------------------------------------
// YYIAPEventsDispatch (0x00714fa0)
// ----------------------------------------------------------------------------
void YYIAPEventsDispatch()
{
    DS_AutoMutex lock;

    g_pIAPMutex->Lock();
    CDS_Map** pQueueMaps = NULL;
    int       numEvents  = 0;
    if (g_IAPEventQueue >= 0 && DsQueueSize(g_IAPEventQueue) > 0)
    {
        int qSize = DsQueueSize(g_IAPEventQueue);
        pQueueMaps = (CDS_Map**)alloca((size_t)qSize * sizeof(CDS_Map*));
        RValue res;
        res.v32 = 0;
        while (DsQueueSize(g_IAPEventQueue) > 0)
        {
            DsQueueDequeue(g_IAPEventQueue, res);
            pQueueMaps[numEvents++] = (CDS_Map*)res.ptr;
        }
        DsQueueClear(g_IAPEventQueue);
    }
    g_pIAPMutex->Unlock();

    for (int evIdx = 0; evIdx < numEvents; ++evIdx)
    {
        int      ind  = FindFreeDsMapIndex();
        CDS_Map* pMap = pQueueMaps[evIdx];
        themaps.arr[ind] = pMap;

        RValue key;
        YYSetString(&key, "type");
        MapStore* pType = pMap->Find(&key);
        FREE_RValue(&key);

        if (pType != NULL)
        {
            bool runDeferred = false;
            int  evType      = (int)lrint(pType->value.val);

            switch (evType)
            {
                case eIAPEventType_StoreLoad:
                {
                    YYSetString(&key, "status");
                    MapStore* pStatus = pMap->Find(&key);
                    FREE_RValue(&key);

                    if ((int)lrint(pStatus->value.val) == eIAPStoreLoad_Success)
                    {
                        runDeferred = true;
                    }
                    else
                    {
                        g_IAPStoreState = eStoreUnavailable;
                    }
                    break;
                }

                case eIAPEventType_ProductUpdate:
                {
                    RValue jsonKey;
                    YYSetString(&jsonKey, "json");
                    MapStore*    pJsonEntry = pMap->Find(&jsonKey);
                    json_object* jobj       = (json_object*)(intptr_t)pJsonEntry->value.val;

                    CIAPProduct product;
                    product.SetFromJSON(jobj);

                    int         prodIdx = -1;
                    const char* prodId  = NULL;
                    if (product.GetProductID() != NULL)
                    {
                        RValue idVal;
                        YYSetString(&idVal, product.GetProductID());
                        prodIdx = GetProductIndex(idVal);
                        FREE_RValue(&idVal);

                        if (prodIdx < 0)
                        {
                            prodIdx = productcount++;
                            if (prodIdx >= theproducts.length)
                            {
                                MemoryManager::SetLength((void**)&theproducts.arr, productcount * (int)sizeof(CIAPProduct*));
                                theproducts.length      = productcount;
                                theproducts.arr[prodIdx] = new CIAPProduct();
                            }
                        }

                        theproducts.arr[prodIdx]->SetFromProduct(product);
                        theproducts.arr[prodIdx]->SetVerified();
                        prodId = product.GetProductID();
                    }

                    pMap->Add("product", 0.0, prodId);
                    pMap->Add("index", (double)prodIdx, NULL);
                    pMap->Delete(&jsonKey);
                    FREE_RValue(&jsonKey);
                    json_object_put(jobj);

                    if (g_IAPStoreState != eStoreLoading)
                    {
                        runDeferred = true;
                    }
                    break;
                }

                case eIAPEventType_PurchaseUpdate:
                {
                    RValue jsonKey;
                    YYSetString(&jsonKey, "json");
                    MapStore*    pJsonEntry = pMap->Find(&jsonKey);
                    json_object* jobj       = (json_object*)(intptr_t)pJsonEntry->value.val;

                    CIAPPurchase purchase;
                    int          purchIdx = purchase.SetFromJSON(jobj);

                    if (purchase.GetProductID() != NULL)
                    {
                        bool matchedIndex = (purchIdx >= 0 &&
                                             thepurchases.arr[purchIdx]->GetProductID() != NULL &&
                                             strcasecmp(purchase.GetProductID(), thepurchases.arr[purchIdx]->GetProductID()) == 0);

                        if (!matchedIndex)
                        {
                            RValue orderVal;
                            YYSetString(&orderVal, purchase.GetOrderID());
                            if (orderVal.kind == VALUE_REAL)
                            {
                                purchIdx = YYGetInt32(&orderVal, 0);
                            }
                            else
                            {
                                purchIdx = -1;
                                if ((orderVal.kind & MASK_KIND_RVALUE) == VALUE_STRING &&
                                    orderVal.pRefString != NULL &&
                                    orderVal.pRefString->m_thing != NULL)
                                {
                                    const char* pOrderId = orderVal.pRefString->m_thing;
                                    for (int i = 0; i < purchasecount; ++i)
                                    {
                                        if (thepurchases.arr[i] != NULL &&
                                            thepurchases.arr[i]->GetOrderID() != NULL &&
                                            strcmp(thepurchases.arr[i]->GetOrderID(), pOrderId) == 0)
                                        {
                                            purchIdx = i;
                                            break;
                                        }
                                    }
                                }
                            }
                            FREE_RValue(&orderVal);

                            if (purchIdx < 0)
                            {
                                // Look for an existing pending purchase with the same product ID and no order ID yet
                                for (int i = 0; i < purchasecount; ++i)
                                {
                                    if (thepurchases.arr[i] != NULL &&
                                        strcmp(thepurchases.arr[i]->GetProductID(), purchase.GetProductID()) == 0 &&
                                        thepurchases.arr[i]->GetOrderID() == NULL)
                                    {
                                        purchIdx = i;
                                        break;
                                    }
                                }
                            }

                            if (purchIdx < 0)
                            {
                                // Reuse any free NULL slot before growing
                                int freeSlot = -1;
                                for (int i = 0; i < purchasecount; ++i)
                                {
                                    if (thepurchases.arr[i] == NULL)
                                    {
                                        freeSlot = i;
                                        break;
                                    }
                                }

                                if (freeSlot >= 0)
                                {
                                    thepurchases.arr[freeSlot] = new CIAPPurchase();
                                    purchIdx = freeSlot;
                                }
                                else
                                {
                                    purchIdx = purchasecount++;
                                    if (thepurchases.length <= purchIdx)
                                    {
                                        MemoryManager::SetLength((void**)&thepurchases.arr, purchasecount * (int)sizeof(CIAPPurchase*));
                                        thepurchases.length = purchasecount;
                                    }
                                    thepurchases.arr[purchIdx] = new CIAPPurchase();
                                }
                            }
                        }

                        thepurchases.arr[purchIdx]->SetFromPurchase(purchase);
                    }

                    pMap->Add("index", (double)purchIdx, NULL);
                    pMap->Add("response", (double)purchase.GetResponseCode(), NULL);
                    pMap->Delete(&jsonKey);
                    FREE_RValue(&jsonKey);
                    json_object_put(jobj);

                    if (g_IAPStoreState != eStoreLoading && g_IAPStoreState != eStoreRestoring)
                    {
                        runDeferred = true;
                    }
                    break;
                }

                case eIAPEventType_Consume:
                {
                    RValue jsonKey;
                    YYSetString(&jsonKey, "json");
                    MapStore*    pJsonEntry = pMap->Find(&jsonKey);
                    json_object* jobj       = (json_object*)(intptr_t)pJsonEntry->value.val;

                    lh_table*   pTable    = json_object_get_object(jobj);
                    const char* productId = NULL;
                    const char* token     = NULL;
                    bool        consumed  = false;

                    for (lh_entry* entry = pTable->head; entry != NULL; entry = entry->next)
                    {
                        const char*  k = (const char*)entry->k;
                        json_object* v = (json_object*)entry->v;
                        if (strcasecmp(k, "productId") == 0)
                        {
                            productId = json_object_get_string(v);
                        }
                        else if (strcasecmp(k, "token") == 0)
                        {
                            token = json_object_get_string(v);
                        }
                        else if (strcasecmp(k, "consumed") == 0)
                        {
                            consumed = (strcasecmp("true", json_object_get_string(v)) == 0);
                        }
                    }

                    if (productId != NULL && consumed)
                    {
                        dbg_csol.Output("BILLING(R): Product %s has been consumed\n", productId);
                        if (thepurchases.length > 0)
                        {
                            for (int i = 0; i < purchasecount; ++i)
                            {
                                CIAPPurchase* pPurch = thepurchases.arr[i];
                                if (pPurch != NULL &&
                                    pPurch->GetProductID() != NULL &&
                                    pPurch->GetToken() != NULL &&
                                    strcmp(pPurch->GetProductID(), productId) == 0 &&
                                    strcmp(pPurch->GetToken(), token) == 0)
                                {
                                    dbg_csol.Output("BILLING(R): Invalidating purchase %d\n", i);
                                    delete pPurch;
                                    thepurchases.arr[i] = NULL;
                                }
                            }
                        }
                    }

                    pMap->Add("product", 0.0, productId);
                    pMap->Add("consumed", consumed ? 1.0 : 0.0, NULL);
                    pMap->Delete(&jsonKey);
                    FREE_RValue(&jsonKey);
                    json_object_put(jobj);

                    runDeferred = true;
                    break;
                }

                case eIAPEventType_Restore:
                    runDeferred = true;
                    break;

                default:
                    break;
            }

            if (runDeferred)
            {
                g_IAPStoreState = eStoreAvailable;
                if (DsQueueSize(g_IAPPendingRequestsQueue) != 0)
                {
                    RValue res;
                    res.kind = VALUE_REAL;
                    res.v32  = 0;
                    DsQueueDequeue(g_IAPPendingRequestsQueue, res);
                    CDS_Map* pReqMap = (CDS_Map*)res.ptr;

                    YYSetString(&res, "type");
                    MapStore* pReqType = pReqMap->Find(&res);
                    FREE_RValue(&res);

                    dbg_csol.Output("BILLING: Executing deferred request=%d\n", (int)lrint(pReqType->value.val));
                    ExecuteIAPRequest(pReqMap);
                }
            }
        }

        // Dispatch Async IAP Event (ev_other = 7, ev_web_iap = 66)
        g_IAP_EventData = ind;
        int64 createCounter = CInstance::ms_CurrentCreateCounter++;
        for (int i = 0; i < obj_numb_event[7][66]; ++i)
        {
            int objId = obj_has_event[7][66].arr[i];
            CObjectGM* pObj = Object_Data(objId);
            if (pObj != NULL)
            {
                SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
                while (pNode != NULL)
                {
                    CInstance* pInst = pNode->m_pObj;
                    if (pInst == NULL)
                    {
                        break;
                    }
                    pNode = pNode->m_pNext;
                    if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= createCounter)
                    {
                        Perform_Event(pInst, pInst, 7, 66);
                    }
                }
            }
        }

        DestroyDsMap(ind);
    }
}

// ----------------------------------------------------------------------------
// F_IAP_Activate (0x00716240)
// ----------------------------------------------------------------------------
void F_IAP_Activate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    if (argc <= 0)
    {
        return;
    }

    if (arg[0].kind == VALUE_STRING)
    {
        F_JsonDecode(Result, selfinst, otherinst, argc, arg);
        int mapIdx = (int)lrint(Result.val);
        if (mapIdx >= 0)
        {
            DS_AutoMutex lock;
            int mapSize = themaps.arr[mapIdx]->Size();
            if (mapSize > productcount)
            {
                MemoryManager::SetLength((void**)&theproducts.arr, mapSize * (int)sizeof(CIAPProduct*));
                theproducts.length = mapSize;
            }

            RValue keyCopy;
            RValue valCopy;
            for (MapStore* pEntry = themaps.arr[mapIdx]->FindFirst();
                 pEntry != NULL;
                 pEntry = themaps.arr[mapIdx]->FindNext(&keyCopy))
            {
                CIAPProduct* pProd = new CIAPProduct();
                theproducts.arr[productcount++] = pProd;

                keyCopy       = pEntry->key;
                keyCopy.kind &= MASK_KIND_RVALUE;
                const char* pId = NULL;
                if (keyCopy.kind == VALUE_STRING && keyCopy.pRefString != NULL)
                {
                    pId = keyCopy.pRefString->m_thing;
                }
                pProd->SetProductID(pId);

                valCopy       = pEntry->value;
                valCopy.kind &= MASK_KIND_RVALUE;
                int subMap    = YYGetInt32(&valCopy, 0);
                if (subMap >= 0)
                {
                    pProd->SetFromMap(subMap);
                }
            }

            RValue mapArg;
            mapArg.kind = VALUE_REAL;
            mapArg.val  = (double)mapIdx;
            F_DsMapClear(Result, selfinst, otherinst, 1, &mapArg);
            F_DsMapDestroy(Result, selfinst, otherinst, 1, &mapArg);
        }
    }
    else if (arg[0].kind == VALUE_REAL)
    {
        RValue listArgs[2];
        RValue listRes;
        listRes.v32      = 0;
        listArgs[0].kind = VALUE_REAL;
        listArgs[0].val  = (double)YYGetInt32(arg, 0);
        F_DsListSize(listRes, NULL, NULL, 1, listArgs);

        for (int i = 0; i < productcount; ++i)
        {
            if (theproducts.arr[i] != NULL)
            {
                delete theproducts.arr[i];
                theproducts.arr[i] = NULL;
            }
        }

        int listSize = (int)listRes.val;
        if (listSize > productcount)
        {
            MemoryManager::SetLength((void**)&theproducts.arr, listSize * (int)sizeof(CIAPProduct*));
            theproducts.length = listSize;
            productcount       = listSize;
        }

        for (int i = 0; i < listSize; ++i)
        {
            listArgs[1].kind = VALUE_REAL;
            listArgs[1].val  = (double)i;
            F_DsListFindValue(listRes, NULL, NULL, 2, listArgs);
            if (listRes.val >= 0.0)
            {
                int subMap = (int)listRes.val;
                theproducts.arr[i] = new CIAPProduct();
                theproducts.arr[i]->SetFromMap(subMap);
            }
        }
    }

    CDS_Map* pReqMap = SetupIAPDsMap(1, "type", (double)eIAPRequest_Activate, NULL);
    switch (g_IAPStoreState)
    {
        case eStoreUninitialised:
        case eStoreUnavailable:
            ExecuteIAPRequest(pReqMap);
            break;

        case eStoreLoading:
        case eStoreProcessing:
            dbg_csol.Output("BILLING: Request deferred, store isn't available right now\n");
            QueuePendingIAPRequest(pReqMap);
            break;

        case eStoreAvailable:
            dbg_csol.Output("BILLING: Activate request ignored; Store has already loaded\n");
            break;

        default:
            break;
    }
}

// ----------------------------------------------------------------------------
// F_IAP_StoreState (0x00716910)
// ----------------------------------------------------------------------------
void F_IAP_StoreState(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)g_IAPStoreState;
}

// ----------------------------------------------------------------------------
// F_IAP_Acquire (0x00716930)
// ----------------------------------------------------------------------------
void F_IAP_Acquire(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    const char* pPayload   = YYGetString(arg, 1);
    int         productIdx = GetProductIndex(arg[0]);
    if (productIdx < 0 || productIdx >= theproducts.length)
    {
        dbg_csol.Output("BILLING(R): Error, product %s does not exist\n", pPayload);
        return;
    }

    const char* pProductId = theproducts.arr[productIdx]->GetProductID();

    int purchIdx = -1;
    for (int i = 0; i < purchasecount; ++i)
    {
        if (thepurchases.arr[i] == NULL)
        {
            purchIdx = i;
            break;
        }
    }

    if (purchIdx >= 0)
    {
        thepurchases.arr[purchIdx] = new CIAPPurchase();
    }
    else
    {
        purchIdx = purchasecount++;
        if (thepurchases.length <= purchIdx)
        {
            MemoryManager::SetLength((void**)&thepurchases.arr, purchasecount * (int)sizeof(CIAPPurchase*));
            thepurchases.length = purchasecount;
        }
        thepurchases.arr[purchIdx] = new CIAPPurchase();
    }

    thepurchases.arr[purchIdx]->SetProductID(pProductId);

    CDS_Map* pReqMap = SetupIAPDsMap(
        4,
        "type",          (double)eIAPRequest_Acquire, NULL,
        "product",       0.0,                         pProductId,
        "payload",       0.0,                         pPayload,
        "purchaseIndex", (double)purchIdx,            NULL);

    switch (g_IAPStoreState)
    {
        case eStoreUninitialised:
        case eStoreUnavailable:
            dbg_csol.Output("BILLING: Request ignored; Store is not available\n");
            break;

        case eStoreLoading:
        case eStoreProcessing:
            dbg_csol.Output("BILLING: Request deferred, store isn't available right now\n");
            QueuePendingIAPRequest(pReqMap);
            break;

        case eStoreAvailable:
            ExecuteIAPRequest(pReqMap);
            break;

        default:
            break;
    }

    Result.val = (double)purchIdx;
}

// ----------------------------------------------------------------------------
// F_IAP_Consume (0x00716cd0)
// ----------------------------------------------------------------------------
void F_IAP_Consume(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int productIdx = GetProductIndex(arg[0]);
    if (productIdx < 0 || productIdx >= theproducts.length)
    {
        dbg_csol.Output("BILLING(R): Error, product %d does not exist\n", productIdx);
        return;
    }

    const char* pProductId = theproducts.arr[productIdx]->GetProductID();
    CDS_Map*    pReqMap    = SetupIAPDsMap(
        2,
        "type",    (double)eIAPRequest_Consume, NULL,
        "product", 0.0,                         pProductId);

    switch (g_IAPStoreState)
    {
        case eStoreUninitialised:
        case eStoreUnavailable:
            dbg_csol.Output("BILLING: Request ignored; Store is not available\n");
            break;

        case eStoreLoading:
        case eStoreProcessing:
            dbg_csol.Output("BILLING: Request deferred, store isn't available right now\n");
            QueuePendingIAPRequest(pReqMap);
            break;

        case eStoreAvailable:
            ExecuteIAPRequest(pReqMap);
            break;

        default:
            break;
    }
}

// ----------------------------------------------------------------------------
// F_IAP_ProductPurchased (0x00716df0)
// ----------------------------------------------------------------------------
void F_IAP_ProductPurchased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc > 0)
    {
        const char* pProductId = YYGetString(arg, 0);
        int         found      = -1;
        for (int i = 0; i < purchasecount; ++i)
        {
            CIAPPurchase* pPurch = thepurchases.arr[i];
            if (pPurch != NULL &&
                strcmp(pPurch->GetProductID(), pProductId) == 0 &&
                pPurch->GetState() == ePurchasePurchased)
            {
                found = i;
                break;
            }
        }
        Result.val = (found >= 0) ? 1.0 : 0.0;
    }
}

// ----------------------------------------------------------------------------
// F_IAP_EnumerateProducts (0x00716eb0)
// ----------------------------------------------------------------------------
void F_IAP_EnumerateProducts(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int listIdx = YYGetInt32(arg, 0);
    if (listIdx >= 0 && listIdx < listnumb && thelists.arr[listIdx] != NULL)
    {
        for (int i = 0; i < productcount; ++i)
        {
            RValue val;
            YYSetString(&val, theproducts.arr[i]->GetProductID());
            thelists.arr[listIdx]->Add(&val);
            FREE_RValue(&val);
        }
    }
    else
    {
        Error_Show_Action("Data structure with index does not exist.", false);
    }
}

// ----------------------------------------------------------------------------
// F_IAP_RestoreAll (0x00716f90)
// ----------------------------------------------------------------------------
void F_IAP_RestoreAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    CDS_Map* pReqMap = SetupIAPDsMap(1, "type", (double)eIAPRequest_Restore, NULL);
    switch (g_IAPStoreState)
    {
        case eStoreUninitialised:
        case eStoreUnavailable:
            dbg_csol.Output("BILLING: Request ignored; Store is not available\n");
            break;

        case eStoreLoading:
        case eStoreProcessing:
            dbg_csol.Output("BILLING: Request deferred, store isn't available right now\n");
            QueuePendingIAPRequest(pReqMap);
            break;

        case eStoreAvailable:
            ExecuteIAPRequest(pReqMap);
            break;

        default:
            break;
    }
}

// ----------------------------------------------------------------------------
// F_IAP_ProductDetails (0x00717050)
// ----------------------------------------------------------------------------
void F_IAP_ProductDetails(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int productIdx = GetProductIndex(arg[0]);
    if (productIdx >= 0 && productIdx < productcount)
    {
        CIAPProduct* pProd = theproducts.arr[productIdx];
        if (!pProd->GetVerified())
        {
            CDS_Map* pReqMap = SetupIAPDsMap(
                2,
                "type",    (double)eIAPRequest_ProductDetails, NULL,
                "product", 0.0,                                pProd->GetProductID());

            switch (g_IAPStoreState)
            {
                case eStoreUninitialised:
                case eStoreUnavailable:
                    dbg_csol.Output("BILLING: Request ignored; Store is not available\n");
                    break;

                case eStoreLoading:
                case eStoreProcessing:
                    dbg_csol.Output("BILLING: Request deferred, store isn't available right now\n");
                    QueuePendingIAPRequest(pReqMap);
                    break;

                case eStoreAvailable:
                    ExecuteIAPRequest(pReqMap);
                    break;

                default:
                    break;
            }
        }

        int dsMap = YYGetInt32(arg, 1);
        theproducts.arr[productIdx]->PopulateMap(dsMap);
        Result.val = 1.0;
    }
}

// ----------------------------------------------------------------------------
// F_IAP_PurchaseDetails (0x007171b0)
// ----------------------------------------------------------------------------
void F_IAP_PurchaseDetails(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int purchIdx = -1;
    if (arg[0].kind == VALUE_REAL)
    {
        purchIdx = YYGetInt32(arg, 0);
    }
    else
    {
        if ((arg[0].kind & MASK_KIND_RVALUE) != VALUE_STRING ||
            arg[0].pRefString == NULL ||
            arg[0].pRefString->m_thing == NULL)
        {
            return;
        }

        const char* pOrderId = arg[0].pRefString->m_thing;
        for (int i = 0; i < purchasecount; ++i)
        {
            if (thepurchases.arr[i] != NULL &&
                thepurchases.arr[i]->GetOrderID() != NULL &&
                strcmp(thepurchases.arr[i]->GetOrderID(), pOrderId) == 0)
            {
                purchIdx = i;
                break;
            }
        }
    }

    if (purchIdx >= 0 && purchIdx < purchasecount)
    {
        int dsMap = YYGetInt32(arg, 1);
        thepurchases.arr[purchIdx]->PopulateMap(dsMap);
        Result.val = 1.0;
    }
}

// ----------------------------------------------------------------------------
// YYIAPProductDetailsReceived (0x007172b0)
// ----------------------------------------------------------------------------
void YYIAPProductDetailsReceived(const char* _jsonData)
{
    g_pIAPMutex->Lock();
    json_object* jobj = json_tokener_parse(_jsonData);
    if (!IsJsonErrorPtr(jobj))
    {
        CDS_Map* pMap = SetupIAPDsMap(
            2,
            "type", (double)eIAPEventType_ProductUpdate, NULL,
            "json", (double)(intptr_t)jobj,              NULL);
        QueueIAPEvent(pMap);
    }
    else
    {
        dbg_csol.Output("BILLING: FATAL ERROR Product details data malformed %s\n", _jsonData);
    }
    g_pIAPMutex->Unlock();
}

// ----------------------------------------------------------------------------
// YYIAPPurchaseEvent (0x00717390)
// ----------------------------------------------------------------------------
void YYIAPPurchaseEvent(const char* _jsonData)
{
    g_pIAPMutex->Lock();
    json_object* jobj = json_tokener_parse(_jsonData);
    if (!IsJsonErrorPtr(jobj))
    {
        CDS_Map* pMap = SetupIAPDsMap(
            2,
            "type", (double)eIAPEventType_PurchaseUpdate, NULL,
            "json", (double)(intptr_t)jobj,               NULL);
        QueueIAPEvent(pMap);
    }
    else
    {
        dbg_csol.Output("BILLING: FATAL ERROR Purchase data malformed %s\n", _jsonData);
    }
    g_pIAPMutex->Unlock();
}

// ----------------------------------------------------------------------------
// YYIAPConsumeEvent (0x00717470)
// ----------------------------------------------------------------------------
void YYIAPConsumeEvent(const char* _jsonData)
{
    g_pIAPMutex->Lock();
    json_object* jobj = json_tokener_parse(_jsonData);
    if (!IsJsonErrorPtr(jobj))
    {
        CDS_Map* pMap = SetupIAPDsMap(
            2,
            "type", (double)eIAPEventType_Consume, NULL,
            "json", (double)(intptr_t)jobj,        NULL);
        QueueIAPEvent(pMap);
    }
    else
    {
        dbg_csol.Output("BILLING: FATAL ERROR Consume data malformed %s\n", _jsonData);
    }
    g_pIAPMutex->Unlock();
}

// ----------------------------------------------------------------------------
// YYIAPStoreLoadEvent (0x00717550)
// ----------------------------------------------------------------------------
void YYIAPStoreLoadEvent(int _status)
{
    g_pIAPMutex->Lock();
    CDS_Map* pMap = SetupIAPDsMap(
        2,
        "type",   (double)eIAPEventType_StoreLoad, NULL,
        "status", (double)_status,                 NULL);
    QueueIAPEvent(pMap);
    g_pIAPMutex->Unlock();
}

// ----------------------------------------------------------------------------
// YYIAPRestoreEvent (0x00717600)
// ----------------------------------------------------------------------------
void YYIAPRestoreEvent(int _result)
{
    g_pIAPMutex->Lock();
    CDS_Map* pMap = SetupIAPDsMap(
        2,
        "type",   (double)eIAPEventType_Restore, NULL,
        "result", (double)_result,               NULL);
    QueueIAPEvent(pMap);
    g_pIAPMutex->Unlock();
}

// ----------------------------------------------------------------------------
// F_IAP_Deprecated (0x007176b0)
// ----------------------------------------------------------------------------
void F_IAP_Deprecated(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    Error_Show("IAP routine has been deprecated", true);
}

// ----------------------------------------------------------------------------
// InitIAPFunctions (0x007176d0)
// ----------------------------------------------------------------------------
void InitIAPFunctions()
{
    g_pIAPMutex = new Mutex();

    Function_Add("iap_activate",           F_IAP_Activate,          1, false);
    Function_Add("iap_status",             F_IAP_StoreState,        0, false);
    Function_Add("iap_acquire",            F_IAP_Acquire,           2, false);
    Function_Add("iap_consume",            F_IAP_Consume,           1, false);
    Function_Add("iap_is_purchased",       F_IAP_ProductPurchased,  1, false);
    Function_Add("iap_enumerate_products", F_IAP_EnumerateProducts, 1, false);
    Function_Add("iap_restore_all",        F_IAP_RestoreAll,        0, false);
    Function_Add("iap_product_details",    F_IAP_ProductDetails,    2, false);
    Function_Add("iap_purchase_details",   F_IAP_PurchaseDetails,   2, false);
    Function_Add("iap_store_status",       F_IAP_StoreState,        0, false);
    Function_Add("iap_event_queue",        F_IAP_Deprecated,        0, false);
    Function_Add("iap_product_status",     F_IAP_Deprecated,        1, false);
    Function_Add("iap_is_downloaded",      F_IAP_Deprecated,        1, false);
    Function_Add("iap_product_files",      F_IAP_Deprecated,        2, false);
    Function_Add("iap_files_purchased",    F_IAP_Deprecated,        0, false);
}
