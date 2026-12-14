/* The public header in a C file, with no other header of HackCAD's (R-FEAT-001 TC-4). */
#include "hackcad/hc_api.h"

#include "hc_contract.h"

hc_status extrude_in_c(hc_context **context, const hc_mesh **mesh) {
    uint64_t revision = 0;
    hc_status status;
    *mesh = NULL;
    *context = hc_create();
    if (*context == NULL)
        return HC_INTERNAL;
    status = hc_execute(*context,
                        "{\"schema\":1,\"id\":\"c1\",\"type\":\"add_extrude\","
                        "\"args\":{\"width\":80,\"depth\":40,\"distance\":10}}",
                        &revision);
    if (status != HC_OK)
        return status;
    if (revision != 1)
        return HC_INTERNAL;
    return hc_fetch_mesh(*context, "extrude-1", 0.1, 15, mesh);
}
