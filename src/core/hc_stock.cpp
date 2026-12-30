/**
 * @file
 * The stock library through the C interface (R-WOOD-001): read, and sizes or new stocks kept for the member or the space.
 */
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/hc_support.h"
#include "core/json_fields.h"
#include "core/schema.h"
#include "core/stock/library.h"

#include <optional>
#include <string>
#include <utility>

using json_fields::text_of;
using hc_support::fail;
using hc_support::run;

hc_stock *hc_load_stock(const char *reading) {
    hc_stock *result = nullptr;
    run([&] {
        const auto wanted = hc_support::stock_reading(reading);
        if (!wanted)
            return HC_BAD_ARGUMENT;
        result = new hc_stock{json::write(stock::to_json(stock::load_library(*wanted)))};
        return HC_OK;
    });
    return result;
}

const char *hc_stock_text(const hc_stock *stock) { return stock ? stock->text.c_str() : ""; }

void hc_free_stock(hc_stock *stock) { delete stock; }

hc_status hc_change_stock_library(const char *change) {
    if (!change)
        return fail(HC_BAD_ARGUMENT, "Changing the stocks needs the change.");
    return run([&] {
        const auto given = json::parse(change);
        if (!given)
            return fail(HC_BAD_COMMAND, "The change is not JSON.");
        if (const auto problem = schema::check(*given, *schema::definition("stock_library_change")))
            return fail(HC_BAD_COMMAND, problem->c_str());
        const auto folder = text_of(*given, "folder"), id = text_of(*given, "id");
        if (text_of(*given, "to") == "space")
            if (const auto refused = stock::refuse_space(folder))
                return fail(HC_BAD_COMMAND, refused->reason.c_str());
        std::optional<core::Refusal> refused;
        if (text_of(*given, "do") == "remove") {
            refused = stock::remove(folder, id);
        } else {
            stock::Change wanted{.id = id, .name = text_of(*given, "name"), .unit = text_of(*given, "unit")};
            if (const auto *like = given->member("like"))
                wanted.base = stock::entry_of(*core::read_source(*like));
            if (const auto *actual = given->member("actual"))
                for (const auto &[name, value] : *actual->as<json::Object>())
                    wanted.actual.emplace(name, *value.as<double>());
            refused = stock::save(folder, wanted);
        }
        return refused ? fail(HC_BAD_COMMAND, refused->reason.c_str()) : HC_OK;
    });
}
