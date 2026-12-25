/* YoYo Games json-c 0.9 extension: json_object_new_null() */
#include <stdlib.h>
#include "printbuf.h"
#include "json_object.h"
#include "json_object_private.h"

static void yoyo_json_object_null_delete(struct json_object *jso)
{
    if (jso->_pb)
    {
        printbuf_free(jso->_pb);
    }
    free(jso);
}

static int yoyo_json_object_null_to_json_string(struct json_object *jso, struct printbuf *pb)
{
    (void)jso;
    return sprintbuf(pb, "null");
}

struct json_object *json_object_new_null(void)
{
    struct json_object *jso = (struct json_object *)calloc(1, sizeof(struct json_object));
    if (!jso)
    {
        return NULL;
    }
    jso->o_type = json_type_null;
    jso->_ref_count = 1;
    jso->_delete = yoyo_json_object_null_delete;
    jso->_to_json_string = yoyo_json_object_null_to_json_string;
    return jso;
}
