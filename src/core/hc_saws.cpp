/**
 * @file
 * The saw profiles through the C interface (R-WOOD-004 C4).
 */
#include "hackcad/hc_library.h"

#include "core/hc_support.h"
#include "core/json.h"
#include "core/saws/profile.h"

#include <string>
#include <utility>

/** The saws of a shell. */
struct hc_saw_profiles {
    std::string text;
};

hc_saw_profiles *hc_load_saw_profiles(const char *space_folder) {
    hc_saw_profiles *profiles = nullptr;
    hc_support::run([&] {
        auto text = json::write(core::saws::to_json(core::saws::load_saw_profiles(space_folder ? space_folder : "")));
        profiles = new hc_saw_profiles{std::move(text)};
        return HC_OK;
    });
    return profiles;
}

const char *hc_saw_profiles_text(const hc_saw_profiles *profiles) { return profiles ? profiles->text.c_str() : ""; }

void hc_free_saw_profiles(hc_saw_profiles *profiles) { delete profiles; }
