/**
 * @file
 * The C interface of the HackCAD core: the only header a shell may include (A-API-1).
 *
 * Every function starts with `hc_`, has C linkage and uses C types only.
 */
#ifndef HACKCAD_HC_API_H
#define HACKCAD_HC_API_H

#ifdef __cplusplus
extern "C" {
#endif

/** The app's name in UTF-8. The text lives as long as the program; do not free it. */
const char *hc_app_name(void);

#ifdef __cplusplus
}
#endif

#endif
