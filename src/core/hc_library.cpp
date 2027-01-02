/**
 * @file
 * The library through the C interface (R-LIB-001, R-LIB-002, A-LIB-1): read, searched, and its parts built for pictures.
 */
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/electronics/traced_board.h"
#include "core/hc_support.h"
#include "core/library/build.h"
#include "core/library/display.h"
#include "core/library/plate.h"
#include "core/library/view.h"
#include "core/schema.h"

#include <string>
#include <utility>
#include <variant>
#include <vector>

using hc_support::fail;
using hc_support::OwnedMesh;
using hc_support::run;

namespace {

/** The part and the size that a call names; HC_NOT_FOUND, with the reason, when the library has none such. */
hc_status find(const hc_library &library, const char *id, const char *size, const library::Part *&part) {
    part = library::find_part(library.library, id);
    if (!part)
        return fail(HC_NOT_FOUND, ("The library has no part " + std::string(id) + ".").c_str());
    if (size && *size && !library::find_size(*part, size))
        return fail(HC_NOT_FOUND, (part->name + " has no size \"" + size + "\".").c_str());
    return HC_OK;
}

} // namespace

hc_library *hc_load_library(const char *space_folder, const char *member_folder) {
    hc_library *library = nullptr;
    run([&] {
        library = new hc_library(library::load_library(space_folder ? space_folder : "", member_folder ? member_folder : ""));
        library->text = json::write(library::to_json(library->library));
        return HC_OK;
    });
    return library;
}

const char *hc_library_text(const hc_library *library) { return library ? library->text.c_str() : ""; }

void hc_free_library(hc_library *library) { delete library; }

hc_status hc_search_library(hc_library *library, const char *text, const char *shelves, const char **found) {
    if (found)
        *found = nullptr;
    if (!library || !text || !shelves || !found)
        return fail(HC_BAD_ARGUMENT, "A search needs the library, the text, the shelves shown and a place for what it finds.");
    return run([&] {
        const auto shown = json::parse(shelves);
        const auto *list = shown ? shown->as<json::Array>() : nullptr;
        if (!list)
            return fail(HC_BAD_ARGUMENT, "The shelves shown are a JSON array of their IDs.");
        std::vector<std::string> ids;
        for (const auto &shelf : *list)
            if (const auto *id = shelf.as<std::string>())
                ids.push_back(*id);
        json::Array parts;
        for (const auto index : library->search.find(text, ids))
            parts.push_back(json::Value{library->library.parts[index].id});
        library->found = json::write(json::Value{std::move(parts)});
        *found = library->found.c_str();
        return HC_OK;
    });
}

hc_status hc_library_details(hc_library *library, const char *part, const char *size, const char **details) {
    if (details)
        *details = nullptr;
    if (!library || !part || !details)
        return fail(HC_BAD_ARGUMENT, "Details need the library, a part and a place for them.");
    return run([&] {
        const library::Part *found = nullptr;
        if (const auto status = find(*library, part, size, found); status != HC_OK)
            return status;
        auto made = library::details_of(*found, size ? size : "");
        if (const auto *refusal = std::get_if<core::Refusal>(&made))
            return fail(HC_NO_SHAPE, refusal->reason.c_str());
        library->details = json::write(std::get<json::Value>(made));
        *details = library->details.c_str();
        return HC_OK;
    });
}

namespace {

/** Answers what somebody measured, which this definition of the schema describes. */
hc_status measured(const char *described, const char **answer, const char *definition, json::Value (*made)(const json::Value &)) {
    if (answer)
        *answer = nullptr;
    if (!described || !answer)
        return fail(HC_BAD_ARGUMENT, "A measured part needs its measures and a place for the answer.");
    return run([&] {
        const auto given = json::parse(described);
        if (!given)
            return fail(HC_BAD_ARGUMENT, "The measures are not JSON.");
        if (const auto problem = schema::check(*given, *schema::definition(definition)))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        thread_local std::string text;
        text = json::write(made(*given));
        *answer = text.c_str();
        return HC_OK;
    });
}

} // namespace

hc_status hc_measured_plate(const char *described, const char **answer) { return measured(described, answer, "measured_plate", library::measured_plate); }

hc_status hc_measured_display(const char *described, const char **answer) { return measured(described, answer, "measured_display", library::measured_display); }

hc_status hc_traced_board(const char *traced, const char **answer) { return measured(traced, answer, "traced_board", core::electronics::traced_board); }

hc_status hc_library_mesh(const hc_library *library, const char *part, const char *size, double chord, double angle, const hc_mesh **mesh) {
    if (mesh)
        *mesh = nullptr;
    if (!library || !part || !mesh)
        return fail(HC_BAD_ARGUMENT, "A mesh of a library part needs the library, the part and a place for the mesh.");
    return run([&] {
        const library::Part *found = nullptr;
        if (const auto status = find(*library, part, size, found); status != HC_OK)
            return status;
        const auto built = library::build(*found, size ? size : "");
        if (const auto *refusal = std::get_if<core::Refusal>(&built))
            return fail(HC_NO_SHAPE, refusal->reason.c_str());
        const auto made = kernel::tessellate(std::get<kernel::Shape>(built), chord, angle);
        if (!made)
            return fail(made.failure().error == kernel::Error::bad_input ? HC_BAD_ARGUMENT : HC_NO_SHAPE, made.failure().reason.c_str());
        *mesh = new OwnedMesh(*made);
        return HC_OK;
    });
}
