// ============================================================================
// Files/Javascript/Javascript_JSON.cpp
// Embedded ECMAScript JSON global object (JSON.stringify, JSON.parse) and
// internal json-c <-> YYObjectBase / JS Array conversion helpers.
// Note: DSMapToJSON and JSONToDSMap live in Files/Function/Function_File.cpp.
// ============================================================================

#include <stdio.h>
#include <string.h>
#include "Files/Javascript/Javascript.h"
#include "Files/Code/Code_Main.h"

extern "C" {
#include "json-c-0.9/bits.h"
#include "json-c-0.9/json_object.h"
#include "json-c-0.9/json_tokener.h"
#include "json-c-0.9/linkhash.h"
}

// Peer JSON value converters owned by Files/Function/Function_File.cpp
extern json_object* EncodeValue(RValue* pValue);
extern void         json_value(json_object* _jobj, RValue* pVal);

// ============================================================================
// EncodeObject (0x005bde40, Javascript_JSON.cpp:8)
// ============================================================================

json_object* EncodeObject(RValue* pValue)
{
    YYObjectBase* pObj = pValue->pObj;
    json_object* jso = json_object_new_object();

    YYObject_EnumerablePropertyNameIterator it(pObj);

    RValue propName;
    memset(&propName, 0, sizeof(propName));
    propName.kind = VALUE_UNSET;

    while (it.Next(&propName))
    {
        RValue propVal;
        JS_GetProperty(pObj, &propVal, propName.pRefString->m_thing);
        json_object* val = EncodeValue(&propVal);
        json_object_object_add(jso, propName.pRefString->m_thing, val);
    }

    return jso;
}

// ============================================================================
// JS_JSON_stringify (0x005bdfb0, Javascript_JSON.cpp:48)
// ============================================================================

void JS_JSON_stringify(RValue& result, CInstance* self, CInstance* other, int argc, RValue* args)
{
    (void)self;
    (void)other;
    (void)argc;

    json_object* jso = EncodeValue(&args[0]);
    const char* pStr = json_object_to_json_string(jso);
    YYCreateString(&result, pStr);
}

// ============================================================================
// json_parse_jsarray (0x005bdfe0, Javascript_JSON.cpp:58)
// ============================================================================

void json_parse_jsarray(json_object* _jobj, RValue& result)
{
    int len = json_object_array_length(_jobj);
    F_JSNewArray_NoArguments(result, NULL, NULL, len, NULL);

    RValue* pArrVar = result.pObj->GetYYVar(1);
    if (len > 0)
    {
        RValue* pElem = pArrVar->pObj->yyvars;
        for (int i = 0; i < len; ++i)
        {
            json_object* elemObj = json_object_array_get_idx(_jobj, i);
            json_parse(elemObj, *pElem);
            pElem->flags = ERV_Writable | ERV_Configurable;
            ++pElem;
        }
    }
}

// ============================================================================
// json_parse (0x005be060, Javascript_JSON.cpp:75)
// ============================================================================

void json_parse(json_object* _jobj, RValue& result)
{
    if (_jobj == NULL)
    {
        json_value(_jobj, &result);
        return;
    }

    switch (json_object_get_type(_jobj))
    {
    case json_type_null:
    case json_type_boolean:
    case json_type_double:
    case json_type_int:
    case json_type_string:
        json_value(_jobj, &result);
        break;
    case json_type_object:
        json_parse_to_object(_jobj, result);
        break;
    case json_type_array:
        json_parse_jsarray(_jobj, result);
        break;
    default:
        break;
    }
}

// ============================================================================
// json_parse_to_object (0x005be110, Javascript_JSON.cpp:99)
// ============================================================================

void json_parse_to_object(json_object* _jobj, RValue& result)
{
    F_JSObjectConstructor_Internal(result, NULL, NULL, 0, NULL);

    lh_table* pTable = json_object_get_object(_jobj);
    for (lh_entry* entry = pTable->head; entry != NULL; entry = entry->next)
    {
        const char* key = (const char*)entry->k;
        json_object* val = (json_object*)entry->v;

        RValue keyVal;
        RValue propVal;
        memset(&keyVal, 0, sizeof(keyVal));
        memset(&propVal, 0, sizeof(propVal));

        YYSetString(&keyVal, key);

        json_object* childObj = NULL;
        if (val != NULL)
        {
            if (json_object_get_type(val) == json_type_object ||
                json_object_get_type(val) == json_type_array)
            {
                childObj = json_object_object_get(_jobj, key);
            }
            else
            {
                childObj = val;
            }
        }

        json_parse(childObj, propVal);
        result.pObj->Add(keyVal.pRefString->m_thing, propVal, ERV_Enumerable | ERV_Writable | ERV_Configurable);

        FREE_RValue(&keyVal);
        FREE_RValue(&propVal);
    }
}

// ============================================================================
// JS_JSON_parse (0x005be2a0, Javascript_JSON.cpp:124)
// ============================================================================

void JS_JSON_parse(RValue& result, CInstance* self, CInstance* other, int argc, RValue* args)
{
    (void)self;
    (void)other;
    (void)argc;

    RValue strVal;
    memset(&strVal, 0, sizeof(strVal));
    strVal.kind = VALUE_UNSET;

    EJSRetVal rv = F_JS_ToString(strVal, &args[0]);
    if (rv == EJSRV_PROPOGATE_EXCEPTION)
    {
        return;
    }
    if (rv == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("Could not convert JSON.parse argument to string before parsing");
        return;
    }

    const char* pInput = strVal.pRefString->m_thing;
    int len = (int)strlen(pInput);

    json_tokener* tok = json_tokener_new();
    json_object* obj = json_tokener_parse_ex(tok, pInput, len);
    if (tok->err != 0)
    {
        obj = (json_object*)error_ptr(tok->err);
    }

    if (tok->char_offset < len)
    {
        char msg[1024];
        sprintf(msg, "JSON.parse - unexpected non-whitespace character at pos %d of input", tok->char_offset);
        JSThrowSyntaxError(msg);
        return;
    }

    json_tokener_free(tok);

    if (is_error(obj))
    {
        JSThrowSyntaxError("JSON.parse - error parsing input data");
        return;
    }

    json_parse(obj, result);
    json_object_put(obj);
}

// ============================================================================
// JS_JSONObjectSetup (0x005a2b90, Javascript_JSON.cpp:162)
// ============================================================================

void JS_JSONObjectSetup()
{
    RValue jsonObjVal;
    F_JSObjectConstructor_Internal(jsonObjVal, NULL, NULL, 0, NULL);
    YYObjectBase* pJSON = jsonObjVal.pObj;
    pJSON->m_class = "JSON";

    pJSON->Add("parse",     JS_SetupFunction(JS_JSON_parse,     0, false), ERV_Writable | ERV_Configurable);
    pJSON->Add("stringify", JS_SetupFunction(JS_JSON_stringify, 0, false), ERV_Writable | ERV_Configurable);

    g_pGlobal->Add("JSON", pJSON, ERV_None);
}
