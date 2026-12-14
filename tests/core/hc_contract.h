/* The part of the contract test that is compiled as C. */
#ifndef HC_CONTRACT_H
#define HC_CONTRACT_H

#include "hackcad/hc_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Makes an 80 x 40 x 10 mm block and its mesh; the caller frees both. */
hc_status extrude_in_c(hc_context **context, const hc_mesh **mesh);

#ifdef __cplusplus
}
#endif

#endif
