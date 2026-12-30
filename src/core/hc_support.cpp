/**
 * @file
 * What several files of the C interface read in the same way.
 */
#include "core/hc_support.h"

#include "core/schema.h"

#include <optional>

namespace hc_support {

std::optional<library::LayerReading> stock_reading(const char *text) {
    const auto given = json::parse(text ? text : "{}");
    if (!given) {
        fail(HC_BAD_ARGUMENT, "What to read is not JSON.");
        return std::nullopt;
    }
    if (const auto problem = schema::check(*given, *schema::definition("stock_reading"))) {
        fail(HC_BAD_ARGUMENT, problem->c_str());
        return std::nullopt;
    }
    return library::reading_of(*given);
}

} // namespace hc_support
