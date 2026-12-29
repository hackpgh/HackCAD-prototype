/**
 * @file
 * The machine profiles through the C interface (R-CAM-004).
 */
#include "hackcad/hc_library.h"

#include "core/cam/machine.h"
#include "core/hc_support.h"
#include "core/json.h"

#include <string>
#include <utility>

/** The machines of a shell. */
struct hc_machines {
    std::string text;
};

hc_machines *hc_load_machines(const char *space_folder, const char *member_folder) {
    hc_machines *machines = nullptr;
    hc_support::run([&] {
        auto text = json::write(core::cam::to_json(core::cam::load_machines(space_folder ? space_folder : "", member_folder ? member_folder : "")));
        machines = new hc_machines{std::move(text)};
        return HC_OK;
    });
    return machines;
}

const char *hc_machines_text(const hc_machines *machines) { return machines ? machines->text.c_str() : ""; }

void hc_free_machines(hc_machines *machines) { delete machines; }
