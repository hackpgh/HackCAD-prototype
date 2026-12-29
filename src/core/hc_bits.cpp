/**
 * @file
 * The tool library through the C interface (R-CAM-005): read, and bits kept for the member or the space.
 */
#include "hackcad/hc_library.h"

#include "core/cam/bit_library.h"
#include "core/hc_support.h"
#include "core/json.h"
#include "core/json_fields.h"
#include "core/schema.h"

#include <string>
#include <utility>

using json_fields::text_of;
using hc_support::fail;
using hc_support::run;

/** The bits of a shell. */
struct hc_bits {
    std::string text;
};

hc_bits *hc_load_bits(const char *reading) {
    hc_bits *result = nullptr;
    run([&] {
        const auto given = json::parse(reading ? reading : "{}");
        if (!given)
            return fail(HC_BAD_ARGUMENT, "What to read is not JSON.");
        if (const auto problem = schema::check(*given, *schema::definition("stock_reading")))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        auto text = json::write(core::cam::to_json(core::cam::load_bits(library::reading_of(*given))));
        result = new hc_bits{std::move(text)};
        return HC_OK;
    });
    return result;
}

const char *hc_bits_text(const hc_bits *bits) { return bits ? bits->text.c_str() : ""; }

void hc_free_bits(hc_bits *bits) { delete bits; }

hc_status hc_change_bit_library(const char *change) {
    if (!change)
        return fail(HC_BAD_ARGUMENT, "Changing the bits needs the change.");
    return run([&] {
        const auto given = json::parse(change);
        if (!given)
            return fail(HC_BAD_COMMAND, "The change is not JSON.");
        if (const auto problem = schema::check(*given, *schema::definition("bit_library_change")))
            return fail(HC_BAD_COMMAND, problem->c_str());
        const auto folder = text_of(*given, "folder");
        if (text_of(*given, "to") == "space")
            if (const auto refused = core::cam::refuse_space_bits(folder))
                return fail(HC_BAD_COMMAND, refused->reason.c_str());
        const bool removes = text_of(*given, "do") == "remove";
        const auto *bit = given->member("bit");
        if (!removes && !bit)
            return fail(HC_BAD_COMMAND, "There is no bit to keep.");
        const auto refused = removes ? core::cam::remove_bit(folder, text_of(*given, "id")) : core::cam::save_bit(folder, core::cam::bit_of(*bit));
        return refused ? fail(HC_BAD_COMMAND, refused->reason.c_str()) : HC_OK;
    });
}
