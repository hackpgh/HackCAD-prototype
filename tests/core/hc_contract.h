/* The part of the contract test that is compiled as C. */
#ifndef HC_CONTRACT_H
#define HC_CONTRACT_H

#include "hackcad/hc_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Makes an 80 x 40 x 10 mm block and its mesh; the caller frees both. */
hc_status extrude_in_c(hc_context **context, const hc_mesh **mesh);

/* Makes a part with a 40 x 20 x 10 mm extrude, polls events, fetches the mesh, saves and closes (R-APP-003 TC-1). The
   events are copied to `events`, `size` characters long. The caller frees the mesh. */
hc_status box_in_c(const char *path, char *events, size_t size, const hc_mesh **mesh);

#ifdef __cplusplus
}
#endif

#endif
