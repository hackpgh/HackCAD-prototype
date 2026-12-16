/* The public header in a C file, with no other header of HackCAD's (R-FEAT-001 TC-4, R-APP-003 TC-1). */
#include "hackcad/hc_api.h"

#include "hc_contract.h"

#include <string.h>

static const char *const PART = "{\"schema\":1,\"id\":\"c1\",\"type\":\"create_part\",\"args\":{\"name\":\"Box\"}}";

hc_status extrude_in_c(hc_context **context, const hc_mesh **mesh) {
    uint64_t revision = 0;
    hc_status status;
    *mesh = NULL;
    *context = hc_create();
    if (*context == NULL)
        return HC_INTERNAL;
    status = hc_execute(*context, PART, NULL);
    if (status != HC_OK)
        return status;
    status = hc_execute(*context,
                        "{\"schema\":1,\"id\":\"c2\",\"type\":\"add_extrude\","
                        "\"args\":{\"part\":\"part-1\",\"width\":80,\"depth\":40,\"distance\":10}}",
                        &revision);
    if (status != HC_OK)
        return status;
    if (revision != 2)
        return HC_INTERNAL;
    status = hc_wait_rebuild(*context, 60000);
    if (status != HC_OK)
        return status;
    return hc_fetch_mesh(*context, "extrude-1", 0.1, 15, mesh);
}

/* The calls of box_in_c() for a context that exists. */
static hc_status box(hc_context *context, const char *path, char *events, size_t size, const hc_mesh **mesh) {
    const char *text = NULL;
    hc_status status = hc_execute(context, PART, NULL);
    if (status != HC_OK)
        return status;
    status = hc_execute(context,
                        "{\"schema\":1,\"id\":\"c2\",\"type\":\"add_extrude\","
                        "\"args\":{\"part\":\"part-1\",\"width\":40,\"depth\":20,\"distance\":10}}",
                        NULL);
    if (status != HC_OK)
        return status;
    status = hc_wait_rebuild(context, 60000);
    if (status != HC_OK)
        return status;
    status = hc_poll_events(context, &text);
    if (status != HC_OK)
        return status;
    if (strlen(text) >= size)
        return HC_INTERNAL;
    memcpy(events, text, strlen(text) + 1);
    status = hc_fetch_mesh(context, "extrude-1", 0.1, 15, mesh);
    if (status != HC_OK)
        return status;
    status = hc_save(context, path);
    if (status != HC_OK)
        return status;
    return hc_close(context);
}

hc_status box_in_c(const char *path, char *events, size_t size, const hc_mesh **mesh) {
    hc_context *context = hc_create();
    hc_status status;
    *mesh = NULL;
    if (context == NULL)
        return HC_INTERNAL;
    status = box(context, path, events, size, mesh);
    hc_destroy(context);
    return status;
}
