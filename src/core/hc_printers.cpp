/**
 * @file
 * Printer profiles through the C interface (R-PRT-001, R-PRT-002): read, and a member's own copy saved.
 */
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/hc_support.h"
#include "core/printers.h"
#include "core/schema.h"

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <variant>

using hc_support::fail;
using hc_support::run;

hc_printers *hc_load_printers(const char *space_folder, const char *member_folder) {
    hc_printers *printers = nullptr;
    run([&] {
        auto loaded = core::load_printers(space_folder ? space_folder : "", member_folder ? member_folder : "");
        auto text = json::write(core::to_json(loaded));
        printers = new hc_printers{std::move(loaded), std::move(text)};
        return HC_OK;
    });
    return printers;
}

const char *hc_printers_text(const hc_printers *printers) { return printers ? printers->text.c_str() : ""; }

void hc_free_printers(hc_printers *printers) { delete printers; }

hc_status hc_save_printer(const hc_printers *printers, const char *member_folder, const char *change) {
    if (!printers || !member_folder || !*member_folder || !change)
        return fail(HC_BAD_ARGUMENT, "Saving a printer needs the printers, the member's folder and the change.");
    return run([&] {
        const auto given = json::parse(change);
        if (!given)
            return fail(HC_BAD_COMMAND, "The change is not JSON.");
        if (const auto problem = schema::check(*given, *schema::definition("printer_change")))
            return fail(HC_BAD_COMMAND, problem->c_str());
        const auto &id = *given->member("printer")->as<std::string>();
        const auto *printer = core::find_printer(printers->printers, id);
        if (!printer)
            return fail(HC_BAD_COMMAND, ("There is no printer " + id + ".").c_str());
        std::map<std::string, double, std::less<>> gaps;
        for (const auto &[name, value] : *given->member("clearances")->as<json::Object>())
            gaps.emplace(name, *value.as<double>());
        const auto edited = core::with_clearances(*printer, gaps, *given->member("date")->as<std::string>());
        if (const auto *refused = std::get_if<core::Refusal>(&edited))
            return fail(HC_BAD_COMMAND, refused->reason.c_str());
        if (const auto refused = core::save_printer(member_folder, std::get<core::Printer>(edited)))
            return fail(HC_BAD_FILE, refused->reason.c_str());
        return HC_OK;
    });
}
