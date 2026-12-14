/**
 * @file
 * The C interface, passed on to the core's C++ code.
 */
#include "hackcad/hc_api.h"

#include "core/title.h"

const char *hc_app_name(void) {
    static const std::string name = core::title();
    return name.c_str();
}
