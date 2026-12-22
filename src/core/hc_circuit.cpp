/**
 * @file
 * The circuit file for HackBench through the C interface (R-ELEC-002): written all or none, and not at all when there is nothing
 * to export.
 */
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/disk.h"
#include "core/electronics/circuit_export.h"
#include "core/hc_support.h"

#include <string>
#include <variant>

using hc_support::fail;
using hc_support::run;

hc_status hc_export_circuit(hc_context *context, const char *path) {
    if (!context || !path)
        return fail(HC_BAD_ARGUMENT, "hc_export_circuit needs a context and a path.");
    if (!context->session)
        return hc_support::no_document();
    return run([&] {
        const auto file = core::electronics::circuit_file(*context->session->document().snapshot());
        if (const auto *refused = std::get_if<core::Refusal>(&file))
            return fail(HC_NOTHING_TO_DO, refused->reason.c_str());
        if (const auto refused = disk::replace(path, std::get<std::string>(file), disk::real()))
            return fail(HC_BAD_FILE, refused->reason.c_str());
        return HC_OK;
    });
}
